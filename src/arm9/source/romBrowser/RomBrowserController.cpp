#include "common.h"
#include <array>
#include "picoLoaderBootstrap.h"
#include "PicoLoaderProcess.h"
#include "FileType/ExtensionFileTypeProvider.h"
#include "FileType/FileType.h"
#include "FileType/Nds/NdsRomHeader.h"
#include "FileType/Nds/NdsFileType.h"
#include "core/Environment.h"
#include "SdFolderFactory.h"
#include "services/settings/IAppSettingsService.h"
#include "cheats/UsrCheatRepositoryFactory.h"
#include "audio/UiSoundService.h"
#include "cheats/EmptyCheatRepository.h"
#include "cheats/PicoLoaderCheatDataFactory.h"
#include "i18n/I18n.h"
#include "bgm/IBgmService.h"
#include "core/mini-printf.h"
#include "rtcIpc.h"
#include "backlightIpc.h"

static constexpr u16 LAUNCH_HOLD_FRAMES = 60; // one second between the cue and the game
#include "SaveFileName.h"
#include "fat/File.h"
#include "fat/Directory.h"
#include "SaveSlotIndex.h"
#include "RomBrowserController.h"

namespace
{
    void SyncSaves();
}

RomBrowserController::RomBrowserController(
    IAppSettingsService* appSettingsService, IGameDataService* gameDataService,
    IBgmService* bgmService, TaskQueueBase* ioTaskQueue, TaskQueueBase* bgTaskQueue)
    : _appSettingsService(appSettingsService)
    , _gameDataService(gameDataService)
    , _bgmService(bgmService)
    , _ioTaskQueue(ioTaskQueue), _bgTaskQueue(bgTaskQueue)
    , _fileTypeProvider(appSettingsService->GetAppSettings())
{
    _ioTaskQueue->Enqueue([] (const vu8& cancelRequested)
    {
        SyncSaves();
        return TaskResult<void>::Completed();
    });
}

namespace
{
    constexpr const char* kSavesFolder = "/_pico/custom/saves";
    constexpr u32 kSavesFolderLength = 19; // strlen("/_pico/custom/saves")

    // Every save lives flat in the saves folder: <saves folder>/<base>.sav.
    FRESULT BuildSavesFolderPath(TCHAR* buffer, u32 bufferLength)
    {
        if (kSavesFolderLength + 1 > bufferLength)
            return FR_NOT_ENOUGH_CORE;
        strcpy(buffer, kSavesFolder);
        return FR_OK;
    }

    FRESULT CopyFile(const TCHAR* source, const TCHAR* target, bool overwrite = false)
    {
        File sourceFile;
        FRESULT result = sourceFile.Open(source, FA_READ | FA_OPEN_EXISTING);
        if (result != FR_OK)
            return result;

        File targetFile;
        result = targetFile.Open(target, FA_WRITE | (overwrite ? FA_CREATE_ALWAYS : FA_CREATE_NEW));
        if (result != FR_OK)
            return result;

        auto buffer = std::make_unique<u8[]>(4096);
        while (result == FR_OK)
        {
            u32 bytesRead = 0;
            result = sourceFile.Read(buffer.get(), 4096, bytesRead);
            if (result != FR_OK || bytesRead == 0)
                break;
            u32 bytesWritten = 0;
            result = targetFile.Write(buffer.get(), bytesRead, bytesWritten);
            if (result != FR_OK || bytesWritten != bytesRead)
            {
                result = result != FR_OK ? result : FR_DISK_ERR;
                break;
            }
        }

        if (result == FR_OK)
            result = targetFile.Sync();
        FRESULT closeResult = targetFile.Close();
        if (result == FR_OK)
            result = closeResult;
        sourceFile.Close();
        if (result != FR_OK)
            f_unlink(target);
        return result;
    }

    FRESULT EnsureDirectory(const TCHAR* path)
    {
        TCHAR temp[256];
        u32 length = strlen(path);
        if (length == 0 || length >= sizeof(temp))
            return FR_INVALID_NAME;
        memcpy(temp, path, length + 1);

        for (u32 i = 1; ; i++)
        {
            if (temp[i] != '/' && temp[i] != 0)
                continue;
            TCHAR separator = temp[i];
            temp[i] = 0;
            FRESULT result = f_mkdir(temp);
            if (result != FR_OK && result != FR_EXIST)
                return result;
            FILINFO info;
            if (f_stat(temp, &info) != FR_OK || !(info.fattrib & AM_DIR))
                return FR_INVALID_NAME;
            temp[i] = separator;
            if (separator == 0)
                break;
        }
        return FR_OK;
    }

    constexpr const char* kSyncManifest = "/_pico/custom/saves/.sync";
    constexpr const char* kSyncManifestTmp = "/_pico/custom/saves/.sync.tmp";
    constexpr const char* kLegacyMirrorManifest = "/_pico/custom/saves/.mirror";
    constexpr const char* kLegacyMirrorManifestTmp = "/_pico/custom/saves/.mirror.tmp";
    constexpr u32 kSyncManifestMax = 64 * 1024;

    bool IsValidSyncRecord(const char* relative)
    {
        if (!relative[0] || relative[0] == '/' || strstr(relative, ".."))
            return false;
        const char* name = strrchr(relative, '/');
        name = name ? name + 1 : relative;
        u32 baseLength;
        return ParseSaveFileName(name, baseLength) == 0;
    }

    bool WriteAll(File& file, const char* data, u32 length)
    {
        u32 written = 0;
        return file.Write(data, length, written) == FR_OK && written == length;
    }

    /// @brief The next-to-ROM save path, relative to the card root, for a save
    ///        name in the current folder.
    bool BuildRelativeSavePath(const char* name, char* out, u32 size)
    {
        TCHAR cwd[256];
        if (f_getcwd(cwd, sizeof(cwd)) != FR_OK)
            return false;
        u32 length = strlen(cwd);
        while (length > 1 && cwd[length - 1] == '/')
            cwd[--length] = 0;
        const TCHAR* relative = cwd;
        const TCHAR* colon = strchr(cwd, ':');
        const TCHAR* firstSlash = strchr(cwd, '/');
        if (colon && (!firstSlash || colon < firstSlash))
            relative = colon + 1;
        while (*relative == '/')
            relative++;
        u32 relativeLength = strlen(relative);
        u32 nameLength = strlen(name);
        u32 needed = (relativeLength ? relativeLength + 1 : 0) + nameLength + 1;
        if (needed > size)
            return false;
        out[0] = 0;
        if (relativeLength)
        {
            strcpy(out, relative);
            strcat(out, "/");
        }
        strcat(out, name);
        return true;
    }

    std::unique_ptr<char[]> LoadSyncManifest(u32& size)
    {
        size = 0;
        File manifest;
        if (manifest.Open(kSyncManifest, FA_READ | FA_OPEN_EXISTING) != FR_OK)
            return nullptr;
        u32 fileSize = manifest.GetSize();
        if (fileSize == 0 || fileSize > kSyncManifestMax)
        {
            manifest.Close();
            return nullptr;
        }
        auto data = std::make_unique<char[]>(fileSize + 1);
        if (!manifest.ReadExact(data.get(), fileSize))
        {
            manifest.Close();
            return nullptr;
        }
        manifest.Close();
        data[fileSize] = 0;
        size = fileSize;
        return data;
    }

    bool ManifestContains(const char* data, u32 size, const char* relative)
    {
        if (!data)
            return false;
        u32 wanted = strlen(relative);
        const char* end = data + size;
        const char* line = data;
        while (line < end)
        {
            const char* newline = static_cast<const char*>(memchr(line, '\n', end - line));
            const char* lineEnd = newline ? newline : end;
            u32 length = lineEnd - line;
            while (length != 0 && (line[length - 1] == '\r' || line[length - 1] == ' '))
                length--;
            if (length == wanted && memcmp(line, relative, wanted) == 0)
                return true;
            if (!newline)
                break;
            line = newline + 1;
        }
        return false;
    }

    bool AppendSyncRecord(const char* relative)
    {
        File manifest;
        if (manifest.Open(kSyncManifest, FA_WRITE | FA_OPEN_APPEND) != FR_OK)
            return false;
        bool ok = WriteAll(manifest, relative, strlen(relative)) &&
            WriteAll(manifest, "\n", 1);
        if (ok)
            ok = manifest.Sync() == FR_OK;
        FRESULT closeResult = manifest.Close();
        return ok && closeResult == FR_OK;
    }

    void RemoveSyncRecord(const char* relative)
    {
        u32 size;
        auto data = LoadSyncManifest(size);
        if (!data)
            return;
        File manifest;
        if (manifest.Open(kSyncManifestTmp, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
            return;
        bool ok = true;
        u32 wanted = strlen(relative);
        const char* end = data.get() + size;
        const char* line = data.get();
        while (line < end)
        {
            const char* newline = static_cast<const char*>(memchr(line, '\n', end - line));
            const char* lineEnd = newline ? newline : end;
            u32 length = lineEnd - line;
            while (length != 0 && (line[length - 1] == '\r' || line[length - 1] == ' '))
                length--;
            bool match = length == wanted && memcmp(line, relative, wanted) == 0;
            if (!match && length != 0)
            {
                ok = WriteAll(manifest, line, length) && WriteAll(manifest, "\n", 1) && ok;
            }
            if (!newline)
                break;
            line = newline + 1;
        }
        if (ok)
            ok = manifest.Sync() == FR_OK;
        FRESULT closeResult = manifest.Close();
        if (ok && closeResult == FR_OK)
        {
            f_unlink(kSyncManifest);
            if (f_rename(kSyncManifestTmp, kSyncManifest) != FR_OK)
                LOG_ERROR("Couldn't replace %s\n", kSyncManifest);
        }
        else
        {
            f_unlink(kSyncManifestTmp);
            LOG_ERROR("Couldn't update %s\n", kSyncManifest);
        }
    }

    /// @brief Older layouts mirrored the game's folder under the saves folder.
    ///        Bring those saves to the flat root before reading the manifest.
    void FlattenSavesDirectory(const TCHAR* directoryPath, u32 depth, u32& budget)
    {
        if (depth > 8 || budget == 0)
            return;
        Directory directory;
        if (directory.Open(directoryPath) != FR_OK)
            return;
        auto buffers = std::make_unique<TCHAR[]>(256 * 2);
        TCHAR* childPath = buffers.get();
        TCHAR* flatPath = childPath + 256;
        FILINFO info;
        while (budget-- != 0)
        {
            if (directory.Read(&info) != FR_OK || info.fname[0] == 0)
                break;
            if (strcmp(info.fname, ".") == 0 || strcmp(info.fname, "..") == 0)
                continue;
            if (strlen(directoryPath) + 1 + strlen(info.fname) + 1 > 256)
                continue;
            strcpy(childPath, directoryPath);
            strcat(childPath, "/");
            strcat(childPath, info.fname);
            if (info.fattrib & AM_DIR)
            {
                FlattenSavesDirectory(childPath, depth + 1, budget);
                continue;
            }
            u32 baseLength;
            if (depth == 0 || ParseSaveFileName(info.fname, baseLength) < 0)
                continue;
            if (kSavesFolderLength + 1 + strlen(info.fname) + 1 > 256)
                continue;
            strcpy(flatPath, kSavesFolder);
            strcat(flatPath, "/");
            strcat(flatPath, info.fname);
            FILINFO flatInfo;
            if (f_stat(flatPath, &flatInfo) == FR_OK)
            {
                LOG_WARNING("Keeping flat %s; %s stays nested\n", flatPath, childPath);
                continue;
            }
            if (CopyFile(childPath, flatPath) == FR_OK)
                f_unlink(childPath);
            else
                LOG_ERROR("Couldn't flatten %s\n", childPath);
        }
        directory.Close();
    }

    void MigrateLegacyManifest()
    {
        FILINFO info;
        if (f_stat(kSyncManifest, &info) != FR_OK &&
            f_stat(kLegacyMirrorManifest, &info) == FR_OK)
        {
            if (f_rename(kLegacyMirrorManifest, kSyncManifest) != FR_OK)
                LOG_ERROR("Couldn't rename %s\n", kLegacyMirrorManifest);
        }
        f_unlink(kLegacyMirrorManifestTmp);
    }

    /// @brief Saves in the saves folder are authoritative. Every recorded pair
    ///        is mirrored next to its ROM; a record whose save is gone takes the
    ///        next-to-ROM copy and the record with it.
    void SyncSaves()
    {
        u32 budget = 1024;
        FlattenSavesDirectory(kSavesFolder, 0, budget);
        MigrateLegacyManifest();

        u32 size;
        auto data = LoadSyncManifest(size);
        if (!data)
            return;

        File manifest;
        if (manifest.Open(kSyncManifestTmp, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
            return;

        bool ok = true;
        TCHAR savesPath[256];
        TCHAR ntrPath[256];
        char record[256];
        const char* end = data.get() + size;
        const char* line = data.get();
        while (line < end)
        {
            const char* newline = static_cast<const char*>(memchr(line, '\n', end - line));
            const char* lineEnd = newline ? newline : end;
            u32 length = lineEnd - line;
            while (length != 0 && (line[length - 1] == '\r' || line[length - 1] == ' '))
                length--;
            if (length != 0 && length < sizeof(record))
            {
                memcpy(record, line, length);
                record[length] = 0;
                const char* name = strrchr(record, '/');
                name = name ? name + 1 : record;
                bool keep = false;
                if (IsValidSyncRecord(record) &&
                    kSavesFolderLength + 1 + strlen(name) + 1 <= sizeof(savesPath) &&
                    1 + length + 1 <= sizeof(ntrPath))
                {
                    strcpy(savesPath, kSavesFolder);
                    strcat(savesPath, "/");
                    strcat(savesPath, name);
                    strcpy(ntrPath, "/");
                    strcat(ntrPath, record);

                    FILINFO savesInfo;
                    if (f_stat(savesPath, &savesInfo) == FR_OK &&
                        !(savesInfo.fattrib & AM_DIR))
                    {
                        FRESULT copyResult = CopyFile(savesPath, ntrPath, true);
                        if (copyResult != FR_OK)
                            LOG_ERROR("Couldn't mirror %s (%d)\n", ntrPath, copyResult);
                        keep = true;
                    }
                    else
                    {
                        FILINFO ntrInfo;
                        if (f_stat(ntrPath, &ntrInfo) == FR_OK &&
                            !(ntrInfo.fattrib & AM_DIR))
                        {
                            FRESULT unlinkResult = f_unlink(ntrPath);
                            if (unlinkResult != FR_OK)
                            {
                                LOG_ERROR("Couldn't remove %s (%d)\n", ntrPath, unlinkResult);
                                keep = true;
                            }
                        }
                    }
                }
                if (keep)
                {
                    ok = WriteAll(manifest, record, length) &&
                        WriteAll(manifest, "\n", 1) && ok;
                }
            }
            if (!newline)
                break;
            line = newline + 1;
        }

        if (ok)
            ok = manifest.Sync() == FR_OK;
        FRESULT closeResult = manifest.Close();
        if (ok && closeResult == FR_OK)
        {
            f_unlink(kSyncManifest);
            if (f_rename(kSyncManifestTmp, kSyncManifest) != FR_OK)
                LOG_ERROR("Couldn't replace %s\n", kSyncManifest);
        }
        else
        {
            f_unlink(kSyncManifestTmp);
            LOG_ERROR("Couldn't update %s\n", kSyncManifest);
        }
    }
}

void RomBrowserController::NavigateToPath(const TCHAR* name)
{
    StringUtil::Copy(_navigatePath, name, sizeof(_navigatePath) / sizeof(_navigatePath[0]));
    _stateMachine.Fire(RomBrowserStateTrigger::Navigate);
}

void RomBrowserController::LaunchFile(const FileInfo& fileInfo, const char* gameCode)
{
    _triggerFileInfo = FileInfo(fileInfo);
    StringUtil::Copy(_triggerGameCode, gameCode ? gameCode : "",
        sizeof(_triggerGameCode) / sizeof(_triggerGameCode[0]));
    // One save per game, always the plain <base>.sav.
    _launchSaveSlot = 0;
    _launchHoldFrames = LAUNCH_HOLD_FRAMES;
    _launchReady = false;
    PlayUiSound(UiSound::Launch);
    _stateMachine.Fire(RomBrowserStateTrigger::Launch);
}

void RomBrowserController::LaunchSelectedGame()
{
    const FileInfo* game = GetSelectedGame();
    if (game)
        LaunchFile(*game, FindGameCode(_romBrowserViewModel->GetSelectedItem()));
}

const FileInfo* RomBrowserController::GetSelectedGame() const
{
    if (!_romBrowserViewModel.IsValid())
        return nullptr;
    int selectedItem = _romBrowserViewModel->GetSelectedItem();
    if (selectedItem < 0)
        return nullptr;
    const auto& item = _romBrowserViewModel->GetFileInfoManager().GetItem(selectedItem);
    return item.GetFileType()->GetClassification() == FileTypeClassification::Game ? &item : nullptr;
}

const char* RomBrowserController::FindGameCode(int index) const
{
    auto& fileInfoManager = _romBrowserViewModel->GetFileInfoManager();
    if (!fileInfoManager.IsFileInfoLoaded(index))
        return nullptr;
    const auto* info = fileInfoManager.GetInternalFileInfo(index);
    return info ? info->GetGameCode() : nullptr;
}

int RomBrowserController::PickRandomGame()
{
    if (!_romBrowserViewModel.IsValid()
        || _stateMachine.GetCurrentState() != RomBrowserState::Browser)
        return -1;
    auto& fileInfoManager = _romBrowserViewModel->GetFileInfoManager();
    u32 gameCount = fileInfoManager.GetGameCount();
    if (gameCount == 0)
        return -1;
    u32 pick = gRandomGenerator->NextU32(gameCount);
    for (u32 i = 0; i < fileInfoManager.GetItemCount(); i++)
    {
        const auto& item = fileInfoManager.GetItem(i);
        if (item.GetFileType()->GetClassification() != FileTypeClassification::Game)
            continue;
        if (pick == 0)
        {
            // Start it straight away; the universal launch hold gives the
            // browser its second to show the pick.
            LaunchFile(item, FindGameCode((int)i));
            return (int)i;
        }
        pick--;
    }
    return -1;
}

FRESULT RomBrowserController::BuildCurrentFolderFilePath(const char* fileName,
    TCHAR* buffer, u32 bufferLength) const
{
    buffer[0] = 0;
    FRESULT folderResult = f_getcwd(buffer, bufferLength);
    int idx = strlcat(buffer, "/", bufferLength);
    // collapse a "//" at the root; guard idx>=2 in case f_getcwd left the
    // buffer empty (then idx==1 and buffer[idx-2] would read out of bounds)
    if (idx >= 2 && buffer[idx - 2] == '/')
    {
        buffer[idx - 1] = 0;
    }
    strlcat(buffer, fileName, bufferLength);
    return folderResult;
}

void RomBrowserController::ToggleFavorite(const FileInfo& fileInfo, const char* gameCode)
{
    // store the path on the entry, as launch tracking does, for tools that read
    // the game data file
    TCHAR fullPath[256];
    BuildCurrentFolderFilePath(fileInfo.GetFileName(), fullPath,
        sizeof(fullPath) / sizeof(fullPath[0]));
    _gameDataService->ToggleFavorite(fileInfo.GetFileName(), gameCode, fullPath);
    _gameDataService->SaveAsync(_ioTaskQueue);
    PlayUiSound(UiSound::Action);
    if (_favoritesFilter)
    {
        // showing only favorites: toggling the mark adds or removes the game
        _stateMachine.Fire(RomBrowserStateTrigger::ChangeDisplayMode);
    }
}

void RomBrowserController::ToggleCompleted(const FileInfo& fileInfo, const char* gameCode)
{
    TCHAR fullPath[256];
    BuildCurrentFolderFilePath(fileInfo.GetFileName(), fullPath,
        sizeof(fullPath) / sizeof(fullPath[0]));
    _gameDataService->ToggleCompleted(fileInfo.GetFileName(), gameCode, fullPath);
    _gameDataService->SaveAsync(_ioTaskQueue);
    PlayUiSound(UiSound::Action);
    if (_completedFilter)
    {
        // showing only completed: toggling the mark adds or removes the game
        _stateMachine.Fire(RomBrowserStateTrigger::ChangeDisplayMode);
    }
}

void RomBrowserController::SetFilters(bool favoritesFilter, bool completedFilter, bool newFilter)
{
    _favoritesFilter = favoritesFilter;
    _completedFilter = completedFilter;
    _newFilter = newFilter;
    _hideFiltersAfterApply = true;
    _stateMachine.Fire(RomBrowserStateTrigger::ChangeDisplayMode);
}

void RomBrowserController::NavigateUp()
{
    if (_isAtRoot)
        return;
    PlayUiSound(UiSound::Cancel);
    NavigateToPath("..");
}

void RomBrowserController::ShowGameInfo(const FileInfo& fileInfo)
{
    _triggerFileInfo = FileInfo(fileInfo);
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowGameInfo);
}

void RomBrowserController::HideGameInfo()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideGameInfo);
}

void RomBrowserController::ShowGameActions(const FileInfo& fileInfo)
{
    _triggerFileInfo = FileInfo(fileInfo);
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowGameActions);
}

void RomBrowserController::HideGameActions()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideGameActions);
}

void RomBrowserController::ShowDisplaySettings()
{
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowDisplaySettings);
}

void RomBrowserController::ShowAccessibility()
{
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowAccessibility);
}

void RomBrowserController::HideAccessibility()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideAccessibility);
}


void RomBrowserController::ShowCheatsForSelectedGame()
{
    const FileInfo* game = GetSelectedGame();
    if (game && game->GetFileType() == &NdsFileType::sInstance)
    {
        ShowGameInfo(*game);
    }
    else
    {
        PlayUiSound(UiSound::Action);
        _stateMachine.Fire(RomBrowserStateTrigger::ShowCheats);
    }
}

void RomBrowserController::FormatNowDateTime(TCHAR* buffer, u32 bufferLength) const
{
    rtc_datetime_t dateTime;
    rtc_readDateTime(&dateTime);
    // the rtc registers hold BCD values, which %x renders as decimal digits
    mini_snprintf(buffer, bufferLength, "20%02x-%02x-%02x %02x:%02x",
        dateTime.date.year, dateTime.date.month, dateTime.date.monthDay,
        dateTime.time.hour, dateTime.time.minute);
}

void RomBrowserController::ShowFilters()
{
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowFilters);
}

void RomBrowserController::HideFilters()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideFilters);
}

void RomBrowserController::ShowAbout()
{
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowAbout);
}

void RomBrowserController::HideAbout()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideAbout);
}

void RomBrowserController::ShowKeybinds()
{
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowKeybinds);
}

void RomBrowserController::HideKeybinds()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideKeybinds);
}

void RomBrowserController::HideDisplaySettings()
{
    if (_saveSettingsPending)
    {
        _saveSettingsPending = false;
        _ioTaskQueue->Enqueue([this] (const vu8& cancelRequested)
        {
            _appSettingsService->Save();
            return TaskResult<void>::Completed();
        });
    }
    _stateMachine.Fire(RomBrowserStateTrigger::HideDisplaySettings);
}

void RomBrowserController::ShowDisplay()
{
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowDisplay);
}

void RomBrowserController::HideDisplay()
{
    if (_saveSettingsPending)
    {
        _saveSettingsPending = false;
        _ioTaskQueue->Enqueue([this] (const vu8& cancelRequested)
        {
            _appSettingsService->Save();
            return TaskResult<void>::Completed();
        });
    }
    _stateMachine.Fire(RomBrowserStateTrigger::HideDisplay);
}

void RomBrowserController::ShowAppearance()
{
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowAppearance);
}

void RomBrowserController::SetRomBrowserDisplaySettings(
    const RomBrowserDisplaySettings& romBrowserDisplaySettings)
{
    _appSettingsService->GetAppSettings().romBrowserDisplaySettings = romBrowserDisplaySettings;
    _saveSettingsPending = true;
    _hideDisplayAfterApply = true;
    _stateMachine.Fire(RomBrowserStateTrigger::ChangeDisplayMode);
}

void RomBrowserController::SetBacklightLevel(int level)
{
    if (level < 0 || level > 4)
        return;
    // apply immediately and keep it in memory only; no browser rebuild is
    // needed for this
    backlight_setLevel(level);
}

int RomBrowserController::GetBacklightLevel() const
{
    return backlight_getLevel();
}

bool RomBrowserController::HasBacklightLevels() const
{
    return backlight_hasLevels();
}

int RomBrowserController::GetBacklightLevelCount() const
{
    return backlight_getLevelCount();
}

bool RomBrowserController::IsGameFile(const char* fileName) const
{
    return _fileTypeProvider.GetFileType(fileName)->GetClassification() == FileTypeClassification::Game;
}

void RomBrowserController::Update()
{
    _stateMachine.Update();
    if (_stateMachine.HasStateChanged())
    {
        HandleTrigger();
    }
    switch (_stateMachine.GetCurrentState())
    {
        case RomBrowserState::Start:
        {
            LOG_DEBUG("RomBrowserState::Start\n");
            const auto& lastUsed = _appSettingsService->GetAppSettings().lastUsedFilePath;
            if (strlen(lastUsed.GetString()) != 0)
            {
                NavigateToPath(lastUsed.GetString());
            }
            else
            {
                NavigateToPath("/");
            }
            break;
        }
        case RomBrowserState::Browser:
        {
            break;
        }
        case RomBrowserState::LoadingFolder:
        {
            if (_navigateTask.GetTask().IsCompletedSuccessfully())
            {
                _navigateTask.Dispose();
                _stateMachine.Fire(RomBrowserStateTrigger::FolderLoadDone);
            }
            break;
        }
        case RomBrowserState::Launching:
        {
            if (_launchCheckTask.IsValid() && _launchCheckTask.GetTask().IsCompleted())
            {
                _launchCheckTask.Dispose();
                LaunchRefusal refusal = _launchRefusal;
                if (refusal == LaunchRefusal::None)
                {
                    _launchReady = true;
                }
                else
                {
                    if (refusal == LaunchRefusal::DsiOnly)
                    {
                        StringUtil::Copy(_launchRefusedText, I18n::Get(Str::NeedsDsiOr3ds),
                            sizeof(_launchRefusedText));
                    }
                    else if (refusal == LaunchRefusal::SaveNameTooLong)
                    {
                        mini_snprintf(_launchRefusedText, sizeof(_launchRefusedText),
                            I18n::Get(Str::SaveNameTooLong), (int)_launchSaveSlot);
                    }
                    else if (refusal == LaunchRefusal::FolderPathTooLong)
                    {
                        StringUtil::Copy(_launchRefusedText, I18n::Get(Str::FolderPathTooLong),
                            sizeof(_launchRefusedText));
                    }
                    else if (refusal == LaunchRefusal::SaveFolderUnavailable)
                    {
                        StringUtil::Copy(_launchRefusedText, I18n::Get(Str::SavesUnavailable),
                            sizeof(_launchRefusedText));
                    }
                    else
                    {
                        StringUtil::Copy(_launchRefusedText, I18n::Get(Str::GameUnreadable),
                            sizeof(_launchRefusedText));
                    }
                    _stateMachine.Fire(RomBrowserStateTrigger::LaunchRefused);
                }
            }
            if (_launchHoldFrames > 0)
                _launchHoldFrames--;
            if (_launchReady && _launchHoldFrames == 0)
            {
                _launchReady = false;
                BeginLaunch();
            }
            break;
        }
        default:
        {
            break;
        }
    }

    // A sheet whose settings changed on close waits for the rebuild it asked
    // for, then closes on the following frame.
    if (_hideFiltersAfterApply)
    {
        _hideFiltersAfterApply = false;
        if (_stateMachine.GetCurrentState() == RomBrowserState::Filters)
            _stateMachine.Fire(RomBrowserStateTrigger::HideFilters);
    }
    if (_hideDisplayAfterApply)
    {
        _hideDisplayAfterApply = false;
        if (_stateMachine.GetCurrentState() == RomBrowserState::Display)
            _stateMachine.Fire(RomBrowserStateTrigger::HideDisplay);
    }
}

void RomBrowserController::HandleTrigger()
{
    switch (_stateMachine.GetLastTrigger())
    {
        case RomBrowserStateTrigger::Navigate:
            HandleNavigateTrigger();
            break;

        case RomBrowserStateTrigger::FolderLoadDone:
            HandleFolderLoadDoneTrigger();
            break;

        case RomBrowserStateTrigger::Launch:
            HandleLaunchTrigger();
            break;

        case RomBrowserStateTrigger::ChangeDisplayMode:
            HandleChangeDisplayModeTrigger();
            break;

        default:
            break;
    }
}

void RomBrowserController::HandleNavigateTrigger()
{
    LOG_DEBUG("RomBrowserStateTrigger::Navigate\n");
    _navigateTask = _ioTaskQueue->Enqueue([this] (const vu8& cancelRequested)
    {
        if (!_coverRepository)
        {
            _coverRepository = std::make_unique<CoverRepository>();
            _coverRepository->Initialize();
        }
        if (!_iconRepository)
        {
            _iconRepository = std::make_unique<IconRepository>();
            _iconRepository->Initialize();
        }
        if (!_bannerRepository)
        {
            _bannerRepository = std::make_unique<BannerRepository>();
            _bannerRepository->Initialize();
        }
        if (!_cheatRepository)
        {
            _cheatRepository = UsrCheatRepositoryFactory().FromUsrCheatDat("/_pico/usrcheat.dat");
            if (!_cheatRepository)
            {
                // When usrcheat.dat is not found or cannot be read use a dummy empty cheat repository
                _cheatRepository = std::make_unique<EmptyCheatRepository>();
            }
        }

        u64 startTick = gTickCounter.GetValue();
        _navigateFileName = nullptr;
        // Going up: land on the folder just left instead of the first entry, so
        // stepping out of a folder does not lose the user's place. The current
        // directory is read here, on the IO thread, because that is the thread
        // that owns the cwd - f_chdir below runs here too, and reading the card
        // from the main thread is unreliable.
        if (strcmp(_navigatePath, "..") == 0)
        {
            TCHAR currentPath[256];
            if (f_getcwd(currentPath, sizeof(currentPath) / sizeof(currentPath[0])) == FR_OK)
            {
                // "fat:/Games/nds" -> "nds"; at the root the separator is the
                // last character, so there is nothing to preselect
                const TCHAR* folderName = strrchr(currentPath, '/');
                if (folderName && folderName[1] != 0)
                {
                    StringUtil::Copy(_navigateSelectName, folderName + 1,
                        sizeof(_navigateSelectName) / sizeof(_navigateSelectName[0]));
                    _navigateFileName = _navigateSelectName;
                }
            }
        }
        if (strcmp(_navigatePath, "/") != 0) // can't f_stat on root dir
        {
            FILINFO fileInfo;
            if (f_stat(_navigatePath, &fileInfo) != FR_OK)
            {
                StringUtil::Copy(_navigatePath, "/", sizeof(_navigatePath) / sizeof(_navigatePath[0]));
            }
            else if (!(fileInfo.fattrib & AM_DIR))
            {
                _navigateFileName = strrchr(_navigatePath, '/') + 1;
                _navigateFileName[-1] = 0;
            }
        }
        f_chdir(_navigatePath);
        TCHAR cwd[256];
        if (f_getcwd(cwd, sizeof(cwd) / sizeof(cwd[0])) == FR_OK)
        {
            _isAtRoot = strcmp(cwd, "/") == 0 || strcmp(cwd, "fat:/") == 0 ||
                strcmp(cwd, "sd:/") == 0;
        }
        SdFolderFactory sdFolderFactory { &_fileTypeProvider };
        _newSdFolder = sdFolderFactory.CreateFromPath(".");
        if (_newSdFolder)
        {
            // Probed unconditionally, not gated on the current "hide empty
            // folders" setting: the cached bit must already be correct
            // whenever the toggle is flipped later (main thread, no I/O -
            // see HandleChangeDisplayModeTrigger), including while the user
            // is already inside the folder. cwd is still _navigatePath here,
            // so bare relative names resolve without building full paths.
            // readBudget is declared once here and shared across every
            // sibling folder below (HasVisibleContent decrements it, never
            // resets it) - otherwise each sibling would get its own fresh
            // allowance and a folder full of large, mostly-empty siblings
            // (photos, DSi system data, ...) could cost their sum instead of
            // a single bounded worst case for the whole navigation.
            int readBudget = SdFolderFactory::kInitialReadBudget;
            // Save slots are local files next to the ROM, noted from names this
            // navigation already reads.
            SaveSlotIndex saveSlotIndex { *_newSdFolder };
            TCHAR savesFolderPath[256];
            if (BuildSavesFolderPath(savesFolderPath, sizeof(savesFolderPath)) == FR_OK)
            {
                // A next-to-ROM save with no .sync record is new to the
                // launcher: import it into saves/, which then owns it, and
                // record the pair. A recorded save whose manager copy is gone
                // has been deleted there, so its local copy goes too.
                u32 syncSize = 0;
                auto syncRecords = LoadSyncManifest(syncSize);
                bool savesFolderReady = false;
                for (int i = 0; i < _newSdFolder->GetFileCount(); i++)
                {
                    FileInfo* file = _newSdFolder->GetFiles()[i];
                    if (file->GetFileType()->GetClassification() == FileTypeClassification::Folder)
                        continue;
                    const char* name = file->GetFileName();
                    u32 baseLength;
                    if (ParseSaveFileName(name, baseLength) < 0)
                        continue;
                    if (strlen(savesFolderPath) + 1 + strlen(name) + 1 > 256)
                        continue;
                    char relative[256];
                    if (!BuildRelativeSavePath(name, relative, sizeof(relative)))
                        continue;
                    TCHAR managerPath[256];
                    strcpy(managerPath, savesFolderPath);
                    strcat(managerPath, "/");
                    strcat(managerPath, name);
                    bool linked = ManifestContains(syncRecords.get(), syncSize, relative);
                    if (linked)
                    {
                        FILINFO managerInfo;
                        if (f_stat(managerPath, &managerInfo) != FR_OK)
                        {
                            f_unlink(name);
                            RemoveSyncRecord(relative);
                        }
                        continue;
                    }
                    if (!savesFolderReady)
                    {
                        if (EnsureDirectory(savesFolderPath) != FR_OK)
                            break;
                        savesFolderReady = true;
                    }
                    FRESULT importResult = CopyFile(name, managerPath, true);
                    if (importResult != FR_OK)
                    {
                        LOG_ERROR("Couldn't import save %s (%d)\n", managerPath, importResult);
                    }
                    else if (!AppendSyncRecord(relative))
                    {
                        LOG_ERROR("Couldn't record save %s\n", relative);
                    }
                }
            }
            FileInfo* const* files = _newSdFolder->GetFiles();
            for (int i = 0; i < _newSdFolder->GetFileCount(); i++)
            {
                FileInfo* file = files[i];
                if (file->GetFileType()->GetClassification() != FileTypeClassification::Folder)
                {
                    saveSlotIndex.AddSaveFile(file->GetFileName());
                }
                else
                {
                    // Entries the listing always drops are not worth a single
                    // read: FilterAndSort discards dot-named and hidden ones
                    // unconditionally. On a card that has been in a Mac this is
                    // most of the cost (.Spotlight-V100 alone is a deep tree of
                    // files nobody ever sees) and it changes between sessions,
                    // which made the whole feature look random.
                    if (file->GetFileName()[0] == '.' || file->IsHidden())
                        continue;
                    // Deliberately NOT filter-aware. Emptiness means "has no
                    // content at all", the same answer whatever the favorites or
                    // completed filter is doing, for two reasons: a filter-aware
                    // probe cannot stop at the first game it finds, so a folder
                    // of 200 unmarked roms cost 200 reads and ate the whole
                    // budget (every folder after it then failed open and came
                    // back into view); and the cached answer would go stale the
                    // moment a filter is toggled, since that only rebuilds the
                    // view model - it does not reload the folder. The trade is
                    // that with a filter on, a listed folder may turn out to
                    // hold nothing that matches.
                    file->SetEmptyFolder(!sdFolderFactory.HasVisibleContent(
                        file->GetFileName(), readBudget));
                }
            }
        }
        u64 endTick = gTickCounter.GetValue();
        LOG_DEBUG("Loading files in folder took: %d us\n", (u32)TickCounter::TicksToMicroSeconds(endTick - startTick));

        // folders can bring their own music via a bgm.bcstm inside them
        FILINFO bgmFileInfo;
        if (f_stat("bgm.bcstm", &bgmFileInfo) == FR_OK && !(bgmFileInfo.fattrib & AM_DIR))
        {
            TCHAR bgmPath[256];
            f_getcwd(bgmPath, sizeof(bgmPath) / sizeof(bgmPath[0]));
            int idx = strlcat(bgmPath, "/", sizeof(bgmPath));
            if (bgmPath[idx - 2] == '/')
            {
                bgmPath[idx - 1] = 0;
            }
            strlcat(bgmPath, "bgm.bcstm", sizeof(bgmPath));
            _bgmService->UpdateBgmForFolder(bgmPath);
        }
        else
        {
            _bgmService->UpdateBgmForFolder(nullptr);
        }
        return TaskResult<void>::Completed();
    });
}

void RomBrowserController::HandleFolderLoadDoneTrigger()
{
    LOG_DEBUG("RomBrowserStateTrigger::FolderLoadDone\n");
    _romBrowserViewModel.Reset();
    _sdFolder = std::move(_newSdFolder);
    _romBrowserViewModel = SharedPtr<RomBrowserViewModel>::MakeShared(this, _navigateFileName);
    BackfillFavoritePaths();

}

// Favorites/completed marks made before path recording existed have no
// stored path, so the panels can't navigate to them. The current folder is
// loaded and is the cwd here (main thread, after the navigate IO task), so
// fill in the path of any flagged game found in it — the marks self-heal as
// the user browses, with no card-wide scan.
void RomBrowserController::BackfillFavoritePaths()
{
    // cheap O(entries) gate: once every mark is navigable, skip the
    // O(files x entries) folder scan entirely (steady state on a big library)
    if (!_sdFolder || !_gameDataService->HasUnpathedFlaggedEntry())
        return;
    bool changed = false;
    TCHAR fullPath[256];
    const FileInfo* const* files = _sdFolder->GetFiles();
    for (int i = 0; i < _sdFolder->GetFileCount(); i++)
    {
        const FileInfo* file = files[i];
        if (file->GetFileType()->GetClassification() != FileTypeClassification::Game)
            continue;
        BuildCurrentFolderFilePath(file->GetFileName(), fullPath,
            sizeof(fullPath) / sizeof(fullPath[0]));
        if (_gameDataService->BackfillPath(file->GetFileName(), fullPath))
            changed = true;
    }
    if (changed)
        _gameDataService->SaveAsync(_ioTaskQueue);
}

void RomBrowserController::HandleLaunchTrigger()
{
    LOG_DEBUG("RomBrowserStateTrigger::Launch\n");
    // A launch that can't go as the player asked is turned away before anything about it
    // is recorded: on a DS or DS Lite a DSi-only game can only end in a white screen, a
    // save other than the main one that the loader can't be pointed at would have it open
    // the main save, and without the game's folder no save can be pointed at. All of it
    // needs the card, read on the io thread like every other file access; the browser sits
    // in the Launching state, with input off, until the answer is in.
    if (!IsDsiOnlyCheckNeeded() && !_triggerFileInfo.GetFileType()->UsesLoaderSave())
    {
        _launchReady = true;
        return;
    }
    _launchRefusal = LaunchRefusal::None;
    _launchCheckTask = _ioTaskQueue->Enqueue([this] (const vu8& cancelRequested)
    {
        if (IsDsiOnlyCheckNeeded() && NdsRomHeader::IsDsiOnly(_triggerFileInfo.GetFastFileRef()))
            _launchRefusal = LaunchRefusal::DsiOnly;
        else if (_triggerFileInfo.GetFileType()->UsesLoaderSave())
            _launchRefusal = ResolveSavePath();
        return TaskResult<void>::Completed();
    });
}

void RomBrowserController::NotifyBigStepJump(int itemIndex)
{
    _bigStepLetter[0] = 0;
    if (!_romBrowserViewModel.IsValid())
        return;
    auto& fileInfoManager = _romBrowserViewModel->GetFileInfoManager();
    if (itemIndex < 0 || itemIndex >= (int)fileInfoManager.GetItemCount())
        return;
    const char* name = fileInfoManager.GetItem(itemIndex).GetFileName();
    _bigStepLetter[0] = (char)toupper((unsigned char)name[0]);
    _bigStepLetter[1] = 0;
    _bigStepJumpPending = true;
}

const char* RomBrowserController::ConsumeBigStepJump()
{
    if (!_bigStepJumpPending)
        return nullptr;
    _bigStepJumpPending = false;
    return _bigStepLetter;
}

bool RomBrowserController::IsMostPlayedGame(const char* fileName) const
{
    if (!fileName || !fileName[0])
        return false;
    u32 version = _gameDataService->GetVersion();
    if (version != _mostPlayedVersion)
    {
        _mostPlayedVersion = version;
        _mostPlayedFileName[0] = 0;
        const GameDataEntry* best = nullptr;
        for (u32 i = 0; i < _gameDataService->GetEntryCount(); i++)
        {
            const auto& entry = _gameDataService->GetEntryByIndex(i);
            if (entry.launchCount == 0)
                continue;
            if (!best || LaunchedMoreThan(entry, *best))
                best = &entry;
        }
        if (best)
            StringUtil::Copy(_mostPlayedFileName, best->fileName.GetString(), sizeof(_mostPlayedFileName));
    }
    return _mostPlayedFileName[0] != 0 && !strcmp(fileName, _mostPlayedFileName);
}

bool RomBrowserController::IsDsiOnlyCheckNeeded() const
{
    return !Environment::IsDsiMode() && _triggerFileInfo.GetFileType() == &NdsFileType::sInstance;
}

void RomBrowserController::BeginLaunch()
{
    bool launchTracking = _appSettingsService->GetAppSettings().launchTracking;
    char lastPlayed[20];
    if (launchTracking)
        FormatNowDateTime(lastPlayed, sizeof(lastPlayed));
    const char* gameCode = _triggerGameCode[0] != 0 ? _triggerGameCode : nullptr;

    // the save picker opens on the save started last time. it is written with launch
    // tracking off too, since the player picked it, but only when it changed
    bool gameDataChanged = false;
    if (_triggerFileInfo.GetFileType()->UsesLoaderSave())
    {
        const auto* entry = _gameDataService->GetEntry(_triggerFileInfo.GetFileName());
        u32 lastSaveSlot = entry ? entry->saveSlot : 0;
        // Only a game with more than one save shows the picker, where the dates and names
        // go. One that already has them keeps its main save's date current too, for when
        // it has extra saves again.
        // One save per game: slot 0 is always the plain <base>.sav.
        gameDataChanged = _gameDataService->RecordSaveLaunch(
            _triggerFileInfo.GetFileName(), 0, false,
            launchTracking ? lastPlayed : nullptr, gameCode);
        if (lastSaveSlot != 0)
        {
            gameDataChanged |= _gameDataService->SetSaveSlot(
                _triggerFileInfo.GetFileName(), 0, gameCode);
        }
    }
    if (launchTracking)
    {
        // full path into a local buffer: _navigatePath belongs to the navigation
        // flow (same construction the favorite/completed toggles use)
        TCHAR fullPath[256];
        BuildCurrentFolderFilePath(_triggerFileInfo.GetFileName(), fullPath,
            sizeof(fullPath) / sizeof(fullPath[0]));
        _gameDataService->RecordLaunch(_triggerFileInfo.GetFileName(), gameCode, fullPath, lastPlayed);
        gameDataChanged = true;
    }
    if (gameDataChanged)
        _gameDataService->SaveAsync(_ioTaskQueue);
    _ioTaskQueue->Enqueue([this] (const vu8& cancelRequested)
    {
        UpdateLastUsedFilepath();
        SetPicoLoaderParams();
        LoadCheats();
        return TaskResult<void>::Completed();
    });
}

void RomBrowserController::HandleChangeDisplayModeTrigger()
{
    LOG_DEBUG("RomBrowserStateTrigger::ChangeDisplayMode\n");
    _romBrowserViewModel = SharedPtr<RomBrowserViewModel>::MakeShared(this);
}

void RomBrowserController::UpdateLastUsedFilepath()
{
    // Build the full path once: it is both the loader's ROM path and the
    // value saved for the next boot. Avoid the old manual append, whose
    // idx-2 read was out of bounds when f_getcwd returned an empty path.
    if (BuildCurrentFolderFilePath(_triggerFileInfo.GetFileName(), _navigatePath,
        sizeof(_navigatePath) / sizeof(_navigatePath[0])) != FR_OK)
    {
        return;
    }
    _appSettingsService->GetAppSettings().lastUsedFilePath = _navigatePath;
    _appSettingsService->Save();
}

void RomBrowserController::SetPicoLoaderParams() const
{
    auto loadParams = pload_getLoadParams();
    loadParams->savePath[0] = 0;
    loadParams->arguments[0] = 0;
    loadParams->argumentsLength = 0;
    if (_triggerFileInfo.GetFileType()->TrySetLaunchParameters(loadParams, _navigatePath))
    {
        if (_triggerFileInfo.GetFileType()->UsesLoaderSave())
        {
            // decided by the launch check, before the launch was recorded
            strcpy(loadParams->savePath, _launchSavePath);
        }
        gProcessManager.Goto<PicoLoaderProcess>();
    }
    else
    {
        LOG_FATAL("Failed to set launch parameters.\n");
    }
}

// Picks the save the loader uses: the local save next to the ROM (slot 0 is the
// plain .sav, slots 1-9 use .savN). /_pico/custom/saves mirrors the same relative path;
// the newer copy is copied to the other side, and the manager wins ties. A save
// path that cannot be built turns the launch away.
RomBrowserController::LaunchRefusal RomBrowserController::ResolveSavePath()
{
    _launchSavePath[0] = 0;

    // Homebrew and DSiWare get no card save from the loader, so no folder or slot for them either.
    bool headerUnreadable = false;
    if (!NdsRomHeader::UsesCardSave(_triggerFileInfo.GetFastFileRef(), &headerUnreadable))
    {
        return headerUnreadable && _launchSaveSlot != 0 ? LaunchRefusal::RomUnreadable : LaunchRefusal::None;
    }

    // Heap-allocated so they don't live on the io task's stack.
    auto saveFileName = std::make_unique<char[]>(sizeof(_launchSavePath));
    if (!BuildSaveFileName(_triggerFileInfo.GetFileName(), _launchSaveSlot,
        saveFileName.get(), sizeof(_launchSavePath)))
    {
        LOG_ERROR("Save name for slot %d too long\n", _launchSaveSlot);
        return LaunchRefusal::SaveNameTooLong;
    }

    // "<game folder>/<file name>", built the same way UpdateLastUsedFilepath builds the
    // rom path the loader gets. Its folder is where the mirror goes.
    const u32 gamePathLength = sizeof(_navigatePath) / sizeof(_navigatePath[0]);
    auto gamePath = std::make_unique<TCHAR[]>(gamePathLength);
    const char* fileName = _triggerFileInfo.GetFileName();
    FRESULT folderResult = BuildCurrentFolderFilePath(fileName, gamePath.get(), gamePathLength);
    if (folderResult != FR_OK)
    {
        LOG_ERROR("Couldn't read the game's folder (%d)\n", folderResult);
        return folderResult == FR_NOT_ENOUGH_CORE ? LaunchRefusal::FolderPathTooLong
            : LaunchRefusal::RomUnreadable;
    }
    u32 pathLength = strlen(gamePath.get());
    u32 fileNameLength = strlen(fileName);
    u32 folderLength = pathLength - fileNameLength;
    if (pathLength <= fileNameLength || gamePath[folderLength - 1] != '/' ||
        strcmp(&gamePath[folderLength], fileName) != 0)
    {
        LOG_ERROR("Unexpected launch path\n");
        return LaunchRefusal::RomUnreadable;
    }

    TCHAR savesFolder[256];
    FRESULT savesResult = BuildSavesFolderPath(savesFolder, sizeof(savesFolder));
    if (savesResult != FR_OK)
    {
        LOG_ERROR("Couldn't build the saves folder path (%d)\n", savesResult);
        return savesResult == FR_NOT_ENOUGH_CORE ? LaunchRefusal::FolderPathTooLong
            : LaunchRefusal::RomUnreadable;
    }

    u32 saveNameLength = strlen(saveFileName.get());
    TCHAR managerPath[256];
    if (strlen(savesFolder) + 1 + saveNameLength + 1 > sizeof(managerPath))
    {
        LOG_ERROR("Save path for slot %d too long\n", _launchSaveSlot);
        return LaunchRefusal::SaveNameTooLong;
    }
    strcpy(managerPath, savesFolder);
    strcat(managerPath, "/");
    strcat(managerPath, saveFileName.get());

    // The saves folder owns the save. Keep its flat copy linked to the
    // next-to-ROM path and hand the manager path to the loader.
    TCHAR romSavePath[256];
    if (folderLength + saveNameLength + 1 > sizeof(romSavePath))
    {
        LOG_ERROR("Local save path for slot %d too long\n", _launchSaveSlot);
        return LaunchRefusal::SaveNameTooLong;
    }
    memcpy(romSavePath, gamePath.get(), folderLength);
    memcpy(&romSavePath[folderLength], saveFileName.get(), saveNameLength + 1);
    if (strlen(managerPath) >= sizeof(_launchSavePath))
    {
        LOG_ERROR("Save path for slot %d too long\n", _launchSaveSlot);
        return LaunchRefusal::SaveNameTooLong;
    }

    FRESULT directoryResult = EnsureDirectory(savesFolder);
    if (directoryResult != FR_OK)
    {
        LOG_ERROR("Couldn't create %s (%d)\n", savesFolder, directoryResult);
        return LaunchRefusal::SaveFolderUnavailable;
    }

    char relative[256];
    bool haveRelative = BuildRelativeSavePath(saveFileName.get(), relative,
        sizeof(relative));
    u32 syncSize = 0;
    auto syncRecords = LoadSyncManifest(syncSize);
    bool linked = haveRelative &&
        ManifestContains(syncRecords.get(), syncSize, relative);

    FILINFO managerInfo;
    FRESULT managerResult = f_stat(managerPath, &managerInfo);
    if (managerResult == FR_OK && (managerInfo.fattrib & AM_DIR))
    {
        LOG_ERROR("%s is a folder\n", managerPath);
        return LaunchRefusal::SaveFolderUnavailable;
    }
    bool hasManager = managerResult == FR_OK;

    FILINFO romInfo;
    FRESULT romResult = f_stat(romSavePath, &romInfo);
    bool hasRom = romResult == FR_OK && !(romInfo.fattrib & AM_DIR);

    if (hasManager && hasRom)
    {
        if (!linked)
        {
            // A local save the launcher has not seen yet: it is the player's
            // existing save, so bring it into saves/ and link the pair.
            FRESULT copyResult = CopyFile(romSavePath, managerPath, true);
            if (copyResult != FR_OK)
            {
                LOG_ERROR("Couldn't import %s (%d)\n", romSavePath, copyResult);
            }
            else if (haveRelative && !AppendSyncRecord(relative))
            {
                LOG_ERROR("Couldn't record save %s\n", relative);
            }
        }
        else
        {
            // Recorded: saves/ is authoritative and refreshes the local copy.
            FRESULT copyResult = CopyFile(managerPath, romSavePath, true);
            if (copyResult != FR_OK)
                LOG_ERROR("Couldn't mirror %s (%d)\n", romSavePath, copyResult);
        }
    }
    else if (hasManager)
    {
        // The local copy is missing: restore it from saves/ and link it when
        // this is the first time the pair is seen.
        FRESULT copyResult = CopyFile(managerPath, romSavePath, true);
        if (copyResult != FR_OK)
        {
            LOG_ERROR("Couldn't restore %s (%d)\n", romSavePath, copyResult);
        }
        else if (!linked && haveRelative && !AppendSyncRecord(relative))
        {
            LOG_ERROR("Couldn't record save %s\n", relative);
        }
    }
    else if (hasRom)
    {
        if (linked)
        {
            // The save was deleted from saves/, so its local copy and record
            // go too; the game starts on a fresh save.
            f_unlink(romSavePath);
            if (haveRelative)
                RemoveSyncRecord(relative);
        }
        else
        {
            FRESULT copyResult = CopyFile(romSavePath, managerPath);
            if (copyResult != FR_OK)
            {
                LOG_ERROR("Couldn't import %s (%d)\n", romSavePath, copyResult);
            }
            else if (haveRelative && !AppendSyncRecord(relative))
            {
                LOG_ERROR("Couldn't record save %s\n", relative);
            }
        }
    }

    strcpy(_launchSavePath, managerPath);
    return LaunchRefusal::None;
}

void RomBrowserController::LoadCheats() const
{
    auto cheats = _cheatRepository->GetCheatsForGame(_triggerFileInfo.GetFastFileRef());
    auto cheatData = PicoLoaderCheatDataFactory().CreateCheatData(cheats);
    pload_setCheatData(cheatData);
}

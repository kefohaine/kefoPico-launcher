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
#include "cheats/EmptyCheatRepository.h"
#include "cheats/PicoLoaderCheatDataFactory.h"
#include "i18n/I18n.h"
#include "bgm/IBgmService.h"
#include "core/mini-printf.h"
#include "rtcIpc.h"
#include "backlightIpc.h"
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

    // The save path for the current folder: the saves folder plus the current folder's path
    // below the card root, so games with the same file name in different folders
    // never share a save.
    FRESULT BuildSavesFolderPath(TCHAR* buffer, u32 bufferLength)
    {
        TCHAR cwd[256];
        FRESULT result = f_getcwd(cwd, sizeof(cwd));
        if (result != FR_OK)
            return result;

        u32 length = strlen(cwd);
        while (length > 1 && cwd[length - 1] == '/')
            cwd[--length] = 0;
        const TCHAR* relative = cwd;
        // f_getcwd prefixes the path with the volume id: "sd:/", "fat:/" or
        // "0:/". Strip everything up to and including the colon, but only when
        // it comes before the first separator.
        const TCHAR* colon = strchr(cwd, ':');
        const TCHAR* firstSlash = strchr(cwd, '/');
        if (colon && (!firstSlash || colon < firstSlash))
            relative = colon + 1;
        while (*relative == '/')
            relative++;
        u32 relativeLength = strlen(relative);
        u32 needed = kSavesFolderLength + (relativeLength != 0 ? 1 + relativeLength : 0) + 1;
        if (needed > bufferLength)
            return FR_NOT_ENOUGH_CORE;

        strcpy(buffer, kSavesFolder);
        if (relativeLength != 0)
        {
            strcat(buffer, "/");
            strcat(buffer, relative);
        }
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

    void MirrorSaveToRom(const TCHAR* savePath, const TCHAR* gamePath,
        u32 folderLength, const char* saveFileName)
    {
        TCHAR outsidePath[256];
        u32 saveNameLength = strlen(saveFileName);
        if (folderLength + saveNameLength + 1 > sizeof(outsidePath))
            return;
        memcpy(outsidePath, gamePath, folderLength);
        memcpy(&outsidePath[folderLength], saveFileName, saveNameLength + 1);
        FRESULT result = CopyFile(savePath, outsidePath, true);
        if (result != FR_OK)
            LOG_ERROR("Couldn't mirror %s next to the ROM (%d)\n", savePath, result);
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

    constexpr const char* kMirrorManifest = "/_pico/custom/saves/.mirror";
    constexpr const char* kMirrorManifestTmp = "/_pico/custom/saves/.mirror.tmp";

    bool IsMirrorPath(const char* relativePath)
    {
        if (relativePath[0] == '/' || strstr(relativePath, ".."))
            return false;
        const char* name = strrchr(relativePath, '/');
        name = name ? name + 1 : relativePath;
        u32 baseLength;
        return ParseSaveFileName(name, baseLength) >= 0;
    }

    void DeleteStaleMirrors()
    {
        File manifest;
        if (manifest.Open(kMirrorManifest, FA_READ | FA_OPEN_EXISTING) != FR_OK)
            return;
        u32 size = manifest.GetSize();
        if (size == 0 || size > 64 * 1024)
        {
            manifest.Close();
            return;
        }
        auto data = std::make_unique<char[]>(size + 1);
        if (!manifest.ReadExact(data.get(), size))
        {
            manifest.Close();
            return;
        }
        manifest.Close();
        data[size] = 0;

        char* line = data.get();
        while (line && *line)
        {
            char* end = strchr(line, '\n');
            if (end)
                *end = 0;
            u32 length = strlen(line);
            while (length != 0 && (line[length - 1] == '\r' || line[length - 1] == ' '))
                line[--length] = 0;
            if (length != 0 && IsMirrorPath(line))
            {
                u32 lineLength = strlen(line);
                TCHAR savesPath[256];
                TCHAR outsidePath[256];
                if (kSavesFolderLength + 1 + lineLength + 1 <= sizeof(savesPath) &&
                    1 + lineLength + 1 <= sizeof(outsidePath))
                {
                    strcpy(savesPath, kSavesFolder);
                    strcat(savesPath, "/");
                    strcat(savesPath, line);
                    strcpy(outsidePath, "/");
                    strcat(outsidePath, line);
                    FILINFO info;
                    if (f_stat(savesPath, &info) == FR_NO_FILE || f_stat(savesPath, &info) == FR_NO_PATH)
                    {
                        if (f_stat(outsidePath, &info) == FR_OK && !(info.fattrib & AM_DIR))
                        {
                            FRESULT unlinkResult = f_unlink(outsidePath);
                            if (unlinkResult != FR_OK)
                                LOG_ERROR("Couldn't remove stale mirror %s (%d)\n", outsidePath, unlinkResult);
                        }
                    }
                }
            }
            line = end ? end + 1 : nullptr;
        }
    }

    FRESULT MirrorSavesDirectory(const TCHAR* savesPath, const TCHAR* relativePath,
        File& manifest, u32 depth, u32& budget, bool& complete)
    {
        if (depth > 8)
        {
            complete = false;
            return FR_OK;
        }
        Directory directory;
        FRESULT result = directory.Open(savesPath);
        if (result != FR_OK)
            return result;

        // Three 256-byte paths per recursion level put the 4 KB IO stack over
        // the edge once a save actually existed to copy. Keep them in one heap
        // block instead, like the folder probe does for its own buffers.
        auto pathBuffers = std::make_unique<TCHAR[]>(256 * 3);
        TCHAR* childSavesPath = pathBuffers.get();
        TCHAR* childRelativePath = childSavesPath + 256;
        TCHAR* outsidePath = childRelativePath + 256;

        FILINFO info;
        while (true)
        {
            if (budget-- == 0)
            {
                complete = false;
                break;
            }
            result = directory.Read(&info);
            if (result != FR_OK)
            {
                complete = false;
                break;
            }
            if (info.fname[0] == 0)
                break;
            if (strcmp(info.fname, ".") == 0 || strcmp(info.fname, "..") == 0)
                continue;

            if (strlen(savesPath) + 1 + strlen(info.fname) + 1 > 256 ||
                strlen(relativePath) + strlen(info.fname) + 2 > 256)
            {
                complete = false;
                continue;
            }
            strcpy(childSavesPath, savesPath);
            strcat(childSavesPath, "/");
            strcat(childSavesPath, info.fname);
            strcpy(childRelativePath, relativePath);
            if (childRelativePath[0] != 0)
                strcat(childRelativePath, "/");
            strcat(childRelativePath, info.fname);

            if (info.fattrib & AM_DIR)
            {
                MirrorSavesDirectory(childSavesPath, childRelativePath, manifest, depth + 1, budget, complete);
                continue;
            }

            u32 baseLength;
            if (ParseSaveFileName(info.fname, baseLength) < 0 ||
                strcmp(info.fname, ".mirror") == 0 || strcmp(info.fname, ".mirror.tmp") == 0)
            {
                continue;
            }

            if (strlen(childRelativePath) + 2 > 256)
            {
                complete = false;
                continue;
            }
            strcpy(outsidePath, "/");
            strcat(outsidePath, childRelativePath);
            if (CopyFile(childSavesPath, outsidePath, true) == FR_OK)
            {
                u32 bytesWritten = 0;
                if (manifest.Write(childRelativePath, strlen(childRelativePath), bytesWritten) != FR_OK ||
                    bytesWritten != strlen(childRelativePath) ||
                    manifest.Write("\n", 1, bytesWritten) != FR_OK || bytesWritten != 1)
                {
                    complete = false;
                    break;
                }
            }
        }

        directory.Close();
        return result;
    }

    void SyncSaves()
    {
        Directory savesDirectory;
        if (savesDirectory.Open(kSavesFolder) != FR_OK)
        {
            // The folder is gone, so every save it held is gone too: remove
            // the mirrors it left behind, but only when it plainly does not
            // exist (not on a read error).
            FILINFO info;
            FRESULT statResult = f_stat(kSavesFolder, &info);
            if (statResult == FR_NO_FILE || statResult == FR_NO_PATH)
            {
                DeleteStaleMirrors();
                f_unlink(kMirrorManifest);
            }
            return;
        }
        savesDirectory.Close();

        File manifest;
        if (manifest.Open(kMirrorManifestTmp, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
            return;

        u32 budget = 4096;
        bool complete = true;
        FRESULT result = MirrorSavesDirectory(kSavesFolder, "", manifest, 0, budget, complete);
        manifest.Close();
        if (result != FR_OK || !complete)
        {
            f_unlink(kMirrorManifestTmp);
            return;
        }

        DeleteStaleMirrors();
        f_unlink(kMirrorManifest);
        FRESULT renameResult = f_rename(kMirrorManifestTmp, kMirrorManifest);
        if (renameResult != FR_OK)
            LOG_ERROR("Couldn't replace the save mirror manifest (%d)\n", renameResult);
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
    // The saves manager keeps exactly one active save as <base>.sav; extra
    // slots are .off until the player activates one.
    LaunchSaveSlot(0);
}

void RomBrowserController::LaunchSaveSlot(u32 saveSlot)
{
    _launchSaveSlot = saveSlot;
    _stateMachine.Fire(RomBrowserStateTrigger::Launch);
}

void RomBrowserController::HideSavePicker()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideSavePicker);
}

bool RomBrowserController::SelectedHasSaveSlots() const
{
    const FileInfo* game = GetSelectedGame();
    return game && game->GetFileType()->UsesLoaderSave();
}

u32 RomBrowserController::FindNewSaveSlotOfSelected() const
{
    if (!SelectedHasSaveSlots())
        return 0;
    const FileInfo* game = GetSelectedGame();
    u16 saveSlots = game->GetSaveSlots();
    // the free one must really be free, as with the save picker's "+ New save"
    if (game->AreSaveSlotsIncomplete())
        saveSlots |= FindSaveSlotsOnCard(game->GetFileName());
    for (u32 slot = 1; slot <= IGameDataService::kMaxSaveSlot; slot++)
    {
        if (!(saveSlots & (1 << slot)))
            return slot;
    }
    return 0;
}

void RomBrowserController::LaunchSelectedOnSaveSlot(u32 saveSlot)
{
    const FileInfo* game = GetSelectedGame();
    if (!game)
        return;
    _triggerFileInfo = FileInfo(*game);
    const char* gameCode = FindGameCode(_romBrowserViewModel->GetSelectedItem());
    StringUtil::Copy(_triggerGameCode, gameCode ? gameCode : "",
        sizeof(_triggerGameCode) / sizeof(_triggerGameCode[0]));
    LaunchSaveSlot(saveSlot);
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

void RomBrowserController::LaunchGameFromLibrary(const char* fullPath)
{
    const char* slash = strrchr(fullPath, '/');
    if (!slash || slash[1] == 0)
        return;

    u32 folderLength = slash - fullPath;
    if (folderLength >= sizeof(_navigatePath) / sizeof(_navigatePath[0]))
        return;

    StringUtil::Copy(_pendingLaunchName, slash + 1, sizeof(_pendingLaunchName));
    char folder[256];
    if (folderLength == 0)
    {
        strcpy(folder, "/");
    }
    else
    {
        if (folderLength >= sizeof(folder))
            return;
        memcpy(folder, fullPath, folderLength);
        folder[folderLength] = 0;
    }
    _pendingLaunch = true;
    NavigateToPath(folder);
}

void RomBrowserController::LaunchRandomGame()
{
    if (!_romBrowserViewModel.IsValid())
        return;
    auto& fileInfoManager = _romBrowserViewModel->GetFileInfoManager();
    u32 gameCount = fileInfoManager.GetGameCount();
    if (gameCount == 0)
        return;
    u32 pick = gRandomGenerator->NextU32(gameCount);
    for (u32 i = 0; i < fileInfoManager.GetItemCount(); i++)
    {
        const auto& item = fileInfoManager.GetItem(i);
        if (item.GetFileType()->GetClassification() != FileTypeClassification::Game)
            continue;
        if (pick == 0)
        {
            // an off-screen random pick usually has no file info loaded yet, so
            // the code is simply not recorded; it is metadata, and the entry is
            // keyed by file name either way
            LaunchFile(item, FindGameCode(i));
            return;
        }
        pick--;
    }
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

u16 RomBrowserController::FindSaveSlotsOnCard(const char* romFileName) const
{
    TCHAR savesFolder[256];
    bool haveSavesFolder = BuildSavesFolderPath(savesFolder, sizeof(savesFolder)) == FR_OK;
    FILINFO fileInfo;
    // Only a plain "not there" counts as missing: after a read error the save may well be
    // there, and the save picker would then offer it as a new one.
    auto isOnCard = [&fileInfo] (const TCHAR* path)
    {
        FRESULT result = f_stat(path, &fileInfo);
        return result != FR_NO_FILE && result != FR_NO_PATH;
    };
    TCHAR slotPath[256];
    u16 saveSlots = 0;
    u32 savesFolderLength = haveSavesFolder ? strlen(savesFolder) : 0;
    for (u32 slot = 1; slot <= IGameDataService::kMaxSaveSlot; slot++)
    {
        char saveFileName[256];
        if (haveSavesFolder && BuildSaveFileName(romFileName, slot, saveFileName, sizeof(saveFileName)) &&
            savesFolderLength + 1 + strlen(saveFileName) + 1 <= sizeof(slotPath))
        {
            strcpy(slotPath, savesFolder);
            strcat(slotPath, "/");
            strcat(slotPath, saveFileName);
            if (isOnCard(slotPath))
                saveSlots |= 1 << slot;
        }
    }
    return saveSlots;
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
    if (_completedFilter)
    {
        // showing only completed: toggling the mark adds or removes the game
        _stateMachine.Fire(RomBrowserStateTrigger::ChangeDisplayMode);
    }
}

void RomBrowserController::SetFilters(bool favoritesFilter, bool completedFilter, bool unplayedFilter)
{
    _favoritesFilter = favoritesFilter;
    _completedFilter = completedFilter;
    _unplayedFilter = unplayedFilter;
    _stateMachine.Fire(RomBrowserStateTrigger::ChangeDisplayMode);
}

void RomBrowserController::ShowGameInfo(const FileInfo& fileInfo)
{
    _triggerFileInfo = FileInfo(fileInfo);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowGameInfo);
}

void RomBrowserController::HideGameInfo()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideGameInfo);
}

void RomBrowserController::ShowDisplaySettings()
{
    _stateMachine.Fire(RomBrowserStateTrigger::ShowDisplaySettings);
}


void RomBrowserController::ShowLibrary()
{
    _stateMachine.Fire(RomBrowserStateTrigger::ShowLibrary);
}

void RomBrowserController::ShowScreenshots()
{
    _stateMachine.Fire(RomBrowserStateTrigger::ShowScreenshots);
}

void RomBrowserController::ShowSaves()
{
    const FileInfo* game = GetSelectedGame();
    if (game)
    {
        _triggerFileInfo = FileInfo(*game);
        const char* gameCode = FindGameCode(_romBrowserViewModel->GetSelectedItem());
        StringUtil::Copy(_triggerGameCode, gameCode ? gameCode : "",
            sizeof(_triggerGameCode) / sizeof(_triggerGameCode[0]));
    }
    _stateMachine.Fire(RomBrowserStateTrigger::ShowSaves);
}

void RomBrowserController::HideSaves()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideSaves);
}

u32 RomBrowserController::GetSaveSlotStates(SaveSlotState* states, u32 max) const
{
    u32 count = max < IGameDataService::kMaxSaveSlot + 1
        ? max : IGameDataService::kMaxSaveSlot + 1;
    for (u32 i = 0; i < count; i++)
        states[i] = { false, false };

    TCHAR savesFolder[256];
    if (BuildSavesFolderPath(savesFolder, sizeof(savesFolder)) != FR_OK)
        return count;

    const char* fileName = _triggerFileInfo.GetFileName();
    for (u32 slot = 0; slot < count; slot++)
    {
        char saveName[256];
        if (!BuildSaveFileName(fileName, slot, saveName, sizeof(saveName)))
            continue;
        TCHAR path[256];
        mini_snprintf(path, sizeof(path), "%s/%s", savesFolder, saveName);
        FILINFO info;
        if (f_stat(path, &info) == FR_OK && !(info.fattrib & AM_DIR))
        {
            states[slot].present = true;
            states[slot].active = true;
            continue;
        }
        mini_snprintf(path, sizeof(path), "%s/%s.off", savesFolder, saveName);
        if (f_stat(path, &info) == FR_OK && !(info.fattrib & AM_DIR))
            states[slot].present = true;
    }
    return count;
}

void RomBrowserController::EnableSaveSlot(u32 slot)
{
    if (slot > IGameDataService::kMaxSaveSlot)
        return;

    TCHAR savesFolder[256];
    if (BuildSavesFolderPath(savesFolder, sizeof(savesFolder)) != FR_OK)
        return;
    if (EnsureDirectory(savesFolder) != FR_OK)
        return;

    const char* fileName = _triggerFileInfo.GetFileName();
    constexpr u32 count = IGameDataService::kMaxSaveSlot + 1;
    char saveNames[count][256];
    bool hasActive[count] = {};
    bool hasOff[count] = {};
    TCHAR activePath[256];
    TCHAR offPath[256];

    for (u32 i = 0; i < count; i++)
    {
        if (!BuildSaveFileName(fileName, i, saveNames[i], sizeof(saveNames[i])))
            return;
        mini_snprintf(activePath, sizeof(activePath), "%s/%s", savesFolder, saveNames[i]);
        mini_snprintf(offPath, sizeof(offPath), "%s/%s.off", savesFolder, saveNames[i]);
        FILINFO info;
        hasActive[i] = f_stat(activePath, &info) == FR_OK && !(info.fattrib & AM_DIR);
        hasOff[i] = f_stat(offPath, &info) == FR_OK && !(info.fattrib & AM_DIR);
    }

    auto pathFor = [&] (u32 i, bool off, TCHAR* buffer)
    {
        mini_snprintf(buffer, 256, "%s/%s%s", savesFolder, saveNames[i], off ? ".off" : "");
    };
    auto disable = [&] (u32 i)
    {
        if (!hasActive[i])
            return;
        TCHAR from[256];
        TCHAR to[256];
        pathFor(i, false, from);
        pathFor(i, true, to);
        FRESULT result = f_rename(from, to);
        if (result == FR_OK)
            hasActive[i] = false;
        else
            LOG_ERROR("Couldn't disable save %s (%d)\n", from, result);
    };

    bool chosenPresent = hasActive[slot] || hasOff[slot];
    if (!chosenPresent)
    {
        // Empty choice: every save off, so the game starts on a fresh .sav.
        for (u32 i = 0; i < count; i++)
            disable(i);
    }
    else if (slot == 0)
    {
        if (!hasActive[0] && hasOff[0])
        {
            TCHAR from[256];
            TCHAR to[256];
            pathFor(0, true, from);
            pathFor(0, false, to);
            if (f_rename(from, to) == FR_OK)
            {
                hasActive[0] = true;
                hasOff[0] = false;
            }
        }
        for (u32 i = 1; i < count; i++)
            disable(i);
    }
    else
    {
        // Move the chosen save to the regular .sav, then disable the rest.
        if (hasActive[0])
            disable(0);
        if (!hasActive[slot] && hasOff[slot])
        {
            TCHAR from[256];
            TCHAR to[256];
            pathFor(slot, true, from);
            pathFor(slot, false, to);
            if (f_rename(from, to) == FR_OK)
            {
                hasActive[slot] = true;
                hasOff[slot] = false;
            }
        }
        if (hasActive[slot])
        {
            TCHAR from[256];
            TCHAR to[256];
            pathFor(slot, false, from);
            pathFor(0, false, to);
            if (f_rename(from, to) == FR_OK)
            {
                hasActive[slot] = false;
                hasActive[0] = true;
            }
        }
        for (u32 i = 1; i < count; i++)
            disable(i);
    }

    const char* gameCode = _triggerGameCode[0] != 0 ? _triggerGameCode : nullptr;
    if (_gameDataService->SetSaveSlot(fileName, 0, gameCode))
        _gameDataService->SaveAsync(_ioTaskQueue);
}

void RomBrowserController::ShowCheatsForSelectedGame()
{
    const FileInfo* game = GetSelectedGame();
    if (game && game->GetFileType() == &NdsFileType::sInstance)
        ShowGameInfo(*game);
    else
        _stateMachine.Fire(RomBrowserStateTrigger::ShowCheats);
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

void RomBrowserController::HideLibrary()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideLibrary);
}

void RomBrowserController::ShowFilters()
{
    _stateMachine.Fire(RomBrowserStateTrigger::ShowFilters);
}

void RomBrowserController::HideFilters()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideFilters);
}

void RomBrowserController::ShowAbout()
{
    _stateMachine.Fire(RomBrowserStateTrigger::ShowAbout);
}

void RomBrowserController::HideAbout()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideAbout);
}

void RomBrowserController::ShowKeybinds()
{
    _stateMachine.Fire(RomBrowserStateTrigger::ShowKeybinds);
}

void RomBrowserController::HideKeybinds()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideKeybinds);
}

void RomBrowserController::ShowRomManager()
{
    const FileInfo* game = GetSelectedGame();
    if (!game)
        return;
    _triggerFileInfo = FileInfo(*game);
    const char* gameCode = FindGameCode(_romBrowserViewModel->GetSelectedItem());
    StringUtil::Copy(_triggerGameCode, gameCode ? gameCode : "",
        sizeof(_triggerGameCode) / sizeof(_triggerGameCode[0]));
    _stateMachine.Fire(RomBrowserStateTrigger::ShowRomManager);
}

void RomBrowserController::HideRomManager()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideRomManager);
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
    _stateMachine.Fire(RomBrowserStateTrigger::ShowAppearance);
}

void RomBrowserController::ShowLanguage()
{
    _stateMachine.Fire(RomBrowserStateTrigger::ShowLanguage);
}

void RomBrowserController::HideLanguage()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideLanguage);
}

void RomBrowserController::SetRomBrowserDisplaySettings(
    const RomBrowserDisplaySettings& romBrowserDisplaySettings)
{
    _appSettingsService->GetAppSettings().romBrowserDisplaySettings = romBrowserDisplaySettings;
    _saveSettingsPending = true;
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
                    BeginLaunch();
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
            break;
        }
        default:
        {
            break;
        }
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
        if (_pendingLaunch)
            _navigateFileName = _pendingLaunchName;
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
                // A save next to its ROM is the player's existing save. Bring
                // it into the manager the first time the folder is listed, so
                // the Saves sheet, the picker and the next launch all see it.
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
                    TCHAR managerPath[256];
                    if (strlen(savesFolderPath) + 1 + strlen(name) + 1 > sizeof(managerPath))
                        continue;
                    if (!savesFolderReady)
                    {
                        if (EnsureDirectory(savesFolderPath) != FR_OK)
                            break;
                        savesFolderReady = true;
                    }
                    strcpy(managerPath, savesFolderPath);
                    strcat(managerPath, "/");
                    strcat(managerPath, name);
                    FILINFO managerInfo;
                    if (f_stat(managerPath, &managerInfo) == FR_OK)
                        continue;
                    FRESULT importResult = CopyFile(name, managerPath);
                    if (importResult != FR_OK)
                        LOG_ERROR("Couldn't import save %s (%d)\n", managerPath, importResult);
                }

                FILINFO savesInfo;
                FRESULT statResult = f_stat(savesFolderPath, &savesInfo);
                if (statResult == FR_OK ? (savesInfo.fattrib & AM_DIR) != 0
                    : (statResult != FR_NO_FILE && statResult != FR_NO_PATH))
                {
                    saveSlotIndex.AddSavesFolder(savesFolderPath);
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

    if (_pendingLaunch)
    {
        _pendingLaunch = false;
        const FileInfo* game = GetSelectedGame();
        if (game)
            LaunchFile(*game, FindGameCode(_romBrowserViewModel->GetSelectedItem()));
    }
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
        BeginLaunch();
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
        u16 saveSlots = _triggerFileInfo.GetSaveSlots();
        if (_launchSaveSlot != 0 || (saveSlots & ~1u) ||
            _gameDataService->GetSaveInfo(_triggerFileInfo.GetFileName(), 0))
        {
            // the picker and New save offer a free slot as the new save
            bool newSave = _launchSaveSlot != 0 && !(saveSlots & (1 << _launchSaveSlot));
            gameDataChanged = _gameDataService->RecordSaveLaunch(_triggerFileInfo.GetFileName(),
                _launchSaveSlot, newSave, launchTracking ? lastPlayed : nullptr, gameCode);
        }
        if (lastSaveSlot != _launchSaveSlot)
        {
            gameDataChanged |= _gameDataService->SetSaveSlot(_triggerFileInfo.GetFileName(),
                _launchSaveSlot, gameCode);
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

    u32 savesFolderLength = strlen(savesFolder);
    u32 saveNameLength = strlen(saveFileName.get());
    if (savesFolderLength + 1 + saveNameLength + 1 > sizeof(_launchSavePath))
    {
        LOG_ERROR("Save path for slot %d too long\n", _launchSaveSlot);
        return LaunchRefusal::SaveNameTooLong;
    }
    strcpy(_launchSavePath, savesFolder);
    strcat(_launchSavePath, "/");
    strcat(_launchSavePath, saveFileName.get());

    FRESULT directoryResult = EnsureDirectory(savesFolder);
    if (directoryResult != FR_OK)
    {
        LOG_ERROR("Couldn't create %s (%d)\n", savesFolder, directoryResult);
        return LaunchRefusal::SaveFolderUnavailable;
    }

    FILINFO saveInfo;
    FRESULT targetResult = f_stat(_launchSavePath, &saveInfo);
    if (targetResult == FR_OK)
    {
        if (saveInfo.fattrib & AM_DIR)
        {
            LOG_ERROR("%s is a folder\n", _launchSavePath);
            return LaunchRefusal::SaveFolderUnavailable;
        }
        MirrorSaveToRom(_launchSavePath, gamePath.get(), folderLength, saveFileName.get());
    }
    else
    {
        // The manager has no copy yet. A save next to the ROM is the save the
        // player already has, so import it rather than starting from scratch.
        TCHAR romSavePath[256];
        u32 saveNameLength = strlen(saveFileName.get());
        if (folderLength + saveNameLength + 1 <= sizeof(romSavePath))
        {
            memcpy(romSavePath, gamePath.get(), folderLength);
            memcpy(&romSavePath[folderLength], saveFileName.get(), saveNameLength + 1);
            FILINFO romSaveInfo;
            if (f_stat(romSavePath, &romSaveInfo) == FR_OK && !(romSaveInfo.fattrib & AM_DIR))
            {
                FRESULT importResult = CopyFile(romSavePath, _launchSavePath);
                if (importResult != FR_OK)
                    LOG_ERROR("Couldn't import %s (%d)\n", romSavePath, importResult);
            }
        }
    }

    return LaunchRefusal::None;
}

void RomBrowserController::LoadCheats() const
{
    auto cheats = _cheatRepository->GetCheatsForGame(_triggerFileInfo.GetFastFileRef());
    auto cheatData = PicoLoaderCheatDataFactory().CreateCheatData(cheats);
    pload_setCheatData(cheatData);
}

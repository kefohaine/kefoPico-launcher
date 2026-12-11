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
#include "services/gamedata/IGameDataService.h"
#include "fat/File.h"

static constexpr u16 LAUNCH_HOLD_FRAMES = 60; // one second between the cue and the game
#include "RomBrowserController.h"

/// @brief Reads a trailing numeric date from a game file name:
///        Game.20251211.nds -> 2025-12-11. An incomplete month keeps only the
///        year; an incomplete day keeps only year and month.
static void ParseReleaseDate(const char* fileName, char* out, u32 size)
{
    out[0] = 0;
    if (!fileName || size < 5)
        return;
    const char* extension = strrchr(fileName, '.');
    if (!extension)
        return;
    const char* segment = extension;
    while (segment > fileName && segment[-1] != '.')
        segment--;
    if (segment == fileName)
        return;
    u32 length = extension - segment;
    if (length < 4 || length > 8)
        return;
    for (u32 i = 0; i < length; i++)
    {
        if (segment[i] < '0' || segment[i] > '9')
            return;
    }

    char year[5];
    memcpy(year, segment, 4);
    year[4] = 0;
    if (length == 4)
        mini_snprintf(out, size, "%s", year);
    else if (length == 5)
        mini_snprintf(out, size, "%s", year);
    else if (length == 6 || length == 7)
        mini_snprintf(out, size, "%s-%.2s", year, segment + 4);
    else
        mini_snprintf(out, size, "%s-%.2s-%.2s", year, segment + 4, segment + 6);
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
    _ioTaskQueue->Enqueue([this] (const vu8& cancelRequested)
    {
        f_mkdir("/_pico");
        FILINFO info;
        if (f_stat("/_pico/temporary.sav", &info) == FR_OK)
            f_unlink("/_pico/temporary.sav");
        return TaskResult<void>::Completed();
    });
}

void RomBrowserController::NavigateToPath(const TCHAR* name)
{
    StringUtil::Copy(_navigatePath, name, sizeof(_navigatePath) / sizeof(_navigatePath[0]));
    _stateMachine.Fire(RomBrowserStateTrigger::Navigate);
}

void RomBrowserController::LaunchFile(const FileInfo& fileInfo, const char* gameCode)
{
    const char* savePath = nullptr;
    if (_temporarySaveGame[0] != 0 &&
        strcmp(_temporarySaveGame, fileInfo.GetFileName()) == 0)
    {
        savePath = "/_pico/temporary.sav";
    }
    LaunchWithSave(fileInfo, gameCode, savePath);
}

void RomBrowserController::LaunchWithSave(const FileInfo& fileInfo, const char* gameCode,
    const char* savePath)
{
    _triggerFileInfo = FileInfo(fileInfo);
    StringUtil::Copy(_triggerGameCode, gameCode ? gameCode : "",
        sizeof(_triggerGameCode) / sizeof(_triggerGameCode[0]));
    _launchSavePath[0] = 0;
    if (savePath)
        StringUtil::Copy(_launchSavePath, savePath, sizeof(_launchSavePath));
    _launchHoldFrames = LAUNCH_HOLD_FRAMES;
    _launchReady = false;
    PlayUiSound(UiSound::Launch);
    _stateMachine.Fire(RomBrowserStateTrigger::Launch);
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

void RomBrowserController::ToggleFavorite(const FileInfo& fileInfo, const char* gameCode,
    bool playCue)
{
    // store the path on the entry, as launch tracking does, for tools that read
    // the game data file
    TCHAR fullPath[256];
    BuildCurrentFolderFilePath(fileInfo.GetFileName(), fullPath,
        sizeof(fullPath) / sizeof(fullPath[0]));
    const auto* entry = _gameDataService->GetEntry(fileInfo.GetFileName());
    bool wasFavorite = entry && entry->favorite;
    _gameDataService->ToggleFavorite(fileInfo.GetFileName(), gameCode, fullPath);
    _gameDataService->SaveAsync(_ioTaskQueue);
    if (playCue && !wasFavorite)
        PlayUiSound(UiSound::Action);
    if (_favoritesFilter)
    {
        // showing only favorites: toggling the mark adds or removes the game
        _stateMachine.Fire(RomBrowserStateTrigger::ChangeDisplayMode);
    }
}

void RomBrowserController::ToggleCompleted(const FileInfo& fileInfo, const char* gameCode,
    bool playCue)
{
    TCHAR fullPath[256];
    BuildCurrentFolderFilePath(fileInfo.GetFileName(), fullPath,
        sizeof(fullPath) / sizeof(fullPath[0]));
    const auto* entry = _gameDataService->GetEntry(fileInfo.GetFileName());
    bool wasCompleted = entry && entry->completed;
    _gameDataService->ToggleCompleted(fileInfo.GetFileName(), gameCode, fullPath);
    _gameDataService->SaveAsync(_ioTaskQueue);
    if (playCue && !wasCompleted)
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
    if (_pickingCheat)
    {
        TCHAR cwd[256];
        bool haveCwd = f_getcwd(cwd, sizeof(cwd)) == FR_OK;
        const char* colon = haveCwd ? strchr(cwd, ':') : nullptr;
        const char* slash = colon ? colon + 1 : cwd;
        bool atPickerRoot = !haveCwd || !strcmp(slash, "/");
        if (atPickerRoot)
        {
            _pickingCheat = false;
            PlayUiSound(UiSound::Cancel);
            NavigateToPath(_cheatPickReturnPath[0] ? _cheatPickReturnPath : "/");
            return;
        }
    }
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

void RomBrowserController::ShowAttributes(const FileInfo& fileInfo)
{
    _triggerFileInfo = FileInfo(fileInfo);
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowAttributes);
}

void RomBrowserController::HideAttributes()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideAttributes);
}

void RomBrowserController::ShowAdvanced(const FileInfo& fileInfo)
{
    _triggerFileInfo = FileInfo(fileInfo);
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowAdvanced);
}

void RomBrowserController::HideAdvanced()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideAdvanced);
}

void RomBrowserController::ShowCustomCheatPicker(const FileInfo& fileInfo)
{
    _triggerFileInfo = FileInfo(fileInfo);
    StringUtil::Copy(_cheatPickGame, fileInfo.GetFileName(), sizeof(_cheatPickGame));
    TCHAR cwd[256];
    if (f_getcwd(cwd, sizeof(cwd)) == FR_OK)
        StringUtil::Copy(_cheatPickReturnPath, cwd, sizeof(_cheatPickReturnPath));
    _pickingCheat = true;
    _startCheatPickNavigation = true;
    HideAdvanced();
}

void RomBrowserController::CompleteCheatPick(const FileInfo& fileInfo)
{
    TCHAR fullPath[256];
    if (BuildCurrentFolderFilePath(fileInfo.GetFileName(), fullPath,
        sizeof(fullPath) / sizeof(fullPath[0])) == FR_OK)
    {
        if (_gameDataService->SetCustomCheat(_cheatPickGame, fullPath))
            _gameDataService->SaveAsync(_ioTaskQueue);
    }
    _pickingCheat = false;
    PlayUiSound(UiSound::Action);
    NavigateToPath(_cheatPickReturnPath[0] ? _cheatPickReturnPath : "/");
}

void RomBrowserController::ShowSave(const FileInfo& fileInfo)
{
    _triggerFileInfo = FileInfo(fileInfo);
    PlayUiSound(UiSound::Action);
    _stateMachine.Fire(RomBrowserStateTrigger::ShowSave);
}

void RomBrowserController::HideSave()
{
    _stateMachine.Fire(RomBrowserStateTrigger::HideSave);
}

void RomBrowserController::SetSaveChoice(const FileInfo& fileInfo, bool temporary)
{
    if (temporary)
    {
        StringUtil::Copy(_temporarySaveGame, fileInfo.GetFileName(),
            sizeof(_temporarySaveGame));
    }
    else if (_temporarySaveGame[0] != 0 &&
        strcmp(_temporarySaveGame, fileInfo.GetFileName()) == 0)
    {
        _temporarySaveGame[0] = 0;
    }
}

bool RomBrowserController::IsTemporarySaveSelected(const FileInfo& fileInfo) const
{
    return _temporarySaveGame[0] != 0 &&
        strcmp(_temporarySaveGame, fileInfo.GetFileName()) == 0;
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
    if (_startCheatPickNavigation &&
        _stateMachine.GetCurrentState() == RomBrowserState::Browser)
    {
        _startCheatPickNavigation = false;
        NavigateToPath("/_pico");
    }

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
            FileInfo* const* files = _newSdFolder->GetFiles();
            for (int i = 0; i < _newSdFolder->GetFileCount(); i++)
            {
                FileInfo* file = files[i];
                if (file->GetFileType()->GetClassification() == FileTypeClassification::Folder)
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
    if (_sdFolder)
    {
        bool changed = false;
        for (int i = 0; i < _sdFolder->GetFileCount(); i++)
        {
            const auto* file = _sdFolder->GetFiles()[i];
            if (file->GetFileType()->GetClassification() != FileTypeClassification::Game)
                continue;
            char releaseDate[11];
            ParseReleaseDate(file->GetFileName(), releaseDate, sizeof(releaseDate));
            changed |= _gameDataService->SetReleaseDate(file->GetFileName(), releaseDate);
        }
        if (changed)
            _gameDataService->SaveAsync(_ioTaskQueue);
    }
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
    // A DSi-only game on a DS or DS Lite can only end in a white screen, so the
    // launch is turned away before anything about it is recorded. The card is read
    // on the io thread; the browser stays in Launching until the answer is in.
    if (!IsDsiOnlyCheckNeeded())
    {
        _launchReady = true;
        return;
    }
    _launchRefusal = LaunchRefusal::None;
    _launchCheckTask = _ioTaskQueue->Enqueue([this] (const vu8& cancelRequested)
    {
        if (NdsRomHeader::IsDsiOnly(_triggerFileInfo.GetFastFileRef()))
            _launchRefusal = LaunchRefusal::DsiOnly;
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

    bool gameDataChanged = false;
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
        // An empty savePath keeps the save next to the ROM; the temporary slot
        // points it at /_pico/temporary.sav instead.
        if (_launchSavePath[0] != 0)
        {
            f_mkdir("/_pico");
            // Make sure the slot exists before the loader opens it; an existing
            // file is left untouched, so progress is never truncated.
            FILINFO info;
            if (f_stat(_launchSavePath, &info) != FR_OK)
            {
                // Seed the slot at the game's save size, in the erased state,
                // so the loader sees a valid new save rather than a zero-byte
                // file it may replace on every launch. The size comes from the
                // normal next-to-ROM save when the game has one.
                TCHAR normalSave[256];
                StringUtil::Copy(normalSave, _navigatePath, sizeof(normalSave));
                char* extension = strrchr(normalSave, '.');
                if (extension && (u32)(extension - normalSave) + 5 <= sizeof(normalSave))
                    strcpy(extension, ".sav");
                u32 saveSize = 0;
                FILINFO normalInfo;
                if (f_stat(normalSave, &normalInfo) == FR_OK &&
                    !(normalInfo.fattrib & AM_DIR))
                {
                    saveSize = (u32)normalInfo.fsize;
                }

                File slot;
                if (slot.Open(_launchSavePath, FA_WRITE | FA_CREATE_NEW) == FR_OK)
                {
                    if (saveSize != 0)
                    {
                        u8 erased[4096];
                        memset(erased, 0xFF, sizeof(erased));
                        u32 remaining = saveSize;
                        while (remaining != 0)
                        {
                            u32 chunk = remaining < sizeof(erased) ? remaining : sizeof(erased);
                            u32 written = 0;
                            if (slot.Write(erased, chunk, written) != FR_OK ||
                                written != chunk)
                            {
                                break;
                            }
                            remaining -= chunk;
                        }
                    }
                    slot.Sync();
                    slot.Close();
                }
            }
            StringUtil::Copy(loadParams->savePath, _launchSavePath,
                sizeof(loadParams->savePath));
        }
        gProcessManager.Goto<PicoLoaderProcess>();
    }
    else
    {
        LOG_FATAL("Failed to set launch parameters.\n");
    }
}

const ICheatRepository& RomBrowserController::GetCheatRepositoryForGame(
    const char* fileName) const
{
    const auto* entry = fileName ? _gameDataService->GetEntry(fileName) : nullptr;
    const char* path = entry ? entry->customCheat.GetString() : "";
    if (path[0] == 0)
        return *_cheatRepository;
    if (strcmp(_customCheatPath, path) != 0)
    {
        StringUtil::Copy(_customCheatPath, path, sizeof(_customCheatPath));
        _customCheatRepository = UsrCheatRepositoryFactory().FromUsrCheatDat(path);
        if (!_customCheatRepository)
            _customCheatRepository = std::make_unique<EmptyCheatRepository>();
    }
    return *_customCheatRepository;
}

void RomBrowserController::LoadCheats() const
{
    auto cheats = GetCheatRepositoryForGame(_triggerFileInfo.GetFileName())
        .GetCheatsForGame(_triggerFileInfo.GetFastFileRef());
    auto cheatData = PicoLoaderCheatDataFactory().CreateCheatData(cheats);
    pload_setCheatData(cheatData);
}

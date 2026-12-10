#pragma once
#include <memory>
#include <ctype.h>
#include "core/SharedPtr.h"
#include "SdFolder.h"
#include "viewModels/RomBrowserViewModel.h"
#include "RomBrowserStateMachine.h"
#include "core/task/TaskQueue.h"
#include "picoLoader7.h"
#include "IRomBrowserController.h"
#include "CoverRepository.h"
#include "IconRepository.h"
#include "BannerRepository.h"
#include "FileType/ExtensionFileTypeProvider.h"
#include "services/settings/IAppSettingsService.h"
#include "cheats/ICheatRepository.h"

class RomBrowserController : public IRomBrowserController
{
public:
    RomBrowserController(IAppSettingsService* appSettingsService,
        IGameDataService* gameDataService, IBgmService* bgmService,
        TaskQueueBase* ioTaskQueue, TaskQueueBase* bgTaskQueue);

    void NavigateUp() override
    {
        if (!_isAtRoot)
            NavigateToPath("..");
    }

    void NavigateToPath(const TCHAR* name) override;
    void LaunchFile(const FileInfo& fileInfo, const char* gameCode) override;
    void LaunchRandomGame() override;
    void LaunchGameFromLibrary(const char* fullPath) override;
    void LaunchSaveSlot(u32 saveSlot) override;
    void HideSavePicker() override;
    bool SelectedHasSaveSlots() const override;
    u32 FindNewSaveSlotOfSelected() const override;
    void LaunchSelectedOnSaveSlot(u32 saveSlot) override;
    void ToggleFavorite(const FileInfo& fileInfo, const char* gameCode) override;
    void ToggleCompleted(const FileInfo& fileInfo, const char* gameCode) override;
    void SetFilters(bool favoritesFilter, bool completedFilter, bool unplayedFilter) override;
    bool IsFavoritesFilterEnabled() const override { return _favoritesFilter; }
    bool IsCompletedFilterEnabled() const override { return _completedFilter; }
    bool IsUnplayedFilterEnabled() const override { return _unplayedFilter; }
    void ShowGameInfo(const FileInfo& fileInfo) override;
    void HideGameInfo() override;
    void ShowDisplaySettings() override;
    void HideDisplaySettings() override;
    void ShowDisplay() override;
    void HideDisplay() override;
    void ShowLibrary() override;
    void HideLibrary() override;
    void ShowSaves() override;
    void HideSaves() override;
    u32 GetSaveSlotStates(SaveSlotState* states, u32 max) const override;
    void EnableSaveSlot(u32 slot) override;
    void ShowScreenshots() override;
    void ShowCheatsForSelectedGame() override;
    void ShowAppearance() override;
    void ShowLanguage() override;
    void HideLanguage() override;
    void ShowFilters() override;
    void HideFilters() override;
    void ShowAbout() override;
    void HideAbout() override;
    void ShowKeybinds() override;
    void HideKeybinds() override;
    void ShowRomManager() override;
    void HideRomManager() override;

    void Update() override;

    void NotifyBigStepJump() override
    {
        _bigStepJumpPending = true;
        _bigStepLetter[0] = 0;
        if (_romBrowserViewModel.IsValid())
        {
            int selected = _romBrowserViewModel->GetSelectedItem();
            if (selected >= 0)
            {
                const char* name = _romBrowserViewModel->GetFileInfoManager()
                    .GetItem(selected).GetFileName();
                _bigStepLetter[0] = (char)toupper((unsigned char)name[0]);
                _bigStepLetter[1] = 0;
            }
        }
    }
    bool ConsumeBigStepJump() override
    {
        bool pending = _bigStepJumpPending;
        _bigStepJumpPending = false;
        return pending;
    }
    const char* GetBigStepLetter() const override { return _bigStepLetter; }

    const SdFolder& GetSdFolder() const override { return *_sdFolder; }
    bool IsAtRoot() const override { return _isAtRoot; }

    const RomBrowserStateMachine& GetStateMachine() const override { return _stateMachine; }

    const SharedPtr<RomBrowserViewModel>& GetRomBrowserViewModel() override { return _romBrowserViewModel; }

    TaskQueueBase* GetIoTaskQueue() const override { return _ioTaskQueue; }
    TaskQueueBase* GetBgTaskQueue() const override { return _bgTaskQueue; }
    const ICoverRepository& GetCoverRepository() const override { return *_coverRepository; }
    const IIconRepository& GetIconRepository() const override { return *_iconRepository; }
    const IBannerRepository& GetBannerRepository() const override { return *_bannerRepository; }
    const ICheatRepository& GetCheatRepository() const override { return *_cheatRepository; }
    IGameDataService* GetGameDataService() override { return _gameDataService; }
    bool IsGameFile(const char* fileName) const override;

    void SetRomBrowserDisplaySettings(const RomBrowserDisplaySettings& romBrowserDisplaySettings) override;

    int GetBacklightLevel() const override;

    void SetBacklightLevel(int level) override;
    bool HasBacklightLevels() const override;
    int GetBacklightLevelCount() const override;

    const RomBrowserDisplaySettings& GetRomBrowserDisplaySettings() const override
    {
        return _appSettingsService->GetAppSettings().romBrowserDisplaySettings;
    }

    virtual const FileInfo& GetTriggerFileInfo() const override { return _triggerFileInfo; }

    /// @brief What the toast says when the last launch was turned away.
    const char* GetLaunchRefusedText() const { return _launchRefusedText; }

private:
    /// @brief Why the game about to launch is turned away.
    enum class LaunchRefusal : u8
    {
        None,
        /// @brief A DSi-only game on a DS or DS Lite.
        DsiOnly,
        /// @brief The path of the chosen save doesn't fit, so the loader would open the main save.
        SaveNameTooLong,
        /// @brief The rom header or its folder can't be read, so it isn't known where the
        ///        chosen save goes.
        RomUnreadable,
        /// @brief The game's folder path is too long to read back, so no save can be
        ///        pointed at.
        FolderPathTooLong,
        /// @brief /saves or the game's folder under it can't be created or used.
        SaveFolderUnavailable
    };

    IAppSettingsService* _appSettingsService;
    IGameDataService* _gameDataService;
    IBgmService* _bgmService;
    TaskQueueBase* _ioTaskQueue;
    TaskQueueBase* _bgTaskQueue;
    bool _favoritesFilter = false;
    bool _completedFilter = false;
    bool _unplayedFilter = false;
    bool _bigStepJumpPending = false;
    char _bigStepLetter[2] = {};
    volatile bool _isAtRoot = true;
    TCHAR _triggerGameCode[8];

    void FormatNowDateTime(TCHAR* buffer, u32 bufferLength) const;
    /// @brief Full path of a file in the current folder (f_getcwd + name).
    /// @return What f_getcwd returned. When it isn't FR_OK the buffer holds "/" + name.
    FRESULT BuildCurrentFolderFilePath(const char* fileName,
        TCHAR* buffer, u32 bufferLength) const;
    /// @brief Which saves of the rom in the current folder are on the card, bit N for
    ///        "<name>.savN", looking each one up. Slot 0 is not looked for.
    u16 FindSaveSlotsOnCard(const char* romFileName) const;

    std::unique_ptr<SdFolder> _sdFolder;
    SharedPtr<RomBrowserViewModel> _romBrowserViewModel;
    std::unique_ptr<SdFolder> _newSdFolder;
    RomBrowserStateMachine _stateMachine;
    TCHAR _navigatePath[256];
    TCHAR* _navigateFileName;
    /// @brief Entry the next listing should land on, when it is not part of
    ///        _navigatePath. Used when going up a folder: the parent listing
    ///        preselects the folder just left instead of its first entry.
    TCHAR _navigateSelectName[256];
    /// @brief File to launch once the library's navigation finishes.
    TCHAR _pendingLaunchName[256] = {};
    bool _pendingLaunch = false;
    FileInfo _triggerFileInfo;
    QueueTask<void> _navigateTask;
    /// @brief Finds out, on the io thread, whether the game about to launch can start, and
    ///        where its save goes.
    QueueTask<void> _launchCheckTask;
    /// @brief The answer, written by the task before it completes.
    volatile LaunchRefusal _launchRefusal = LaunchRefusal::None;
    /// @brief Save slot of the game being launched, set on the main thread before the
    ///        io task that builds the save path starts.
    u32 _launchSaveSlot = 0;
    /// @brief Save path for the loader, written by the launch check. Empty when the loader
    ///        names the save itself.
    char _launchSavePath[sizeof(pload_params_t::savePath)];
    char _launchRefusedText[64] = "";
    bool _saveSettingsPending = false;
    std::unique_ptr<CoverRepository> _coverRepository;
    std::unique_ptr<IconRepository> _iconRepository;
    std::unique_ptr<BannerRepository> _bannerRepository;
    ExtensionFileTypeProvider _fileTypeProvider;
    std::unique_ptr<ICheatRepository> _cheatRepository;

    void HandleTrigger();
    void HandleNavigateTrigger();
    void HandleFolderLoadDoneTrigger();
    void BackfillFavoritePaths();
    void HandleLaunchTrigger();
    /// @brief The highlighted entry when it is a game, which is what the
    ///        filters sheet acts on.
    const FileInfo* GetSelectedGame() const;
    /// @brief The game code of an entry of the folder, when its file info is loaded.
    const char* FindGameCode(int index) const;
    /// @brief On a DS or DS Lite, an nds file may be a DSi-only game that can't run there.
    bool IsDsiOnlyCheckNeeded() const;
    /// @brief Records the launch and hands the game to the loader.
    void BeginLaunch();
    void HandleChangeDisplayModeTrigger();
    void UpdateLastUsedFilepath();
    void SetPicoLoaderParams() const;
    /// @brief Writes the save path for the game being launched to _launchSavePath.
    LaunchRefusal ResolveSavePath();
    void LoadCheats() const;
};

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

    void NavigateUp() override;

    void NavigateToPath(const TCHAR* name) override;
    void LaunchFile(const FileInfo& fileInfo, const char* gameCode) override;
    int PickRandomGame() override;
    void ToggleFavorite(const FileInfo& fileInfo, const char* gameCode = nullptr,
        bool playCue = true) override;
    void ToggleCompleted(const FileInfo& fileInfo, const char* gameCode = nullptr,
        bool playCue = true) override;
    void SetFilters(bool favoritesFilter, bool completedFilter, bool newFilter) override;
    bool IsFavoritesFilterEnabled() const override { return _favoritesFilter; }
    bool IsCompletedFilterEnabled() const override { return _completedFilter; }
    bool IsNewFilterEnabled() const override { return _newFilter; }
    bool IsMostPlayedGame(const char* fileName) const override;
    void NotifyBigStepJump(int itemIndex) override;
    const char* ConsumeBigStepJump() override;
    void ShowGameInfo(const FileInfo& fileInfo) override;
    void ShowGameActions(const FileInfo& fileInfo) override;
    void HideGameActions() override;
    void ShowAttributes(const FileInfo& fileInfo) override;
    void HideAttributes() override;
    void ShowAdvanced(const FileInfo& fileInfo) override;
    void HideAdvanced() override;
    void ShowCustomCheatPicker(const FileInfo& fileInfo) override;
    bool IsPickingCheat() const override { return _pickingCheat; }
    void CompleteCheatPick(const FileInfo& fileInfo) override;
    void ShowSave(const FileInfo& fileInfo) override;
    void HideSave() override;
    void SetSaveChoice(const FileInfo& fileInfo, bool temporary) override;
    bool IsTemporarySaveSelected(const FileInfo& fileInfo) const override;
    void HideGameInfo() override;
    void ShowDisplaySettings() override;
    void ShowAccessibility() override;
    void HideAccessibility() override;
    void HideDisplaySettings() override;
    void ShowDisplay() override;
    void HideDisplay() override;
    void ShowCheatsForSelectedGame() override;
    void ShowAppearance() override;
    void ShowFilters() override;
    void HideFilters() override;
    void ShowAbout() override;
    void HideAbout() override;
    void ShowKeybinds() override;
    void HideKeybinds() override;

    void Update() override;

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
    const ICheatRepository& GetCheatRepositoryForGame(const char* fileName) const override;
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
        DsiOnly
    };

    IAppSettingsService* _appSettingsService;
    IGameDataService* _gameDataService;
    IBgmService* _bgmService;
    TaskQueueBase* _ioTaskQueue;
    TaskQueueBase* _bgTaskQueue;
    bool _favoritesFilter = false;
    bool _completedFilter = false;
    bool _newFilter = false;
    bool _bigStepJumpPending = false;
    char _bigStepLetter[2] = {};
    /// @brief Most played file name, cached by game data version.
    mutable u32 _mostPlayedVersion = 0xFFFFFFFF;
    mutable char _mostPlayedFileName[FF_LFN_BUF + 1] = {};
    volatile bool _isAtRoot = true;
    TCHAR _triggerGameCode[8];

    void FormatNowDateTime(TCHAR* buffer, u32 bufferLength) const;
    /// @brief Full path of a file in the current folder (f_getcwd + name).
    /// @return What f_getcwd returned. When it isn't FR_OK the buffer holds "/" + name.
    FRESULT BuildCurrentFolderFilePath(const char* fileName,
        TCHAR* buffer, u32 bufferLength) const;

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
    /// @brief Frames left in the launch hold; the browser is in Launching while it runs.
    u16 _launchHoldFrames = 0;
    /// @brief The launch check passed and the hold is what is left before starting.
    bool _launchReady = false;
    bool _hideFiltersAfterApply = false;
    bool _hideDisplayAfterApply = false;
    FileInfo _triggerFileInfo;
    QueueTask<void> _navigateTask;
    /// @brief Finds out, on the io thread, whether the game about to launch can start, and
    ///        where its save goes.
    QueueTask<void> _launchCheckTask;
    /// @brief The answer, written by the task before it completes.
    volatile LaunchRefusal _launchRefusal = LaunchRefusal::None;
    /// @brief Empty for a normal launch, otherwise the loader's save path.
    char _launchSavePath[256] = {};
    /// @brief The game whose next launch uses /_pico/temporary.sav.
    char _temporarySaveGame[256] = {};
    bool _pickingCheat = false;
    bool _startCheatPickNavigation = false;
    char _cheatPickGame[256] = {};
    char _cheatPickReturnPath[256] = {};
    char _launchRefusedText[64] = "";
    bool _saveSettingsPending = false;
    std::unique_ptr<CoverRepository> _coverRepository;
    std::unique_ptr<IconRepository> _iconRepository;
    std::unique_ptr<BannerRepository> _bannerRepository;
    ExtensionFileTypeProvider _fileTypeProvider;
    std::unique_ptr<ICheatRepository> _cheatRepository;
    mutable std::unique_ptr<ICheatRepository> _customCheatRepository;
    mutable char _customCheatPath[256] = {};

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
    void LaunchWithSave(const FileInfo& fileInfo, const char* gameCode, const char* savePath);
    /// @brief On a DS or DS Lite, an nds file may be a DSi-only game that can't run there.
    bool IsDsiOnlyCheckNeeded() const;
    /// @brief Records the launch and hands the game to the loader.
    void BeginLaunch();
    void HandleChangeDisplayModeTrigger();
    void UpdateLastUsedFilepath();
    void SetPicoLoaderParams() const;
    void LoadCheats() const;
};

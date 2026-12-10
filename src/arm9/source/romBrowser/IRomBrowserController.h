#pragma once
#include "core/SharedPtr.h"
#include "services/settings/AppSettings.h"

class SdFolder;
class RomBrowserStateMachine;
class RomBrowserViewModel;
class FileInfo;
class TaskQueueBase;
class ICoverRepository;
class IIconRepository;
class IBannerRepository;
class ICheatRepository;
class IGameDataService;
class IBgmService;

class IRomBrowserController
{
public:
    /// @brief The state of one of the selected game's save slots.
    struct SaveSlotState
    {
        bool present;
        bool active;
    };
    virtual ~IRomBrowserController() = 0;

    virtual void NavigateUp() = 0;
    virtual void NavigateToPath(const TCHAR* name) = 0;
    /// @brief gameCode is the file's internal game code when the caller has
    ///        it loaded, or nullptr; it keys the game's persisted data. A DS game
    ///        with saves besides its main one opens the save picker instead.
    virtual void LaunchFile(const FileInfo& fileInfo, const char* gameCode = nullptr) = 0;
    virtual void LaunchRandomGame() = 0;
    /// @brief Navigates to the game's folder and launches it, as if its row
    ///        had been picked there. Used by the library's most played button.
    virtual void LaunchGameFromLibrary(const char* fullPath) = 0;
    /// @brief Launches the game the save picker shows with one of its saves: 0 for
    ///        the main one, 1 to IGameDataService::kMaxSaveSlot for the others.
    virtual void LaunchSaveSlot(u32 saveSlot) = 0;
    virtual void HideSavePicker() = 0;
    /// @brief Whether the highlighted entry is a DS game, the only kind with extra saves.
    virtual bool SelectedHasSaveSlots() const = 0;
    /// @brief The save the filters sheet's "New save" would start the highlighted game on: the
    ///        lowest of 1 to IGameDataService::kMaxSaveSlot not on the card, or 0 when the
    ///        entry is not a DS game or all of them are taken. Looks on the card when the
    ///        saves folder wasn't read to its end.
    virtual u32 FindNewSaveSlotOfSelected() const = 0;
    /// @brief Launches the highlighted game with that save, as the save picker would.
    virtual void LaunchSelectedOnSaveSlot(u32 saveSlot) = 0;
    virtual void ToggleFavorite(const FileInfo& fileInfo, const char* gameCode = nullptr) = 0;
    virtual void ToggleCompleted(const FileInfo& fileInfo, const char* gameCode = nullptr) = 0;
    /// @brief Sets the On filters and rebuilds the browser's list, which from the
    ///        filters sheet closes it too. A game is kept when it matches at
    ///        least one On filter.
    virtual void SetFilters(bool favoritesFilter, bool completedFilter, bool unplayedFilter) = 0;
    virtual bool IsFavoritesFilterEnabled() const = 0;
    virtual bool IsCompletedFilterEnabled() const = 0;
    virtual bool IsUnplayedFilterEnabled() const = 0;
    virtual void ShowGameInfo(const FileInfo& fileInfo) = 0;
    virtual void HideGameInfo() = 0;
    virtual void ShowDisplaySettings() = 0;
    virtual void HideDisplaySettings() = 0;
    /// @brief The Display sheet behind Preferences' Display row.
    virtual void ShowDisplay() = 0;
    virtual void HideDisplay() = 0;
    virtual void ShowLibrary() = 0;
    virtual void HideLibrary() = 0;
    virtual void ShowSaves() = 0;
    virtual void HideSaves() = 0;
    /// @brief Fills the selected game's eight save-slot states, returning how
    ///        many were written.
    virtual u32 GetSaveSlotStates(SaveSlotState* states, u32 max) const = 0;
    /// @brief Makes \p slot the active save: the chosen file becomes <base>.sav
    ///        and every other save of the game gets .off. A slot with no file
    ///        disables all of them, so the game starts on a fresh save.
    virtual void EnableSaveSlot(u32 slot) = 0;
    virtual void ShowScreenshots() = 0;
    /// @brief Opens the cheats sheet for the game selected in the browser.
    virtual void ShowCheatsForSelectedGame() = 0;
    /// @brief The filters sheet behind the app bar's funnel button.
    virtual void ShowAppearance() = 0;
    /// @brief The language sheet behind Preferences' Language row.
    virtual void ShowLanguage() = 0;
    virtual void HideLanguage() = 0;
    virtual void ShowFilters() = 0;
    virtual void HideFilters() = 0;
    /// @brief The about sheet, reached from the app bar's info button.
    virtual void ShowAbout() = 0;
    virtual void HideAbout() = 0;
    virtual void ShowKeybinds() = 0;
    virtual void HideKeybinds() = 0;
    /// @brief The ROM manager sheet for the highlighted game (Y).
    virtual void ShowRomManager() = 0;
    virtual void HideRomManager() = 0;

    virtual void Update() = 0;

    /// @brief Records that the last list move was a big jump by L/R, so the
    ///        letter chip shows for those and not for a d-pad step.
    virtual void NotifyBigStepJump() = 0;
    /// @brief Returns whether a big jump has happened since the last call, and
    ///        clears the flag.
    virtual bool ConsumeBigStepJump() = 0;
    /// @brief The initial the last big step landed on, or "".
    virtual const char* GetBigStepLetter() const = 0;

    virtual const SdFolder& GetSdFolder() const = 0;
    /// @brief Whether the browser is at the drive root.
    virtual bool IsAtRoot() const = 0;

    virtual const RomBrowserStateMachine& GetStateMachine() const = 0;

    virtual const SharedPtr<RomBrowserViewModel>& GetRomBrowserViewModel() = 0;

    virtual TaskQueueBase* GetIoTaskQueue() const = 0;
    virtual TaskQueueBase* GetBgTaskQueue() const = 0;
    virtual const ICoverRepository& GetCoverRepository() const = 0;
    virtual const IIconRepository& GetIconRepository() const = 0;
    virtual const IBannerRepository& GetBannerRepository() const = 0;
    virtual const ICheatRepository& GetCheatRepository() const = 0;
    virtual IGameDataService* GetGameDataService() = 0;
    /// @brief Whether a file name is classified as a game (ROM or a
    ///        file-associated extension). Reads no card.
    virtual bool IsGameFile(const char* fileName) const = 0;

    virtual const RomBrowserDisplaySettings& GetRomBrowserDisplaySettings() const = 0;

    virtual void SetRomBrowserDisplaySettings(
        const RomBrowserDisplaySettings& romBrowserDisplaySettings) = 0;

    /// @brief The level the console is on right now (0-based), or -1 until the
    ///        ARM7 reports it. Read live; never stored by the launcher.
    virtual int GetBacklightLevel() const = 0;
    /// @brief Applies a level immediately; it is not written to settings.
    virtual void SetBacklightLevel(int level) = 0;
    /// @brief Whether this console has backlight levels to set.
    virtual bool HasBacklightLevels() const = 0;
    /// @brief Number of backlight levels: 4 on a DS Lite, 5 on a DSi, 0 on an
    ///        original DS or a 3DS.
    virtual int GetBacklightLevelCount() const = 0;

    virtual const FileInfo& GetTriggerFileInfo() const = 0;
};

inline IRomBrowserController::~IRomBrowserController() { }

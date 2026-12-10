#pragma once
#include "../IRomBrowserController.h"

/// @brief One game found by the library scan.
struct LibraryGame
{
    char fileName[FF_LFN_BUF + 1];
    char title[128];
    char path[256];
    /// @brief "YYYY-MM-DD HH:MM", empty when never played.
    char lastPlayed[20] = {};
    u32 launchCount = 0;
    u16 fdate = 0;
    u16 ftime = 0;
    bool favorite = false;
    bool completed = false;
    bool played = false;
};

/// @brief View model for the library sheet. Scans the whole SD card on the IO
///        thread and exposes the games it finds. The scan state is a plain
///        file-static buffer, not std::vector/std::shared_ptr: those pull in
///        libstdc++'s exception pool initializer, which allocates before the
///        launcher's heap exists and leaves a white screen.
class LibraryViewModel
{
public:
    explicit LibraryViewModel(IRomBrowserController* romBrowserController);

    /// @brief Returns true once, on the frame the scan has completed.
    bool Poll();

    bool IsScanning() const;
    u32 GetGameCount() const;
    const LibraryGame& GetGame(u32 index) const;
    u32 GetPlayedCount() const { return _playedCount; }
    u32 GetFavoriteCount() const { return _favoriteCount; }
    u32 GetCompletedCount() const { return _completedCount; }

    /// @brief True when a played game was moved to the top of the list.
    bool HasMostPlayed() const { return _hasMostPlayed; }
    bool IsMostPlayed(u32 index) const { return _hasMostPlayed && index == 0; }

    /// @brief Flips the game's favorite mark, keeping the scan entry in step.
    void ToggleFavorite(u32 index);
    /// @brief Flips the game's completed mark, keeping the scan entry in step.
    void ToggleCompleted(u32 index);

    void Close() { _romBrowserController->HideLibrary(); }
    void ShowScreenshots() { _romBrowserController->ShowScreenshots(); }
    void ShowManageGames() { _romBrowserController->ShowManageGames(); }
    void HideManageGames() { _romBrowserController->HideManageGames(); }
    void ShowSaves() { _romBrowserController->ShowSaves(); }
    void ShowCheats() { _romBrowserController->ShowCheatsForSelectedGame(); }

private:
    IRomBrowserController* _romBrowserController;
    bool _done = false;
    u32 _gameCount = 0;
    u32 _playedCount = 0;
    u32 _favoriteCount = 0;
    u32 _completedCount = 0;
    bool _hasMostPlayed = false;
};

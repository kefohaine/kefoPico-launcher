#pragma once
#include "../IRomBrowserController.h"

/// @brief One game found by the library scan.
struct LibraryGame
{
    char fileName[FF_LFN_BUF + 1];
    char title[128];
    char path[256];
    u32 launchCount = 0;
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

    /// @brief Starts the one boot-time scan, if it has not started yet.
    static void Prefetch(IRomBrowserController* romBrowserController);

    /// @brief Stops the scan early so a process switch does not wait for the
    ///        whole card. The next App starts it again with Prefetch.
    static void CancelPrefetch();

    /// @brief Returns true once, on the frame the scan has completed.
    bool Poll();

    bool IsScanning() const;
    u32 GetGameCount() const;
    /// @brief The most launched game, or nullptr when nothing was played.
    const LibraryGame* GetMostPlayed() const;
    u32 GetPlayedCount() const { return _playedCount; }
    u32 GetFavoriteCount() const { return _favoriteCount; }
    u32 GetCompletedCount() const { return _completedCount; }

    /// @brief True when a played game was found.
    bool HasMostPlayed() const { return _hasMostPlayed; }

    void Close() { _romBrowserController->HideLibrary(); }
    void ShowScreenshots() { _romBrowserController->ShowScreenshots(); }
    void ShowSaves() { _romBrowserController->ShowSaves(); }
    void LaunchMostPlayed();

private:
    IRomBrowserController* _romBrowserController;
    bool _done = false;
    u32 _gameCount = 0;
    u32 _playedCount = 0;
    u32 _favoriteCount = 0;
    u32 _completedCount = 0;
    bool _hasMostPlayed = false;
    u32 _mostPlayedIndex = 0;
};

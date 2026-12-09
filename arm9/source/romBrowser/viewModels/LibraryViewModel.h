#pragma once
#include <memory>
#include <vector>
#include "../IRomBrowserController.h"
#include "services/gamedata/IGameDataService.h"

/// @brief One game found by the library scan.
struct LibraryGame
{
    char fileName[FF_LFN_BUF + 1];
    char path[256];
    bool favorite = false;
    bool completed = false;
    bool played = false;
};

/// @brief View model for the library sheet. Scans the whole SD card on the IO
///        thread, from the root through every subfolder, and exposes the games
///        it finds with their marks. The sheet polls Poll() until it returns
///        true, which happens once when the scan is done.
class LibraryViewModel
{
public:
    explicit LibraryViewModel(IRomBrowserController* romBrowserController);

    /// @brief Returns true once, on the frame the scan has completed. Computes
    ///        the counts from the scanned list at that point.
    bool Poll();

    bool IsScanning() const { return !_done; }
    u32 GetGameCount() const { return _gameCount; }
    const LibraryGame& GetGame(u32 index) const { return _state->games[index]; }
    u32 GetPlayedCount() const { return _playedCount; }
    u32 GetFavoriteCount() const { return _favoriteCount; }
    u32 GetCompletedCount() const { return _completedCount; }

    void Close() { _romBrowserController->HideLibrary(); }

private:
    struct ScanState
    {
        std::vector<LibraryGame> games;
        volatile bool done = false;
    };

    IRomBrowserController* _romBrowserController;
    std::shared_ptr<ScanState> _state;
    bool _done = false;
    u32 _gameCount = 0;
    u32 _playedCount = 0;
    u32 _favoriteCount = 0;
    u32 _completedCount = 0;

    void StartScan();
};

#pragma once
#include "romBrowser/IRomBrowserController.h"

/// @brief View model for the View Screenshots sheet. Scans
///        /_pico/custom/screenshots on the IO thread and exposes the shot
///        pairs. The scan state is a file-static buffer, like the library's,
///        so no libstdc++ exception pool is set up before the heap exists.
class ScreenshotsViewModel
{
public:
    struct Entry
    {
        char base[40];
        char top[64];
        char bottom[64];
        /// @brief "YYYY-MM-DD", written at scan time.
        char date[11];
        bool favorite;
    };

    explicit ScreenshotsViewModel(IRomBrowserController* romBrowserController);

    /// @brief Returns true once, on the frame the scan has completed.
    bool Poll();

    bool IsScanning() const;
    u32 GetCount() const { return _count; }
    const Entry& GetEntry(u32 index) const;

    int GetSortMode() const { return _sortMode; }
    const char* GetSortName() const;

    /// @brief Steps the sort (name A-Z, name Z-A, newest, oldest).
    void CycleSort(int direction);

    /// @brief Adds or removes the "-favorite" suffix on both screenshots.
    void ToggleFavorite(u32 index);

    void Hide() { _romBrowserController->HideScreenshots(); }

private:
    IRomBrowserController* _romBrowserController;
    bool _done = false;
    u32 _count = 0;
    int _sortMode = 0;
};

#pragma once
#include "romBrowser/IRomBrowserController.h"

/// @brief View model for the experimental Saves sheet. Scans /_pico/custom/saves on
///        the IO thread and lists every save file; a save is disabled by
///        renaming it with an ".off" suffix. The scan state is a file-static
///        buffer, like the library's.
class SavesViewModel
{
public:
    struct Entry
    {
        /// @brief Path below /_pico/custom/saves, including ".off" when disabled.
        char relative[256];
        bool disabled;
    };

    explicit SavesViewModel(IRomBrowserController* romBrowserController);

    /// @brief Returns true once, on the frame the scan has completed.
    bool Poll();

    bool IsScanning() const;
    u32 GetCount() const { return _count; }
    const Entry& GetEntry(u32 index) const;

    int GetSelected() const { return _selected; }
    void SetSelected(int selected);

    /// @brief Renames the save to add or remove the ".off" suffix.
    void Toggle(u32 index);

    void Hide() { _romBrowserController->HideSaves(); }

private:
    IRomBrowserController* _romBrowserController;
    bool _done = false;
    u32 _count = 0;
    int _selected = 0;
};

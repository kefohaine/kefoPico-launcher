#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the About sheet: close, plus the save-manager file list
///        shown on the Saves page.
class AboutViewModel
{
public:
    explicit AboutViewModel(IRomBrowserController* romBrowserController);
    ~AboutViewModel();

    void Close() { _romBrowserController->HideAbout(); }

    u32 GetSaveFileCount() const { return _saveFileCount; }
    const char* GetSaveFile(u32 index) const { return _saveFiles[index]; }

private:
    IRomBrowserController* _romBrowserController;
    char (*_saveFiles)[128] = nullptr;
    u32 _saveFileCount = 0;
    u32 _saveFileCapacity = 0;

    void ScanSaves();
    void AddSaveFile(const char* name);
    void ScanSavesDirectory(const char* path, u32 depth, u32& budget);
};

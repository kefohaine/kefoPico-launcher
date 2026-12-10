#pragma once
#include "../IRomBrowserController.h"
#include "services/settings/RomBrowserDisplaySettings.h"
#include "audio/UiSoundService.h"

/// @brief View model for the preferences sheet.
class DisplaySettingsViewModel
{
public:
    explicit DisplaySettingsViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
        , _romBrowserDisplaySettings(_romBrowserController->GetRomBrowserDisplaySettings()) { }

    constexpr RomBrowserLayout GetRomBrowserDisplayMode() const
    {
        return _romBrowserDisplaySettings.layout;
    }

    void SetRomBrowserDisplayMode(RomBrowserLayout romBrowserDisplayMode)
    {
        if (_romBrowserDisplaySettings.layout != romBrowserDisplayMode)
        {
            _romBrowserDisplaySettings.layout = romBrowserDisplayMode;
            PlayUiSound(UiSound::Confirm);
            _romBrowserController->SetRomBrowserDisplaySettings(_romBrowserDisplaySettings);
        }
    }

    constexpr RomBrowserSortMode GetRomBrowserSortMode() const
    {
        return _romBrowserDisplaySettings.sortMode;
    }

    void SetRomBrowserSortMode(RomBrowserSortMode romBrowserSortMode)
    {
        if (_romBrowserDisplaySettings.sortMode != romBrowserSortMode)
        {
            _romBrowserDisplaySettings.sortMode = romBrowserSortMode;
            PlayUiSound(UiSound::Confirm);
            _romBrowserController->SetRomBrowserDisplaySettings(_romBrowserDisplaySettings);
        }
    }

    constexpr bool GetHideEmptyFolders() const
    {
        return _romBrowserDisplaySettings.hideEmptyFolders;
    }

    void SetHideEmptyFolders(bool hideEmptyFolders)
    {
        if (_romBrowserDisplaySettings.hideEmptyFolders != hideEmptyFolders)
        {
            _romBrowserDisplaySettings.hideEmptyFolders = hideEmptyFolders;
            PlayUiSound(UiSound::Confirm);
            _romBrowserController->SetRomBrowserDisplaySettings(_romBrowserDisplaySettings);
        }
    }

    int GetBacklightLevel() const
    {
        return _romBrowserController->GetBacklightLevel();
    }

    void SetBacklightLevel(int level)
    {
        if (level == _romBrowserController->GetBacklightLevel())
            return;
        PlayUiSound(UiSound::Confirm);
        _romBrowserController->SetBacklightLevel(level);
    }

    bool HasBacklightLevels() const
    {
        return _romBrowserController->HasBacklightLevels();
    }

    int GetBacklightLevelCount() const
    {
        return _romBrowserController->GetBacklightLevelCount();
    }

    void Close()
    {
        _romBrowserController->HideDisplaySettings();
    }

    void CloseDisplay()
    {
        _romBrowserController->HideDisplay();
    }

    void ShowDisplay()
    {
        _romBrowserController->ShowDisplay();
    }

    void ShowKeybinds()
    {
        _romBrowserController->ShowKeybinds();
    }

    void ShowAppearance()
    {
        _romBrowserController->ShowAppearance();
    }

    void ShowSound()
    {
        _romBrowserController->ShowSound();
    }

    TaskQueueBase* GetIoTaskQueue() const
    {
        return _romBrowserController->GetIoTaskQueue();
    }

private:
    IRomBrowserController* _romBrowserController;
    RomBrowserDisplaySettings _romBrowserDisplaySettings;
};

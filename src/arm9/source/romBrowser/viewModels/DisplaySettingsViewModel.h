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
            _displaySettingsChanged = true;
            PlayUiSound(UiSound::Action);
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
            _displaySettingsChanged = true;
            PlayUiSound(UiSound::Action);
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
            _displaySettingsChanged = true;
            PlayUiSound(UiSound::Action);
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
        PlayUiSound(UiSound::Action);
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
        if (_displaySettingsChanged)
        {
            _displaySettingsChanged = false;
            _romBrowserController->SetRomBrowserDisplaySettings(_romBrowserDisplaySettings);
        }
        else
        {
            _romBrowserController->HideDisplay();
        }
    }

    void ShowDisplay()
    {
        _romBrowserController->ShowDisplay();
    }

    void ShowAccessibility()
    {
        _romBrowserController->ShowAccessibility();
    }

    void CloseAccessibility()
    {
        _romBrowserController->HideAccessibility();
    }

    void ShowKeybinds()
    {
        _romBrowserController->ShowKeybinds();
    }

    void ShowAppearance()
    {
        _romBrowserController->ShowAppearance();
    }

    TaskQueueBase* GetIoTaskQueue() const
    {
        return _romBrowserController->GetIoTaskQueue();
    }

private:
    IRomBrowserController* _romBrowserController;
    RomBrowserDisplaySettings _romBrowserDisplaySettings;
    bool _displaySettingsChanged = false;
};

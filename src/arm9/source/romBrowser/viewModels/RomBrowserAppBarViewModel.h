#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the rom browser app bar
class RomBrowserAppBarViewModel
{
public:
    explicit RomBrowserAppBarViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController) { }

    void NavigateUp()
    {
        _romBrowserController->NavigateUp();
    }

    void ShowFilters()
    {
        _romBrowserController->ShowFilters();
    }

    void ShowLibrary()
    {
        _romBrowserController->ShowLibrary();
    }

    void ShowDisplaySettings()
    {
        _romBrowserController->ShowDisplaySettings();
    }

    void ShowAbout()
    {
        _romBrowserController->ShowAbout();
    }

    constexpr RomBrowserLayout GetRomBrowserLayout() const
    {
        return _romBrowserController->GetRomBrowserDisplaySettings().layout;
    }

    bool IsAtRoot() const { return _romBrowserController->IsAtRoot(); }

private:
    IRomBrowserController* _romBrowserController;
};

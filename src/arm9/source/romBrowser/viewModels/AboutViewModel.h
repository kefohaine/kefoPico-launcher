#pragma once
#include "../IRomBrowserController.h"

class AboutViewModel
{
public:
    explicit AboutViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController) { }

    void Close() { _romBrowserController->HideAbout(); }
    void ShowPreferences() { _romBrowserController->ShowDisplaySettings(); }
    void ShowKeybinds() { _romBrowserController->ShowKeybinds(); }

private:
    IRomBrowserController* _romBrowserController;
};

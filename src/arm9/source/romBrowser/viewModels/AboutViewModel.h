#pragma once
#include "../IRomBrowserController.h"

class AboutViewModel
{
public:
    explicit AboutViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController) { }

    void Close() { _romBrowserController->HideAbout(); }
    void ShowSettings() { _romBrowserController->ShowDisplaySettings(); }
    void ShowCheats() { _romBrowserController->ShowCheatsForSelectedGame(); }

private:
    IRomBrowserController* _romBrowserController;
};

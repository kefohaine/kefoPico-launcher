#pragma once

enum class RomBrowserStateTrigger
{
    None,
    Navigate,
    ChangeDisplayMode,
    ShowGameInfo,
    HideGameInfo,
    ShowCheats,
    FolderLoadDone,
    Launch,
    LaunchRefused,
    ShowDisplaySettings,
    HideDisplaySettings,
    ShowDisplay,
    HideDisplay,
    ShowAppearance,
    ShowLibrary,
    HideLibrary,
    ShowScreenshots,
    ShowFilters,
    HideFilters,
    ShowAbout,
    HideAbout,
    ShowKeybinds,
    HideKeybinds,
    ShowSavePicker,
    HideSavePicker,
    ShowRomManager,
    HideRomManager
};

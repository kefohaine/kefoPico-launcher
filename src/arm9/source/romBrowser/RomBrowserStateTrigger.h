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
    HideAppearance,
    ShowLibrary,
    HideLibrary,
    ShowSaves,
    HideSaves,
    ShowScreenshots,
    HideScreenshots,
    ShowFilters,
    HideFilters,
    ShowAbout,
    HideAbout,
    ShowKeybinds,
    HideKeybinds,
    ShowSavePicker,
    HideSavePicker
};

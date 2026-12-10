#pragma once

enum class RomBrowserStateTrigger
{
    None,
    Navigate,
    ChangeDisplayMode,
    ShowGameInfo,
    HideGameInfo,
    FolderLoadDone,
    Launch,
    LaunchRefused,
    ShowDisplaySettings,
    HideDisplaySettings,
    ShowDisplay,
    HideDisplay,
    GotoSettingsScreen,
    ShowLibrary,
    HideLibrary,
    ShowManageGames,
    HideManageGames,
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

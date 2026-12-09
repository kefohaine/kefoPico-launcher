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
    GotoSettingsScreen,
    ShowLibrary,
    HideLibrary,
    ShowFilters,
    HideFilters,
    ShowAbout,
    HideAbout,
    ShowSavePicker,
    HideSavePicker
};

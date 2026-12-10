#pragma once

enum class RomBrowserStateTrigger
{
    None,
    Navigate,
    ChangeDisplayMode,
    ShowGameInfo,
    ShowGameActions,
    HideGameActions,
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
    ShowFilters,
    HideFilters,
    ShowAbout,
    HideAbout,
    ShowKeybinds,
    HideKeybinds,
};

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
    ShowSound,
    HideSound,
    HideDisplaySettings,
    ShowDisplay,
    HideDisplay,
    ShowAppearance,
    ShowFilters,
    HideFilters,
    ShowAbout,
    HideAbout,
    ShowKeybinds,
    HideKeybinds,
};

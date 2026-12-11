#pragma once

enum class RomBrowserState
{
    Start,
    Browser,
    GameInfo,
    GameActions,
    Attributes,
    Advanced,
    Save,
    LoadingFolder,
    Launching,
    DisplaySettings,
    Accessibility,
    Display,
    Appearance,
    Filters,
    About,
    Keybinds,
};

/// @brief The browser stays behind every overlay, sheet, launch and picker.
///        Only the two states that have no browser yet hide it, so a new sheet
///        state is visible without editing a list.
constexpr bool IsRomBrowserVisibleState(RomBrowserState state)
{
    return state != RomBrowserState::Start && state != RomBrowserState::LoadingFolder;
}

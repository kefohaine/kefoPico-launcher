#pragma once
#include "common.h"

/// @brief The interface languages the bundled fonts can draw.
enum class Language : u8
{
    English = 0,
    French,
    German,
    Italian,
    Spanish,
    Count
};

/// @brief Every user-visible string. Format specifiers are kept in the
///        translations, so the same mini_snprintf calls work in each language.
enum class Str : u16
{
    Preferences,
    Appearance,
    Display,
    Layout,
    Sorting,
    Light,
    Cheats,
    Filter,
    Library,
    Saves,
    Screenshots,
    About,
    Keybinds,
    Language,

    Favorites,
    Completed,
    Unplayed,
    On,
    Off,

    Total,
    PlayedCaption,
    FavoritesCaption,
    CompletedCaption,
    NoGamePlayed,
    PlayedTimes,

    Scanning,
    NoSaveFound,
    NoScreenshotFound,
    NoCheatFound,
    TurnOnOff,
    AllOff,
    FavoriteChip,

    SortNameAsc,
    SortNameDesc,
    SortNewest,
    SortOldest,
    Top,
    Bottom,
    ScreenshotHint,
    ScreenshotSaved,
    ScreenshotSaveFailed,
    ScreenshotBusy,

    NeedsDsiOr3ds,
    SaveNameTooLong,
    FolderPathTooLong,
    SavesUnavailable,
    GameUnreadable,

    MainSave,
    SaveNumber,
    NewSave,

    LastPlayed,
    TimesPlayed,
    ManageRom,
    Active,
    Empty,
    Combo,
    Complete,
    Never,
    Maker,

    ByLnh,
    ByKefo,

    KeyOpen,
    KeyClose,
    KeyComingSoon,
    KeyNavigate,
    KeyInitials,
    KeyRandom,
    KeyScreenshot,
    BindingArrows,
    BindingTriggers,
    ShowingRange,

    System,

    Count
};

class I18n
{
public:
    /// @brief Picks the language to use. "system" (or an empty/unknown
    ///        setting) follows the console's firmware language; otherwise the
    ///        setting names a language from LanguageSetting().
    static void Initialize(const char* setting);

    static void SetLanguage(Language language);
    static Language GetLanguage();

    /// @brief The selected language's text for \p id, in UTF-8. Never null.
    static const char* Get(Str id);

    /// @brief The language's name written in that language ("Français").
    static const char* LanguageName(Language language);

    /// @brief The settings.json value for a language ("french").
    static const char* LanguageSetting(Language language);

    /// @brief The console's language, or English when it isn't one the fonts
    ///        can write (Japanese, Chinese, Korean).
    static Language DetectSystemLanguage();

private:
    static void Rebuild();
};

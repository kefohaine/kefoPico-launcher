#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "themeIcon.h"
#include "coverflowIcon.h"
#include "checkboxChecked.h"
#include "languageIcon.h"
#include "i18n/I18n.h"
#include "PreferencesBottomSheetView.h"

PreferencesBottomSheetView::PreferencesBottomSheetView(DisplaySettingsViewModel* viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Preferences), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _viewModel(viewModel)
{
    static const Icon kIcons[ITEM_COUNT] =
    {
        { languageIconTiles, languageIconTilesLen },
        { themeIconTiles, themeIconTilesLen },
        { coverflowIconTiles, coverflowIconTilesLen },
        { checkboxCheckedTiles, checkboxCheckedTilesLen }
    };

    AddItem(I18n::Get(Str::Language), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_LANGUAGE]);
    AddItem(I18n::Get(Str::Appearance), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_APPEARANCE]);
    AddItem(I18n::Get(Str::Display), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_DISPLAY]);
    AddItem(I18n::Get(Str::Cheats), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_CHEATS]);
}

void PreferencesBottomSheetView::Activate(int index)
{
    if (index == ITEM_LANGUAGE)
        _viewModel->ShowLanguage();
    else if (index == ITEM_APPEARANCE)
        _viewModel->ShowAppearance();
    else if (index == ITEM_DISPLAY)
        _viewModel->ShowDisplay();
    else if (index == ITEM_CHEATS)
        _viewModel->ShowCheats();
}

void PreferencesBottomSheetView::Close()
{
    _viewModel->Close();
}

#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "accessibilityIcon.h"
#include "coverflowIcon.h"
#include "themeIcon.h"
#include "i18n/I18n.h"
#include "SettingsBottomSheetView.h"

SettingsBottomSheetView::SettingsBottomSheetView(DisplaySettingsViewModel* viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Settings), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _viewModel(viewModel)
{
    static const Icon kIcons[ITEM_COUNT] =
    {
        { accessibilityIconTiles, accessibilityIconTilesLen },
        { coverflowIconTiles, coverflowIconTilesLen },
        { themeIconTiles, themeIconTilesLen }
    };
    AddItem(I18n::Get(Str::Accessibility), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_ACCESSIBILITY]);
    AddItem(I18n::Get(Str::Display), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_DISPLAY]);
    AddItem(I18n::Get(Str::Appearance), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_APPEARANCE]);
}

void SettingsBottomSheetView::Activate(int index)
{
    if (index == ITEM_ACCESSIBILITY)
        _viewModel->ShowAccessibility();
    else if (index == ITEM_DISPLAY)
        _viewModel->ShowDisplay();
    else if (index == ITEM_APPEARANCE)
        _viewModel->ShowAppearance();
}

void SettingsBottomSheetView::Close()
{
    _viewModel->Close();
}

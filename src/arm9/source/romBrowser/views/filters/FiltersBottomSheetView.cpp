#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "heartIcon.h"
#include "checkOutlineIcon.h"
#include "gamesIcon.h"
#include "leafIcon.h"
#include "i18n/I18n.h"
#include "FiltersBottomSheetView.h"

FiltersBottomSheetView::FiltersBottomSheetView(SharedPtr<FiltersViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Filter), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _viewModel(std::move(viewModel))
{
    static const Icon kIcons[ITEM_COUNT] =
    {
        { heartIconTiles, heartIconTilesLen },
        { checkOutlineIconTiles, checkOutlineIconTilesLen },
        { gamesIconTiles, gamesIconTilesLen },
        { leafIconTiles, leafIconTilesLen }
    };

    AddItem(I18n::Get(Str::Favorites), "", MenuItemView::Layout::MenuIconRight,
        &kIcons[ITEM_FAVORITES]);
    AddItem(I18n::Get(Str::Completed), "", MenuItemView::Layout::MenuIconRight,
        &kIcons[ITEM_COMPLETED]);
    AddItem(I18n::Get(Str::Played), "", MenuItemView::Layout::MenuIconRight,
        &kIcons[ITEM_PLAYED]);
    AddItem(I18n::Get(Str::New), "", MenuItemView::Layout::MenuIconRight,
        &kIcons[ITEM_NEW]);

    for (int i = 0; i < ITEM_COUNT; i++)
        GetItem(i)->SetIconVisible(false);
}

void FiltersBottomSheetView::Update()
{
    MenuSheetView::Update();

    GetItem(ITEM_FAVORITES)->SetStateText(I18n::Get(
        _viewModel->IsFavoritesFilterEnabled() ? Str::On : Str::Off));
    GetItem(ITEM_COMPLETED)->SetStateText(I18n::Get(
        _viewModel->IsCompletedFilterEnabled() ? Str::On : Str::Off));
    GetItem(ITEM_PLAYED)->SetStateText(I18n::Get(
        _viewModel->IsPlayedFilterEnabled() ? Str::On : Str::Off));
    GetItem(ITEM_NEW)->SetStateText(I18n::Get(
        _viewModel->IsNewFilterEnabled() ? Str::On : Str::Off));
    GetItem(ITEM_FAVORITES)->SetIconVisible(_viewModel->IsFavoritesFilterEnabled());
    GetItem(ITEM_COMPLETED)->SetIconVisible(_viewModel->IsCompletedFilterEnabled());
    GetItem(ITEM_PLAYED)->SetIconVisible(_viewModel->IsPlayedFilterEnabled());
    GetItem(ITEM_NEW)->SetIconVisible(_viewModel->IsNewFilterEnabled());
}

void FiltersBottomSheetView::Activate(int index)
{
    if (index == ITEM_FAVORITES)
        _viewModel->ToggleFavorites();
    else if (index == ITEM_COMPLETED)
        _viewModel->ToggleCompleted();
    else if (index == ITEM_PLAYED)
        _viewModel->TogglePlayed();
    else if (index == ITEM_NEW)
        _viewModel->ToggleNew();
}

void FiltersBottomSheetView::Close()
{
    _viewModel->Close();
}

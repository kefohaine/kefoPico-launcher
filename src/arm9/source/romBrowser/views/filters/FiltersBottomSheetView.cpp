#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "romBrowser/views/SheetUtils.h"
#include "i18n/I18n.h"
#include "FiltersBottomSheetView.h"

FiltersBottomSheetView::FiltersBottomSheetView(SharedPtr<FiltersViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Filter), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _viewModel(std::move(viewModel))
{
    AddItem(I18n::Get(Str::Favorites), "", MenuItemView::Layout::MenuIconRight, nullptr);
    AddItem(I18n::Get(Str::Completed), "", MenuItemView::Layout::MenuIconRight, nullptr);
    AddItem(I18n::Get(Str::New), "", MenuItemView::Layout::MenuIconRight, nullptr);
}

void FiltersBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _checkbox.Upload(*objVramManager);
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _checkbox.Apply(*GetItem(i), false);
    }
}

void FiltersBottomSheetView::Update()
{
    MenuSheetView::Update();

    const bool enabled[ITEM_COUNT] =
    {
        _viewModel->IsFavoritesFilterEnabled(),
        _viewModel->IsCompletedFilterEnabled(),
        _viewModel->IsNewFilterEnabled()
    };
    GetItem(ITEM_FAVORITES)->SetStateText(I18n::Get(enabled[ITEM_FAVORITES] ? Str::On : Str::Off));
    GetItem(ITEM_COMPLETED)->SetStateText(I18n::Get(enabled[ITEM_COMPLETED] ? Str::On : Str::Off));
    GetItem(ITEM_NEW)->SetStateText(I18n::Get(enabled[ITEM_NEW] ? Str::On : Str::Off));
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _checkbox.Apply(*GetItem(i), enabled[i]);
    }
}

void FiltersBottomSheetView::Activate(int index)
{
    if (index == ITEM_FAVORITES)
        _viewModel->ToggleFavorites();
    else if (index == ITEM_COMPLETED)
        _viewModel->ToggleCompleted();
    else if (index == ITEM_NEW)
        _viewModel->ToggleNew();
}

void FiltersBottomSheetView::Close()
{
    _viewModel->Close();
}

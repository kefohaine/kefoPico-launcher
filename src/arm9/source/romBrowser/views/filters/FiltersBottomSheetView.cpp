#include "common.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "cheatSelector.h"
#include "heartIcon.h"
#include "checkOutlineIcon.h"
#include "gamesIcon.h"
#include "i18n/I18n.h"
#include "FiltersBottomSheetView.h"

#define TITLE_X             sheet::TitleX
#define TITLE_Y             sheet::Padding

#define ITEMS_X             sheet::Border
#define ITEM_WIDTH          sheet::ContentWidth
#define ROWS_Y              sheet::Below(TITLE_Y, sheet::TitleHeight)
#define ROW_SPACING         sheet::MenuRowHeight

FiltersBottomSheetView::FiltersBottomSheetView(SharedPtr<FiltersViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
{
    _titleLabel = Label2DView::CreateShared(sheet::TitleWidth, sheet::TitleHeight, 25,
        fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetText(I18n::Get(Str::Filter));
    AddChildTail(_titleLabel.GetPointer());

    const char* names[ITEM_COUNT] =
    {
        I18n::Get(Str::Favorites), I18n::Get(Str::Completed), I18n::Get(Str::Unplayed)
    };
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _items[i] = MenuItemView::CreateShared(this, i, ITEM_WIDTH, names[i],
            "", materialColorScheme->primary, materialColorScheme, fontRepository,
            MenuItemView::Layout::MenuIconRight);
        AddChildTail(_items[i].GetPointer());
    }
}

void FiltersBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    static const unsigned int* const kTiles[ITEM_COUNT] =
        { heartIconTiles, checkOutlineIconTiles, gamesIconTiles };
    static const u32 kTilesLength[ITEM_COUNT] =
        { heartIconTilesLen, checkOutlineIconTilesLen, gamesIconTilesLen };
    u32 selectorVramOffset = LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _items[i]->SetIconVramOffset(LoadSprite(*objVramManager, kTiles[i], kTilesLength[i]));
        _items[i]->SetSelectorVramOffset(selectorVramOffset);
    }
}

u32 FiltersBottomSheetView::LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const
{
    u32 vramOffset = vramManager.Alloc(tilesLength);
    dma_ntrCopy32(3, tiles, vramManager.GetVramAddress(vramOffset), tilesLength);
    return vramOffset;
}

void FiltersBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetPosition(ITEMS_X, y + ROWS_Y + i * ROW_SPACING);

    _items[ITEM_FAVORITES]->SetStateText(I18n::Get(_viewModel->IsFavoritesFilterEnabled() ? Str::On : Str::Off));
    _items[ITEM_COMPLETED]->SetStateText(I18n::Get(_viewModel->IsCompletedFilterEnabled() ? Str::On : Str::Off));
    _items[ITEM_UNPLAYED]->SetStateText(I18n::Get(_viewModel->IsUnplayedFilterEnabled() ? Str::On : Str::Off));
    _items[ITEM_FAVORITES]->SetIconVisible(_viewModel->IsFavoritesFilterEnabled());
    _items[ITEM_COMPLETED]->SetIconVisible(_viewModel->IsCompletedFilterEnabled());
    _items[ITEM_UNPLAYED]->SetIconVisible(_viewModel->IsUnplayedFilterEnabled());

    BottomSheetView::Update();
}

void FiltersBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        _titleLabel->SetBackgroundColor(_materialColorScheme->GetColor(md::sys::color::surfaceContainerLow));
        _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
        BottomSheetView::Draw(graphicsContext);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool FiltersBottomSheetView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        _viewModel->Close();
        return true;
    }
    return false;
}

SharedPtr<View> FiltersBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    int idx = -1;
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        if (currentFocus.GetPointer() == _items[i].GetPointer())
            idx = i;
    }
    if (idx < 0)
        return nullptr;

    if (direction == FocusMoveDirection::Down && idx + 1 < ITEM_COUNT)
        return _items[idx + 1];
    if (direction == FocusMoveDirection::Up && idx > 0)
        return _items[idx - 1];
    return nullptr;
}

void FiltersBottomSheetView::Activate(int index)
{
    switch (index)
    {
        case ITEM_FAVORITES:
            _viewModel->ToggleFavorites();
            break;
        case ITEM_COMPLETED:
            _viewModel->ToggleCompleted();
            break;
        case ITEM_UNPLAYED:
            _viewModel->ToggleUnplayed();
            break;
    }
}

void FiltersBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_items[ITEM_FAVORITES]);
}

void FiltersBottomSheetView::Close()
{
    _viewModel->Close();
}

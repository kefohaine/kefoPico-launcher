#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "cheatSelector.h"
#include "heartIcon.h"
#include "checkIcon.h"
#include "recentIcon.h"
#include "plusIcon.h"
#include "../MarkerColors.h"
#include "FiltersBottomSheetView.h"

#define TITLE_X             20
#define TITLE_Y             16

// One column over the 224 px the sheets use. Rows sit 24 apart so the 24 px
// items touch, four of them ending at screen y 168.
#define ITEMS_X             16
#define ITEM_WIDTH          224
#define ROWS_Y              40
#define ROW_SPACING         24

namespace
{
    struct FilterEntry
    {
        const char* name;
        int row;
    };
}

// In the order of FiltersBottomSheetView::Item.
static constexpr FilterEntry kEntries[] =
{
    { "Favorites", 0 },
    { "Completed", 1 },
    { "Played", 2 },
    { "New save", 3 }
};

static const char* GetCompletedFilterName(CompletedFilter filter)
{
    return filter == CompletedFilter::Hidden ? "Hidden"
        : filter == CompletedFilter::Only ? "Only" : "All";
}

static const char* GetPlayedFilterName(PlayedFilter filter)
{
    return filter == PlayedFilter::Hidden ? "Hidden"
        : filter == PlayedFilter::Only ? "Only" : "All";
}

FiltersBottomSheetView::FiltersBottomSheetView(SharedPtr<FiltersViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
{
    _titleLabel = Label2DView::CreateShared(128, 16, 25, fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetText("Filters");
    AddChildTail(_titleLabel.GetPointer());

    static_assert(std::size(kEntries) == ITEM_COUNT, "one entry per item");
    _isDsGame = _viewModel->IsDsGame();
    u32 newSaveSlot = _viewModel->GetNewSaveSlot();
    char newSaveText[8];
    mini_snprintf(newSaveText, sizeof(newSaveText), "Save %u", newSaveSlot);

    for (int i = 0; i < ITEM_COUNT; i++)
    {
        const char* stateText = nullptr;
        auto layout = MenuItemView::Layout::Menu;
        if (i == ITEM_FAVORITES)
            stateText = "All";
        else if (i == ITEM_COMPLETED)
        {
            stateText = "All";
            layout = MenuItemView::Layout::MenuShortState;
        }
        else if (i == ITEM_PLAYED)
        {
            stateText = "All";
            layout = MenuItemView::Layout::MenuShortState;
        }
        else if (i == ITEM_NEW_SAVE && newSaveSlot != 0)
            stateText = newSaveText;

        const Rgb<8, 8, 8>& activeColor = i == ITEM_FAVORITES ? kFavoriteRed
            : i == ITEM_COMPLETED ? kCompletedGreen : materialColorScheme->primary;
        _items[i] = MenuItemView::CreateShared(this, i, ITEM_WIDTH, kEntries[i].name,
            stateText, activeColor, materialColorScheme, fontRepository, layout);
        if (IsShown(i))
            AddChildTail(_items[i].GetPointer());
    }
    _items[ITEM_NEW_SAVE]->SetEnabled(newSaveSlot != 0);
}

void FiltersBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    static const unsigned int* const kTiles[ITEM_COUNT] =
        { heartIconTiles, checkIconTiles, recentIconTiles, plusIconTiles };
    static const u32 kTilesLength[ITEM_COUNT] =
        { heartIconTilesLen, checkIconTilesLen, recentIconTilesLen, plusIconTilesLen };
    u32 selectorVramOffset = LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        if (!IsShown(i))
            continue;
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

bool FiltersBottomSheetView::IsShown(int index) const
{
    return index != ITEM_NEW_SAVE || _isDsGame;
}

int FiltersBottomSheetView::FindEntry(int row) const
{
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        if (IsShown(i) && kEntries[i].row == row)
            return i;
    }
    return -1;
}

void FiltersBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        if (!IsShown(i))
            continue;
        _items[i]->SetPosition(ITEMS_X, y + ROWS_Y + kEntries[i].row * ROW_SPACING);
    }

    _items[ITEM_FAVORITES]->SetStateText(_viewModel->IsFavoritesFilterEnabled() ? "Only" : "All");
    _items[ITEM_FAVORITES]->SetActive(_viewModel->IsFavoritesFilterEnabled());
    _items[ITEM_COMPLETED]->SetStateText(GetCompletedFilterName(_viewModel->GetCompletedFilter()));
    _items[ITEM_COMPLETED]->SetActive(_viewModel->GetCompletedFilter() != CompletedFilter::All);
    _items[ITEM_PLAYED]->SetStateText(GetPlayedFilterName(_viewModel->GetPlayedFilter()));
    _items[ITEM_PLAYED]->SetActive(_viewModel->GetPlayedFilter() != PlayedFilter::All);
    _items[ITEM_NEW_SAVE]->SetEnabled(_viewModel->GetNewSaveSlot() != 0);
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
        if (IsShown(i) && currentFocus.GetPointer() == _items[i].GetPointer())
            idx = i;
    }
    if (idx < 0)
        return nullptr;

    int row = kEntries[idx].row;
    int target;
    if (direction == FocusMoveDirection::Down)
        target = FindEntry(row + 1);
    else if (direction == FocusMoveDirection::Up)
        target = FindEntry(row - 1);
    else
        return nullptr;
    return target >= 0 ? _items[target] : nullptr;
}

void FiltersBottomSheetView::Activate(int index)
{
    switch (index)
    {
        case ITEM_FAVORITES:
            _viewModel->ToggleFavoritesFilter();
            break;
        case ITEM_COMPLETED:
            _viewModel->PickNextCompletedFilter();
            break;
        case ITEM_PLAYED:
            _viewModel->PickNextPlayedFilter();
            break;
        case ITEM_NEW_SAVE:
            // faded and inert without a free save: the view model checks
            _viewModel->StartNewSave();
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

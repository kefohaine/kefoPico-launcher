#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/OamBuilder.h"
#include "gui/palette/GradientPalette.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "../MarkerColors.h"
#include "folderIcon.h"
#include "controllerIcon.h"
#include "smallHeartIconFilled.h"
#include "checkIcon.h"
#include "picturesIcon.h"
#include "cheatSelector.h"
#include "starMarker.h"
#include "libraryOutlineH.h"
#include "libraryOutlineV.h"
#include "i18n/I18n.h"
#include "LibraryBottomSheetView.h"

// Everything is placed from the sheet's top edge, which rests at y 32 once the
// sheet is open.
#define TITLE_X             sheet::TitleX
#define TITLE_Y             sheet::Padding
#define TITLE_WIDTH         sheet::TitleWidth

#define TILES_X             sheet::TitleX
#define TILE_WIDTH          54
#define TILE_Y              sheet::Below(TITLE_Y, sheet::TitleHeight)
#define TILE_ICON_DX        7
#define TILE_NUMBER_DX      27
#define TILE_NUMBER_DY      1
#define TILE_NUMBER_WIDTH   32
#define CAPTION_Y           (TILE_Y + 18)

#define ITEMS_X             sheet::Border
#define ITEM_WIDTH          sheet::ContentWidth
#define ITEMS_Y             sheet::Below(CAPTION_Y, sheet::RowHeight)
#define ITEM_SPACING        sheet::MenuRowHeight

#define ICON_SIZE           sheet::IconSize

LibraryBottomSheetView::LibraryBottomSheetView(SharedPtr<LibraryViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
    , _fontRepository(fontRepository)
{
    _titleLabel = AddLabel(fontRepository, FontType::Medium11, TITLE_WIDTH, 25, I18n::Get(Str::Library));

    static const char* const kCaptions[TILE_COUNT] =
    {
        I18n::Get(Str::Total),
        I18n::Get(Str::PlayedCaption),
        I18n::Get(Str::FavoritesCaption),
        I18n::Get(Str::CompletedCaption)
    };
    for (u32 i = 0; i < TILE_COUNT; i++)
    {
        _tileNumbers[i] = AddLabel(fontRepository, FontType::Medium11, TILE_NUMBER_WIDTH, 10, "0");
        _tileCaptions[i] = AddLabel(fontRepository, FontType::Medium7_5, TILE_WIDTH, 15, kCaptions[i],
            Alignment::Center);
    }

    _mostPlayedButton = MostPlayedButtonView::CreateShared(materialColorScheme, fontRepository);
    _mostPlayedButton->SetAction([] (void* arg)
    {
        ((LibraryBottomSheetView*)arg)->_viewModel->LaunchMostPlayed();
    }, this);
    AddChildTail(_mostPlayedButton.GetPointer());

    static const char* const kItemNames[ITEM_COUNT] =
        { I18n::Get(Str::Saves), I18n::Get(Str::Screenshots) };
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _items[i] = MenuItemView::CreateShared(this, i, ITEM_WIDTH, kItemNames[i], nullptr,
            materialColorScheme->primary, materialColorScheme, fontRepository);
        AddChildTail(_items[i].GetPointer());
    }
}

SharedPtr<Label2DView> LibraryBottomSheetView::AddLabel(const IFontRepository* fontRepository,
    FontType fontType, u32 width, u32 maxChars, const char* text, Alignment alignment)
{
    auto label = Label2DView::CreateShared(width, 16, maxChars, fontRepository->GetFont(fontType));
    label->SetHorizontalAlignment(alignment);
    label->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    label->SetText(text);
    AddChildTail(label.GetPointer());
    return label;
}

void LibraryBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;

    static const unsigned int* const kTiles[TILE_COUNT] =
        { folderIconTiles, controllerIconTiles, smallHeartIconFilledTiles, checkIconTiles };
    static const u32 kTilesLength[TILE_COUNT] =
        { folderIconTilesLen, controllerIconTilesLen, smallHeartIconFilledTilesLen, checkIconTilesLen };
    for (u32 i = 0; i < TILE_COUNT; i++)
        _tileIconVramOffsets[i] = LoadSprite(*objVramManager, kTiles[i], kTilesLength[i]);

    static const unsigned int* const kItemTiles[ITEM_COUNT] =
        { folderIconTiles, picturesIconTiles };
    static const u32 kItemTilesLength[ITEM_COUNT] =
        { folderIconTilesLen, picturesIconTilesLen };
    u32 selectorVramOffset = LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _items[i]->SetIconVramOffset(LoadSprite(*objVramManager, kItemTiles[i], kItemTilesLength[i]));
        _items[i]->SetSelectorVramOffset(selectorVramOffset);
    }

    MostPlayedButtonView::VramOffsets buttonOffsets;
    buttonOffsets.selectorVramOffset = selectorVramOffset;
    buttonOffsets.starVramOffset = LoadSprite(*objVramManager, starMarkerTiles, starMarkerTilesLen);
    buttonOffsets.outlineHVramOffset = LoadSprite(*objVramManager,
        libraryOutlineHTiles, libraryOutlineHTilesLen);
    buttonOffsets.outlineVVramOffset = LoadSprite(*objVramManager,
        libraryOutlineVTiles, libraryOutlineVTilesLen);
    _mostPlayedButton->SetVramOffsets(buttonOffsets);
}

u32 LibraryBottomSheetView::LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const
{
    u32 vramOffset = vramManager.Alloc(tilesLength);
    dma_ntrCopy32(3, tiles, vramManager.GetVramAddress(vramOffset), tilesLength);
    return vramOffset;
}

void LibraryBottomSheetView::UpdateTileNumbers()
{
    char text[16];
    const u32 figures[TILE_COUNT] =
    {
        _viewModel->GetGameCount(),
        _viewModel->GetPlayedCount(),
        _viewModel->GetFavoriteCount(),
        _viewModel->GetCompletedCount()
    };
    for (u32 i = 0; i < TILE_COUNT; i++)
    {
        mini_snprintf(text, sizeof(text), "%u", figures[i]);
        _tileNumbers[i]->SetText(text);
    }
}

void LibraryBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    for (u32 i = 0; i < TILE_COUNT; i++)
    {
        int tileX = TILES_X + (int)i * TILE_WIDTH;
        _tileNumbers[i]->SetPosition(tileX + TILE_NUMBER_DX, y + TILE_Y + TILE_NUMBER_DY);
        _tileCaptions[i]->SetPosition(tileX, y + CAPTION_Y);
    }
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetPosition(ITEMS_X, y + ITEMS_Y + (i + 1) * ITEM_SPACING);
    _mostPlayedButton->SetPosition(ITEMS_X, y + ITEMS_Y);

    if (_viewModel->Poll())
        UpdateTileNumbers();
    _mostPlayedButton->SetGame(_viewModel->GetMostPlayed());

    BottomSheetView::Update();
}

void LibraryBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        const auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
        const Rgb<8, 8, 8>& bright = _materialColorScheme->onSurface;
        const Rgb<8, 8, 8>& body = _materialColorScheme->onSurfaceVariant;
        const Rgb<8, 8, 8>& faint = _materialColorScheme->outline;

        _titleLabel->SetBackgroundColor(backColor);
        _titleLabel->SetForegroundColor(bright);
        const Rgb<8, 8, 8> tints[TILE_COUNT] =
            { body, _materialColorScheme->primary, kFavoriteRed, kCompletedGreen };
        for (u32 i = 0; i < TILE_COUNT; i++)
        {
            _tileNumbers[i]->SetBackgroundColor(backColor);
            _tileNumbers[i]->SetForegroundColor(bright);
            _tileCaptions[i]->SetBackgroundColor(backColor);
            _tileCaptions[i]->SetForegroundColor(faint);
            DrawIcon(graphicsContext, TILES_X + (int)i * TILE_WIDTH + TILE_ICON_DX, _position.y + TILE_Y,
                _tileIconVramOffsets[i], backColor, tints[i]);
        }

        BottomSheetView::Draw(graphicsContext);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

void LibraryBottomSheetView::DrawIcon(GraphicsContext& graphicsContext, int x, int y, u32 vramOffset,
    const Rgb<8, 8, 8>& backColor, const Rgb<8, 8, 8>& tint) const
{
    if (!graphicsContext.IsVisible(Rectangle(x, y, ICON_SIZE, ICON_SIZE)))
        return;
    u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
        GradientPalette(backColor, tint), y, y + ICON_SIZE);
    auto oams = graphicsContext.GetOamManager().AllocOams(1);
    OamBuilder::OamWithSize<ICON_SIZE, ICON_SIZE>(x, y, vramOffset >> 7)
        .WithPalette16(paletteRow)
        .WithPriority(graphicsContext.GetPriority())
        .Build(oams[0]);
}

bool LibraryBottomSheetView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        _viewModel->Close();
        return true;
    }
    return false;
}

SharedPtr<View> LibraryBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    if (currentFocus.GetPointer() == _mostPlayedButton.GetPointer())
    {
        if (direction == FocusMoveDirection::Down)
            return _items[0];
        return nullptr;
    }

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
    if (direction == FocusMoveDirection::Up)
        return idx == 0 ? SharedPtr<View>(_mostPlayedButton) : SharedPtr<View>(_items[idx - 1]);
    return nullptr;
}

void LibraryBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_mostPlayedButton);
}

void LibraryBottomSheetView::Activate(int index)
{
    switch (index)
    {
        case ITEM_SAVES:
            _viewModel->ShowSaves();
            break;
        case ITEM_SCREENSHOTS:
            _viewModel->ShowScreenshots();
            break;
    }
}

void LibraryBottomSheetView::Close()
{
    _viewModel->Close();
}

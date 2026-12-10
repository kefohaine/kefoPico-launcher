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
#include "cheatSelector.h"
#include "starMarker.h"
#include "libraryOutlineH.h"
#include "libraryOutlineV.h"
#include "i18n/I18n.h"
#include "romBrowser/views/SheetUtils.h"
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
    _titleLabel = sheet::AddLabel(*this, fontRepository, FontType::Medium11,
        TITLE_WIDTH, 25, I18n::Get(Str::Library), Alignment::Start);

    static const char* const kCaptions[TILE_COUNT] =
    {
        I18n::Get(Str::Total),
        I18n::Get(Str::PlayedCaption),
        I18n::Get(Str::FavoritesCaption),
        I18n::Get(Str::CompletedCaption)
    };
    for (u32 i = 0; i < TILE_COUNT; i++)
    {
        _tileNumbers[i] = sheet::AddLabel(*this, fontRepository, FontType::Medium11,
            TILE_NUMBER_WIDTH, 10, "0", Alignment::Start);
        _tileCaptions[i] = sheet::AddLabel(*this, fontRepository, FontType::Medium7_5,
            TILE_WIDTH, 15, kCaptions[i], Alignment::Center);
    }

    _mostPlayedButton = MostPlayedButtonView::CreateShared(materialColorScheme, fontRepository);
    _mostPlayedButton->SetAction([] (void* arg)
    {
        ((LibraryBottomSheetView*)arg)->_viewModel->LaunchMostPlayed();
    }, this);
    AddChildTail(_mostPlayedButton.GetPointer());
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
        _tileIconVramOffsets[i] = sheet::LoadSprite(*objVramManager, kTiles[i], kTilesLength[i]);

    u32 selectorVramOffset = sheet::LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);

    MostPlayedButtonView::VramOffsets buttonOffsets;
    buttonOffsets.selectorVramOffset = selectorVramOffset;
    buttonOffsets.starVramOffset = sheet::LoadSprite(*objVramManager, starMarkerTiles, starMarkerTilesLen);
    buttonOffsets.outlineHVramOffset = sheet::LoadSprite(*objVramManager,
        libraryOutlineHTiles, libraryOutlineHTilesLen);
    buttonOffsets.outlineVVramOffset = sheet::LoadSprite(*objVramManager,
        libraryOutlineVTiles, libraryOutlineVTilesLen);
    _mostPlayedButton->SetVramOffsets(buttonOffsets);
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

SharedPtr<View> LibraryBottomSheetView::MoveFocus(const SharedPtr<View>&, FocusMoveDirection, View*)
{
    // The most played game is the only focusable row left in this sheet.
    return nullptr;
}

void LibraryBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_mostPlayedButton);
}

void LibraryBottomSheetView::Close()
{
    _viewModel->Close();
}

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
#include "../MarkerColors.h"
#include "folderIcon.h"
#include "gamesIcon.h"
#include "smallHeartIconFilled.h"
#include "checkIcon.h"
#include "gamesIcon.h"
#include "picturesIcon.h"
#include "cheatSelector.h"
#include "LibraryBottomSheetView.h"

// Everything is placed from the sheet's top edge, which rests at y 32 once the
// sheet is open.
#define TITLE_X             20
#define TITLE_Y             16
#define TITLE_WIDTH         128

#define TILES_X             20
#define TILE_WIDTH          54
#define TILE_Y              34
#define TILE_ICON_DX        7
#define TILE_NUMBER_DX      27
#define TILE_NUMBER_DY      1
#define TILE_NUMBER_WIDTH   32
#define CAPTION_Y           52

#define LIST_X              16
#define LIST_Y              68
#define LIST_WIDTH          224
#define LIST_HEIGHT         112

#define MESSAGE_X           20
#define MESSAGE_Y           (LIST_Y + 8)
#define MESSAGE_WIDTH       200

#define ICON_SIZE           16

LibraryBottomSheetView::LibraryBottomSheetView(SharedPtr<LibraryViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
    FocusManager* focusManager)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
    , _fontRepository(fontRepository)
    , _focusManager(focusManager)
{
    _titleLabel = AddLabel(fontRepository, FontType::Medium11, TITLE_WIDTH, 25, "Library");
    _screenshotButton = IconButton2DView::CreateShared(IconButtonView::Type::Standard,
        IconButtonView::State::NoToggle, md::sys::color::inverseOnSurface, materialColorScheme);
    _screenshotButton->SetAction([] (IconButtonView*, void* arg)
    {
        ((LibraryBottomSheetView*)arg)->_viewModel->ShowScreenshots();
    }, this);
    AddChildTail(_screenshotButton.GetPointer());

    static const char* const kCaptions[TILE_COUNT] = { "in storage", "played", "favorites", "completed" };
    for (u32 i = 0; i < TILE_COUNT; i++)
    {
        _tileNumbers[i] = AddLabel(fontRepository, FontType::Medium11, TILE_NUMBER_WIDTH, 10, "0");
        _tileCaptions[i] = AddLabel(fontRepository, FontType::Medium7_5, TILE_WIDTH, 15, kCaptions[i],
            Alignment::Center);
    }

    _scanningLabel = AddLabel(fontRepository, FontType::Regular10, MESSAGE_WIDTH, 32,
        "Scanning the SD card...");
    _emptyLabel = AddLabel(fontRepository, FontType::Regular10, MESSAGE_WIDTH, 32, "");

    _recycler = RecyclerView::CreateShared(LIST_X, LIST_Y, LIST_WIDTH, LIST_HEIGHT,
        RecyclerView::Mode::VerticalList);
    AddChildTail(_recycler.GetPointer());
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
    _objVramManager = objVramManager;

    static const unsigned int* const kTiles[TILE_COUNT] =
        { folderIconTiles, gamesIconTiles, smallHeartIconFilledTiles, checkIconTiles };
    static const u32 kTilesLength[TILE_COUNT] =
        { folderIconTilesLen, gamesIconTilesLen, smallHeartIconFilledTilesLen, checkIconTilesLen };
    for (u32 i = 0; i < TILE_COUNT; i++)
        _tileIconVramOffsets[i] = LoadSprite(*objVramManager, kTiles[i], kTilesLength[i]);

    _listOffsets.selectorVramOffset = LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);
    _listOffsets.favoriteVramOffset = LoadSprite(*objVramManager, smallHeartIconFilledTiles, smallHeartIconFilledTilesLen);
    _listOffsets.completedVramOffset = LoadSprite(*objVramManager, checkIconTiles, checkIconTilesLen);
    _listOffsets.playedVramOffset = LoadSprite(*objVramManager, gamesIconTiles, gamesIconTilesLen);
    _screenshotButton->SetGraphics(IconButton2DView::UploadGraphics(*objVramManager));
    _screenshotButton->SetIconVramOffset(LoadSprite(*objVramManager, picturesIconTiles, picturesIconTilesLen));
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
    _screenshotButton->SetPosition(216, y + 8);
    for (u32 i = 0; i < TILE_COUNT; i++)
    {
        int tileX = TILES_X + (int)i * TILE_WIDTH;
        _tileNumbers[i]->SetPosition(tileX + TILE_NUMBER_DX, y + TILE_Y + TILE_NUMBER_DY);
        _tileCaptions[i]->SetPosition(tileX, y + CAPTION_Y);
    }
    _scanningLabel->SetPosition(MESSAGE_X, y + MESSAGE_Y);
    _emptyLabel->SetPosition(MESSAGE_X, y + MESSAGE_Y);
    if (_recycler)
        _recycler->SetPosition(LIST_X, y + LIST_Y);

    if (_viewModel->Poll())
    {
        UpdateTileNumbers();
        _scanningLabel->SetText("");
        if (_viewModel->GetGameCount() == 0)
            _emptyLabel->SetText("No games found.");
    }

    if (!_listBuilt && !_viewModel->IsScanning() && _viewModel->GetGameCount() > 0 && _objVramManager)
    {
        _listBuilt = true;
        _adapter = SharedPtr<LibraryAdapter>::MakeShared(
            _viewModel, _materialColorScheme, _fontRepository, _listOffsets);
        _recycler->SetAdapter(_adapter);
        _recycler->InitVram(VramContext(nullptr, _objVramManager, nullptr, nullptr));
        _recycler->Focus(*_focusManager);
    }

    BottomSheetView::Update();
}

void LibraryBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);

        if (_listBuilt)
        {
            graphicsContext.SetClipArea(_recycler->GetBounds());
            _recycler->Draw(graphicsContext);
            graphicsContext.SetClipArea(GetBounds());

            // mask strip above the list so scrolled-out rows don't bleed into the tiles
            auto maskOam = graphicsContext.GetOamManager().AllocOams(4);
            u32 maskPaletteRow = graphicsContext.GetPaletteManager().AllocRow(
                GradientPalette(backColor, backColor),
                _position.y + LIST_Y - 24, _position.y + LIST_Y);
            for (int i = 0; i < 4; i++)
            {
                int x = LIST_X + (i < 3 ? i * 64 : 2 * 64 + 32);
                OamBuilder::OamWithSize<64, 32>(x, _position.y + LIST_Y - 24, _listOffsets.selectorVramOffset >> 7)
                    .WithPalette16(maskPaletteRow)
                    .WithPriority(graphicsContext.GetPriority())
                    .Build(maskOam[i]);
            }
        }

        const Rgb<8, 8, 8>& bright = _materialColorScheme->onSurface;
        const Rgb<8, 8, 8>& body = _materialColorScheme->onSurfaceVariant;
        const Rgb<8, 8, 8>& faint = _materialColorScheme->outline;
        auto paint = [&](const SharedPtr<Label2DView>& label, const Rgb<8, 8, 8>& color)
        {
            if (!label)
                return;
            label->SetBackgroundColor(backColor);
            label->SetForegroundColor(color);
            label->Draw(graphicsContext);
        };

        paint(_titleLabel, bright);
        const Rgb<8, 8, 8> tints[TILE_COUNT] = { body, _materialColorScheme->primary, kFavoriteRed, kCompletedGreen };
        for (u32 i = 0; i < TILE_COUNT; i++)
        {
            paint(_tileNumbers[i], bright);
            paint(_tileCaptions[i], faint);
            DrawIcon(graphicsContext, TILES_X + (int)i * TILE_WIDTH + TILE_ICON_DX, _position.y + TILE_Y,
                _tileIconVramOffsets[i], backColor, tints[i]);
        }
        if (_viewModel->IsScanning())
            paint(_scanningLabel, body);
        if (!_viewModel->IsScanning() && _viewModel->GetGameCount() == 0)
            paint(_emptyLabel, body);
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

void LibraryBottomSheetView::Focus(FocusManager& focusManager)
{
    if (_listBuilt)
        _recycler->Focus(focusManager);
    else
        focusManager.Focus(_titleLabel->SharedFromThis());
}

void LibraryBottomSheetView::Close()
{
    _viewModel->Close();
}

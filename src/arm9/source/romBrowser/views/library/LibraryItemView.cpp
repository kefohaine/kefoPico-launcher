#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/palette/GradientPalette.h"
#include "gui/GraphicsContext.h"
#include "gui/OamBuilder.h"
#include "../MarkerColors.h"
#include "starMarker.h"
#include "libraryOutlineH.h"
#include "libraryOutlineV.h"
#include "LibraryItemView.h"

#define NAME_X          4
#define NAME_Y          5
#define NAME_WIDTH      140

#define BADGE_Y         4
#define FAVORITE_X      168
#define COMPLETED_X     186
#define PLAYED_X        204
#define PINNED_FAVORITE_X   150
#define PINNED_COMPLETED_X  168
#define PINNED_PLAYED_X     186
#define STAR_X              204
#define BADGE_SIZE      16

LibraryItemView::LibraryItemView(const VramOffsets& vramOffsets,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _nameLabel(Label2DView::CreateShared(NAME_WIDTH, 16, 256, fontRepository->GetFont(FontType::Regular10)))
    , _vramOffsets(vramOffsets)
    , _materialColorScheme(materialColorScheme)
{
    _nameLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    AddChildTail(_nameLabel.GetPointer());
}

void LibraryItemView::Update()
{
    _nameLabel->SetPosition(_position.x + NAME_X, _position.y + NAME_Y);
    _nameLabel->SetEllipsisStyle(IsFocused()
        ? LabelView::EllipsisStyle::Marquee
        : LabelView::EllipsisStyle::Ellipsis);
    ViewContainer::Update();
}

void LibraryItemView::Draw(GraphicsContext& graphicsContext)
{
    if (!graphicsContext.IsVisible(GetBounds()))
        return;

    auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
    if (IsFocused())
    {
        auto selectorFullColor = _materialColorScheme->GetColor(md::sys::color::onSurface);
        backColor = RgbMixer::Lerp(backColor, selectorFullColor, 10, 100);
    }

    _nameLabel->SetBackgroundColor(backColor);
    _nameLabel->SetForegroundColor(_materialColorScheme->onSurface);

    if (IsFocused())
    {
        u32 selectorPaletteRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(backColor, backColor),
            _position.y, _position.y + 24);
        auto selectorOam = graphicsContext.GetOamManager().AllocOams(4);
        OamBuilder::OamWithSize<64, 32>(_position.x, _position.y, _vramOffsets.selectorVramOffset >> 7)
            .WithPalette16(selectorPaletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(selectorOam[0]);
        OamBuilder::OamWithSize<64, 32>(_position.x + 64, _position.y, _vramOffsets.selectorVramOffset >> 7)
            .WithPalette16(selectorPaletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(selectorOam[1]);
        OamBuilder::OamWithSize<64, 32>(_position.x + 2 * 64, _position.y, _vramOffsets.selectorVramOffset >> 7)
            .WithPalette16(selectorPaletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(selectorOam[2]);
        OamBuilder::OamWithSize<64, 32>(_position.x + 2 * 64 + 32, _position.y, _vramOffsets.selectorVramOffset >> 7)
            .WithPalette16(selectorPaletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(selectorOam[3]);
    }

    if (_pinned)
    {
        // Gold frame: two 64px horizontal border strips tiled across the row,
        // plus a vertical cap at each end.
        u32 framePaletteRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(kStarFillColor, kStarFillColor),
            _position.y, _position.y + 24);
        auto frameOams = graphicsContext.GetOamManager().AllocOams(6);
        static const int kHorizontalX[4] = { 0, 64, 128, 160 };
        for (int i = 0; i < 4; i++)
        {
            OamBuilder::OamWithSize<64, 32>(_position.x + kHorizontalX[i], _position.y,
                    _vramOffsets.outlineHVramOffset >> 7)
                .WithPalette16(framePaletteRow)
                .WithPriority(graphicsContext.GetPriority())
                .Build(frameOams[i]);
        }
        OamBuilder::OamWithSize<8, 32>(_position.x, _position.y,
                _vramOffsets.outlineVVramOffset >> 7)
            .WithPalette16(framePaletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(frameOams[4]);
        OamBuilder::OamWithSize<8, 32>(_position.x + 224 - 8, _position.y,
                _vramOffsets.outlineVVramOffset >> 7)
            .WithPalette16(framePaletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .WithHFlip()
            .Build(frameOams[5]);
    }

    ViewContainer::Draw(graphicsContext);

    if (!_game)
        return;

    auto drawBadge = [&] (u32 vramOffset, int x, const Rgb<8, 8, 8>& color)
    {
        if (vramOffset == 0)
            return;
        int badgeY = _position.y + BADGE_Y;
        if (!graphicsContext.IsVisible(Rectangle(_position.x + x, badgeY, BADGE_SIZE, BADGE_SIZE)))
            return;
        u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(backColor, color), badgeY, badgeY + BADGE_SIZE);
        auto oam = graphicsContext.GetOamManager().AllocOams(1);
        OamBuilder::OamWithSize<BADGE_SIZE, BADGE_SIZE>(_position.x + x, badgeY, vramOffset >> 7)
            .WithPalette16(paletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(oam[0]);
    };

    int favoriteX = _pinned ? PINNED_FAVORITE_X : FAVORITE_X;
    int completedX = _pinned ? PINNED_COMPLETED_X : COMPLETED_X;
    int playedX = _pinned ? PINNED_PLAYED_X : PLAYED_X;
    if (_game->favorite)
        drawBadge(_vramOffsets.favoriteVramOffset, favoriteX, kFavoriteRed);
    if (_game->completed)
        drawBadge(_vramOffsets.completedVramOffset, completedX, kCompletedGreen);
    if (_game->played)
        drawBadge(_vramOffsets.playedVramOffset, playedX, _materialColorScheme->primary);

    if (_pinned && _vramOffsets.starVramOffset != 0)
    {
        int badgeY = _position.y + BADGE_Y;
        if (graphicsContext.IsVisible(Rectangle(_position.x + STAR_X, badgeY, BADGE_SIZE, BADGE_SIZE)))
        {
            u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
                GradientPalette(kStarOutlineColor, kStarFillColor), badgeY, badgeY + BADGE_SIZE);
            auto oam = graphicsContext.GetOamManager().AllocOams(1);
            OamBuilder::OamWithSize<BADGE_SIZE, BADGE_SIZE>(_position.x + STAR_X, badgeY,
                    _vramOffsets.starVramOffset >> 7)
                .WithPalette16(paletteRow)
                .WithPriority(graphicsContext.GetPriority())
                .Build(oam[0]);
        }
    }
}

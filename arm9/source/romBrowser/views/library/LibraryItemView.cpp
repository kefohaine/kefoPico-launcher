#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/palette/GradientPalette.h"
#include "gui/GraphicsContext.h"
#include "gui/OamBuilder.h"
#include "../MarkerColors.h"
#include "LibraryItemView.h"

#define NAME_X          4
#define NAME_Y          5
#define NAME_WIDTH      160

#define BADGE_Y         4
#define FAVORITE_X      168
#define COMPLETED_X     186
#define PLAYED_X        204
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

    if (_game->favorite)
        drawBadge(_vramOffsets.favoriteVramOffset, FAVORITE_X, kFavoriteRed);
    if (_game->completed)
        drawBadge(_vramOffsets.completedVramOffset, COMPLETED_X, kCompletedGreen);
    if (_game->played)
        drawBadge(_vramOffsets.playedVramOffset, PLAYED_X, _materialColorScheme->onSurfaceVariant);
}

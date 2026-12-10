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
#define PINNED_NAME_WIDTH   104

#define BADGE_Y         4
#define FAVORITE_X      168
#define COMPLETED_X     186
#define PLAYED_X        204
#define PINNED_FAVORITE_X   110
#define PINNED_COMPLETED_X  128
#define STAR_X              204
#define MOST_PLAYED_X       146
#define MOST_PLAYED_WIDTH    56
#define BADGE_SIZE      16

LibraryItemView::LibraryItemView(const VramOffsets& vramOffsets,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _nameLabel(Label2DView::CreateShared(NAME_WIDTH, 16, 256, fontRepository->GetFont(FontType::Regular10)))
    , _pinnedNameLabel(Label2DView::CreateShared(PINNED_NAME_WIDTH, 16, 256,
        fontRepository->GetFont(FontType::Regular10)))
    , _mostPlayedLabel(Label2DView::CreateShared(MOST_PLAYED_WIDTH, 16, 16,
        fontRepository->GetFont(FontType::Medium7_5)))
    , _vramOffsets(vramOffsets)
    , _materialColorScheme(materialColorScheme)
{
    _nameLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    AddChildTail(_nameLabel.GetPointer());
    _pinnedNameLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    AddChildTail(_pinnedNameLabel.GetPointer());
    _mostPlayedLabel->SetHorizontalAlignment(Alignment::End);
    _mostPlayedLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    AddChildTail(_mostPlayedLabel.GetPointer());
}

void LibraryItemView::UpdateNameText()
{
    const char* title = _game ? _game->title : "";
    _nameLabel->SetText(_pinned ? "" : title);
    _pinnedNameLabel->SetText(_pinned ? title : "");
    _mostPlayedLabel->SetText(_pinned ? "most played" : "");
}

void LibraryItemView::Update()
{
    _nameLabel->SetPosition(_position.x + NAME_X, _position.y + NAME_Y);
    _pinnedNameLabel->SetPosition(_position.x + NAME_X, _position.y + NAME_Y);
    _mostPlayedLabel->SetPosition(_position.x + MOST_PLAYED_X, _position.y + NAME_Y);
    bool focused = IsFocused();
    _nameLabel->SetEllipsisStyle(focused && !_pinned
        ? LabelView::EllipsisStyle::Marquee
        : LabelView::EllipsisStyle::Ellipsis);
    _pinnedNameLabel->SetEllipsisStyle(focused && _pinned
        ? LabelView::EllipsisStyle::Marquee
        : LabelView::EllipsisStyle::Ellipsis);
    ViewContainer::Update();
}

bool LibraryItemView::IsOnBadge(const Point& point, PenBadge badge) const
{
    int x = badge == PenBadge::Favorite
        ? (_pinned ? PINNED_FAVORITE_X : FAVORITE_X)
        : (_pinned ? PINNED_COMPLETED_X : COMPLETED_X);
    int badgeY = _position.y + BADGE_Y;
    int badgeX = _position.x + x;
    return point.x >= badgeX && point.x < badgeX + BADGE_SIZE &&
        point.y >= badgeY && point.y < badgeY + BADGE_SIZE;
}

void LibraryItemView::HandlePenDown(const Point& touchPoint, FocusManager& focusManager)
{
    _penBadge = PenBadge::None;
    if (!_game || !_host || _index < 0)
        return;
    if (IsOnBadge(touchPoint, PenBadge::Favorite))
        _penBadge = PenBadge::Favorite;
    else if (IsOnBadge(touchPoint, PenBadge::Completed))
        _penBadge = PenBadge::Completed;
}

void LibraryItemView::HandlePenMove(const Point& touchPoint, FocusManager& focusManager)
{
    if (_penBadge != PenBadge::None && !IsOnBadge(touchPoint, _penBadge))
        _penBadge = PenBadge::None;
}

void LibraryItemView::HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager)
{
    if (_penBadge != PenBadge::None && _host && IsOnBadge(lastTouchPoint, _penBadge))
    {
        if (_penBadge == PenBadge::Favorite)
            _host->ToggleFavorite(_index);
        else
            _host->ToggleCompleted(_index);
    }
    _penBadge = PenBadge::None;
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
    _pinnedNameLabel->SetBackgroundColor(backColor);
    _pinnedNameLabel->SetForegroundColor(_materialColorScheme->onSurface);
    _mostPlayedLabel->SetBackgroundColor(backColor);
    _mostPlayedLabel->SetForegroundColor(_materialColorScheme->onSurfaceVariant);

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
    if (_game->favorite)
        drawBadge(_vramOffsets.favoriteVramOffset, favoriteX, kFavoriteRed);
    if (_game->completed)
        drawBadge(_vramOffsets.completedVramOffset, completedX, kCompletedGreen);
    // The star already says this game is played, so the pinned row leaves the
    // controller badge out.
    if (_game->played && !_pinned)
        drawBadge(_vramOffsets.playedVramOffset, PLAYED_X, _materialColorScheme->primary);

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

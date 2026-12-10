#include "common.h"
#include "core/mini-printf.h"
#include "core/math/RgbMixer.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/palette/GradientPalette.h"
#include "gui/GraphicsContext.h"
#include "gui/input/InputProvider.h"
#include "gui/OamBuilder.h"
#include "../MarkerColors.h"
#include "starMarker.h"
#include "libraryOutlineH.h"
#include "libraryOutlineV.h"
#include "i18n/I18n.h"
#include "MostPlayedButtonView.h"

#define NAME_X          8
#define NAME_Y          5
#define NAME_WIDTH      140

#define COUNT_X         152
#define COUNT_Y         8
#define COUNT_WIDTH     48

#define STAR_X          204
#define BADGE_Y         4
#define BADGE_SIZE      16

MostPlayedButtonView::MostPlayedButtonView(const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : _nameLabel(Label2DView::CreateShared(NAME_WIDTH, 16, 256, fontRepository->GetFont(FontType::Regular10)))
    , _countLabel(Label2DView::CreateShared(COUNT_WIDTH, 16, 24, fontRepository->GetFont(FontType::Medium7_5)))
    , _materialColorScheme(materialColorScheme)
{
    _nameLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    AddChildTail(_nameLabel.GetPointer());
    _countLabel->SetHorizontalAlignment(Alignment::End);
    _countLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    AddChildTail(_countLabel.GetPointer());
}

void MostPlayedButtonView::SetGame(const LibraryGame* game)
{
    _game = game;
    if (game)
    {
        _nameLabel->SetText(game->title);
        char count[24];
        mini_snprintf(count, sizeof(count), I18n::Get(Str::PlayedTimes), game->launchCount);
        _countLabel->SetText(count);
    }
    else
    {
        _nameLabel->SetText(I18n::Get(Str::NoGamePlayed));
        _countLabel->SetText("");
    }
}

void MostPlayedButtonView::Update()
{
    _nameLabel->SetPosition(_position.x + NAME_X, _position.y + NAME_Y);
    _countLabel->SetPosition(_position.x + COUNT_X, _position.y + COUNT_Y);
    _nameLabel->SetEllipsisStyle(IsFocused()
        ? LabelView::EllipsisStyle::Marquee
        : LabelView::EllipsisStyle::Ellipsis);
    ViewContainer::Update();
}

void MostPlayedButtonView::Draw(GraphicsContext& graphicsContext)
{
    if (!graphicsContext.IsVisible(GetBounds()))
        return;

    auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
    bool hasGame = _game != nullptr;
    if (IsFocused() && hasGame)
    {
        auto selectorFullColor = _materialColorScheme->GetColor(md::sys::color::onSurface);
        backColor = RgbMixer::Lerp(backColor, selectorFullColor, 10, 100);
    }

    _nameLabel->SetBackgroundColor(backColor);
    _nameLabel->SetForegroundColor(hasGame ? _materialColorScheme->onSurface : _materialColorScheme->outline);
    _countLabel->SetBackgroundColor(backColor);
    _countLabel->SetForegroundColor(hasGame
        ? _materialColorScheme->onSurfaceVariant
        : _materialColorScheme->outline);

    if (!hasGame)
    {
        ViewContainer::Draw(graphicsContext);
        return;
    }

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

    if (_vramOffsets.outlineHVramOffset != 0)
    {
        // One pixel of black, then one pixel of gold, both inside the button:
        // drawing the gold line at its bounds and the black line around it.
        u32 blackRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(Rgb<8, 8, 8>(0, 0, 0), Rgb<8, 8, 8>(0, 0, 0)),
            _position.y, _position.y + 24);
        u32 goldRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(kStarFillColor, kStarFillColor),
            _position.y, _position.y + 24);
        auto frameOams = graphicsContext.GetOamManager().AllocOams(20);
        static const int kBlackX[4] = { 0, 64, 128, 160 };
        static const int kGoldX[4] = { 1, 65, 129, 191 };
        int oamIndex = 0;
        for (int i = 0; i < 4; i++)
        {
            OamBuilder::OamWithSize<64, 32>(_position.x + kBlackX[i], _position.y,
                    _vramOffsets.outlineHVramOffset >> 7)
                .WithPalette16(blackRow)
                .WithPriority(graphicsContext.GetPriority())
                .Build(frameOams[oamIndex++]);
        }
        for (int i = 0; i < 4; i++)
        {
            OamBuilder::OamWithSize<64, 32>(_position.x + kBlackX[i], _position.y - 8,
                    _vramOffsets.outlineHVramOffset >> 7)
                .WithPalette16(blackRow).WithPriority(graphicsContext.GetPriority())
                .WithVFlip().Build(frameOams[oamIndex++]);
        }
        OamBuilder::OamWithSize<8, 32>(_position.x, _position.y,
                _vramOffsets.outlineVVramOffset >> 7)
            .WithPalette16(blackRow).WithPriority(graphicsContext.GetPriority())
            .Build(frameOams[oamIndex++]);
        OamBuilder::OamWithSize<8, 32>(_position.x + 216, _position.y,
                _vramOffsets.outlineVVramOffset >> 7)
            .WithPalette16(blackRow).WithPriority(graphicsContext.GetPriority())
            .WithHFlip().Build(frameOams[oamIndex++]);

        // Gold top at +1, gold bottom at +22 (the line is the asset's top row).
        for (int i = 0; i < 4; i++)
        {
            int width = i == 3 ? 32 : 64;
            if (width == 32)
            {
                OamBuilder::OamWithSize<32, 32>(_position.x + kGoldX[i], _position.y + 1,
                        _vramOffsets.outlineHVramOffset >> 7)
                    .WithPalette16(goldRow).WithPriority(graphicsContext.GetPriority())
                    .Build(frameOams[oamIndex++]);
            }
            else
            {
                OamBuilder::OamWithSize<64, 32>(_position.x + kGoldX[i], _position.y + 1,
                        _vramOffsets.outlineHVramOffset >> 7)
                    .WithPalette16(goldRow).WithPriority(graphicsContext.GetPriority())
                    .Build(frameOams[oamIndex++]);
            }
        }
        for (int i = 0; i < 4; i++)
        {
            int width = i == 3 ? 32 : 64;
            if (width == 32)
            {
                OamBuilder::OamWithSize<32, 32>(_position.x + kGoldX[i], _position.y - 9,
                        _vramOffsets.outlineHVramOffset >> 7)
                    .WithPalette16(goldRow).WithPriority(graphicsContext.GetPriority())
                    .WithVFlip().Build(frameOams[oamIndex++]);
            }
            else
            {
                OamBuilder::OamWithSize<64, 32>(_position.x + kGoldX[i], _position.y - 9,
                        _vramOffsets.outlineHVramOffset >> 7)
                    .WithPalette16(goldRow).WithPriority(graphicsContext.GetPriority())
                    .WithVFlip().Build(frameOams[oamIndex++]);
            }
        }
        OamBuilder::OamWithSize<8, 32>(_position.x + 1, _position.y,
                _vramOffsets.outlineVVramOffset >> 7)
            .WithPalette16(goldRow).WithPriority(graphicsContext.GetPriority())
            .Build(frameOams[oamIndex++]);
        OamBuilder::OamWithSize<8, 32>(_position.x + 215, _position.y,
                _vramOffsets.outlineVVramOffset >> 7)
            .WithPalette16(goldRow).WithPriority(graphicsContext.GetPriority())
            .WithHFlip().Build(frameOams[oamIndex++]);
    }

    ViewContainer::Draw(graphicsContext);

    if (_vramOffsets.starVramOffset != 0)
    {
        int badgeY = _position.y + BADGE_Y;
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

void MostPlayedButtonView::Activate() const
{
    if (_game && _action)
        _action(_actionArg);
}

bool MostPlayedButtonView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::A))
    {
        Activate();
        return true;
    }
    return View::HandleInput(inputProvider, focusManager);
}

void MostPlayedButtonView::HandlePenDown(const Point& touchPoint, FocusManager& focusManager)
{
    _penDown = _game && GetBounds().Contains(touchPoint);
}

void MostPlayedButtonView::HandlePenMove(const Point& touchPoint, FocusManager& focusManager)
{
    if (!GetBounds().Contains(touchPoint))
        _penDown = false;
}

void MostPlayedButtonView::HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager)
{
    if (_penDown && _game && GetBounds().Contains(lastTouchPoint))
        Activate();
    _penDown = false;
}

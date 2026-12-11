#include "common.h"
#include <algorithm>
#include "gui/GraphicsContext.h"
#include "gui/OamBuilder.h"
#include "gui/palette/GradientPalette.h"
#include "gui/palette/DirectPalette.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "core/math/RgbMixer.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "MenuItemView.h"

// Inside an item. The state text ("Save 7") takes 34 px and leaves the name
// room to read.
#define ICON_DX             4
#define ICON_DY             4
#define ICON_SIZE           16
#define NAME_DX             26
#define NAME_DY             4
#define STATE_WIDTH         34
#define STATE_DY            7
// "Hidden", the longest short state, takes 27 px and leaves the name 54.
#define SHORT_STATE_WIDTH   28

// In the save picker's entries, which have no icon: "16/11" takes 19 of the 24 px,
// leaving the name 76, about 14 characters.
#define SAVE_PICKER_NAME_DX 8
#define DATE_WIDTH          24

// The list's highlight sprite: 64 px wide, laid end to end.
#define SELECTOR_WIDTH      64

MenuItemView::MenuItemView(IMenuItemHost* sheet, int index, int width, const char* name,
    const char* stateText, const Rgb<8, 8, 8>& activeColor,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository, Layout layout)
    : _sheet(sheet), _index(index), _width(width)
    , _nameX(layout == Layout::SavePicker ? SAVE_PICKER_NAME_DX
        : (layout == Layout::MenuIconRight || layout == Layout::MenuIconRightWide) ? 8 : NAME_DX)
    , _stateWidth(layout == Layout::SavePicker ? DATE_WIDTH
        : layout == Layout::MenuIconRightWide ? 88
        : (layout == Layout::MenuShortState || layout == Layout::MenuIconRight
            || layout == Layout::MenuStateIcon) ? SHORT_STATE_WIDTH : STATE_WIDTH)
    , _iconOnRight(layout == Layout::MenuIconRight || layout == Layout::MenuStateIcon
        || layout == Layout::MenuIconRightWide)
    , _iconBeforeState(layout == Layout::MenuStateIcon)
    , _activeColor(activeColor), _materialColorScheme(materialColorScheme)
{
    int trailing = stateText ? _stateWidth + (_iconOnRight ? ICON_SIZE + 4 : 0) : 0;
    int nameWidth = width - _nameX - 4 - trailing;
    // 24 holds a save's name, which is up to 20 characters
    _nameLabel = Label2DView::CreateShared(nameWidth, 16, 24, fontRepository->GetFont(FontType::Regular10));
    _nameLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    _nameLabel->SetText(name);
    AddChildTail(_nameLabel.GetPointer());
    if (stateText)
    {
        _stateLabel = Label2DView::CreateShared(_stateWidth, 16,
            layout == Layout::MenuIconRightWide ? 24 : 8,
            fontRepository->GetFont(FontType::Medium7_5));
        _stateLabel->SetHorizontalAlignment(Alignment::End);
        _stateLabel->SetText(stateText);
        AddChildTail(_stateLabel.GetPointer());
    }
}

void MenuItemView::Update()
{
    if (!_visible)
        return;
    _nameLabel->SetPosition(_position.x + _nameX, _position.y + NAME_DY);
    if (_stateLabel)
    {
        int stateX = _width - 4 - _stateWidth;
        if (_iconOnRight && !_iconBeforeState)
            stateX -= ICON_SIZE + 4;
        _stateLabel->SetPosition(_position.x + stateX, _position.y + STATE_DY);
    }
    ViewContainer::Update();
}

void MenuItemView::Draw(GraphicsContext& graphicsContext)
{
    if (!_visible)
        return;
    // The sheet slides in from the bottom, and an oam y past the screen wraps.
    if (!graphicsContext.IsVisible(GetBounds()))
        return;

    auto back = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
    if (IsFocused())
    {
        // The list's highlight: a rounded bar a tenth of the way to the text colour.
        back = RgbMixer::Lerp(back, _materialColorScheme->onSurface, 10, 100);
        u32 selectorRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(back, back), _position.y, _position.y + HEIGHT);
        for (int dx = 0; dx < _width; dx += SELECTOR_WIDTH)
        {
            // the last sprite is pulled back to the edge, so the bar ends rounded
            auto oams = graphicsContext.GetOamManager().AllocOams(1);
            OamBuilder::OamWithSize<SELECTOR_WIDTH, 32>(
                    _position.x + std::min(dx, _width - SELECTOR_WIDTH), _position.y, _selectorVramOffset >> 7)
                .WithPalette16(selectorRow)
                .WithPriority(graphicsContext.GetPriority())
                .Build(oams[0]);
        }
    }

    // Faded when it cannot act, its own colour while a filter is on, plain
    // otherwise. Focus also takes the icon to the accent while the entry can
    // act, the same rule the icon buttons follow (see IconButtonView.h), on top
    // of the bar; a disabled entry keeps its faded icon. The name keeps its
    // colour, so an active filter still reads as on while focused.
    Rgb<8, 8, 8> tint = _materialColorScheme->onSurfaceVariant;
    Rgb<8, 8, 8> nameColor = _materialColorScheme->onSurface;
    if (!_enabled)
        tint = nameColor = _materialColorScheme->outline;
    else if (_active)
        tint = nameColor = _activeColor;
    if (_enabled && IsFocused())
        tint = _materialColorScheme->primary;

    _nameLabel->SetBackgroundColor(back);
    _nameLabel->SetForegroundColor(nameColor);
    if (_stateLabel)
    {
        _stateLabel->SetBackgroundColor(back);
        _stateLabel->SetForegroundColor(_enabled
            ? (_active ? _activeColor : _materialColorScheme->onSurfaceVariant)
            : _materialColorScheme->outline);
    }
    ViewContainer::Draw(graphicsContext);

    if (!_hasIcon || !_showIcon)
        return;
    int iconY = _position.y + ICON_DY;
    int iconX;
    if (_iconBeforeState)
        iconX = _position.x + _width - 4 - _stateWidth - 4 - ICON_SIZE;
    else if (_iconOnRight)
        iconX = _position.x + _width - 4 - ICON_SIZE;
    else
        iconX = _position.x + ICON_DX;
    u32 iconRow = _iconPalette
        ? graphicsContext.GetPaletteManager().AllocRow(
            DirectPalette(_iconPalette), iconY, iconY + ICON_SIZE)
        : graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(back, tint), iconY, iconY + ICON_SIZE);
    auto oams = graphicsContext.GetOamManager().AllocOams(1);
    OamBuilder::OamWithSize<ICON_SIZE, ICON_SIZE>(iconX, iconY, _iconVramOffset >> 7)
        .WithPalette16(iconRow)
        .WithPriority(graphicsContext.GetPriority())
        .Build(oams[0]);
}

bool MenuItemView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (!_visible)
        return false;
    if (inputProvider.Triggered(InputKey::A))
    {
        _sheet->Activate(_index);
        return true;
    }
    // B goes up to the sheet
    return View::HandleInput(inputProvider, focusManager);
}

void MenuItemView::HandlePenDown(const Point& touchPoint, FocusManager& focusManager)
{
    _penDown = _visible && GetBounds().Contains(touchPoint);
}

void MenuItemView::HandlePenMove(const Point& touchPoint, FocusManager& focusManager)
{
    if (!GetBounds().Contains(touchPoint))
        _penDown = false;
}

void MenuItemView::HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager)
{
    // One tap runs the entry. A list row takes a first tap to select it, but a
    // sheet is picked from, not browsed; the focus is only so the row lights up
    // for the frames the sheet takes to leave.
    if (_visible && _penDown && GetBounds().Contains(lastTouchPoint))
    {
        focusManager.Focus(SharedFromThis());
        _sheet->Activate(_index);
    }
    _penDown = false;
}

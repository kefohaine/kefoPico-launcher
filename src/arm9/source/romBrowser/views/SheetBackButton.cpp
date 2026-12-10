#include "common.h"
#include <libtwl/dma/dmaNitro.h>
#include "gui/GraphicsContext.h"
#include "gui/IVramManager.h"
#include "gui/OamBuilder.h"
#include "gui/OamManager.h"
#include "gui/PaletteManager.h"
#include "gui/VramContext.h"
#include "gui/palette/GradientPalette.h"
#include "themes/material/MaterialColorScheme.h"
#include "backIcon.h"
#include "SheetBackButton.h"

void SheetBackButton::InitVram(const VramContext& vramContext)
{
    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _vramOffset = objVramManager->Alloc(backIconTilesLen);
    dma_ntrCopy32(3, backIconTiles, objVramManager->GetVramAddress(_vramOffset), backIconTilesLen);
}

void SheetBackButton::Draw(GraphicsContext& graphicsContext)
{
    if (!graphicsContext.IsVisible(GetBounds()))
        return;
    int iconX = _position.x + 4;
    int iconY = _position.y + 4;
    u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
        GradientPalette(_materialColorScheme->GetColor(md::sys::color::surfaceContainerLow),
            _materialColorScheme->onSurfaceVariant),
        iconY, iconY + 16);
    auto oams = graphicsContext.GetOamManager().AllocOams(1);
    OamBuilder::OamWithSize<16, 16>(iconX, iconY, _vramOffset >> 7)
        .WithPalette16(paletteRow)
        .WithPriority(graphicsContext.GetPriority())
        .Build(oams[0]);
}

void SheetBackButton::HandlePenDown(const Point& touchPoint, FocusManager& focusManager)
{
    _penDown = GetBounds().Contains(touchPoint);
}

void SheetBackButton::HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager)
{
    if (_penDown && GetBounds().Contains(lastTouchPoint) && _action)
        _action(_actionArg);
    _penDown = false;
}

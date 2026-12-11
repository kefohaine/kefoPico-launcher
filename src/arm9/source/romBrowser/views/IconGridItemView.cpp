#include "common.h"
#include <libtwl/dma/dmaNitro.h>
#include "gui/IVramManager.h"
#include "gui/GraphicsContext.h"
#include "gui/OamBuilder.h"
#include "gui/OamManager.h"
#include "gui/PaletteManager.h"
#include "gui/palette/GradientPalette.h"
#include "gui/VramContext.h"
#include "gui/input/InputProvider.h"
#include "BadgeUtils.h"
#include "crownIcon.h"
#include "MarkerColors.h"
#include "IconGridItemView.h"

void IconGridItemView::InitVram(const VramContext& vramContext)
{
    const auto objVramManager = vramContext.GetObjVramManager();
    if (objVramManager)
    {
        _iconVramOffset = objVramManager->Alloc(FILE_ICON_VRAM_SIZE);
        _iconVram = objVramManager->GetVramAddress(_iconVramOffset);
        badges::Upload(*objVramManager, _badgeVram);
        _crownVram = objVramManager->Alloc(crownIconTilesLen);
        dma_ntrCopy32(3, crownIconTiles, objVramManager->GetVramAddress(_crownVram), crownIconTilesLen);
    }
}

void IconGridItemView::Update()
{
    _viewModel->DisposeQueueTaskWhenComplete();

    if (_icon)
    {
        _icon->Update();
    }
}

void IconGridItemView::DrawBadges(GraphicsContext& graphicsContext,
    int leftX, int rightX, int y) const
{
    badges::Draw(graphicsContext, _badgeVram,
        _viewModel->IsFavorite(), _viewModel->IsCompleted(),
        _viewModel->IsMostPlayed(), _viewModel->IsNew(), leftX, rightX, y);
}

void IconGridItemView::DrawCrown(GraphicsContext& graphicsContext, int rightX, int bottomY) const
{
    if (!_viewModel->IsMostPlayed())
        return;
    int x = rightX - 16;
    int y = bottomY - 16;
    u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
        GradientPalette(kStarOutlineColor, kStarFillColor), y, y + 16);
    auto oams = graphicsContext.GetOamManager().AllocOams(1);
    OamBuilder::OamWithSize<16, 16>(x, y, _crownVram >> 7)
        .WithPalette16(paletteRow)
        .WithPriority(graphicsContext.GetPriority())
        .Build(oams[0]);
}

bool IconGridItemView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    return _inputHandler.HandleInput(inputProvider, focusManager)
        || View::HandleInput(inputProvider, focusManager);
}

void IconGridItemView::HandlePenDown(const Point& touchPoint, FocusManager& focusManager)
{
    _inputHandler.HandlePenDown(touchPoint, focusManager);
}

void IconGridItemView::HandlePenMove(const Point& touchPoint, FocusManager& focusManager)
{
    _inputHandler.HandlePenMove(touchPoint, focusManager);
}

void IconGridItemView::HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager)
{
    _inputHandler.HandlePenUp(lastTouchPoint, focusManager);
}

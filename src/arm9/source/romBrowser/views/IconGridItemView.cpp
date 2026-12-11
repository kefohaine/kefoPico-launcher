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
        badges::UploadFrame(*objVramManager, _frameVram);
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

void IconGridItemView::DrawFrame(GraphicsContext& graphicsContext,
    int left, int top, int right, int bottom) const
{
    if (_viewModel->IsMostPlayed())
    {
        badges::DrawFrame(graphicsContext, _frameVram[0], _frameVram[1],
            left, top, right, bottom);
    }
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

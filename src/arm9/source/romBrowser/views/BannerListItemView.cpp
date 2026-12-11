#include "common.h"
#include <libtwl/dma/dmaNitro.h>
#include "gui/IVramManager.h"
#include "gui/GraphicsContext.h"
#include "gui/input/InputProvider.h"
#include "gui/VramContext.h"
#include "gui/GraphicsContext.h"
#include "gui/OamBuilder.h"
#include "gui/OamManager.h"
#include "gui/PaletteManager.h"
#include "gui/palette/GradientPalette.h"
#include "BadgeUtils.h"
#include "crownIcon.h"
#include "MarkerColors.h"
#include "BannerListItemView.h"

BannerListItemView::BannerListItemView(std::unique_ptr<IRomBrowserItemViewModel> viewModel,
    SharedPtr<LabelView> firstLine, SharedPtr<LabelView> secondLine, SharedPtr<LabelView> thirdLine)
    : _viewModel(std::move(viewModel))
    , _firstLine(std::move(firstLine))
    , _secondLine(std::move(secondLine))
    , _thirdLine(std::move(thirdLine))
    , _inputHandler(this, _viewModel.get())
{
    AddChildTail(_firstLine.GetPointer());
    AddChildTail(_secondLine.GetPointer());
    AddChildTail(_thirdLine.GetPointer());
}

void BannerListItemView::InitVram(const VramContext& vramContext)
{
    BannerView::InitVram(vramContext);
    const auto objVramManager = vramContext.GetObjVramManager();
    if (objVramManager)
        badges::Upload(*objVramManager, _badgeVram);
        _crownVram = objVramManager->Alloc(crownIconTilesLen);
        dma_ntrCopy32(3, crownIconTiles, objVramManager->GetVramAddress(_crownVram), crownIconTilesLen);
}

void BannerListItemView::DrawBadges(GraphicsContext& graphicsContext,
    int leftX, int rightX, int y) const
{
    badges::Draw(graphicsContext, _badgeVram,
        _viewModel->IsFavorite(), _viewModel->IsCompleted(),
        _viewModel->IsMostPlayed(), _viewModel->IsNew(), leftX, rightX, y);
}

void BannerListItemView::DrawCrown(GraphicsContext& graphicsContext, int rightX, int bottomY) const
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

void BannerListItemView::Update()
{
    _viewModel->DisposeQueueTaskWhenComplete();

    if (IsFocused())
    {
        _firstLine->SetEllipsisStyle(LabelView::EllipsisStyle::Marquee);
        _secondLine->SetEllipsisStyle(LabelView::EllipsisStyle::Marquee);
        _thirdLine->SetEllipsisStyle(LabelView::EllipsisStyle::Marquee);
    }
    else
    {
        _firstLine->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
        _secondLine->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
        _thirdLine->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    }

    ViewContainer::Update();

    if (_icon)
    {
        _icon->Update();
    }
}

bool BannerListItemView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    return _inputHandler.HandleInput(inputProvider, focusManager)
        || View::HandleInput(inputProvider, focusManager);
}

void BannerListItemView::HandlePenDown(const Point& touchPoint, FocusManager& focusManager)
{
    _inputHandler.HandlePenDown(touchPoint, focusManager);
}

void BannerListItemView::HandlePenMove(const Point& touchPoint, FocusManager& focusManager)
{
    _inputHandler.HandlePenMove(touchPoint, focusManager);
}

void BannerListItemView::HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager)
{
    _inputHandler.HandlePenUp(lastTouchPoint, focusManager);
}

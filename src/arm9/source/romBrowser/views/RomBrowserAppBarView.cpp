#include "common.h"
#include "../viewModels/RomBrowserAppBarViewModel.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "backIcon.h"
#include "filtersIcon.h"
#include "aboutIcon.h"
#include "gui/IVramManager.h"
#include "../DisplayMode/RomBrowserDisplayMode.h"
#include "RomBrowserAppBarView.h"

RomBrowserAppBarView::RomBrowserAppBarView(
    RomBrowserAppBarViewModel* viewModel, const RomBrowserDisplayMode& displayMode,
    const IRomBrowserViewFactory* romBrowserViewFactory)
    : _viewModel(viewModel)
{
    _appBarView = displayMode.CreateAppBarView(romBrowserViewFactory, 1, 2);
    AddChildTail(_appBarView.GetPointer());

    _appBarView->SetButtonAction(APP_BAR_BUTTON_BACK, [] (IconButtonView* sender, void* arg)
    {
        ((RomBrowserAppBarViewModel*)arg)->NavigateUp();
    }, _viewModel);
    _appBarView->SetButtonPlaysNavigationCue(APP_BAR_BUTTON_FILTERS, true);
    _appBarView->SetButtonPlaysNavigationCue(APP_BAR_BUTTON_ABOUT, true);
    _appBarView->SetButtonAction(APP_BAR_BUTTON_FILTERS, [] (IconButtonView* sender, void* arg)
    {
        ((RomBrowserAppBarViewModel*)arg)->ShowFilters();
    }, _viewModel);
    _appBarView->SetButtonAction(APP_BAR_BUTTON_ABOUT, [] (IconButtonView* sender, void* arg)
    {
        ((RomBrowserAppBarViewModel*)arg)->ShowAbout();
    }, _viewModel);
}

void RomBrowserAppBarView::InitVram(const VramContext& vramContext)
{
    ViewContainer::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (objVramManager)
    {
        u32 backIconVramOffset = objVramManager->Alloc(backIconTilesLen);
        dma_ntrCopy32(3, backIconTiles, objVramManager->GetVramAddress(backIconVramOffset), backIconTilesLen);
        _appBarView->SetButtonIcon(APP_BAR_BUTTON_BACK, backIconVramOffset);

        u32 filtersIconVramOffset = objVramManager->Alloc(filtersIconTilesLen);
        dma_ntrCopy32(3, filtersIconTiles, objVramManager->GetVramAddress(filtersIconVramOffset), filtersIconTilesLen);
        _appBarView->SetButtonIcon(APP_BAR_BUTTON_FILTERS, filtersIconVramOffset);

        u32 aboutIconVramOffset = objVramManager->Alloc(aboutIconTilesLen);
        dma_ntrCopy32(3, aboutIconTiles, objVramManager->GetVramAddress(aboutIconVramOffset), aboutIconTilesLen);
        _appBarView->SetButtonIcon(APP_BAR_BUTTON_ABOUT, aboutIconVramOffset);
    }
}

void RomBrowserAppBarView::Update()
{
    bool atRoot = _viewModel->IsAtRoot();
    _appBarView->SetButtonVisible(APP_BAR_BUTTON_BACK, !atRoot);
    _appBarView->SetButtonEnabled(APP_BAR_BUTTON_BACK, !atRoot);
    ViewContainer::Update();
}

SharedPtr<View> RomBrowserAppBarView::MoveFocus(const SharedPtr<View>& currentFocus, FocusMoveDirection direction, View* source)
{
    if (!currentFocus)
    {
        return nullptr;
    }
    if (source == _appBarView.GetPointer())
    {
        return View::MoveFocus(currentFocus, direction, source);
    }
    else if (source == GetParent())
    {
        return _appBarView->MoveFocus(currentFocus, direction, this);
    }
    return nullptr;
}

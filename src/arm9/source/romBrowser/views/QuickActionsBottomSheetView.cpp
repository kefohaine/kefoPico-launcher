#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "checkMarker.h"
#include "gameCardIcon.h"
#include "i18n/I18n.h"
#include "QuickActionsBottomSheetView.h"

QuickActionsBottomSheetView::QuickActionsBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::QuickActions), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _romBrowserController(romBrowserController)
{
    static const Icon kAttributesIcon = { checkMarkerTiles, checkMarkerTilesLen };
    static const Icon kSaveIcon = { gameCardIconTiles, gameCardIconTilesLen };
    AddItem(I18n::Get(Str::Save), nullptr, MenuItemView::Layout::Menu, &kSaveIcon);
    AddItem(I18n::Get(Str::Attributes), nullptr, MenuItemView::Layout::Menu, &kAttributesIcon);
    GetItem(ITEM_SAVE_SLOT)->SetPlaysNavigationCue(true);
    GetItem(ITEM_ATTRIBUTES)->SetPlaysNavigationCue(true);
}

void QuickActionsBottomSheetView::Activate(int index)
{
    if (index == ITEM_SAVE_SLOT)
        _romBrowserController->ShowSaveSlot(_romBrowserController->GetTriggerFileInfo());
    else if (index == ITEM_ATTRIBUTES)
        _romBrowserController->ShowAttributes(_romBrowserController->GetTriggerFileInfo());
}

void QuickActionsBottomSheetView::Close()
{
    _romBrowserController->HideGameActions();
}

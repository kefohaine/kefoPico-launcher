#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "starMarker.h"
#include "gameCardIcon.h"
#include "i18n/I18n.h"
#include "QuickActionsBottomSheetView.h"

QuickActionsBottomSheetView::QuickActionsBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::QuickActions), materialColorScheme, fontRepository, []
        {
            // The Save Slot row reads to the far right of the sheet.
            auto geometry = MenuSheetView::DefaultGeometry();
            geometry.itemWidth = 256 - sheet::Border;
            return geometry;
        }())
    , _romBrowserController(romBrowserController)
{
    static const Icon kAttributesIcon = { starMarkerTiles, starMarkerTilesLen };
    static const Icon kSaveSlotIcon = { gameCardIconTiles, gameCardIconTilesLen };
    AddItem(I18n::Get(Str::Attributes), nullptr, MenuItemView::Layout::Menu, &kAttributesIcon);
    AddItem(I18n::Get(Str::SaveSlot), nullptr, MenuItemView::Layout::Menu, &kSaveSlotIcon);
    GetItem(ITEM_ATTRIBUTES)->SetPlaysNavigationCue(true);
    GetItem(ITEM_SAVE_SLOT)->SetPlaysNavigationCue(true);
}

void QuickActionsBottomSheetView::Activate(int index)
{
    if (index == ITEM_ATTRIBUTES)
        _romBrowserController->ShowAttributes(_romBrowserController->GetTriggerFileInfo());
    else if (index == ITEM_SAVE_SLOT)
        _romBrowserController->ShowSaveSlot(_romBrowserController->GetTriggerFileInfo());
}

void QuickActionsBottomSheetView::Close()
{
    _romBrowserController->HideGameActions();
}

#include "common.h"
#include "GameActionsBottomSheetView.h"

GameActionsBottomSheetView::GameActionsBottomSheetView(IRomBrowserController* romBrowserController,
    const char* title, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : MenuSheetView(title, materialColorScheme, fontRepository, DefaultGeometry())
    , _romBrowserController(romBrowserController) { }

void GameActionsBottomSheetView::Close()
{
    _romBrowserController->HideGameActions();
}

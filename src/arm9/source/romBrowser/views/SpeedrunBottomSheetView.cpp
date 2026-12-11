#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "gui/FocusManager.h"
#include "i18n/I18n.h"
#include "SpeedrunBottomSheetView.h"

SpeedrunBottomSheetView::SpeedrunBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Speedrun), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _romBrowserController(romBrowserController)
{
    // The explanation uses ordinary rows, the same widgets every working sheet
    // draws; they are disabled so they never act.
    static const Str kLines[3] =
    {
        Str::SpeedrunLine1, Str::SpeedrunLine2, Str::SpeedrunLine3
    };
    for (int i = 0; i < 3; i++)
    {
        AddItem(I18n::Get(kLines[i]), nullptr, MenuItemView::Layout::MenuIconRight);
        GetItem(i)->SetEnabled(false);
    }
    AddItem(I18n::Get(Str::Yes), nullptr, MenuItemView::Layout::MenuIconRight);
    AddItem(I18n::Get(Str::No), nullptr, MenuItemView::Layout::MenuIconRight);
}

void SpeedrunBottomSheetView::Activate(int index)
{
    if (index == ITEM_NO)
    {
        _romBrowserController->HideSpeedrun();
    }
    else if (index == ITEM_YES)
    {
        _romBrowserController->LaunchSpeedrun(
            _romBrowserController->GetTriggerFileInfo());
    }
}

SharedPtr<View> SpeedrunBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    if (currentFocus.GetPointer() == GetItem(ITEM_YES).GetPointer())
    {
        if (direction == FocusMoveDirection::Down)
            return GetItem(ITEM_NO);
        return nullptr;
    }
    if (currentFocus.GetPointer() == GetItem(ITEM_NO).GetPointer())
    {
        if (direction == FocusMoveDirection::Up)
            return GetItem(ITEM_YES);
        return nullptr;
    }
    return nullptr;
}

void SpeedrunBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(GetItem(ITEM_YES));
}

void SpeedrunBottomSheetView::Close()
{
    _romBrowserController->HideSpeedrun();
}

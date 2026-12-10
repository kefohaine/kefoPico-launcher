#include "common.h"
#include "core/mini-printf.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/gamedata/IGameDataService.h"
#include "i18n/I18n.h"
#include "../IRomBrowserController.h"
#include "SaveSlotsBottomSheetView.h"

SaveSlotsBottomSheetView::SaveSlotsBottomSheetView(IRomBrowserController* controller,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Saves), materialColorScheme, fontRepository,
        Geometry { 8, 28, 16, sheet::ContentWidth })
    , _controller(controller)
{
    char name[32];
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        if (i == 0)
            mini_snprintf(name, sizeof(name), "%s", I18n::Get(Str::MainSave));
        else
            mini_snprintf(name, sizeof(name), I18n::Get(Str::SaveNumber), (u32)i);
        AddItem(name, "", MenuItemView::Layout::Menu);
    }
}

void SaveSlotsBottomSheetView::Update()
{
    MenuSheetView::Update();

    IRomBrowserController::SaveSlotState states[ITEM_COUNT];
    _controller->GetSaveSlotStates(states, ITEM_COUNT);
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        Str state = states[i].active ? Str::Active
            : (states[i].present ? Str::Off : Str::Empty);
        GetItem(i)->SetStateText(I18n::Get(state));
    }
}

void SaveSlotsBottomSheetView::Activate(int index)
{
    if (index >= 0 && index < ITEM_COUNT)
        _controller->EnableSaveSlot((u32)index);
}

void SaveSlotsBottomSheetView::Close()
{
    _controller->HideSaves();
}

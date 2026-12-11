#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The Actions sheet: Attributes and Save Slot.
class QuickActionsBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(QuickActionsBottomSheetView)

public:
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_ATTRIBUTES = 0,
        ITEM_SAVE_SLOT,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;

    QuickActionsBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

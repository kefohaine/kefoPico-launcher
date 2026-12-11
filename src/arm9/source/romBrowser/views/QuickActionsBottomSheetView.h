#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The Actions sheet: Save and Attributes.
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
        ITEM_SAVE = 0,
        ITEM_ATTRIBUTES,
        ITEM_ADVANCED,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;

    QuickActionsBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

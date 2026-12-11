#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The Speedrun confirmation. The text and buttons are visual only:
///        its backend was removed, so Yes/No do nothing.
class SpeedrunBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SpeedrunBottomSheetView)

public:
    void Activate(int index) override;
    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus,
        FocusMoveDirection direction, View* source) override;
    void Focus(FocusManager& focusManager) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_LINE_1 = 0,
        ITEM_LINE_2,
        ITEM_LINE_3,
        ITEM_YES,
        ITEM_NO,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;

    SpeedrunBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

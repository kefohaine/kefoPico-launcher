#pragma once
#include <array>
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The Speedrun confirmation: a short explanation paragraph and Yes/No
///        rows. Yes starts the selected game on the speedrun save, No closes.
class SpeedrunBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SpeedrunBottomSheetView)

public:
    void Update() override;
    void Activate(int index) override;
    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus,
        FocusMoveDirection direction, View* source) override;
    void Focus(FocusManager& focusManager) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_YES = 0,
        ITEM_NO,
        ITEM_COUNT
    };

    static constexpr int kLineCount = 3;

    IRomBrowserController* _romBrowserController;
    std::array<SharedPtr<Label2DView>, kLineCount> _lines;

    SpeedrunBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

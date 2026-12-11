#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "SheetUtils.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief Chooses the save slot for the next launch: Default (persistent) or
///        Temporary (/_pico/temporary.sav, deleted at boot).
class SaveBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SaveBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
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
        ITEM_MAIN = 0,
        ITEM_TEMPORARY,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;
    bool _temporary;
    const char* _lastDescription = nullptr;
    SharedPtr<Label2DView> _descriptionLabel;
    SharedPtr<Label2DView> _hintLabel;
    sheet::CheckboxSprites _checkbox;

    SaveBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

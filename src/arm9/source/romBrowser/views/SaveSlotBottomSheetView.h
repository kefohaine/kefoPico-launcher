#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief Chooses the save slot for the next launch: Main (persistent) or
///        Temporary (/_pico/temporary.sav, deleted at boot).
class SaveSlotBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SaveSlotBottomSheetView)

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
    u32 _checkedIconVram = 0;
    u32 _uncheckedIconVram = 0;

    SaveSlotBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

#pragma once
#include "core/SharedPtr.h"
#include "gui/Alignment.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"

class IRomBrowserController;
class MaterialColorScheme;
class IFontRepository;

/// @brief The controls list opened from the About sheet: button and action
///        rows, scrolled with up/down and a range label.
class KeybindsBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(KeybindsBottomSheetView)

public:
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus,
        FocusMoveDirection direction, View* source) override;
    void Focus(FocusManager& focusManager) override;

protected:
    void Close() override;

private:
    static constexpr int VISIBLE_ROWS = 4;

    IRomBrowserController* _controller;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _buttons[VISIBLE_ROWS];
    SharedPtr<Label2DView> _actions[VISIBLE_ROWS];
    SharedPtr<Label2DView> _rangeLabel;
    int _scroll = 0;

    KeybindsBottomSheetView(IRomBrowserController* controller,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
    SharedPtr<Label2DView> AddLabel(const IFontRepository* fontRepository, FontType fontType,
        u32 width, u32 maxChars, const char* text, Alignment alignment);
    void ShowFrom(int scroll);
};

#pragma once
#include "core/SharedPtr.h"
#include "gui/Alignment.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/SavesViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief Experimental Saves sheet: every save file under /_pico/custom/saves, with
///        A turning one off or on by adding or removing its ".off" suffix.
class SavesBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(SavesBottomSheetView)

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
    static constexpr int VISIBLE_ROWS = 5;

    SharedPtr<SavesViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _statusLabel;
    SharedPtr<Label2DView> _rows[VISIBLE_ROWS];
    SharedPtr<Label2DView> _states[VISIBLE_ROWS];

    int _scroll = 0;
    bool _ready = false;

    SavesBottomSheetView(SharedPtr<SavesViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    SharedPtr<Label2DView> AddLabel(const IFontRepository* fontRepository, FontType fontType,
        u32 width, u32 maxChars, const char* text, Alignment alignment);
    void RefreshRows();
    void EnsureVisible();
};

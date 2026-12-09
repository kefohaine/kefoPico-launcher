#pragma once
#include "core/SharedPtr.h"
#include "gui/Alignment.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/ScreenshotsViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The View Screenshots sheet: the shot pairs under
///        /_pico/custom/screenshots, sorted with L/R. A marks a pair as a
///        favorite by adding or removing the "-favorite" suffix.
class ScreenshotsBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(ScreenshotsBottomSheetView)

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
    static constexpr int VISIBLE_ROWS = 6;

    SharedPtr<ScreenshotsViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _sortLabel;
    SharedPtr<Label2DView> _statusLabel;
    SharedPtr<Label2DView> _hintLabel;
    SharedPtr<Label2DView> _rows[VISIBLE_ROWS];

    int _selected = 0;
    int _scroll = 0;
    bool _ready = false;

    ScreenshotsBottomSheetView(SharedPtr<ScreenshotsViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    SharedPtr<Label2DView> AddLabel(const IFontRepository* fontRepository, FontType fontType,
        u32 width, u32 maxChars, const char* text, Alignment alignment);
    void RefreshRows();
    void EnsureVisible();
};

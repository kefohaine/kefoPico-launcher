#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "gui/Alignment.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/LibraryViewModel.h"
#include "MostPlayedButtonView.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;

/// @brief The library sheet: four figures (total, combo, favorites,
///        completed) over the most played game.
class LibraryBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(LibraryBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus,
        FocusMoveDirection direction, View* source) override;
    void Focus(FocusManager& focusManager) override;

protected:
    void Close() override;

private:
    static constexpr u32 TILE_COUNT = 4;

    SharedPtr<LibraryViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    const IFontRepository* _fontRepository;

    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _tileNumbers[TILE_COUNT];
    SharedPtr<Label2DView> _tileCaptions[TILE_COUNT];
    u32 _tileIconVramOffsets[TILE_COUNT] = {};
    SharedPtr<MostPlayedButtonView> _mostPlayedButton;

    LibraryBottomSheetView(SharedPtr<LibraryViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    void DrawIcon(GraphicsContext& graphicsContext, int x, int y, u32 vramOffset,
        const Rgb<8, 8, 8>& backColor, const Rgb<8, 8, 8>& tint) const;
    void UpdateTileNumbers();
};

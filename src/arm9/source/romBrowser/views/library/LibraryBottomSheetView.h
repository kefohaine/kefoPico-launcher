#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "gui/Alignment.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/LibraryViewModel.h"
#include "romBrowser/views/MenuItemView.h"
#include "MostPlayedButtonView.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;

/// @brief The library sheet: four figures (total, played, favorites,
///        completed) over the most played game and the Saves and Screenshots
///        actions.
class LibraryBottomSheetView : public BottomSheetView, public IMenuItemHost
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

    void Activate(int index) override;

protected:
    void Close() override;

private:
    static constexpr u32 TILE_COUNT = 4;
    static constexpr int ITEM_COUNT = 2;

    enum Item
    {
        ITEM_SAVES = 0,
        ITEM_SCREENSHOTS,
    };

    SharedPtr<LibraryViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    const IFontRepository* _fontRepository;

    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _tileNumbers[TILE_COUNT];
    SharedPtr<Label2DView> _tileCaptions[TILE_COUNT];
    u32 _tileIconVramOffsets[TILE_COUNT] = {};
    SharedPtr<MostPlayedButtonView> _mostPlayedButton;
    SharedPtr<MenuItemView> _items[ITEM_COUNT];

    LibraryBottomSheetView(SharedPtr<LibraryViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    SharedPtr<Label2DView> AddLabel(const IFontRepository* fontRepository, FontType fontType,
        u32 width, u32 maxChars, const char* text, Alignment alignment = Alignment::Start);
    u32 LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const;
    void DrawIcon(GraphicsContext& graphicsContext, int x, int y, u32 vramOffset,
        const Rgb<8, 8, 8>& backColor, const Rgb<8, 8, 8>& tint) const;
    void UpdateTileNumbers();
};

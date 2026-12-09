#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "gui/Alignment.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/views/MenuItemView.h"
#include "romBrowser/viewModels/AboutViewModel.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;

/// @brief The About sheet: credits/build on top, then Keybinds, Saves and
///        Screenshots. Keybinds and Saves keep the spreadsheet-like rows.
class AboutBottomSheetView : public BottomSheetView, public IMenuItemHost
{
    SHARED_ONLY(AboutBottomSheetView)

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
    enum class Page { Main, Keybinds, Saves };
    static constexpr int VISIBLE_ROWS = 3;
    static constexpr int ITEM_COUNT = 2;

    SharedPtr<AboutViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _upstreamName;
    SharedPtr<Label2DView> _upstreamBy;
    SharedPtr<Label2DView> _forkName;
    SharedPtr<Label2DView> _forkBy;
    SharedPtr<Label2DView> _buildLabel;
    SharedPtr<MenuItemView> _items[ITEM_COUNT];
    SharedPtr<Label2DView> _commandButtons[VISIBLE_ROWS];
    SharedPtr<Label2DView> _commandLabels[VISIBLE_ROWS];
    SharedPtr<Label2DView> _saveLabels[VISIBLE_ROWS];
    /// "1-3 of 7": where the visible rows sit in the list.
    SharedPtr<Label2DView> _rangeLabel;
    u32 _logoVramOffset = 0;
    u32 _kefoIconVramOffset = 0;
    Page _page = Page::Main;
    int _commandScroll = 0;
    int _saveScroll = 0;

    AboutBottomSheetView(SharedPtr<AboutViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    SharedPtr<Label2DView> AddLabel(const IFontRepository* fontRepository, FontType fontType,
        u32 width, u32 maxChars, const char* text, Alignment alignment);
    void ShowPage(Page page);
    void ShowCommandsFrom(int scroll);
    void ShowSavesFrom(int scroll);
    u32 LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const;
};

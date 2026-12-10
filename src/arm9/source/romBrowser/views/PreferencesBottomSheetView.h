#pragma once
#include "core/SharedPtr.h"
#include "gui/Alignment.h"
#include "BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "MenuItemView.h"
#include "../viewModels/DisplaySettingsViewModel.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;

/// @brief The Preferences sheet: Appearance (theme selector) and Display
///        (layout, sorting and light) as list rows.
class PreferencesBottomSheetView : public BottomSheetView, public IMenuItemHost
{
    SHARED_ONLY(PreferencesBottomSheetView)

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
    static constexpr int ITEM_COUNT = 4;

    enum Item
    {
        ITEM_APPEARANCE = 0,
        ITEM_DISPLAY,
        ITEM_CHEATS,
        ITEM_LANGUAGE,
    };

    DisplaySettingsViewModel* _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<MenuItemView> _items[ITEM_COUNT];

    PreferencesBottomSheetView(DisplaySettingsViewModel* viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    u32 LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const;
};

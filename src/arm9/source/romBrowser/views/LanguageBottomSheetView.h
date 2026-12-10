#pragma once
#include "core/SharedPtr.h"
#include "gui/Alignment.h"
#include "BottomSheetView.h"
#include "MenuItemView.h"
#include "i18n/I18n.h"

class MaterialColorScheme;
class IFontRepository;
class IAppSettingsService;
class IRomBrowserController;
class IVramManager;

/// @brief Picks the interface language: System (the console's language) or
///        one of the languages the bundled fonts can draw.
class LanguageBottomSheetView : public BottomSheetView, public IMenuItemHost
{
    SHARED_ONLY(LanguageBottomSheetView)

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
    // "System" plus every value of Language.
    static constexpr int ITEM_COUNT = 1 + (int)Language::Count;

    IAppSettingsService* _settings;
    IRomBrowserController* _controller;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<MenuItemView> _items[ITEM_COUNT];
    int _currentItem;

    LanguageBottomSheetView(IAppSettingsService* settings, IRomBrowserController* controller,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    int FindCurrentItem() const;
    void Select(int index);
};

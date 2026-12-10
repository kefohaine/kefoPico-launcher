#pragma once
#include "core/SharedPtr.h"
#include "BottomSheetView.h"
#include "MenuItemView.h"
#include "gui/views/Label2DView.h"
#include "gui/views/SheetLayout.h"
#include "SheetBackButton.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief A bottom sheet whose content is a title plus vertical menu rows.
///        Handles the title, selector and icon vram, positioning, B-to-close
///        and up/down focus; a subclass only adds its rows and says what A does.
class MenuSheetView : public BottomSheetView, public IMenuItemHost
{
public:
    struct Geometry
    {
        int titleY;
        int itemsY;
        int itemSpacing;
        int itemWidth;
    };

    struct Icon
    {
        const unsigned int* tiles;
        u32 length;
    };

    static constexpr Geometry DefaultGeometry()
    {
        return
        {
            sheet::Padding,
            sheet::Below(sheet::Padding, sheet::TitleHeight),
            sheet::MenuRowHeight,
            sheet::ContentWidth
        };
    }

    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus,
        FocusMoveDirection direction, View* source) override;
    void Focus(FocusManager& focusManager) override;

    /// @brief Hides the top-right back arrow (the About page keeps none).
    void DisableBackButton();

protected:
    MenuSheetView(const char* title, const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository, const Geometry& geometry);
    void AddItem(const char* name, const char* stateText, MenuItemView::Layout layout,
        const Icon* icon = nullptr);
    SharedPtr<MenuItemView> GetItem(int index) const;
    int GetItemCount() const { return _itemCount; }
    void SetTitleEllipsisStyle(LabelView::EllipsisStyle style)
    {
        if (_titleLabel)
            _titleLabel->SetEllipsisStyle(style);
    }
    const MaterialColorScheme* GetMaterialColorScheme() const { return _materialColorScheme; }

private:
    static constexpr int kMaxItems = 8;

    const MaterialColorScheme* _materialColorScheme;
    const IFontRepository* _fontRepository;
    Geometry _geometry;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<SheetBackButton> _backButton;
    SharedPtr<MenuItemView> _items[kMaxItems];
    Icon _icons[kMaxItems];
    int _itemCount = 0;
};

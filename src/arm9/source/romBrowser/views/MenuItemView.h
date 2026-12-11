#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "gui/views/ViewContainer.h"
#include "gui/views/Label2DView.h"
#include "gui/Alignment.h"

class GraphicsContext;
class InputProvider;
class FocusManager;
class MaterialColorScheme;
class IFontRepository;
class IVramManager;

/// @brief A sheet made of MenuItemViews, which call it with their index on A or a tap.
class IMenuItemHost
{
public:
    virtual void Activate(int index) = 0;

protected:
    ~IMenuItemHost() = default;
};

/// @brief One row of a sheet: an icon, its name and optional state text.
///        A tap or A runs it; the sheet decides what that means.
class MenuItemView : public ViewContainer
{
    SHARED_ONLY(MenuItemView)

public:
    static constexpr int HEIGHT = 24;

    /// @brief The filters sheet has an icon before the name and room for a
    ///        state. The completed/played states are shorter, which leaves
    ///        the name more room. The save picker's rows have no icon, so the
    ///        name starts at the left, and a date at the end, which is narrower.
    enum class Layout
    {
        Menu,
        MenuShortState,
        /// @brief Name on the left, then the state and icon at the right.
        MenuIconRight,
        /// @brief Name on the left, then the icon and the state at the right.
        MenuStateIcon,
        /// @brief Like MenuIconRight, with room for a country name.
        MenuIconRightWide,
        SavePicker
    };

    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    void HandlePenDown(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenMove(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager) override;

    Rectangle GetBounds() const override
    {
        return Rectangle(_position.x, _position.y, _width, HEIGHT);
    }

    void SetIconVramOffset(u32 vramOffset)
    {
        _iconVramOffset = vramOffset;
        _hasIcon = true;
    }
    void SetIconVisible(bool visible) { _showIcon = visible; }
    /// @brief Uses the given 16 colours for the icon instead of the row tint.
    void SetIconPalette(const u16* colors) { _iconPalette = colors; }
    void ClearIconPalette() { _iconPalette = nullptr; }
    void SetSelectorVramOffset(u32 vramOffset) { _selectorVramOffset = vramOffset; }

    /// @brief A filter that is on draws its name and icon in its color.
    void SetActive(bool active) { _active = active; }
    void SetVisible(bool visible) { _visible = visible; }
    void SetActiveColor(const Rgb<8, 8, 8>& color) { _activeColor = color; }

    /// @brief Off is faded and inert.
    void SetEnabled(bool enabled) { _enabled = enabled; }

    /// @brief Changes the text at the end, for an item made with one.
    void SetStateText(const char* stateText) { _stateLabel->SetText(stateText); }
    void SetNameText(const char* name) { _nameLabel->SetText(name); }

    void SetPlaysNavigationCue(bool opens) { _playsNavigationCue = opens; }
    bool PlaysNavigationCue() const override { return _playsNavigationCue; }

private:
    IMenuItemHost* _sheet;
    int _index;
    int _width;
    int _nameX;
    int _stateWidth;
    bool _iconOnRight;
    bool _iconBeforeState;
    Rgb<8, 8, 8> _activeColor;    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _nameLabel;
    /// Small gray text at the end of the item, when one was given.
    SharedPtr<Label2DView> _stateLabel;
    u32 _iconVramOffset = 0;
    const u16* _iconPalette = nullptr;
    u32 _selectorVramOffset = 0;
    bool _hasIcon = false;
    bool _showIcon = true;
    bool _active = false;
    bool _enabled = true;
    bool _visible = true;
    bool _playsNavigationCue = false;
    bool _penDown = false;

    /// @param width A cell of the sheet.
    /// @param stateText Text at the end of the item, or nullptr for none.
    MenuItemView(IMenuItemHost* sheet, int index, int width, const char* name,
        const char* stateText, const Rgb<8, 8, 8>& activeColor,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
        Layout layout = Layout::Menu);
};

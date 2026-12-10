#pragma once
#include "core/SharedPtr.h"
#include "gui/views/View.h"

class MaterialColorScheme;
class GraphicsContext;
class VramContext;

/// @brief Small back arrow at the top-right of a sheet. Call its action on tap.
class SheetBackButton : public View
{
    SHARED_ONLY(SheetBackButton)

public:
    void InitVram(const VramContext& vramContext) override;
    void Draw(GraphicsContext& graphicsContext) override;

    Rectangle GetBounds() const override
    {
        return Rectangle(_position, 24, 24);
    }

    void HandlePenDown(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager) override;

    void SetAction(void (*action)(void*), void* arg)
    {
        _action = action;
        _actionArg = arg;
    }

private:
    const MaterialColorScheme* _materialColorScheme;
    u32 _vramOffset = 0;
    bool _penDown = false;
    void (*_action)(void*) = nullptr;
    void* _actionArg = nullptr;

    explicit SheetBackButton(const MaterialColorScheme* materialColorScheme)
        : _materialColorScheme(materialColorScheme) { }
};

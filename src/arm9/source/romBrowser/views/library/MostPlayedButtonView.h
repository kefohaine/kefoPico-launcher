#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "gui/views/ViewContainer.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/LibraryViewModel.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;

/// @brief The Library sheet's most-played game button: a gold frame, star and
///        title, which launches the game on A or a tap.
class MostPlayedButtonView : public ViewContainer
{
    SHARED_ONLY(MostPlayedButtonView)

public:
    struct VramOffsets
    {
        u32 selectorVramOffset = 0;
        u32 starVramOffset = 0;
        u32 outlineHVramOffset = 0;
        u32 outlineVVramOffset = 0;
    };

    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    void HandlePenDown(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenMove(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager) override;

    Rectangle GetBounds() const override
    {
        return Rectangle(_position.x, _position.y, 224, 24);
    }

    void SetGame(const LibraryGame* game);
    void SetVramOffsets(const VramOffsets& vramOffsets) { _vramOffsets = vramOffsets; }
    void SetAction(void (*action)(void*), void* arg)
    {
        _action = action;
        _actionArg = arg;
    }

private:
    SharedPtr<Label2DView> _nameLabel;
    SharedPtr<Label2DView> _countLabel;
    VramOffsets _vramOffsets;
    const MaterialColorScheme* _materialColorScheme;
    const LibraryGame* _game = nullptr;
    void (*_action)(void*) = nullptr;
    void* _actionArg = nullptr;
    bool _penDown = false;

    MostPlayedButtonView(const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
    void Activate() const;
};

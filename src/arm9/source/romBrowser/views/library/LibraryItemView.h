#pragma once
#include "core/SharedPtr.h"
#include "gui/views/ViewContainer.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/LibraryViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief Receives taps on the favorite/completed badges of a Games row.
class ILibraryItemHost
{
public:
    virtual void ToggleFavorite(int index) = 0;
    virtual void ToggleCompleted(int index) = 0;

protected:
    ~ILibraryItemHost() = default;
};

/// @brief One game in the library list: its name and up to three badges,
///        favorite (heart), completed (check) and played (clock). The most
///        played game gets a gold frame, a "most played" subtitle and a star.
class LibraryItemView : public ViewContainer
{
    SHARED_ONLY(LibraryItemView)

public:
    struct VramOffsets
    {
        u32 selectorVramOffset = 0;
        u32 favoriteVramOffset = 0;
        u32 completedVramOffset = 0;
        u32 playedVramOffset = 0;
        u32 starVramOffset = 0;
        u32 outlineHVramOffset = 0;
        u32 outlineVVramOffset = 0;
    };

    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    void HandlePenDown(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenMove(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager) override;

    Rectangle GetBounds() const override
    {
        return Rectangle(_position.x, _position.y, 224, 24);
    }

    void SetGame(const LibraryGame* game, int index)
    {
        _game = game;
        _index = index;
        UpdateNameText();
    }

    /// @brief The most launched game, drawn with a gold frame and star badge.
    void SetPinned(bool pinned)
    {
        _pinned = pinned;
        UpdateNameText();
    }

    void SetHost(ILibraryItemHost* host) { _host = host; }

private:
    enum class PenBadge
    {
        None,
        Favorite,
        Completed
    };

    SharedPtr<Label2DView> _nameLabel;
    SharedPtr<Label2DView> _pinnedNameLabel;
    SharedPtr<Label2DView> _mostPlayedLabel;
    VramOffsets _vramOffsets;
    const MaterialColorScheme* _materialColorScheme;
    const LibraryGame* _game = nullptr;
    ILibraryItemHost* _host = nullptr;
    int _index = -1;
    bool _pinned = false;
    PenBadge _penBadge = PenBadge::None;

    LibraryItemView(const VramOffsets& vramOffsets, const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
    void UpdateNameText();
    bool IsOnBadge(const Point& point, PenBadge badge) const;
};

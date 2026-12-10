#pragma once
#include "core/SharedPtr.h"
#include "gui/views/ViewContainer.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/LibraryViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief One game in the library list: its name and up to three badges,
///        favorite (heart), completed (check) and played (clock).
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

    Rectangle GetBounds() const override
    {
        return Rectangle(_position.x, _position.y, 224, 24);
    }

    void SetGame(const LibraryGame* game, int index)
    {
        _game = game;
        _index = index;
        _nameLabel->SetText(game->title);
    }

    /// @brief The most launched game, drawn with a gold frame and star badge.
    void SetPinned(bool pinned) { _pinned = pinned; }

private:
    SharedPtr<Label2DView> _nameLabel;
    VramOffsets _vramOffsets;
    const MaterialColorScheme* _materialColorScheme;
    const LibraryGame* _game = nullptr;
    int _index = -1;
    bool _pinned = false;

    LibraryItemView(const VramOffsets& vramOffsets, const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

#pragma once
#include "core/math/Rgb.h"
#include "gui/IVramManager.h"

class GraphicsContext;

/// @brief The favorite/completed/most-played markers, shared by the browser's
///        cells and drawn like the top screen's.
namespace badges
{
    constexpr int SPRITE_SIZE = 16;
    constexpr int STRIDE = 15;

    /// @brief Clears the per-frame palette row cache; call once before drawing
    ///        the browser so every cell reuses three rows instead of adding
    ///        one per marker.
    void BeginFrame();

    /// @brief Uploads the four marker sprites into \p offsets (heart, check, star, leaf).
    void Upload(IVramManager& vramManager, u32 offsets[4]);

    /// @brief Draws the shown markers packed in order (New, Completed,
    ///        Favorite, Most Played). The cluster is centred between \p leftX
    ///        and \p rightX, or right-aligned when \p rightAnchor is set (wide
    ///        banner cards). Spacing compresses only when the cell is too narrow.
    void Draw(GraphicsContext& graphicsContext, const u32 offsets[4],
        bool favorite, bool completed, bool mostPlayed, bool isNew,
        int leftX, int rightX, int y, bool rightAnchor = false);
}

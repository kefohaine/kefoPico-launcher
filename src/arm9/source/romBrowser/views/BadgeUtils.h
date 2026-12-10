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

    /// @brief Uploads the three marker sprites into \p offsets (heart, check, star).
    void Upload(IVramManager& vramManager, u32 offsets[3]);

    /// @brief Draws the markers right-aligned at \p rightX on row \p y.
    void Draw(GraphicsContext& graphicsContext, const u32 offsets[3],
        bool favorite, bool completed, bool mostPlayed, int rightX, int y);
}

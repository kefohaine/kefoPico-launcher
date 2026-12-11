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

    /// @brief Draws every marker in one fixed cluster between \p leftX and
    ///        \p rightX, compressing the spacing (and overlapping the sprites)
    ///        when the cell is too narrow for the full stride.
    void Draw(GraphicsContext& graphicsContext, const u32 offsets[4],
        bool favorite, bool completed, bool mostPlayed, bool isNew,
        int leftX, int rightX, int y);
}

namespace badges
{
    /// @brief Draws a red 1 px frame around a game cell or cover using the
    ///        horizontal and vertical line sprites from UploadFrameLines.
    void UploadFrame(IVramManager& vramManager, u32 offsets[2]);

    void DrawFrame(GraphicsContext& graphicsContext, u32 horizontalVram, u32 verticalVram,
        int left, int top, int right, int bottom);
}

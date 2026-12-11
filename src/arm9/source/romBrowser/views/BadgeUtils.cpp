#include "common.h"
#include <libtwl/dma/dmaNitro.h>
#include "gui/GraphicsContext.h"
#include "gui/OamBuilder.h"
#include "gui/OamManager.h"
#include "gui/PaletteManager.h"
#include "gui/palette/GradientPalette.h"
#include "heartMarker.h"
#include "checkMarker.h"
#include "starMarker.h"
#include "leafIcon.h"
#include "frameLineH.h"
#include "frameLineV.h"
#include "MarkerColors.h"
#include "BadgeUtils.h"

namespace
{
    struct PaletteCache
    {
        const void* manager;
        u32 rows[4];
        bool valid[4];
    };
    PaletteCache sPaletteCache;
}

void badges::BeginFrame()
{
    sPaletteCache.manager = nullptr;
    for (int i = 0; i < 4; i++)
        sPaletteCache.valid[i] = false;
}

static u32 GetBadgePalette(GraphicsContext& graphicsContext, int kind,
    const Rgb<8, 8, 8>& edge, const Rgb<8, 8, 8>& fill)
{
    auto* paletteManager = &graphicsContext.GetPaletteManager();
    if (sPaletteCache.manager != paletteManager)
    {
        sPaletteCache.manager = paletteManager;
        for (int i = 0; i < 4; i++)
            sPaletteCache.valid[i] = false;
    }
    if (!sPaletteCache.valid[kind])
    {
        sPaletteCache.rows[kind] = paletteManager->AllocRow(
            GradientPalette(edge, fill), 0, 192);
        sPaletteCache.valid[kind] = true;
    }
    return sPaletteCache.rows[kind];
}

void badges::Upload(IVramManager& vramManager, u32 offsets[4])
{
    const unsigned int* const tiles[4] = { heartMarkerTiles, checkMarkerTiles,
        starMarkerTiles, leafIconTiles };
    const u32 lengths[4] = { heartMarkerTilesLen, checkMarkerTilesLen,
        starMarkerTilesLen, leafIconTilesLen };
    for (int i = 0; i < 4; i++)
    {
        offsets[i] = vramManager.Alloc(lengths[i]);
        dma_ntrCopy32(3, tiles[i], vramManager.GetVramAddress(offsets[i]), lengths[i]);
    }
}

static Rgb<8, 8, 8> edgeOf(const Rgb<8, 8, 8>& tint)
{
    return Rgb<8, 8, 8>(tint.r * 2 / 5, tint.g * 2 / 5, tint.b * 2 / 5);
}

void badges::Draw(GraphicsContext& graphicsContext, const u32 offsets[4],
    bool favorite, bool completed, bool mostPlayed, bool isNew,
    int leftX, int rightX, int y)
{
    struct Marker
    {
        bool show;
        u32 vramOffset;
        Rgb<8, 8, 8> edge;
        Rgb<8, 8, 8> fill;
    };
    // Fixed left-to-right slots: New, Completed, Favorite, Most Played.
    // Missing markers keep their slot, so the order never shifts.
    const Marker leaf = { isNew, offsets[3], edgeOf(kNewLeafColor), kNewLeafColor };
    const Marker check = { completed, offsets[1], edgeOf(kCompletedGreen), kCompletedGreen };
    const Marker star = { favorite, offsets[2], kStarOutlineColor, kStarFillColor };
    const Marker heart = { mostPlayed, offsets[0], edgeOf(kFavoriteRed), kFavoriteRed };
    const Marker markers[4] = { leaf, check, star, heart };

    // Shrink the stride only as far as needed to keep the four slots inside
    // the cell; overlapping sprites beat badges hanging off the frame.
    int available = rightX - leftX;
    int stride = STRIDE;
    if (available > 0)
    {
        int maxStride = (available - SPRITE_SIZE) / 3;
        if (maxStride < stride)
            stride = maxStride > 0 ? maxStride : 1;
    }
    int x = rightX - (SPRITE_SIZE + 3 * stride);
    for (int i = 0; i < 4; i++)
    {
        if (markers[i].show)
        {
            u32 paletteRow = GetBadgePalette(graphicsContext, i,
                markers[i].edge, markers[i].fill);
            auto oams = graphicsContext.GetOamManager().AllocOams(1);
            OamBuilder::OamWithSize<SPRITE_SIZE, SPRITE_SIZE>(x, y, markers[i].vramOffset >> 7)
                .WithPalette16(paletteRow)
                .WithPriority(graphicsContext.GetPriority())
                .Build(oams[0]);
        }
        x += stride;
    }
}

void badges::UploadFrame(IVramManager& vramManager, u32 offsets[2])
{
    offsets[0] = vramManager.Alloc(frameLineHTilesLen);
    dma_ntrCopy32(3, frameLineHTiles, vramManager.GetVramAddress(offsets[0]), frameLineHTilesLen);
    offsets[1] = vramManager.Alloc(frameLineVTilesLen);
    dma_ntrCopy32(3, frameLineVTiles, vramManager.GetVramAddress(offsets[1]), frameLineVTilesLen);
}

void badges::DrawFrame(GraphicsContext& graphicsContext, u32 horizontalVram, u32 verticalVram,
    int left, int top, int right, int bottom)
{
    if (right - left < 2 || bottom - top < 2)
        return;
    u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
        GradientPalette(kFavoriteRed, kFavoriteRed), top, bottom);
    for (int x = left; x < right; x += 16)
    {
        int px = x + 16 > right ? right - 16 : x;
        auto topOam = graphicsContext.GetOamManager().AllocOams(1);
        OamBuilder::OamWithSize<16, 8>(px, top, horizontalVram >> 7)
            .WithPalette16(paletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(topOam[0]);
        auto bottomOam = graphicsContext.GetOamManager().AllocOams(1);
        OamBuilder::OamWithSize<16, 8>(px, bottom - 8, horizontalVram >> 7)
            .WithPalette16(paletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .WithVFlip()
            .Build(bottomOam[0]);
    }
    for (int y = top; y < bottom; y += 16)
    {
        int py = y + 16 > bottom ? bottom - 16 : y;
        auto leftOam = graphicsContext.GetOamManager().AllocOams(1);
        OamBuilder::OamWithSize<8, 16>(left, py, verticalVram >> 7)
            .WithPalette16(paletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(leftOam[0]);
        auto rightOam = graphicsContext.GetOamManager().AllocOams(1);
        OamBuilder::OamWithSize<8, 16>(right - 8, py, verticalVram >> 7)
            .WithPalette16(paletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .WithHFlip()
            .Build(rightOam[0]);
    }
}

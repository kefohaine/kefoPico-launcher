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
    int leftX, int rightX, int y, bool rightAnchor)
{
    struct Marker
    {
        bool show;
        u32 vramOffset;
        Rgb<8, 8, 8> edge;
        Rgb<8, 8, 8> fill;
    };
    // Order is fixed; missing markers take no space and the ones after them
    // move left, so the cluster fills its cell instead of leaving slots empty.
    const Marker markers[4] =
    {
        { isNew, offsets[3], edgeOf(kNewLeafColor), kNewLeafColor },
        { completed, offsets[1], edgeOf(kCompletedGreen), kCompletedGreen },
        { favorite, offsets[2], kStarOutlineColor, kStarFillColor },
        { mostPlayed, offsets[0], edgeOf(kFavoriteRed), kFavoriteRed }
    };

    int count = 0;
    for (const auto& marker : markers)
        count += marker.show ? 1 : 0;
    if (count == 0)
        return;

    int available = rightX - leftX;
    int stride = STRIDE;
    int width = SPRITE_SIZE + (count - 1) * stride;
    if (count > 1 && width > available)
    {
        stride = (available - SPRITE_SIZE) / (count - 1);
        if (stride < 1)
            stride = 1;
        width = SPRITE_SIZE + (count - 1) * stride;
    }

    int x;
    if (width <= available)
        x = rightAnchor ? rightX - width : leftX + (available - width) / 2;
    else
        x = leftX;

    for (int i = 0; i < 4; i++)
    {
        if (!markers[i].show)
            continue;
        u32 paletteRow = GetBadgePalette(graphicsContext, i,
            markers[i].edge, markers[i].fill);
        auto oams = graphicsContext.GetOamManager().AllocOams(1);
        OamBuilder::OamWithSize<SPRITE_SIZE, SPRITE_SIZE>(x, y, markers[i].vramOffset >> 7)
            .WithPalette16(paletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(oams[0]);
        x += stride;
    }
}

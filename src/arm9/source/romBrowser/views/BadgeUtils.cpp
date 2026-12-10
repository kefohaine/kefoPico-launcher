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
#include "MarkerColors.h"
#include "BadgeUtils.h"

void badges::Upload(IVramManager& vramManager, u32 offsets[3])
{
    const unsigned int* const tiles[3] = { heartMarkerTiles, checkMarkerTiles, starMarkerTiles };
    const u32 lengths[3] = { heartMarkerTilesLen, checkMarkerTilesLen, starMarkerTilesLen };
    for (int i = 0; i < 3; i++)
    {
        offsets[i] = vramManager.Alloc(lengths[i]);
        dma_ntrCopy32(3, tiles[i], vramManager.GetVramAddress(offsets[i]), lengths[i]);
    }
}

static Rgb<8, 8, 8> edgeOf(const Rgb<8, 8, 8>& tint)
{
    return Rgb<8, 8, 8>(tint.r * 2 / 5, tint.g * 2 / 5, tint.b * 2 / 5);
}

void badges::Draw(GraphicsContext& graphicsContext, const u32 offsets[3],
    bool favorite, bool completed, bool mostPlayed, int rightX, int y)
{
    struct Marker
    {
        bool show;
        u32 vramOffset;
        Rgb<8, 8, 8> edge;
        Rgb<8, 8, 8> fill;
    };
    const Marker star = { mostPlayed, offsets[2], kStarOutlineColor, kStarFillColor };
    const Marker check = { completed, offsets[1], edgeOf(kCompletedGreen), kCompletedGreen };
    const Marker heart = { favorite, offsets[0], edgeOf(kFavoriteRed), kFavoriteRed };
    const Marker markers[3] = { star, check, heart };

    int count = 0;
    for (const auto& marker : markers)
        count += marker.show ? 1 : 0;
    if (count == 0)
        return;

    int x = rightX - (SPRITE_SIZE + (count - 1) * STRIDE);
    for (const auto& marker : markers)
    {
        if (!marker.show)
            continue;
        u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(marker.edge, marker.fill), y, y + SPRITE_SIZE);
        auto oams = graphicsContext.GetOamManager().AllocOams(1);
        OamBuilder::OamWithSize<SPRITE_SIZE, SPRITE_SIZE>(x, y, marker.vramOffset >> 7)
            .WithPalette16(paletteRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(oams[0]);
        x += STRIDE;
    }
}

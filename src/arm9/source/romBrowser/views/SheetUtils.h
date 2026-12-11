#pragma once
#include "core/SharedPtr.h"
#include "gui/Alignment.h"
#include "gui/views/Label2DView.h"
#include "themes/FontType.h"

class ViewContainer;
class IFontRepository;
class IVramManager;
class MenuItemView;

/// @brief Helpers shared by the bottom sheets: the label and sprite-vram
///        boilerplate that every sheet used to copy.
namespace sheet
{
    /// @brief Makes a label with the standard ellipsis style and appends it
    ///        to \p parent.
    SharedPtr<Label2DView> AddLabel(ViewContainer& parent,
        const IFontRepository* fontRepository, FontType fontType, u32 width,
        u32 maxChars, const char* text, Alignment alignment, bool ellipsis = true);

    /// @brief Allocates obj vram for \p tilesLength and copies the sprite in.
    /// @return The vram offset of the sprite.
    u32 LoadSprite(IVramManager& vramManager, const unsigned int* tiles,
        u32 tilesLength);

    /// @brief The shared checked/unchecked checkbox pair used by toggle rows.
    struct CheckboxSprites
    {
        u32 checkedVram = 0;
        u32 uncheckedVram = 0;

        void Upload(IVramManager& vramManager);
        void Apply(MenuItemView& item, bool checked) const;
    };
}

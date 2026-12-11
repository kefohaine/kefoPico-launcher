#include "common.h"
#include <libtwl/dma/dmaNitro.h>
#include "gui/IVramManager.h"
#include "gui/views/ViewContainer.h"
#include "themes/IFontRepository.h"
#include "checkboxChecked.h"
#include "checkboxUnchecked.h"
#include "MenuItemView.h"
#include "SheetUtils.h"

SharedPtr<Label2DView> sheet::AddLabel(ViewContainer& parent,
    const IFontRepository* fontRepository, FontType fontType, u32 width,
    u32 maxChars, const char* text, Alignment alignment, bool ellipsis)
{
    auto label = Label2DView::CreateShared(width, 16, maxChars,
        fontRepository->GetFont(fontType));
    label->SetHorizontalAlignment(alignment);
    if (ellipsis)
        label->SetEllipsisStyle(LabelView::EllipsisStyle::Marquee);
    label->SetText(text);
    parent.AddChildTail(label.GetPointer());
    return label;
}

u32 sheet::LoadSprite(IVramManager& vramManager, const unsigned int* tiles,
    u32 tilesLength)
{
    u32 vramOffset = vramManager.Alloc(tilesLength);
    dma_ntrCopy32(3, tiles, vramManager.GetVramAddress(vramOffset), tilesLength);
    return vramOffset;
}

void sheet::CheckboxSprites::Upload(IVramManager& vramManager)
{
    uncheckedVram = sheet::LoadSprite(vramManager,
        checkboxUncheckedTiles, checkboxUncheckedTilesLen);
    checkedVram = sheet::LoadSprite(vramManager,
        checkboxCheckedTiles, checkboxCheckedTilesLen);
}

void sheet::CheckboxSprites::Apply(MenuItemView& item, bool checked) const
{
    item.SetIconVramOffset(checked ? checkedVram : uncheckedVram);
    item.SetIconVisible(true);
}

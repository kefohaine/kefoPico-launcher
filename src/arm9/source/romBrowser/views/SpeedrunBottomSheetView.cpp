#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/materialDesign.h"
#include "i18n/I18n.h"
#include "SpeedrunBottomSheetView.h"

namespace
{
    MenuSheetView::Geometry ConfirmGeometry()
    {
        auto geometry = MenuSheetView::DefaultGeometry();
        geometry.itemsY += 3 * sheet::RowHeight + sheet::Spacing;
        return geometry;
    }
}

SpeedrunBottomSheetView::SpeedrunBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Speedrun), materialColorScheme, fontRepository,
        ConfirmGeometry())
    , _romBrowserController(romBrowserController)
{
    AddItem(I18n::Get(Str::Yes), nullptr, MenuItemView::Layout::MenuIconRight);
    AddItem(I18n::Get(Str::No), nullptr, MenuItemView::Layout::MenuIconRight);

    static const Str kLineStrings[SpeedrunBottomSheetView::kLineCount] =
    {
        Str::SpeedrunLine1, Str::SpeedrunLine2, Str::SpeedrunLine3
    };
    for (int i = 0; i < SpeedrunBottomSheetView::kLineCount; i++)
    {
        _lines[i] = Label2DView::CreateShared(128, sheet::RowHeight, 40,
            fontRepository->GetFont(FontType::Regular10));
        _lines[i]->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
        _lines[i]->SetText(I18n::Get(kLineStrings[i]));
        _lines[i]->SetBackgroundColor(materialColorScheme->GetColor(
            md::sys::color::surfaceContainerLow));
        _lines[i]->SetForegroundColor(materialColorScheme->onSurfaceVariant);
        AddChildTail(_lines[i].GetPointer());
    }
}

void SpeedrunBottomSheetView::Update()
{
    MenuSheetView::Update();

    for (int i = 0; i < kLineCount; i++)
    {
        _lines[i]->SetPosition(sheet::TitleX,
            _position.y + DefaultGeometry().itemsY + i * sheet::RowHeight);
    }
}

void SpeedrunBottomSheetView::Activate(int index)
{
    // Visual only: the speedrun backend is disabled for now.
    (void)index;
}

void SpeedrunBottomSheetView::Close()
{
    _romBrowserController->HideSpeedrun();
}

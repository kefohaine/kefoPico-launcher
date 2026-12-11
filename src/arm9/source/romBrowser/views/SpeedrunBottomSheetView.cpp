#include "common.h"
#include "core/mini-printf.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/materialDesign.h"
#include "gui/views/ToastView.h"
#include "audio/UiSoundService.h"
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
    IRomBrowserController* romBrowserController, bool manage,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(manage ? Str::ManageSpeedrun : Str::Speedrun),
        materialColorScheme, fontRepository,
        manage ? DefaultGeometry() : ConfirmGeometry())
    , _romBrowserController(romBrowserController)
    , _manage(manage)
{
    if (_manage)
    {
        AddItem(I18n::Get(Str::EraseSave), nullptr, MenuItemView::Layout::MenuIconRight);
        return;
    }

    AddItem(I18n::Get(Str::Yes), nullptr, MenuItemView::Layout::MenuIconRight);
    AddItem(I18n::Get(Str::No), nullptr, MenuItemView::Layout::MenuIconRight);

    static const Str kLineStrings[SpeedrunBottomSheetView::kLineCount] =
    {
        Str::SpeedrunLine1, Str::SpeedrunLine2, Str::SpeedrunLine3
    };
    for (int i = 0; i < SpeedrunBottomSheetView::kLineCount; i++)
    {
        _lines[i] = Label2DView::CreateShared(sheet::ContentWidth, sheet::RowHeight, 64,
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

    if (_manage)
        return;
    for (int i = 0; i < kLineCount; i++)
    {
        _lines[i]->SetPosition(sheet::TitleX,
            _position.y + DefaultGeometry().itemsY + i * sheet::RowHeight);
    }
}

void SpeedrunBottomSheetView::Activate(int index)
{
    if (_manage)
    {
        if (index == MANAGE_ERASE)
            _romBrowserController->EraseSpeedrun();
        return;
    }

    if (index == CONFIRM_NO)
    {
        _romBrowserController->HideSpeedrun();
        return;
    }
    if (index != CONFIRM_YES)
        return;

    const auto& fileInfo = _romBrowserController->GetTriggerFileInfo();
    if (!_romBrowserController->ClaimSpeedrun(fileInfo))
    {
        char message[96];
        mini_snprintf(message, sizeof(message), "%s%s",
            I18n::Get(Str::ErrorPrefix), I18n::Get(Str::SpeedrunSlotTaken));
        if (gToastView)
            gToastView->Show(message);
        PlayUiSound(UiSound::Cancel);
        return;
    }
    _romBrowserController->LaunchSpeedrun(fileInfo);
}

void SpeedrunBottomSheetView::Close()
{
    _romBrowserController->HideSpeedrun();
}

#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/materialDesign.h"
#include "gui/FocusManager.h"
#include "i18n/I18n.h"
#include "SpeedrunBottomSheetView.h"

namespace
{
    MenuSheetView::Geometry ParagraphGeometry()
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
        ParagraphGeometry())
    , _romBrowserController(romBrowserController)
{
    AddItem(I18n::Get(Str::Yes), nullptr, MenuItemView::Layout::MenuIconRight);
    AddItem(I18n::Get(Str::No), nullptr, MenuItemView::Layout::MenuIconRight);
    GetItem(ITEM_YES)->SetPlaysNavigationCue(true);
    GetItem(ITEM_NO)->SetPlaysNavigationCue(true);

    static const Str kLineStrings[kLineCount] =
    {
        Str::SpeedrunLine1, Str::SpeedrunLine2, Str::SpeedrunLine3
    };
    for (int i = 0; i < kLineCount; i++)
    {
        _lines[i] = Label2DView::CreateShared(sheet::ContentWidth, sheet::RowHeight, 64,
            fontRepository->GetFont(FontType::Regular10));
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
    if (index == ITEM_NO)
    {
        _romBrowserController->HideSpeedrun();
    }
    else if (index == ITEM_YES)
    {
        _romBrowserController->LaunchSpeedrun(
            _romBrowserController->GetTriggerFileInfo());
    }
}

SharedPtr<View> SpeedrunBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    if (currentFocus.GetPointer() == GetItem(ITEM_YES).GetPointer())
    {
        if (direction == FocusMoveDirection::Down)
            return GetItem(ITEM_NO);
        return nullptr;
    }
    if (currentFocus.GetPointer() == GetItem(ITEM_NO).GetPointer())
    {
        if (direction == FocusMoveDirection::Up)
            return GetItem(ITEM_YES);
        return nullptr;
    }
    return nullptr;
}

void SpeedrunBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(GetItem(ITEM_YES));
}

void SpeedrunBottomSheetView::Close()
{
    _romBrowserController->HideSpeedrun();
}

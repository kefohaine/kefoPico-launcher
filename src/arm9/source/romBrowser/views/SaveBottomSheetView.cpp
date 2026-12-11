#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/materialDesign.h"
#include "gui/FocusManager.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "romBrowser/views/SheetUtils.h"
#include "audio/UiSoundService.h"
#include "i18n/I18n.h"
#include "SaveBottomSheetView.h"

SaveBottomSheetView::SaveBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Save), materialColorScheme, fontRepository, []
        {
            auto geometry = MenuSheetView::DefaultGeometry();
            geometry.itemsY = sheet::Below(geometry.itemsY, sheet::RowHeight);
            return geometry;
        }())
    , _romBrowserController(romBrowserController)
    , _temporary(romBrowserController->IsTemporarySaveSelected(
        romBrowserController->GetTriggerFileInfo()))
{
    AddItem(I18n::Get(Str::DefaultSlot), "", MenuItemView::Layout::MenuIconRightWide);
    AddItem(I18n::Get(Str::TemporarySlot), "", MenuItemView::Layout::MenuIconRightWide);
    GetItem(ITEM_MAIN)->SetPlaysNavigationCue(true);
    GetItem(ITEM_TEMPORARY)->SetPlaysNavigationCue(true);

    // Plain text rows: the same 8 px inset and 16 px line as a menu row,
    // filled with the sheet surface so the paragraph frames itself cleanly.
    auto makeLabel = [&] (u32 maxChars)
    {
        auto label = Label2DView::CreateShared(sheet::ContentWidth - 16, sheet::RowHeight,
            maxChars, fontRepository->GetFont(FontType::Regular10));
        label->SetEllipsisStyle(LabelView::EllipsisStyle::Marquee);
        label->SetBackgroundColor(materialColorScheme->GetColor(
            md::sys::color::surfaceContainerLow));
        label->SetForegroundColor(materialColorScheme->onSurfaceVariant);
        AddChildTail(label.GetPointer());
        return label;
    };
    _descriptionLabel = makeLabel(128);
    _hintLabel = makeLabel(64);
}

void SaveBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);
    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _checkbox.Upload(*objVramManager);
    _checkbox.Apply(*GetItem(ITEM_MAIN), !_temporary);
    _checkbox.Apply(*GetItem(ITEM_TEMPORARY), _temporary);
}

void SaveBottomSheetView::Update()
{
    MenuSheetView::Update();

    const char* description = I18n::Get(
        _temporary ? Str::TemporarySlotDescription : Str::DefaultSlotDescription);
    if (description != _lastDescription)
    {
        _lastDescription = description;
        _descriptionLabel->SetText(description);
    }
    _hintLabel->SetText(_temporary ? I18n::Get(Str::CanOnlyOneGame) : "");

    _checkbox.Apply(*GetItem(ITEM_MAIN), !_temporary);
    _checkbox.Apply(*GetItem(ITEM_TEMPORARY), _temporary);
    GetItem(ITEM_MAIN)->SetStateText(_temporary ? "" : I18n::Get(Str::Selected));
    GetItem(ITEM_TEMPORARY)->SetStateText(_temporary ? I18n::Get(Str::Selected) : "");

    _descriptionLabel->SetPosition(_position.x + sheet::Border + 8,
        _position.y + MenuSheetView::DefaultGeometry().itemsY);
    _hintLabel->SetPosition(_position.x + sheet::Border + 8,
        _position.y + 64 + 2 * sheet::MenuRowHeight + sheet::Spacing);
}

void SaveBottomSheetView::Activate(int index)
{
    if (index == ITEM_MAIN && _temporary)
    {
        _temporary = false;
        PlayToggleCue(true);
    }
    else if (index == ITEM_TEMPORARY && !_temporary)
    {
        _temporary = true;
        PlayToggleCue(true);
    }
}

SharedPtr<View> SaveBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    if (currentFocus.GetPointer() == GetItem(ITEM_MAIN).GetPointer())
    {
        if (direction == FocusMoveDirection::Down)
            return GetItem(ITEM_TEMPORARY);
        return nullptr;
    }
    if (currentFocus.GetPointer() == GetItem(ITEM_TEMPORARY).GetPointer())
    {
        if (direction == FocusMoveDirection::Up)
            return GetItem(ITEM_MAIN);
        return nullptr;
    }
    return nullptr;
}

void SaveBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(GetItem(_temporary ? ITEM_TEMPORARY : ITEM_MAIN));
}

void SaveBottomSheetView::Close()
{
    _romBrowserController->SetSaveChoice(
        _romBrowserController->GetTriggerFileInfo(), _temporary);
    _romBrowserController->HideSave();
}

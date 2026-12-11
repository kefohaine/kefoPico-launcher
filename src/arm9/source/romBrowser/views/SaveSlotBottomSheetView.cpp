#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "checkboxChecked.h"
#include "checkboxUnchecked.h"
#include "gui/materialDesign.h"
#include "gui/FocusManager.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "romBrowser/views/SheetUtils.h"
#include "audio/UiSoundService.h"
#include "i18n/I18n.h"
#include "SaveSlotBottomSheetView.h"

SaveSlotBottomSheetView::SaveSlotBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::SaveSlot), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _romBrowserController(romBrowserController)
    , _temporary(romBrowserController->IsTemporarySaveSelected(
        romBrowserController->GetTriggerFileInfo()))
{
    AddItem("", nullptr, MenuItemView::Layout::MenuIconRight);
    GetItem(ITEM_DESCRIPTION)->SetEnabled(false);
    AddItem(I18n::Get(Str::MainSlot), "", MenuItemView::Layout::MenuIconRightWide);
    AddItem(I18n::Get(Str::TemporarySlot), "", MenuItemView::Layout::MenuIconRightWide);
    GetItem(ITEM_MAIN)->SetPlaysNavigationCue(true);
    GetItem(ITEM_TEMPORARY)->SetPlaysNavigationCue(true);

    // A plain label under the rows, to check that long text glides.
    _glideTestLabel = Label2DView::CreateShared(sheet::ContentWidth, sheet::RowHeight, 128,
        fontRepository->GetFont(FontType::Regular10));
    _glideTestLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Marquee);
    _glideTestLabel->SetText(
        "This is a long plain text field used to verify that overflowing text glides from right to left.");
    _glideTestLabel->SetBackgroundColor(materialColorScheme->GetColor(
        md::sys::color::surfaceContainerLow));
    _glideTestLabel->SetForegroundColor(materialColorScheme->onSurfaceVariant);
    AddChildTail(_glideTestLabel.GetPointer());
}

void SaveSlotBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);
    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _uncheckedIconVram = sheet::LoadSprite(*objVramManager,
        checkboxUncheckedTiles, checkboxUncheckedTilesLen);
    _checkedIconVram = sheet::LoadSprite(*objVramManager,
        checkboxCheckedTiles, checkboxCheckedTilesLen);
    GetItem(ITEM_MAIN)->SetIconVramOffset(
        _temporary ? _uncheckedIconVram : _checkedIconVram);
    GetItem(ITEM_TEMPORARY)->SetIconVramOffset(
        _temporary ? _checkedIconVram : _uncheckedIconVram);
    GetItem(ITEM_MAIN)->SetIconVisible(true);
    GetItem(ITEM_TEMPORARY)->SetIconVisible(true);
}

void SaveSlotBottomSheetView::Update()
{
    MenuSheetView::Update();

    const char* description = I18n::Get(
        _temporary ? Str::TemporarySlotDescription : Str::MainSlotDescription);
    if (description != _lastDescription)
    {
        _lastDescription = description;
        GetItem(ITEM_DESCRIPTION)->SetNameText(description);
    }
    GetItem(ITEM_MAIN)->SetIconVramOffset(
        _temporary ? _uncheckedIconVram : _checkedIconVram);
    GetItem(ITEM_TEMPORARY)->SetIconVramOffset(
        _temporary ? _checkedIconVram : _uncheckedIconVram);
    GetItem(ITEM_MAIN)->SetStateText(_temporary ? "" : I18n::Get(Str::Selected));
    GetItem(ITEM_TEMPORARY)->SetStateText(_temporary ? I18n::Get(Str::Selected) : "");
    _glideTestLabel->SetPosition(sheet::TitleX,
        _position.y + MenuSheetView::DefaultGeometry().itemsY +
            ITEM_COUNT * sheet::MenuRowHeight);
}

void SaveSlotBottomSheetView::Activate(int index)
{
    if (index == ITEM_MAIN && _temporary)
    {
        _temporary = false;
        PlayUiSound(UiSound::Action);
    }
    else if (index == ITEM_TEMPORARY && !_temporary)
    {
        _temporary = true;
        PlayUiSound(UiSound::Action);
    }
}

SharedPtr<View> SaveSlotBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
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

void SaveSlotBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(GetItem(_temporary ? ITEM_TEMPORARY : ITEM_MAIN));
}

void SaveSlotBottomSheetView::Close()
{
    _romBrowserController->SetSaveSlotChoice(
        _romBrowserController->GetTriggerFileInfo(), _temporary);
    _romBrowserController->HideSaveSlot();
}

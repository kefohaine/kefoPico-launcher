#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "checkboxChecked.h"
#include "checkboxUnchecked.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "romBrowser/views/SheetUtils.h"
#include "services/gamedata/IGameDataService.h"
#include "romBrowser/FileInfo.h"
#include "audio/UiSoundService.h"
#include "i18n/I18n.h"
#include "AttributesBottomSheetView.h"

AttributesBottomSheetView::AttributesBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Attributes), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _romBrowserController(romBrowserController)
{
    AddItem(I18n::Get(Str::FavoriteChip), "", MenuItemView::Layout::MenuIconRight, nullptr);
    AddItem(I18n::Get(Str::CompletedAction), "", MenuItemView::Layout::MenuIconRight, nullptr);

    const auto* entry = _romBrowserController->GetGameDataService()->GetEntry(
        _romBrowserController->GetTriggerFileInfo().GetFileName());
    _favorite = _initialFavorite = entry && entry->favorite;
    _completed = _initialCompleted = entry && entry->completed;
}

void AttributesBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);
    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _uncheckedIconVram = sheet::LoadSprite(*objVramManager,
        checkboxUncheckedTiles, checkboxUncheckedTilesLen);
    _checkedIconVram = sheet::LoadSprite(*objVramManager,
        checkboxCheckedTiles, checkboxCheckedTilesLen);
    GetItem(ITEM_FAVORITE)->SetIconVramOffset(
        _favorite ? _checkedIconVram : _uncheckedIconVram);
    GetItem(ITEM_COMPLETED)->SetIconVramOffset(
        _completed ? _checkedIconVram : _uncheckedIconVram);
    GetItem(ITEM_FAVORITE)->SetIconVisible(true);
    GetItem(ITEM_COMPLETED)->SetIconVisible(true);
}

void AttributesBottomSheetView::Update()
{
    MenuSheetView::Update();
    GetItem(ITEM_FAVORITE)->SetStateText(I18n::Get(_favorite ? Str::Yes : Str::No));
    GetItem(ITEM_COMPLETED)->SetStateText(I18n::Get(_completed ? Str::Yes : Str::No));
    GetItem(ITEM_FAVORITE)->SetIconVramOffset(
        _favorite ? _checkedIconVram : _uncheckedIconVram);
    GetItem(ITEM_COMPLETED)->SetIconVramOffset(
        _completed ? _checkedIconVram : _uncheckedIconVram);
}

void AttributesBottomSheetView::Activate(int index)
{
    if (index == ITEM_FAVORITE)
    {
        _favorite = !_favorite;
        if (_favorite)
            PlayUiSound(UiSound::Action);
    }
    else if (index == ITEM_COMPLETED)
    {
        _completed = !_completed;
        if (_completed)
            PlayUiSound(UiSound::Action);
    }
}

void AttributesBottomSheetView::Close()
{
    const auto& fileInfo = _romBrowserController->GetTriggerFileInfo();
    if (_favorite != _initialFavorite)
        _romBrowserController->ToggleFavorite(fileInfo, nullptr, false);
    if (_completed != _initialCompleted)
        _romBrowserController->ToggleCompleted(fileInfo, nullptr, false);
    _romBrowserController->HideAttributes();
}

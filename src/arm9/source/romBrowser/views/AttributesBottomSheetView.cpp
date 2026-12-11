#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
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
    _favorite = entry && entry->favorite;
    _completed = entry && entry->completed;
}

void AttributesBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);
    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _checkbox.Upload(*objVramManager);
    _checkbox.Apply(*GetItem(ITEM_FAVORITE), _favorite);
    _checkbox.Apply(*GetItem(ITEM_COMPLETED), _completed);
}

void AttributesBottomSheetView::Update()
{
    MenuSheetView::Update();
    GetItem(ITEM_FAVORITE)->SetStateText(I18n::Get(_favorite ? Str::Yes : Str::No));
    GetItem(ITEM_COMPLETED)->SetStateText(I18n::Get(_completed ? Str::Yes : Str::No));
    _checkbox.Apply(*GetItem(ITEM_FAVORITE), _favorite);
    _checkbox.Apply(*GetItem(ITEM_COMPLETED), _completed);
}

void AttributesBottomSheetView::Activate(int index)
{
    const auto& fileInfo = _romBrowserController->GetTriggerFileInfo();
    if (index == ITEM_FAVORITE)
    {
        _favorite = !_favorite;
        _romBrowserController->ToggleFavorite(fileInfo);
    }
    else if (index == ITEM_COMPLETED)
    {
        _completed = !_completed;
        _romBrowserController->ToggleCompleted(fileInfo);
    }
}

void AttributesBottomSheetView::Close()
{
    _romBrowserController->HideAttributes();
}

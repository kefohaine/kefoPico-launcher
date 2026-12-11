#include "common.h"
#include "i18n/I18n.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "checkboxChecked.h"
#include "checkboxUnchecked.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "romBrowser/views/SheetUtils.h"
#include "services/gamedata/IGameDataService.h"
#include "romBrowser/FileInfo.h"
#include "QuickActionsBottomSheetView.h"

QuickActionsBottomSheetView::QuickActionsBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::QuickActions), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _romBrowserController(romBrowserController)
{
    SetTitleEllipsisStyle(LabelView::EllipsisStyle::Marquee);
    AddItem(I18n::Get(Str::FavoriteChip), "", MenuItemView::Layout::Menu, nullptr);
    AddItem(I18n::Get(Str::Completed), "", MenuItemView::Layout::Menu, nullptr);
}

void QuickActionsBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _uncheckedIconVram = sheet::LoadSprite(*objVramManager,
        checkboxUncheckedTiles, checkboxUncheckedTilesLen);
    _checkedIconVram = sheet::LoadSprite(*objVramManager,
        checkboxCheckedTiles, checkboxCheckedTilesLen);
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        GetItem(i)->SetIconVramOffset(_uncheckedIconVram);
        GetItem(i)->SetIconVisible(true);
    }
}

void QuickActionsBottomSheetView::Update()
{
    MenuSheetView::Update();

    auto* gameData = _romBrowserController->GetGameDataService();
    u32 version = gameData->GetVersion();
    if (version != _dataVersion)
    {
        const auto* entry = gameData->GetEntry(
            _romBrowserController->GetTriggerFileInfo().GetFileName());
        _favorite = entry && entry->favorite;
        _completed = entry && entry->completed;
        _dataVersion = version;
        GetItem(ITEM_FAVORITE)->SetStateText(I18n::Get(_favorite ? Str::Yes : Str::No));
        GetItem(ITEM_COMPLETE)->SetStateText(I18n::Get(_completed ? Str::Yes : Str::No));
        GetItem(ITEM_FAVORITE)->SetIconVramOffset(
            _favorite ? _checkedIconVram : _uncheckedIconVram);
        GetItem(ITEM_COMPLETE)->SetIconVramOffset(
            _completed ? _checkedIconVram : _uncheckedIconVram);
    }
}

void QuickActionsBottomSheetView::Activate(int index)
{
    const auto& fileInfo = _romBrowserController->GetTriggerFileInfo();
    if (index == ITEM_FAVORITE)
        _romBrowserController->ToggleFavorite(fileInfo);
    else if (index == ITEM_COMPLETE)
        _romBrowserController->ToggleCompleted(fileInfo);
}

void QuickActionsBottomSheetView::Close()
{
    _romBrowserController->HideGameActions();
}

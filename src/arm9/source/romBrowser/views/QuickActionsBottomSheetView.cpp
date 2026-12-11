#include "common.h"
#include "i18n/I18n.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "checkboxChecked.h"
#include "hourglassIcon.h"
#include "checkboxUnchecked.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "romBrowser/views/SheetUtils.h"
#include "services/gamedata/IGameDataService.h"
#include "audio/UiSoundService.h"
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
    AddItem(I18n::Get(Str::FavoriteChip), "", MenuItemView::Layout::MenuIconRight, nullptr);
    AddItem(I18n::Get(Str::Completed), "", MenuItemView::Layout::MenuIconRight, nullptr);
    GetItem(ITEM_FAVORITE)->SetMutesNavigationCue(true);
    GetItem(ITEM_COMPLETED)->SetMutesNavigationCue(true);
    static const Icon kSpeedrunIcon = { hourglassIconTiles, hourglassIconTilesLen };
    AddItem(I18n::Get(Str::Speedrun), nullptr, MenuItemView::Layout::Menu, &kSpeedrunIcon);

    const char* speedrunGame = _romBrowserController->GetSpeedrunGame();
    if (speedrunGame[0] != 0 && strcmp(speedrunGame,
        _romBrowserController->GetTriggerFileInfo().GetFileName()) == 0)
    {
        AddItem(I18n::Get(Str::ManageSpeedrun), nullptr, MenuItemView::Layout::MenuIconRight);
        _hasManage = true;
    }

    const auto* entry = _romBrowserController->GetGameDataService()->GetEntry(
        _romBrowserController->GetTriggerFileInfo().GetFileName());
    _favorite = _initialFavorite = entry && entry->favorite;
    _completed = _initialCompleted = entry && entry->completed;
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
    GetItem(ITEM_FAVORITE)->SetIconVramOffset(_uncheckedIconVram);
    GetItem(ITEM_FAVORITE)->SetIconVisible(true);
    GetItem(ITEM_COMPLETED)->SetIconVramOffset(_uncheckedIconVram);
    GetItem(ITEM_COMPLETED)->SetIconVisible(true);
}

void QuickActionsBottomSheetView::Update()
{
    MenuSheetView::Update();

    GetItem(ITEM_FAVORITE)->SetStateText(I18n::Get(_favorite ? Str::Yes : Str::No));
    GetItem(ITEM_COMPLETED)->SetStateText(I18n::Get(_completed ? Str::Yes : Str::No));
    GetItem(ITEM_FAVORITE)->SetIconVramOffset(
        _favorite ? _checkedIconVram : _uncheckedIconVram);
    GetItem(ITEM_COMPLETED)->SetIconVramOffset(
        _completed ? _checkedIconVram : _uncheckedIconVram);
}

void QuickActionsBottomSheetView::Activate(int index)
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
    else if (index == ITEM_SPEEDRUN)
    {
        ApplyPending();
        _romBrowserController->ShowSpeedrun(_romBrowserController->GetTriggerFileInfo());
    }
    else if (index == ITEM_MANAGE && _hasManage)
    {
        ApplyPending();
        _romBrowserController->ShowManageSpeedrun(
            _romBrowserController->GetTriggerFileInfo());
    }
}

void QuickActionsBottomSheetView::ApplyPending()
{
    const auto& fileInfo = _romBrowserController->GetTriggerFileInfo();
    if (_favorite != _initialFavorite)
    {
        _initialFavorite = _favorite;
        _romBrowserController->ToggleFavorite(fileInfo, nullptr, false);
    }
    if (_completed != _initialCompleted)
    {
        _initialCompleted = _completed;
        _romBrowserController->ToggleCompleted(fileInfo, nullptr, false);
    }
}

void QuickActionsBottomSheetView::Close()
{
    // Apply only when the sheet closes, and without a second cue: the On press
    // already gave its feedback.
    ApplyPending();
    _romBrowserController->HideGameActions();
}

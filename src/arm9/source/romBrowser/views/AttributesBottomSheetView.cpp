#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "starMarker.h"
#include "checkMarker.h"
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
    static const Icon kFavoriteIcon = { starMarkerTiles, starMarkerTilesLen };
    static const Icon kCompletedIcon = { checkMarkerTiles, checkMarkerTilesLen };
    AddItem(I18n::Get(Str::FavoriteChip), "", MenuItemView::Layout::Menu, &kFavoriteIcon);
    AddItem(I18n::Get(Str::Completed), "", MenuItemView::Layout::Menu, &kCompletedIcon);

    const auto* entry = _romBrowserController->GetGameDataService()->GetEntry(
        _romBrowserController->GetTriggerFileInfo().GetFileName());
    _favorite = _initialFavorite = entry && entry->favorite;
    _completed = _initialCompleted = entry && entry->completed;
}

void AttributesBottomSheetView::Update()
{
    MenuSheetView::Update();
    GetItem(ITEM_FAVORITE)->SetStateText(I18n::Get(_favorite ? Str::Yes : Str::No));
    GetItem(ITEM_COMPLETED)->SetStateText(I18n::Get(_completed ? Str::Yes : Str::No));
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

#include "common.h"
#include "core/mini-printf.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "romBrowser/FileType/InternalFileInfo.h"
#include "romBrowser/viewModels/RomBrowserViewModel.h"
#include "romBrowser/FileInfoManager.h"
#include "services/gamedata/IGameDataService.h"
#include "i18n/I18n.h"
#include "../IRomBrowserController.h"
#include "RomManagerBottomSheetView.h"

RomManagerBottomSheetView::RomManagerBottomSheetView(IRomBrowserController* controller,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(controller->GetTriggerFileInfo().GetFileName(), materialColorScheme,
        fontRepository, Geometry { 16, 40, 20, sheet::ContentWidth })
    , _controller(controller)
    , _gameDataService(controller->GetGameDataService())
    , _fileInfo(controller->GetTriggerFileInfo())
{
    AddItem(I18n::Get(Str::Maker), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::FavoriteChip), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::Complete), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::LastPlayed), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::Combo), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::Saves), nullptr, MenuItemView::Layout::Menu);
}

const GameDataEntry* RomManagerBottomSheetView::GetEntry() const
{
    return _gameDataService ? _gameDataService->GetEntry(_fileInfo.GetFileName()) : nullptr;
}

const char* RomManagerBottomSheetView::GetGameCode() const
{
    const GameDataEntry* entry = GetEntry();
    return entry && entry->gameCode.GetString()[0] != 0 ? entry->gameCode.GetString() : nullptr;
}

void RomManagerBottomSheetView::Update()
{
    MenuSheetView::Update();

    // Use the browser's cached banner info; the sheet itself never touches the
    // card, so it cannot collide with the io thread's scan.
    if (!_infoApplied)
    {
        auto& viewModel = _controller->GetRomBrowserViewModel();
        int index = viewModel->GetSelectedItem();
        if (index >= 0)
        {
            auto& fileInfoManager = viewModel->GetFileInfoManager();
            if (fileInfoManager.IsFileInfoLoaded(index))
            {
                const InternalFileInfo* info = fileInfoManager.GetInternalFileInfo(index);
                const char* maker = info ? info->GetMakerCode() : nullptr;
                if (maker && maker[0])
                    mini_snprintf(_maker, sizeof(_maker), "%c%c", maker[0], maker[1]);
                _infoApplied = true;
            }
        }
    }

    const GameDataEntry* entry = GetEntry();
    GetItem(ITEM_MAKER)->SetStateText(_maker[0] ? _maker : "-");
    GetItem(ITEM_FAVORITE)->SetStateText(I18n::Get(entry && entry->favorite ? Str::On : Str::Off));
    GetItem(ITEM_COMPLETE)->SetStateText(I18n::Get(entry && entry->completed ? Str::On : Str::Off));

    char value[24];
    const char* lastPlayed = entry ? entry->lastPlayed.GetString() : "";
    if (strlen(lastPlayed) >= 10)
        mini_snprintf(value, sizeof(value), "%.10s", lastPlayed);
    else
        mini_snprintf(value, sizeof(value), "%s", I18n::Get(Str::Never));
    GetItem(ITEM_LAST_PLAYED)->SetStateText(value);

    mini_snprintf(value, sizeof(value), "%ux", entry ? entry->launchCount : 0);
    GetItem(ITEM_COMBO)->SetStateText(value);
}

void RomManagerBottomSheetView::Activate(int index)
{
    if (index == ITEM_FAVORITE)
        _controller->ToggleFavorite(_fileInfo, GetGameCode());
    else if (index == ITEM_COMPLETE)
        _controller->ToggleCompleted(_fileInfo, GetGameCode());
    else if (index == ITEM_SAVES)
        _controller->ShowSaves();
}

void RomManagerBottomSheetView::Close()
{
    _controller->HideRomManager();
}

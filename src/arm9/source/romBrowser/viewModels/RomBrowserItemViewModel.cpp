#include "common.h"
#include "romBrowser/IRomBrowserController.h"
#include "RomBrowserViewModel.h"
#include "romBrowser/FileType/Nds/NdsFileType.h"
#include "services/gamedata/IGameDataService.h"
#include "audio/UiSoundService.h"
#include "RomBrowserItemViewModel.h"

void RomBrowserItemViewModel::Activate()
{
    if (_index >= 0)
    {
        auto& fileInfoManager = _romBrowserController->GetRomBrowserViewModel()->GetFileInfoManager();
        const auto& item = fileInfoManager.GetItem(_index);
        if (_romBrowserController->IsPickingCheat())
        {
            if (item.GetFileType()->GetClassification() == FileTypeClassification::Folder)
                _romBrowserController->NavigateToPath(item.GetFileName());
            else
                _romBrowserController->CompleteCheatPick(item);
            return;
        }
        if (item.GetFileType()->GetClassification() == FileTypeClassification::Folder)
        {
            PlayUiSound(UiSound::Action);
            _romBrowserController->NavigateToPath(item.GetFileName());
        }
        else
        {
            _romBrowserController->LaunchFile(item, GetGameCode(fileInfoManager));
        }
    }
}

void RomBrowserItemViewModel::ToggleFavorite()
{
    if (_romBrowserController->IsPickingCheat())
        return;
    if (_index >= 0)
    {
        auto& fileInfoManager = _romBrowserController->GetRomBrowserViewModel()->GetFileInfoManager();
        const auto& item = fileInfoManager.GetItem(_index);
        if (item.GetFileType()->GetClassification() == FileTypeClassification::Game)
        {
            _romBrowserController->ToggleFavorite(item, GetGameCode(fileInfoManager));
        }
    }
}

void RomBrowserItemViewModel::ToggleCompleted()
{
    if (_index >= 0)
    {
        auto& fileInfoManager = _romBrowserController->GetRomBrowserViewModel()->GetFileInfoManager();
        const auto& item = fileInfoManager.GetItem(_index);
        if (item.GetFileType()->GetClassification() == FileTypeClassification::Game)
        {
            _romBrowserController->ToggleCompleted(item, GetGameCode(fileInfoManager));
        }
    }
}

const char* RomBrowserItemViewModel::GetGameCode(FileInfoManager& fileInfoManager) const
{
    if (!fileInfoManager.IsFileInfoLoaded(_index))
        return nullptr;
    const auto* info = fileInfoManager.GetInternalFileInfo(_index);
    return info ? info->GetGameCode() : nullptr;
}

void RomBrowserItemViewModel::RefreshBadges() const
{
    u32 version = _romBrowserController->GetGameDataService()->GetVersion();
    if (version == _badgeVersion && _index == _badgeIndex)
        return;
    _badgeVersion = version;
    _badgeIndex = _index;
    _favorite = _completed = _mostPlayed = _isNew = false;
    if (_index < 0 || !_romBrowserController->GetRomBrowserViewModel().IsValid())
        return;
    const auto& fileInfoManager = _romBrowserController->GetRomBrowserViewModel()->GetFileInfoManager();
    const auto& item = fileInfoManager.GetItem(_index);
    if (item.GetFileType()->GetClassification() != FileTypeClassification::Game)
        return;
    const auto* entry = _romBrowserController->GetGameDataService()->GetEntry(item.GetFileName());
    if (entry)
    {
        _favorite = entry->favorite;
        _completed = entry->completed;
    }
    _isNew = !entry || entry->launchCount == 0;
    _mostPlayed = _romBrowserController->IsMostPlayedGame(item.GetFileName());
}

bool RomBrowserItemViewModel::IsFavorite() const
{
    RefreshBadges();
    return _favorite;
}

bool RomBrowserItemViewModel::IsCompleted() const
{
    RefreshBadges();
    return _completed;
}

bool RomBrowserItemViewModel::IsMostPlayed() const
{
    RefreshBadges();
    return _mostPlayed;
}

bool RomBrowserItemViewModel::IsNew() const
{
    RefreshBadges();
    return _isNew;
}

void RomBrowserItemViewModel::ShowGameActions()
{
    if (_romBrowserController->IsPickingCheat())
        return;
    if (_index >= 0)
    {
        const auto& item = _romBrowserController->GetRomBrowserViewModel()->GetFileInfoManager().GetItem(_index);
        if (item.GetFileType()->GetClassification() == FileTypeClassification::Game)
            _romBrowserController->ShowGameActions(item);
    }
}

void RomBrowserItemViewModel::ShowGameInfo()
{
    if (_index >= 0)
    {
        const auto& item = _romBrowserController->GetRomBrowserViewModel()->GetFileInfoManager().GetItem(_index);
        if (item.GetFileType() == &NdsFileType::sInstance)
        {
            _romBrowserController->ShowGameInfo(item);
        }
    }
}

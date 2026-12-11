#include "common.h"
#include <algorithm>
#include "romBrowser/FileType/Nds/NdsFileType.h"
#include "RomBrowserViewModel.h"

RomBrowserViewModel::RomBrowserViewModel(IRomBrowserController* romBrowserController, const char* initialSelectedFileName)
    : _romBrowserController(romBrowserController)
{
    SdFolderFilterSortParams filterSortParams;
    switch (romBrowserController->GetRomBrowserDisplaySettings().sortMode)
    {
        case RomBrowserSortMode::NameAscending:
        default:
        {
            filterSortParams = SdFolderFilterSortParams(
                SdFolderSortType::Name, SdFolderSortDirection::Ascending, false);
            break;
        }
        case RomBrowserSortMode::NameDescending:
        {
            filterSortParams = SdFolderFilterSortParams(
                SdFolderSortType::Name, SdFolderSortDirection::Descending, false);
            break;
        }
        case RomBrowserSortMode::LastModified:
        {
            filterSortParams = SdFolderFilterSortParams(
                SdFolderSortType::LastModified, SdFolderSortDirection::Descending, false);
            break;
        }
        case RomBrowserSortMode::RecentlyPlayed:
        {
            filterSortParams = SdFolderFilterSortParams(
                SdFolderSortType::LastPlayed, SdFolderSortDirection::Descending, false);
            break;
        }
        case RomBrowserSortMode::ReleaseDate:
        {
            filterSortParams = SdFolderFilterSortParams(
                SdFolderSortType::ReleaseDate, SdFolderSortDirection::Descending, false);
            break;
        }
    }
    bool pickingCheat = romBrowserController->IsPickingCheat();
    filterSortParams.favoritesFilter = !pickingCheat && romBrowserController->IsFavoritesFilterEnabled();
    filterSortParams.completedFilter = !pickingCheat && romBrowserController->IsCompletedFilterEnabled();
    filterSortParams.newFilter = !pickingCheat && romBrowserController->IsNewFilterEnabled();
    filterSortParams.hideEmptyFolders = !pickingCheat &&
        romBrowserController->GetRomBrowserDisplaySettings().hideEmptyFolders;
    filterSortParams.hideSavesFolders = !pickingCheat;
    filterSortParams.hideSystemEntries = !pickingCheat && romBrowserController->IsAtRoot();
    filterSortParams.includeUnknownFiles = pickingCheat;
    filterSortParams.gameDataService = romBrowserController->GetGameDataService();
    u64 startTick = gTickCounter.GetValue();
    const auto& sdFolder = romBrowserController->GetSdFolder();
    u32 filteredCount;
    auto sortedFilteredFiles = sdFolder.FilterAndSort(filterSortParams, filteredCount);
    u64 endTick = gTickCounter.GetValue();
    LOG_DEBUG("Filter + sort took: %d us\n", (u32)TickCounter::TicksToMicroSeconds(endTick - startTick));
    _fileInfoManager = std::make_unique<FileInfoManager>(std::move(sortedFilteredFiles),
        filteredCount, _romBrowserController->GetCoverRepository(), _romBrowserController->GetIconRepository(),
        _romBrowserController->GetBannerRepository());
    _selectedItem = _fileInfoManager->GetItemIndex(initialSelectedFileName);
}

void RomBrowserViewModel::NavigateUp()
{
    _romBrowserController->NavigateUp();
}

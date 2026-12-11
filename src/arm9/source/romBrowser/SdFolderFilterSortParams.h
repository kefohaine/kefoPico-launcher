#pragma once
#include "SdFolderSortType.h"
#include "SdFolderSortDirection.h"

class IGameDataService;

class SdFolderFilterSortParams
{
public:
    SdFolderSortType sortType = SdFolderSortType::Name;
    SdFolderSortDirection sortDirection = SdFolderSortDirection::Ascending;
    bool includeHiddenFiles = false;
    /// @brief On filters. A game is kept when it matches at least one of them;
    ///        with none on, nothing is filtered. Requires gameDataService.
    bool favoritesFilter = false;
    bool completedFilter = false;
    bool newFilter = false;
    /// @brief When true, folders with no visible content are dropped. Relies
    ///        on FileInfo::IsEmptyFolder() already being populated (see
    ///        SdFolderFactory::HasVisibleContent) - this flag itself does no SD
    ///        access. That answer ignores enabled filters on
    ///        purpose, so it stays valid when a filter is toggled without
    ///        reloading the folder.
    bool hideEmptyFolders = false;
    /// @brief When true, folders named "saves" are dropped: with the saves folder setting
    ///        on they hold save files the browser has nothing to show for.
    bool hideSavesFolders = false;
    /// @brief When true (at the drive root), the launcher's own folder and boot
    ///        file are dropped from the listing.
    bool hideSystemEntries = false;
    /// @brief Keeps files with no registered type; the cheat picker needs them.
    bool includeUnknownFiles = false;
    const IGameDataService* gameDataService = nullptr;

    SdFolderFilterSortParams() { }

    SdFolderFilterSortParams(SdFolderSortType sortType, SdFolderSortDirection sortDirection, bool includeHiddenFiles)
        : sortType(sortType), sortDirection(sortDirection), includeHiddenFiles(includeHiddenFiles) { }
};

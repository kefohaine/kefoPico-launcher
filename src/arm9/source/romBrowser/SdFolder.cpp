#include "common.h"
#include <string.h>
#include <algorithm>
#include "services/gamedata/IGameDataService.h"
#include "SdFolder.h"

SdFolder::SdFolder(FileInfo** files, int fileCount)
    : _files(files), _fileCount(fileCount) { }

SdFolder::~SdFolder()
{
    for (int i = 0; i < _fileCount; i++)
        delete _files[i];
    free(_files);
}

std::unique_ptr<const FileInfo*[]> SdFolder::FilterAndSort(
    const SdFolderFilterSortParams& filterSortParams, u32& resultCount) const
{
    auto sortedFilteredFiles = std::make_unique<const FileInfo*[]>(_fileCount);
    u32 filteredCount = 0;
    for (int i = 0; i < _fileCount; i++)
    {
        const FileInfo* file = _files[i];
        bool isHidden = file->GetFileName()[0] == '.' || file->IsHidden();
        auto classification = file->GetFileType()->GetClassification();
        if ((classification == FileTypeClassification::Unknown &&
                !filterSortParams.includeUnknownFiles) ||
            (isHidden && !filterSortParams.includeHiddenFiles))
        {
            continue;
        }
        if (filterSortParams.hideSavesFolders && classification == FileTypeClassification::Folder &&
            !strcasecmp(file->GetFileName(), "saves"))
        {
            continue;
        }
        if (filterSortParams.hideSystemEntries &&
            ((classification == FileTypeClassification::Folder &&
                !strcasecmp(file->GetFileName(), "_pico")) ||
             !strcasecmp(file->GetFileName(), "_picoboot.nds")))
        {
            continue;
        }
        bool anyFilter = filterSortParams.favoritesFilter || filterSortParams.completedFilter ||
            filterSortParams.newFilter;
        if (anyFilter && filterSortParams.gameDataService &&
            classification != FileTypeClassification::Folder)
        {
            const auto* entry = filterSortParams.gameDataService->GetEntry(file->GetFileName());
            bool favorite = entry && entry->favorite;
            bool completed = entry && entry->completed;
            bool isNew = !entry || entry->launchCount == 0;
            bool matches = (filterSortParams.favoritesFilter && favorite) ||
                (filterSortParams.completedFilter && completed) ||
                (filterSortParams.newFilter && isNew);
            if (!matches)
                continue;
        }
        if (filterSortParams.hideEmptyFolders &&
            classification == FileTypeClassification::Folder && file->IsEmptyFolder())
        {
            continue;
        }
        sortedFilteredFiles[filteredCount++] = file;
    }
    std::sort(sortedFilteredFiles.get(), sortedFilteredFiles.get() + filteredCount,
        [filterSortParams] (const FileInfo*& a, const FileInfo*& b)
        {
            bool result = true;
            if (CompareClassification(a, b, result))
                return result;

            auto sortType = filterSortParams.sortType;
            auto sortDirection = filterSortParams.sortDirection;
            if (a->GetFileType()->GetClassification() == FileTypeClassification::Folder &&
                b->GetFileType()->GetClassification() == FileTypeClassification::Folder)
            {
                if (sortType != SdFolderSortType::Name)
                {
                    sortType = SdFolderSortType::Name;
                    sortDirection = SdFolderSortDirection::Ascending;
                }
            }
            switch (sortType)
            {
                case SdFolderSortType::LastPlayed:
                {
                    // Most recent first, with never-played games last whatever
                    // the direction says; ties stay alphabetical.
                    const auto* gameData = filterSortParams.gameDataService;
                    const auto* entryA = gameData ? gameData->GetEntry(a->GetFileName()) : nullptr;
                    const auto* entryB = gameData ? gameData->GetEntry(b->GetFileName()) : nullptr;
                    const char* playedA = entryA ? entryA->lastPlayed.GetString() : "";
                    const char* playedB = entryB ? entryB->lastPlayed.GetString() : "";
                    bool hasA = playedA[0] != 0;
                    bool hasB = playedB[0] != 0;
                    if (hasA != hasB)
                        return hasA;
                    if (hasA)
                    {
                        int cmp = strcmp(playedA, playedB);
                        if (cmp != 0)
                            return cmp > 0;
                    }
                    return CompareName(a, b);
                }
                case SdFolderSortType::ReleaseDate:
                {
                    // Most recent first; games without a date last; ties by name.
                    const auto* gameData = filterSortParams.gameDataService;
                    const auto* entryA = gameData ? gameData->GetEntry(a->GetFileName()) : nullptr;
                    const auto* entryB = gameData ? gameData->GetEntry(b->GetFileName()) : nullptr;
                    const char* dateA = entryA ? entryA->releaseDate.GetString() : "";
                    const char* dateB = entryB ? entryB->releaseDate.GetString() : "";
                    bool hasA = dateA[0] != 0;
                    bool hasB = dateB[0] != 0;
                    if (hasA != hasB)
                        return hasA;
                    if (hasA)
                    {
                        int cmp = strcmp(dateA, dateB);
                        if (cmp != 0)
                            return cmp > 0;
                    }
                    return CompareName(a, b);
                }
                case SdFolderSortType::Name:
                default:
                {
                    result = CompareName(a, b);
                    break;
                }
            }
            return sortDirection == SdFolderSortDirection::Ascending ? result : !result;
        });
    resultCount = filteredCount;
    return sortedFilteredFiles;
}

bool SdFolder::CompareClassification(const FileInfo* a, const FileInfo* b, bool& result)
{
    auto aClassification = a->GetFileType()->GetClassification();
    auto bClassification = b->GetFileType()->GetClassification();
    if (aClassification == bClassification)
        return false;

    if (aClassification == FileTypeClassification::Folder)
    {
        result = true;
        return true;
    }
    else if (bClassification == FileTypeClassification::Folder)
    {
        result = false;
        return true;
    }

    return false;
}

bool SdFolder::CompareName(const FileInfo* a, const FileInfo* b)
{
    return strcasecmp(a->GetFileName(), b->GetFileName()) < 0;
}

void SdFolder::SortByNameInPlace()
{
    std::sort(_files, _files + _fileCount, CompareName);
}

const FileInfo* SdFolder::BinarySearch(const char* fileName) const
{
    if (_fileCount != 0)
    {
        const auto file = std::lower_bound(_files, _files + _fileCount, fileName,
            [] (const FileInfo* entry, const char* value)
            {
                return strcasecmp(entry->GetFileName(), value) < 0;
            });

        if (file != _files + _fileCount && !strcasecmp((*file)->GetFileName(), fileName))
        {
            return *file;
        }
    }

    return nullptr;
}

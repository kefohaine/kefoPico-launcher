#include "common.h"
#include <stdlib.h>
#include <string.h>
#include "core/mini-printf.h"
#include "fat/Directory.h"
#include "fat/File.h"
#include "../FileType/Nds/ndsBanner.h"
#include "core/task/TaskQueue.h"
#include "services/gamedata/IGameDataService.h"
#include "services/settings/RomBrowserSortMode.h"
#include "LibraryViewModel.h"

namespace
{
    struct PendingDir
    {
        char path[256];
    };

    LibraryGame* sGames = nullptr;
    u32 sCount = 0;
    u32 sCapacity = 0;
    volatile bool sDone = false;
    volatile bool sRunning = false;

    void Utf16ToUtf8(const char16_t* source, char* destination, u32 destinationLength)
    {
        u32 out = 0;
        for (u32 i = 0; source[i] != 0 && out + 1 < destinationLength; i++)
        {
            u32 codepoint = source[i];
            if (codepoint >= 0xD800 && codepoint <= 0xDBFF &&
                source[i + 1] >= 0xDC00 && source[i + 1] <= 0xDFFF)
            {
                codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (source[i + 1] - 0xDC00);
                i++;
            }
            if (codepoint < 0x80)
            {
                destination[out++] = (char)codepoint;
            }
            else if (codepoint < 0x800)
            {
                destination[out++] = (char)(0xC0 | (codepoint >> 6));
                destination[out++] = (char)(0x80 | (codepoint & 0x3F));
            }
            else if (codepoint < 0x10000)
            {
                destination[out++] = (char)(0xE0 | (codepoint >> 12));
                destination[out++] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
                destination[out++] = (char)(0x80 | (codepoint & 0x3F));
            }
            else
            {
                destination[out++] = (char)(0xF0 | (codepoint >> 18));
                destination[out++] = (char)(0x80 | ((codepoint >> 12) & 0x3F));
                destination[out++] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
                destination[out++] = (char)(0x80 | (codepoint & 0x3F));
            }
        }
        destination[out] = 0;
    }

    void ReadGameTitle(const char* path, char* title, u32 titleLength)
    {
        title[0] = 0;
        File file;
        if (file.Open(path, FA_READ | FA_OPEN_EXISTING) != FR_OK)
            return;
        u32 bannerOffset = 0;
        if (file.Seek(0x68) != FR_OK || !file.ReadExact(&bannerOffset, sizeof(bannerOffset)) ||
            bannerOffset == 0)
        {
            return;
        }
        char16_t rawTitle[128];
        static const u32 kTitleOffsets[] =
        {
            NDS_BANNER_TITLE_LANGUAGE_ENGLISH,
            NDS_BANNER_TITLE_LANGUAGE_JAPANESE
        };
        for (u32 language : kTitleOffsets)
        {
            u32 offset = bannerOffset + 0x240 + language * 0x100;
            if (file.Seek(offset) != FR_OK || !file.ReadExact(rawTitle, sizeof(rawTitle)))
                return;
            if (rawTitle[0] != 0)
            {
                Utf16ToUtf8(rawTitle, title, titleLength);
                return;
            }
        }
    }

    void AddGame(const char* fileName, const char* path,
        const GameDataEntry* entry, u16 fdate, u16 ftime)
    {
        if (sCount == sCapacity)
        {
            u32 newCapacity = sCapacity == 0 ? 128 : sCapacity * 2;
            auto* newGames = new LibraryGame[newCapacity];
            if (sGames)
            {
                memcpy(newGames, sGames, sCount * sizeof(LibraryGame));
                delete[] sGames;
            }
            sGames = newGames;
            sCapacity = newCapacity;
        }

        LibraryGame& game = sGames[sCount++];
        strncpy(game.fileName, fileName, sizeof(game.fileName) - 1);
        game.fileName[sizeof(game.fileName) - 1] = 0;
        ReadGameTitle(path, game.title, sizeof(game.title));
        if (game.title[0] == 0)
        {
            strncpy(game.title, fileName, sizeof(game.title) - 1);
            game.title[sizeof(game.title) - 1] = 0;
            char* extension = strrchr(game.title, '.');
            if (extension)
                *extension = 0;
        }
        strncpy(game.path, path, sizeof(game.path) - 1);
        game.path[sizeof(game.path) - 1] = 0;
        game.favorite = entry && entry->favorite;
        game.completed = entry && entry->completed;
        game.played = entry && entry->launchCount > 0;
        game.launchCount = entry ? entry->launchCount : 0;
        game.lastPlayed[0] = 0;
        if (entry && entry->lastPlayed.GetString()[0] != 0)
        {
            strncpy(game.lastPlayed, entry->lastPlayed.GetString(), sizeof(game.lastPlayed) - 1);
            game.lastPlayed[sizeof(game.lastPlayed) - 1] = 0;
        }
        game.fdate = fdate;
        game.ftime = ftime;
    }

    RomBrowserSortMode sSortMode;

    int CompareGamesForMode(const void* a, const void* b)
    {
        const auto& ga = *(const LibraryGame*)a;
        const auto& gb = *(const LibraryGame*)b;
        switch (sSortMode)
        {
            case RomBrowserSortMode::NameDescending:
            {
                int order = strcasecmp(ga.fileName, gb.fileName);
                if (order == 0)
                    order = strcmp(ga.path, gb.path);
                return -order;
            }
            case RomBrowserSortMode::LastModified:
            {
                u32 ta = ((u32)ga.fdate << 16) | ga.ftime;
                u32 tb = ((u32)gb.fdate << 16) | gb.ftime;
                if (ta != tb)
                    return ta > tb ? -1 : 1;
                return strcasecmp(ga.fileName, gb.fileName);
            }
            case RomBrowserSortMode::RecentlyPlayed:
            {
                bool hasA = ga.lastPlayed[0] != 0;
                bool hasB = gb.lastPlayed[0] != 0;
                if (hasA != hasB)
                    return hasA ? -1 : 1;
                if (hasA)
                {
                    int order = strcmp(ga.lastPlayed, gb.lastPlayed);
                    if (order != 0)
                        return -order;
                }
                return strcasecmp(ga.fileName, gb.fileName);
            }
            case RomBrowserSortMode::NameAscending:
            default:
            {
                int order = strcasecmp(ga.fileName, gb.fileName);
                return order != 0 ? order : strcmp(ga.path, gb.path);
            }
        }
    }

    void Scan(IRomBrowserController* controller)
    {
        PendingDir* pending = new PendingDir[64];
        u32 pendingCount = 0;
        u32 pendingCapacity = 64;
        strcpy(pending[pendingCount++].path, "/");

        while (pendingCount != 0)
        {
            PendingDir current = pending[--pendingCount];

            Directory directory;
            if (directory.Open(current.path) != FR_OK)
                continue;

            FILINFO fileInfo;
            while (directory.Read(&fileInfo) == FR_OK && fileInfo.fname[0] != 0)
            {
                if (fileInfo.fname[0] == '.')
                    continue;

                char path[256];
                if (strlen(current.path) + 1 + strlen(fileInfo.fname) + 1 > sizeof(path))
                    continue;
                if (strcmp(current.path, "/") == 0)
                    mini_snprintf(path, sizeof(path), "/%s", fileInfo.fname);
                else
                    mini_snprintf(path, sizeof(path), "%s/%s", current.path, fileInfo.fname);

                if (fileInfo.fattrib & AM_DIR)
                {
                    if (pendingCount == pendingCapacity)
                    {
                        u32 newCapacity = pendingCapacity * 2;
                        auto* newPending = new PendingDir[newCapacity];
                        memcpy(newPending, pending, pendingCount * sizeof(PendingDir));
                        delete[] pending;
                        pending = newPending;
                        pendingCapacity = newCapacity;
                    }
                    strcpy(pending[pendingCount++].path, path);
                }
                else if (strcasecmp(fileInfo.fname, "_picoboot.nds") != 0 &&
                    controller->IsGameFile(fileInfo.fname))
                {
                    AddGame(fileInfo.fname, path,
                        controller->GetGameDataService()->GetEntry(fileInfo.fname),
                        fileInfo.fdate, fileInfo.ftime);
                }
            }
        }

        delete[] pending;
    }
}

LibraryViewModel::LibraryViewModel(IRomBrowserController* romBrowserController)
    : _romBrowserController(romBrowserController)
{
    if (!sRunning)
    {
        delete[] sGames;
        sGames = nullptr;
        sCount = 0;
        sCapacity = 0;
        sDone = false;
        sRunning = true;
        auto* controller = _romBrowserController;
        _romBrowserController->GetIoTaskQueue()->Enqueue([controller] (const vu8& cancelRequested)
        {
            Scan(controller);
            asm volatile("" ::: "memory");
            sDone = true;
            sRunning = false;
            return TaskResult<void>::Completed();
        });
    }
}

bool LibraryViewModel::Poll()
{
    if (_done || !sDone)
        return false;
    asm volatile("" ::: "memory");
    _done = true;

    sSortMode = _romBrowserController->GetRomBrowserDisplaySettings().sortMode;
    qsort(sGames, sCount, sizeof(LibraryGame), CompareGamesForMode);

    // The most launched game is always the first row, leaving the rest in the
    // browser's current sort order.
    _hasMostPlayed = false;
    if (sCount > 0)
    {
        u32 best = 0;
        for (u32 i = 1; i < sCount; i++)
        {
            if (sGames[i].launchCount > sGames[best].launchCount ||
                (sGames[i].launchCount == sGames[best].launchCount &&
                    sGames[i].launchCount > 0 &&
                    strcasecmp(sGames[i].fileName, sGames[best].fileName) < 0))
            {
                best = i;
            }
        }
        if (sGames[best].launchCount > 0)
        {
            _hasMostPlayed = true;
            if (best != 0)
            {
                LibraryGame pinned = sGames[best];
                memmove(&sGames[1], &sGames[0], best * sizeof(LibraryGame));
                sGames[0] = pinned;
            }
        }
    }

    _gameCount = sCount;
    for (u32 i = 0; i < sCount; i++)
    {
        if (sGames[i].played)
            _playedCount++;
        if (sGames[i].favorite)
            _favoriteCount++;
        if (sGames[i].completed)
            _completedCount++;
    }
    return true;
}

bool LibraryViewModel::IsScanning() const
{
    return !sDone;
}

u32 LibraryViewModel::GetGameCount() const
{
    return _gameCount;
}

const LibraryGame& LibraryViewModel::GetGame(u32 index) const
{
    return sGames[index];
}

void LibraryViewModel::ToggleFavorite(u32 index)
{
    if (index >= sCount)
        return;
    LibraryGame& game = sGames[index];
    game.favorite = !game.favorite;
    auto gameDataService = _romBrowserController->GetGameDataService();
    gameDataService->ToggleFavorite(game.fileName, nullptr, game.path);
    gameDataService->SaveAsync(_romBrowserController->GetIoTaskQueue());
}

void LibraryViewModel::ToggleCompleted(u32 index)
{
    if (index >= sCount)
        return;
    LibraryGame& game = sGames[index];
    game.completed = !game.completed;
    auto gameDataService = _romBrowserController->GetGameDataService();
    gameDataService->ToggleCompleted(game.fileName, nullptr, game.path);
    gameDataService->SaveAsync(_romBrowserController->GetIoTaskQueue());
}

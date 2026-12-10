#include "common.h"
#include <stdlib.h>
#include <string.h>
#include "core/mini-printf.h"
#include "fat/Directory.h"
#include "fat/File.h"
#include "../FileType/Nds/ndsBanner.h"
#include "core/task/TaskQueue.h"
#include "services/gamedata/IGameDataService.h"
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
    bool sStarted = false;
    volatile bool sCancelRequested = false;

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
        const GameDataEntry* entry)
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
    }

    void Scan(IRomBrowserController* controller)
    {
        PendingDir* pending = new PendingDir[64];
        u32 pendingCount = 0;
        u32 pendingCapacity = 64;
        strcpy(pending[pendingCount++].path, "/");

        while (pendingCount != 0)
        {
            if (sCancelRequested)
                break;
            PendingDir current = pending[--pendingCount];

            Directory directory;
            if (directory.Open(current.path) != FR_OK)
                continue;

            FILINFO fileInfo;
            while (directory.Read(&fileInfo) == FR_OK && fileInfo.fname[0] != 0)
            {
                if (sCancelRequested)
                    break;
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
                        controller->GetGameDataService()->GetEntry(fileInfo.fname));
                }
            }
        }

        delete[] pending;
    }
}

LibraryViewModel::LibraryViewModel(IRomBrowserController* romBrowserController)
    : _romBrowserController(romBrowserController)
{
    Prefetch(romBrowserController);
}

void LibraryViewModel::Prefetch(IRomBrowserController* romBrowserController)
{
    if (!sRunning && !sStarted)
    {
        sStarted = true;
        sCancelRequested = false;
        delete[] sGames;
        sGames = nullptr;
        sCount = 0;
        sCapacity = 0;
        sDone = false;
        sRunning = true;
        auto* controller = romBrowserController;
        romBrowserController->GetIoTaskQueue()->Enqueue([controller] (const vu8& cancelRequested)
        {
            Scan(controller);
            asm volatile("" ::: "memory");
            sDone = true;
            sRunning = false;
            return TaskResult<void>::Completed();
        });
    }
}

void LibraryViewModel::CancelPrefetch()
{
    if (!sRunning)
        return;
    // The scan checks this between entries; the process switch then only waits
    // for the current read instead of the whole card.
    sCancelRequested = true;
    sStarted = false;
}

bool LibraryViewModel::Poll(){
    if (_done || !sDone)
        return false;
    asm volatile("" ::: "memory");
    _done = true;

    // The file list is scanned once at boot, but favorites, completed marks
    // and play counts are refreshed from the game data service every time the
    // sheet opens, so they reflect changes made since boot.
    IGameDataService* gameDataService = _romBrowserController->GetGameDataService();
    for (u32 i = 0; i < sCount; i++)
    {
        const GameDataEntry* entry = gameDataService->GetEntry(sGames[i].fileName);
        sGames[i].favorite = entry && entry->favorite;
        sGames[i].completed = entry && entry->completed;
        sGames[i].played = entry && entry->launchCount > 0;
        sGames[i].launchCount = entry ? entry->launchCount : 0;
    }

    _hasMostPlayed = false;
    _mostPlayedIndex = 0;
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
            _mostPlayedIndex = best;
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

const LibraryGame* LibraryViewModel::GetMostPlayed() const
{
    return _hasMostPlayed ? &sGames[_mostPlayedIndex] : nullptr;
}

void LibraryViewModel::LaunchMostPlayed()
{
    if (_hasMostPlayed)
        _romBrowserController->LaunchGameFromLibrary(sGames[_mostPlayedIndex].path);
}

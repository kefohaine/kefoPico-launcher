#include "common.h"
#include <stdlib.h>
#include <string.h>
#include "core/mini-printf.h"
#include "fat/Directory.h"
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
        strncpy(game.path, path, sizeof(game.path) - 1);
        game.path[sizeof(game.path) - 1] = 0;
        game.favorite = entry && entry->favorite;
        game.completed = entry && entry->completed;
        game.played = entry && entry->launchCount > 0;
    }

    int CompareGames(const void* a, const void* b)
    {
        const auto& ga = *(const LibraryGame*)a;
        const auto& gb = *(const LibraryGame*)b;
        int nameOrder = strcasecmp(ga.fileName, gb.fileName);
        return nameOrder != 0 ? nameOrder : strcmp(ga.path, gb.path);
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
                        controller->GetGameDataService()->GetEntry(fileInfo.fname));
                }
            }
        }

        delete[] pending;
        qsort(sGames, sCount, sizeof(LibraryGame), CompareGames);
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

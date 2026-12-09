#include "common.h"
#include <algorithm>
#include <string.h>
#include "core/mini-printf.h"
#include "fat/Directory.h"
#include "core/task/TaskQueue.h"
#include "LibraryViewModel.h"

namespace
{
    struct PendingDir
    {
        char path[256];
    };

    void BuildPath(char* dst, size_t dstSize, const char* dir, const char* name)
    {
        if (strcmp(dir, "/") == 0)
            mini_snprintf(dst, dstSize, "/%s", name);
        else
            mini_snprintf(dst, dstSize, "%s/%s", dir, name);
    }

    void Scan(IRomBrowserController* controller, std::vector<LibraryGame>& games)
    {
        std::vector<PendingDir> pending;
        PendingDir root;
        strcpy(root.path, "/");
        pending.push_back(root);

        while (!pending.empty())
        {
            PendingDir current = pending.back();
            pending.pop_back();

            Directory directory;
            if (directory.Open(current.path) != FR_OK)
                continue;

            FILINFO fileInfo;
            while (directory.Read(&fileInfo) == FR_OK && fileInfo.fname[0] != 0)
            {
                // "." and ".." and the hidden files the browser leaves out
                if (fileInfo.fname[0] == '.')
                    continue;

                char path[256];
                if (strlen(current.path) + 1 + strlen(fileInfo.fname) + 1 > sizeof(path))
                    continue;
                BuildPath(path, sizeof(path), current.path, fileInfo.fname);

                if (fileInfo.fattrib & AM_DIR)
                {
                    PendingDir child;
                    strcpy(child.path, path);
                    pending.push_back(child);
                }
                else if (controller->IsGameFile(fileInfo.fname))
                {
                    LibraryGame game;
                    strncpy(game.fileName, fileInfo.fname, sizeof(game.fileName) - 1);
                    game.fileName[sizeof(game.fileName) - 1] = 0;
                    strncpy(game.path, path, sizeof(game.path) - 1);
                    game.path[sizeof(game.path) - 1] = 0;

                    const auto* entry = controller->GetGameDataService()->GetEntry(game.fileName);
                    game.favorite = entry && entry->favorite;
                    game.completed = entry && entry->completed;
                    game.played = entry && entry->launchCount > 0;
                    games.push_back(game);
                }
            }
        }

        std::sort(games.begin(), games.end(), [] (const LibraryGame& a, const LibraryGame& b)
        {
            int nameOrder = strcasecmp(a.fileName, b.fileName);
            return nameOrder != 0 ? nameOrder < 0 : strcmp(a.path, b.path) < 0;
        });
    }
}

LibraryViewModel::LibraryViewModel(IRomBrowserController* romBrowserController)
    : _romBrowserController(romBrowserController)
{
    StartScan();
}

void LibraryViewModel::StartScan()
{
    _state = std::make_shared<ScanState>();
    auto state = _state;
    auto* controller = _romBrowserController;
    _romBrowserController->GetIoTaskQueue()->Enqueue([state, controller] (const vu8& cancelRequested)
    {
        Scan(controller, state->games);
        // the games are written before the flag that says they are there
        asm volatile("" ::: "memory");
        state->done = true;
        return TaskResult<void>::Completed();
    });
}

bool LibraryViewModel::Poll()
{
    if (_done || !_state || !_state->done)
        return false;

    asm volatile("" ::: "memory");
    _done = true;
    _gameCount = (u32)_state->games.size();
    for (const auto& game : _state->games)
    {
        if (game.played)
            _playedCount++;
        if (game.favorite)
            _favoriteCount++;
        if (game.completed)
            _completedCount++;
    }
    return true;
}

#include "common.h"
#include <stdlib.h>
#include <string.h>
#include "core/mini-printf.h"
#include "core/task/TaskQueue.h"
#include "fat/Directory.h"
#include "fat/File.h"
#include "../SaveFileName.h"
#include "SavesViewModel.h"

namespace
{
    constexpr const char* kSavesDir = "/_pico/custom/saves";
    constexpr u32 kMaxEntries = 256;

    struct PendingDir
    {
        char path[256];
    };

    SavesViewModel::Entry sEntries[kMaxEntries];
    u32 sCount = 0;
    volatile bool sDone = false;
    volatile bool sRunning = false;

    enum class SaveMatch
    {
        None,
        Enabled,
        Disabled
    };

    SaveMatch MatchSave(const char* name)
    {
        u32 length = strlen(name);
        bool off = length > 4 && strcasecmp(name + length - 4, ".off") == 0;
        char stripped[256];
        const char* candidate = name;
        if (off)
        {
            u32 strippedLength = length - 4;
            memcpy(stripped, name, strippedLength);
            stripped[strippedLength] = 0;
            candidate = stripped;
        }
        u32 baseLength;
        if (ParseSaveFileName(candidate, baseLength) < 0)
            return SaveMatch::None;
        return off ? SaveMatch::Disabled : SaveMatch::Enabled;
    }

    int CompareEntries(const void* a, const void* b)
    {
        return strcasecmp(((const SavesViewModel::Entry*)a)->relative,
            ((const SavesViewModel::Entry*)b)->relative);
    }

    void Scan()
    {
        sCount = 0;
        PendingDir* pending = new PendingDir[32];
        u32 pendingCount = 0;
        u32 pendingCapacity = 32;
        strcpy(pending[pendingCount++].path, kSavesDir);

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
                    continue;
                }

                SaveMatch match = MatchSave(fileInfo.fname);
                if (match == SaveMatch::None || sCount == kMaxEntries)
                    continue;

                const char* relative = path + strlen(kSavesDir);
                if (*relative == '/')
                    relative++;
                if (strlen(relative) + 4 >= sizeof(sEntries[sCount].relative))
                    continue;
                strcpy(sEntries[sCount].relative, relative);
                sEntries[sCount].disabled = match == SaveMatch::Disabled;
                sCount++;
            }
        }

        delete[] pending;
        qsort(sEntries, sCount, sizeof(SavesViewModel::Entry), CompareEntries);
    }
}

SavesViewModel::SavesViewModel(IRomBrowserController* romBrowserController)
    : _romBrowserController(romBrowserController)
{
    if (!sRunning)
    {
        sCount = 0;
        sDone = false;
        sRunning = true;
        _romBrowserController->GetIoTaskQueue()->Enqueue([] (const vu8& cancelRequested)
        {
            Scan();
            asm volatile("" ::: "memory");
            sDone = true;
            sRunning = false;
            return TaskResult<void>::Completed();
        });
    }
}

bool SavesViewModel::Poll()
{
    if (_done || !sDone)
        return false;
    asm volatile("" ::: "memory");
    _done = true;
    _count = sCount;
    _selected = 0;
    return true;
}

bool SavesViewModel::IsScanning() const
{
    return !sDone;
}

const SavesViewModel::Entry& SavesViewModel::GetEntry(u32 index) const
{
    return sEntries[index];
}

void SavesViewModel::SetSelected(int selected)
{
    if (selected < 0)
        selected = 0;
    if ((u32)selected >= _count)
        selected = _count == 0 ? 0 : (int)_count - 1;
    _selected = selected;
}

void SavesViewModel::Toggle(u32 index)
{
    if (index >= sCount)
        return;
    Entry& entry = sEntries[index];
    char oldPath[320];
    char newPath[320];
    mini_snprintf(oldPath, sizeof(oldPath), "%s/%s", kSavesDir, entry.relative);

    if (entry.disabled)
    {
        char newRelative[256];
        u32 length = strlen(entry.relative);
        memcpy(newRelative, entry.relative, length - 4);
        newRelative[length - 4] = 0;
        mini_snprintf(newPath, sizeof(newPath), "%s/%s", kSavesDir, newRelative);
        if (f_rename(oldPath, newPath) == FR_OK)
        {
            strcpy(entry.relative, newRelative);
            entry.disabled = false;
        }
    }
    else
    {
        mini_snprintf(newPath, sizeof(newPath), "%s/%s.off", kSavesDir, entry.relative);
        if (f_rename(oldPath, newPath) == FR_OK)
        {
            strcat(entry.relative, ".off");
            entry.disabled = true;
        }
    }
}

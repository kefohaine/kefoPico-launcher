#include "common.h"
#include <string.h>
#include "core/mini-printf.h"
#include "core/task/TaskQueue.h"
#include "fat/Directory.h"
#include "fat/File.h"
#include "ScreenshotsViewModel.h"

#define SHOT_DIR "/_pico/custom/screenshots"

namespace
{
    constexpr u32 kMaxEntries = 128;

    ScreenshotsViewModel::Entry sEntries[kMaxEntries];
    u32 sCount = 0;
    volatile bool sDone = false;
    volatile bool sRunning = false;

    bool IsTopOrBottom(const char* name)
    {
        const char* ext = strrchr(name, '.');
        return ext && strcasecmp(ext, ".bmp") == 0;
    }

    void FormatDate(u16 fdate, char* out, u32 outLength)
    {
        u32 day = fdate & 0x1F;
        u32 month = (fdate >> 5) & 0xF;
        u32 year = 1980 + ((fdate >> 9) & 0x7F);
        mini_snprintf(out, outLength, "%04u-%02u-%02u", year, month, day);
    }

    void Sort(int sortMode)
    {
        for (u32 i = 1; i < sCount; i++)
        {
            ScreenshotsViewModel::Entry key = sEntries[i];
            int j = i - 1;
            while (j >= 0)
            {
                bool after;
                if (sortMode == 0)
                    after = strcasecmp(sEntries[j].base, key.base) > 0;
                else if (sortMode == 1)
                    after = strcasecmp(sEntries[j].base, key.base) < 0;
                else if (sortMode == 2)
                    after = strcmp(sEntries[j].date, key.date) < 0;
                else
                    after = strcmp(sEntries[j].date, key.date) > 0;
                if (!after)
                    break;
                sEntries[j + 1] = sEntries[j];
                j--;
            }
            sEntries[j + 1] = key;
        }
    }

    void Scan()
    {
        sCount = 0;
        Directory directory;
        if (directory.Open(SHOT_DIR) != FR_OK)
            return;

        FILINFO info;
        while (directory.Read(&info) == FR_OK && info.fname[0] != 0 && sCount < kMaxEntries)
        {
            if ((info.fattrib & AM_DIR) || !IsTopOrBottom(info.fname))
                continue;

            bool top = true;
            const char* marker = strstr(info.fname, "_top");
            if (!marker)
            {
                marker = strstr(info.fname, "_bot");
                top = false;
            }
            if (!marker)
                continue;

            char base[40];
            u32 baseLength = marker - info.fname;
            if (baseLength >= sizeof(base))
                continue;
            memcpy(base, info.fname, baseLength);
            base[baseLength] = 0;
            char* favorite = strstr(base, "-favorite");
            if (favorite)
                *favorite = 0;

            int idx = -1;
            for (u32 i = 0; i < sCount; i++)
            {
                if (strcasecmp(sEntries[i].base, base) == 0)
                {
                    idx = i;
                    break;
                }
            }
            if (idx < 0)
            {
                idx = sCount++;
                u32 baseLength = strlen(base);
                if (baseLength >= sizeof(sEntries[idx].base))
                    baseLength = sizeof(sEntries[idx].base) - 1;
                memcpy(sEntries[idx].base, base, baseLength);
                sEntries[idx].base[baseLength] = 0;
                sEntries[idx].top[0] = 0;
                sEntries[idx].bottom[0] = 0;
                sEntries[idx].favorite = false;
            }

            u32 nameLength = strlen(info.fname);
            char* destination = top ? sEntries[idx].top : sEntries[idx].bottom;
            u32 capacity = top ? sizeof(sEntries[idx].top) : sizeof(sEntries[idx].bottom);
            if (nameLength >= capacity)
                nameLength = capacity - 1;
            memcpy(destination, info.fname, nameLength);
            destination[nameLength] = 0;
            FormatDate(info.fdate, sEntries[idx].date, sizeof(sEntries[idx].date));
            sEntries[idx].favorite = strstr(sEntries[idx].top, "-favorite") != nullptr ||
                strstr(sEntries[idx].bottom, "-favorite") != nullptr;
        }
        directory.Close();
        Sort(0);
    }
}

ScreenshotsViewModel::ScreenshotsViewModel(IRomBrowserController* romBrowserController)
    : _romBrowserController(romBrowserController)
{
    if (!sRunning)
    {
        sCount = 0;
        sDone = false;
        sRunning = true;
        auto* controller = _romBrowserController;
        _romBrowserController->GetIoTaskQueue()->Enqueue([controller] (const vu8& cancelRequested)
        {
            Scan();
            asm volatile("" ::: "memory");
            sDone = true;
            sRunning = false;
            return TaskResult<void>::Completed();
        });
    }
}

bool ScreenshotsViewModel::Poll()
{
    if (_done || !sDone)
        return false;
    asm volatile("" ::: "memory");
    _done = true;
    Sort(_sortMode);
    _count = sCount;
    return true;
}

bool ScreenshotsViewModel::IsScanning() const
{
    return !sDone;
}

const ScreenshotsViewModel::Entry& ScreenshotsViewModel::GetEntry(u32 index) const
{
    return sEntries[index];
}

const char* ScreenshotsViewModel::GetSortName() const
{
    static const char* const kNames[] = { "Name A-Z", "Name Z-A", "Newest", "Oldest" };
    return kNames[_sortMode];
}

void ScreenshotsViewModel::CycleSort(int direction)
{
    _sortMode = (_sortMode + direction + 4) & 3;
    Sort(_sortMode);
}

void ScreenshotsViewModel::ToggleFavorite(u32 index)
{
    if (index >= sCount)
        return;
    Entry& entry = sEntries[index];
    char newTop[64];
    char newBottom[64];
    auto renameOne = [] (const char* oldName, char* out)
    {
        if (oldName[0] == 0)
        {
            out[0] = 0;
            return;
        }
        const char* marker = strstr(oldName, "_top");
        if (!marker)
            marker = strstr(oldName, "_bot");
        if (!marker)
        {
            strcpy(out, oldName);
            return;
        }
        u32 prefix = marker - oldName;
        const char* favorite = strstr(oldName, "-favorite");
        bool isFavorite = favorite && favorite < marker;
        char base[40];
        u32 baseLength = isFavorite ? (u32)(favorite - oldName) : prefix;
        memcpy(base, oldName, baseLength);
        base[baseLength] = 0;
        if (!isFavorite)
            mini_snprintf(out, 64, "%s-favorite%s", base, marker);
        else
            mini_snprintf(out, 64, "%s%s", base, marker);
    };
    renameOne(entry.top, newTop);
    renameOne(entry.bottom, newBottom);

    char oldPath[128];
    char newPath[128];
    if (entry.top[0])
    {
        mini_snprintf(oldPath, sizeof(oldPath), SHOT_DIR "/%s", entry.top);
        mini_snprintf(newPath, sizeof(newPath), SHOT_DIR "/%s", newTop);
        f_rename(oldPath, newPath);
        strcpy(entry.top, newTop);
    }
    if (entry.bottom[0])
    {
        mini_snprintf(oldPath, sizeof(oldPath), SHOT_DIR "/%s", entry.bottom);
        mini_snprintf(newPath, sizeof(newPath), SHOT_DIR "/%s", newBottom);
        f_rename(oldPath, newPath);
        strcpy(entry.bottom, newBottom);
    }
    entry.favorite = !entry.favorite;
}

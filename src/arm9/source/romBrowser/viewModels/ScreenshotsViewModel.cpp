#include "common.h"
#include <string.h>
#include <nds/arm9/cache.h>
#include "core/mini-printf.h"
#include "core/math/ColorConverter.h"
#include "core/math/Rgb.h"
#include "core/task/TaskQueue.h"
#include "fat/Directory.h"
#include "fat/File.h"
#include "i18n/I18n.h"
#include "ScreenshotsViewModel.h"

#define SHOT_DIR "/_pico/custom/screenshots"

namespace
{
    constexpr u32 kMaxEntries = 128;

    ScreenshotsViewModel::Entry sEntries[kMaxEntries];
    u32 sCount = 0;
    volatile bool sDone = false;
    volatile bool sRunning = false;

    /// @brief The selected shot as 15bpp, ready for the top screen's BG2.
    u16 sPreview[256 * 192] alignas(32);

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
    _selected = 0;
    _showTop = true;
    LoadPreview();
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
    static const Str kNames[] = { Str::SortNameAsc, Str::SortNameDesc, Str::SortNewest, Str::SortOldest };
    return I18n::Get(kNames[_sortMode]);
}

void ScreenshotsViewModel::CycleSort(int direction)
{
    _sortMode = (_sortMode + direction + 4) & 3;
    Sort(_sortMode);
    _selected = 0;
    LoadPreview();
}

void ScreenshotsViewModel::SetSelected(int selected)
{
    if (selected < 0)
        selected = 0;
    if ((u32)selected >= _count)
        selected = _count == 0 ? 0 : (int)_count - 1;
    if (selected == _selected)
        return;
    _selected = selected;
    LoadPreview();
}

void ScreenshotsViewModel::ToggleSide()
{
    _showTop = !_showTop;
    LoadPreview();
}

bool ScreenshotsViewModel::ConsumePreviewDirty()
{
    if (!_previewDirty)
        return false;
    _previewDirty = false;
    return true;
}

const u16* ScreenshotsViewModel::GetPreview() const
{
    return sPreview;
}

void ScreenshotsViewModel::LoadPreview()
{
    _previewReady = false;
    if (_count == 0 || _selected < 0 || (u32)_selected >= _count)
        return;

    const Entry& entry = sEntries[_selected];
    const char* name = _showTop ? entry.top : entry.bottom;
    if (name[0] == 0)
        name = _showTop ? entry.bottom : entry.top;
    if (name[0] == 0)
        return;

    char path[128];
    mini_snprintf(path, sizeof(path), SHOT_DIR "/%s", name);
    File file;
    if (file.Open(path, FA_READ | FA_OPEN_EXISTING) != FR_OK)
        return;

    u8 header[54];
    if (!file.ReadExact(header, sizeof(header)))
        return;
    u32 dataOffset = header[10] | (header[11] << 8) | (header[12] << 16) | (header[13] << 24);
    u32 width = header[18] | (header[19] << 8) | (header[20] << 16) | (header[21] << 24);
    u32 height = header[22] | (header[23] << 8) | (header[24] << 16) | (header[25] << 24);
    u16 bpp = header[28] | (header[29] << 8);
    if (width != 256 || height != 192 || bpp != 24)
        return;
    if (file.Seek(dataOffset) != FR_OK)
        return;

    // BMP rows are stored bottom-up; stream them so no 147 KB copy is needed.
    u32 rowBytes = ((width * 3 + 3) & ~3);
    u8 row[256 * 3 + 4];
    for (u32 y = 0; y < height; y++)
    {
        if (!file.ReadExact(row, rowBytes))
            return;
        u32 outY = height - 1 - y;
        for (u32 x = 0; x < width; x++)
        {
            u8 b = row[x * 3], g = row[x * 3 + 1], r = row[x * 3 + 2];
            sPreview[outY * width + x] = ColorConverter::ToXBGR555(
                Rgb<5, 5, 5>(Rgb8(r, g, b)));
        }
    }

    DC_FlushRange(sPreview, sizeof(sPreview));
    _previewReady = true;
    _previewDirty = true;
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

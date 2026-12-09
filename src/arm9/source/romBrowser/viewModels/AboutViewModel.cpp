#include "common.h"
#include <string.h>
#include "fat/Directory.h"
#include "AboutViewModel.h"

static constexpr const char* kSavesManager = "/_pico/saves";

AboutViewModel::AboutViewModel(IRomBrowserController* romBrowserController)
    : _romBrowserController(romBrowserController)
{
    ScanSaves();
}

AboutViewModel::~AboutViewModel()
{
    delete[] _saveFiles;
}

void AboutViewModel::AddSaveFile(const char* name)
{
    if (_saveFileCount == _saveFileCapacity)
    {
        u32 newCapacity = _saveFileCapacity == 0 ? 64 : _saveFileCapacity * 2;
        auto* newFiles = new char[newCapacity][128];
        if (_saveFiles)
        {
            memcpy(newFiles, _saveFiles, _saveFileCount * sizeof(_saveFiles[0]));
            delete[] _saveFiles;
        }
        _saveFiles = newFiles;
        _saveFileCapacity = newCapacity;
    }
    strncpy(_saveFiles[_saveFileCount], name, sizeof(_saveFiles[0]) - 1);
    _saveFiles[_saveFileCount][sizeof(_saveFiles[0]) - 1] = 0;
    _saveFileCount++;
}

void AboutViewModel::ScanSavesDirectory(const char* path, u32 depth, u32& budget)
{
    if (depth > 8 || budget == 0)
        return;
    Directory directory;
    if (directory.Open(path) != FR_OK)
        return;

    FILINFO info;
    while (budget != 0)
    {
        budget--;
        if (directory.Read(&info) != FR_OK || info.fname[0] == 0)
            break;
        if (strcmp(info.fname, ".") == 0 || strcmp(info.fname, "..") == 0 ||
            strcmp(info.fname, ".mirror") == 0)
        {
            continue;
        }
        char child[256];
        if (strlen(path) + 1 + strlen(info.fname) + 1 > sizeof(child))
            continue;
        strcpy(child, path);
        strcat(child, "/");
        strcat(child, info.fname);
        if (info.fattrib & AM_DIR)
            ScanSavesDirectory(child, depth + 1, budget);
        else if (info.fname[0] != '.')
            AddSaveFile(info.fname);
    }
    directory.Close();
}

void AboutViewModel::ScanSaves()
{
    u32 budget = 1024;
    ScanSavesDirectory(kSavesManager, 0, budget);
}

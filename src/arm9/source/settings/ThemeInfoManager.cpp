#include "common.h"
#include <nds/arm9/cache.h>
#include "core/mini-printf.h"
#include "core/math/ColorConverter.h"
#include "core/math/RgbMixer.h"
#include "fat/Directory.h"
#include "fat/File.h"
#include "ThemeInfoManager.h"

ThemeInfoManager::ThemeInfoManager(const ThemeRepository& themeRepository)
    : _themeRepository(themeRepository)
    , _extraThemeInfo(std::make_unique<AtomicSharedPtr<ExtraThemeInfo>[]>(themeRepository.GetThemeCount())) { }

void ThemeInfoManager::LoadThemeInfo(int index)
{
    auto extraThemeInfo = SharedPtr<ExtraThemeInfo>::MakeShared();
    extraThemeInfo->themeInfo = _themeRepository.LoadThemeInfo(index);
    if (extraThemeInfo->themeInfo)
    {
        LoadThemeIcon(extraThemeInfo);
        LoadThemePreviewImage(extraThemeInfo);
        _extraThemeInfo[index] = std::move(extraThemeInfo);
    }
}

void ThemeInfoManager::ReleaseThemeInfo(int index)
{
    _extraThemeInfo[index].Reset();
}

void ThemeInfoManager::LoadThemeIcon(SharedPtr<ExtraThemeInfo>& extraThemeInfo)
{
    char pathBuffer[256];
    mini_snprintf(pathBuffer, sizeof(pathBuffer), "/_pico/themes/%s", extraThemeInfo->themeInfo->GetFolderName());
    auto folderDir = std::make_unique<Directory>();
    if (folderDir->Open(pathBuffer) == FR_OK)
    {
        FILINFO folderFileInfo;
        while (folderDir->Read(&folderFileInfo) == FR_OK && folderFileInfo.fname[0] != 0)
        {
            if (!(folderFileInfo.fattrib & AM_DIR) && !strcasecmp(folderFileInfo.fname, "icon.bmp"))
            {
                auto iconData = SharedPtr<BmpFileIconData>::MakeShared(
                    FastFileRef(folderDir->GetFatFsDirectory(), &folderFileInfo));
                if (iconData->IsLoaded())
                {
                    extraThemeInfo->iconData = std::move(iconData);
                }

                break;
            }
        }
    }
}

static void GeneratePreviewImage(ThemeInfoManager::ExtraThemeInfo* extraThemeInfo)
{
    const Rgb8& primary = extraThemeInfo->themeInfo->GetPrimaryColor();
    const Rgb8 base = extraThemeInfo->themeInfo->GetIsDarkTheme()
        ? Rgb8(0, 0, 0)
        : Rgb8(255, 255, 255);

    for (u32 y = 0; y < 192; y++)
    {
        Rgb8 color = RgbMixer::Lerp(primary, base, y, 191);
        u16 packed = ColorConverter::ToXBGR555(Rgb<5, 5, 5>(color));
        for (u32 x = 0; x < 256; x++)
            extraThemeInfo->previewImage[y * 256 + x] = packed;
    }
}

void ThemeInfoManager::LoadThemePreviewImage(SharedPtr<ExtraThemeInfo>& extraThemeInfo)
{
    bool previewOk = false;
    char pathBuffer[256];
    mini_snprintf(pathBuffer, sizeof(pathBuffer), "/_pico/themes/%s/preview.bin", extraThemeInfo->themeInfo->GetFolderName());
    auto file = std::make_unique<File>();
    if (file->Open(pathBuffer, FA_READ) == FR_OK &&
        file->ReadExact(extraThemeInfo->previewImage, 256 * 192 * 2))
    {
        previewOk = true;
    }
    file->Close();

    if (!previewOk)
    {
        if (extraThemeInfo->themeInfo->GetType() == ThemeType::Custom)
        {
            mini_snprintf(pathBuffer, sizeof(pathBuffer), "/_pico/themes/%s/topbg.bin", extraThemeInfo->themeInfo->GetFolderName());
            if (file->Open(pathBuffer, FA_READ) == FR_OK &&
                file->ReadExact(extraThemeInfo->previewImage, 256 * 192 * 2))
            {
                previewOk = true;
            }
        }
    }

    if (!previewOk)
    {
        GeneratePreviewImage(extraThemeInfo.GetPointer());
    }

    DC_FlushRange(extraThemeInfo->previewImage, 256 * 192 * 2);
}

#include "common.h"
#include <nds/arm9/cache.h>
#include <string.h>
#include <libtwl/dma/dmaNitro.h>
#include <libtwl/gfx/gfx.h>
#include <libtwl/gfx/gfx3d.h>
#include <libtwl/gfx/gfxBackground.h>
#include <libtwl/gfx/gfxOam.h>
#include <libtwl/gfx/gfxPalette.h>
#include <libtwl/mem/memVram.h>
#include "core/math/ColorConverter.h"
#include "core/mini-printf.h"
#include "fat/Directory.h"
#include "fat/File.h"
#include "gui/GraphicsContext.h"
#include "gui/Gx.h"
#include "themes/ThemeFactory.h"
#include "themes/ThemeInfoFactory.h"
#include "App.h"
#include "ScreenshotsProcess.h"

#define SHOT_DIR "/_pico/custom/screenshots"
#define BG_COLOR 0x2104

ScreenshotsProcess::ScreenshotsProcess(IAppSettingsService& appSettingsService)
    : _mainObjPltt(GFX_PLTT_OBJ_MAIN)
    , _mainObjVram(GFX_OBJ_MAIN)
    , _mainObjDialogVram(GFX_OBJ_MAIN, 128 * 1024)
    , _subObjVram(GFX_OBJ_SUB)
    , _textureVram((vu16*)0x06860000)
    , _texturePaletteVram((vu16*)0x6880000)
    , _mainVramContext(nullptr, &_mainObjVram, &_textureVram, &_texturePaletteVram)
    , _subVramContext(nullptr, &_subObjVram, nullptr, nullptr)
    , _appSettingsService(appSettingsService)
    , _inputProvider(&_keyInputSource, &_touchInputSource)
    , _inputRepeater(&_inputProvider,
        InputKey::DpadUp | InputKey::DpadDown | InputKey::L | InputKey::R, 20, 5)
{
    strcpy(_entries[0].base, "");
}

void ScreenshotsProcess::Run()
{
    InitVramMapping();
    gx_init();
    mem_setVramEMapping(MEM_VRAM_E_LCDC);
    _rgb6Palette.UploadGraphics(_mainVramContext);
    mem_setVramEMapping(MEM_VRAM_E_TEX_PLTT_SLOT_0123);
    LoadTheme();
    Scan();

    auto fontRepository = _theme->GetFontRepository();
    _titleLabel = Label2DView::CreateShared(200, 16, 40, fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetText("Screenshots");
    _sortLabel = Label2DView::CreateShared(120, 16, 20, fontRepository->GetFont(FontType::Regular10));
    _statusLabel = Label2DView::CreateShared(224, 16, 40, fontRepository->GetFont(FontType::Regular10));
    for (int i = 0; i < kVisibleRows; i++)
        _rows[i] = Label2DView::CreateShared(224, 16, 40, fontRepository->GetFont(FontType::Regular10));

    REG_DISPCNT = 0x211F1B;
    REG_BG0CNT = 3;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0xF) | 5 | (4 << 8);
    REG_BG2CNT_SUB = 0x4084;
    REG_BG2HOFS_SUB = 0;
    REG_BG2VOFS_SUB = 0;
    gfx_setSubBg2Affine(256, 0, 0, 256, 0, 0);

    REG_DMA3FILL = 0;
    dma_ntrSetParams(3, (const void*)&REG_DMA3FILL, GFX_BG_SUB,
        DMACNT_ENABLE | DMACNT_MODE_IMMEDIATE | DMACNT_32BIT |
        DMACNT_SRC_MODE_FIXED | DMACNT_DST_MODE_INCREMENT |
        DMACNT_COUNT((256 * 192 * 2) >> 2));
    dma_ntrWait(3);

    Gx::MtxMode(GX_MTX_MODE_PROJECTION);
    mtx43_t orthoMtx = { 2048, 0, 0, 0, -21845, 0, 0, 0, 4096 >> 5, -4096, 4096, 0 };
    Gx::MtxLoad43(&orthoMtx);

    _vcountIrqStarted = false;
    rtos_disableIrqMask(RTOS_IRQ_VCOUNT);
    rtos_setIrqFunc(RTOS_IRQ_VCOUNT, [] (u32) { });
    _fadeAnimator = Animator(16, 0, 16, &md::sys::motion::easing::linear);
    REG_MASTER_BRIGHT = 0;
    REG_MASTER_BRIGHT_SUB = 0;

    while (!_exit)
    {
        Update();
        Draw();
        VBlank::Wait();
        VBlank();
    }

    rtos_disableIrqMask(RTOS_IRQ_VCOUNT);
    rtos_setIrqFunc(RTOS_IRQ_VCOUNT, nullptr);
}

void ScreenshotsProcess::Exit()
{
    _exit = true;
}

void ScreenshotsProcess::InitVramMapping() const
{
    mem_setVramAMapping(MEM_VRAM_AB_TEX_SLOT_1);
    mem_setVramBMapping(MEM_VRAM_AB_MAIN_OBJ_00000);
    mem_setVramCMapping(MEM_VRAM_C_SUB_BG_00000);
    mem_setVramDMapping(MEM_VRAM_D_TEX_SLOT_0);
    mem_setVramEMapping(MEM_VRAM_E_TEX_PLTT_SLOT_0123);
    mem_setVramFMapping(MEM_VRAM_FG_MAIN_BG_00000);
    mem_setVramGMapping(MEM_VRAM_FG_MAIN_BG_04000);
    mem_setVramHMapping(MEM_VRAM_H_SUB_BG_EXT_PLTT_SLOT_0123);
    mem_setVramIMapping(MEM_VRAM_I_SUB_OBJ_00000);
}

void ScreenshotsProcess::LoadTheme()
{
    ThemeInfoFactory factory;
    auto active = factory.CreateFromThemeFolder(_appSettingsService.GetAppSettings().theme);
    std::unique_ptr<ThemeInfo> info;
    if (active)
        info = std::make_unique<ThemeInfo>("", ThemeType::Material, "", "", "",
            active->GetPrimaryColor(), active->GetIsDarkTheme());
    else
        info = factory.CreateFallbackTheme();
    active.reset();
    _theme = ThemeFactory().CreateFromThemeInfo(info.get());
    info.reset();
    _theme->LoadRomBrowserResources(_mainVramContext, _subVramContext);
}

static bool IsTopOrBottom(const char* name)
{
    const char* ext = strrchr(name, '.');
    return ext && strcasecmp(ext, ".bmp") == 0;
}

void ScreenshotsProcess::Scan()
{
    _entryCount = 0;
    Directory directory;
    if (directory.Open(SHOT_DIR) != FR_OK)
        return;
    FILINFO info;
    while (directory.Read(&info) == FR_OK && info.fname[0] != 0 && _entryCount < kMaxEntries)
    {
        if (info.fattrib & AM_DIR || !IsTopOrBottom(info.fname))
            continue;
        const char* marker = strstr(info.fname, "_top");
        bool top = marker != nullptr;
        if (!top)
            marker = strstr(info.fname, "_bot");
        if (!marker)
            continue;

        char base[40];
        u32 baseLen = marker - info.fname;
        if (baseLen >= sizeof(base))
            continue;
        memcpy(base, info.fname, baseLen);
        base[baseLen] = 0;
        char* favorite = strstr(base, "-favorite");
        if (favorite)
            *favorite = 0;

        int idx = -1;
        for (int i = 0; i < _entryCount; i++)
            if (strcasecmp(_entries[i].base, base) == 0) { idx = i; break; }
        if (idx < 0)
        {
            idx = _entryCount++;
            u32 baseLength = strlen(base);
            if (baseLength >= sizeof(_entries[idx].base)) baseLength = sizeof(_entries[idx].base) - 1;
            memcpy(_entries[idx].base, base, baseLength);
            _entries[idx].base[baseLength] = 0;
            _entries[idx].top[0] = _entries[idx].bottom[0] = 0;
            _entries[idx].date = info.fdate;
            _entries[idx].time = info.ftime;
        }
        if (top)
        {
            u32 nameLength = strlen(info.fname);
            if (nameLength >= sizeof(_entries[idx].top)) nameLength = sizeof(_entries[idx].top) - 1;
            memcpy(_entries[idx].top, info.fname, nameLength);
            _entries[idx].top[nameLength] = 0;
        }
        else
        {
            u32 nameLength = strlen(info.fname);
            if (nameLength >= sizeof(_entries[idx].bottom)) nameLength = sizeof(_entries[idx].bottom) - 1;
            memcpy(_entries[idx].bottom, info.fname, nameLength);
            _entries[idx].bottom[nameLength] = 0;
        }
        _entries[idx].date = info.fdate;
        _entries[idx].time = info.ftime;
    }
    directory.Close();
    Sort();
    _selected = 0;
    _scroll = 0;
    _previewDirty = true;
}

void ScreenshotsProcess::Sort()
{
    for (int i = 1; i < _entryCount; i++)
    {
        Entry key = _entries[i];
        int j = i - 1;
        while (j >= 0)
        {
            bool after;
            u32 a = ((u32)_entries[j].date << 16) | _entries[j].time;
            u32 b = ((u32)key.date << 16) | key.time;
            if (_sortMode == 0) after = strcasecmp(_entries[j].base, key.base) > 0;
            else if (_sortMode == 1) after = strcasecmp(_entries[j].base, key.base) < 0;
            else if (_sortMode == 2) after = a < b;
            else after = a > b;
            if (!after) break;
            _entries[j + 1] = _entries[j];
            j--;
        }
        _entries[j + 1] = key;
    }
}

void ScreenshotsProcess::LoadPreview()
{
    static u8 fileBuffer[256 * 192 * 3 + 64];
    if (_entryCount == 0)
        return;
    const char* name = _showTop ? _entries[_selected].top : _entries[_selected].bottom;
    if (name[0] == 0)
        name = _showTop ? _entries[_selected].bottom : _entries[_selected].top;
    if (name[0] == 0) return;
    char path[128];
    mini_snprintf(path, sizeof(path), SHOT_DIR "/%s", name);
    File file;
    if (file.Open(path, FA_READ | FA_OPEN_EXISTING) != FR_OK) return;
    u8 header[54];
    if (!file.ReadExact(header, sizeof(header))) return;
    u32 dataOffset = header[10] | (header[11] << 8) | (header[12] << 16) | (header[13] << 24);
    u32 width = header[18] | (header[19] << 8) | (header[20] << 16) | (header[21] << 24);
    u32 height = header[22] | (header[23] << 8) | (header[24] << 16) | (header[25] << 24);
    u16 bpp = header[28] | (header[29] << 8);
    if (width != 256 || height != 192 || bpp != 24) return;
    if (file.Seek(dataOffset) != FR_OK) return;
    u32 rowBytes = ((width * 3 + 3) & ~3);
    if (rowBytes * height > sizeof(fileBuffer)) return;
    if (!file.ReadExact(fileBuffer, rowBytes * height)) return;
    for (u32 y = 0; y < height; y++)
    {
        const u8* row = &fileBuffer[(height - 1 - y) * rowBytes];
        for (u32 x = 0; x < width; x++)
        {
            u8 b = row[x * 3], g = row[x * 3 + 1], r = row[x * 3 + 2];
            _preview[y * width + x] = ColorConverter::ToXBGR555(
                Rgb<5, 5, 5>(Rgb8(r, g, b)));
        }
    }
    DC_FlushRange(_preview, sizeof(_preview));
    _previewDirty = true;
}

void ScreenshotsProcess::HandleInput()
{
    if (_inputRepeater.Triggered(InputKey::B))
    {
        gProcessManager.Goto<App>();
        return;
    }
    if (_inputRepeater.Triggered(InputKey::DpadDown) && _selected + 1 < _entryCount)
    {
        _selected++;
        if (_selected >= _scroll + kVisibleRows) _scroll = _selected - kVisibleRows + 1;
        _previewDirty = true;
    }
    if (_inputRepeater.Triggered(InputKey::DpadUp) && _selected > 0)
    {
        _selected--;
        if (_selected < _scroll) _scroll = _selected;
        _previewDirty = true;
    }
    if (_inputRepeater.Triggered(InputKey::L))
    {
        _sortMode = (_sortMode + 3) & 3;
        Sort();
        _selected = 0; _scroll = 0; _previewDirty = true;
    }
    if (_inputRepeater.Triggered(InputKey::R))
    {
        _sortMode = (_sortMode + 1) & 3;
        Sort();
        _selected = 0; _scroll = 0; _previewDirty = true;
    }
    if (_inputRepeater.Triggered(InputKey::Y))
    {
        _showTop = !_showTop;
        _previewDirty = true;
    }
    if (_inputRepeater.Triggered(InputKey::A) && _entryCount != 0)
    {
        Entry& e = _entries[_selected];
        bool favorite = strstr(e.top[0] ? e.top : e.bottom, "-favorite") != nullptr;
        char newTop[64], newBot[64];
        auto renameOne = [] (const char* oldName, char* out) {
            if (oldName[0] == 0) { out[0] = 0; return; }
            const char* marker = strstr(oldName, "_top");
            if (!marker) marker = strstr(oldName, "_bot");
            if (!marker) { strcpy(out, oldName); return; }
            u32 prefix = marker - oldName;
            const char* fav = strstr(oldName, "-favorite");
            bool isFav = fav && fav < marker;
            char base[40];
            u32 baseLen = isFav ? (u32)(fav - oldName) : prefix;
            memcpy(base, oldName, baseLen);
            base[baseLen] = 0;
            if (!isFav)
                mini_snprintf(out, 64, "%s-favorite%s", base, marker);
            else
                mini_snprintf(out, 64, "%s%s", base, marker);
        };
        if (!favorite)
        {
            renameOne(e.top, newTop);
            renameOne(e.bottom, newBot);
        }
        else
        {
            renameOne(e.top, newTop);
            renameOne(e.bottom, newBot);
        }
        char oldPath[128], newPath[128];
        if (e.top[0]) { mini_snprintf(oldPath, sizeof(oldPath), SHOT_DIR "/%s", e.top); mini_snprintf(newPath, sizeof(newPath), SHOT_DIR "/%s", newTop); f_rename(oldPath, newPath); strcpy(e.top, newTop); }
        if (e.bottom[0]) { mini_snprintf(oldPath, sizeof(oldPath), SHOT_DIR "/%s", e.bottom); mini_snprintf(newPath, sizeof(newPath), SHOT_DIR "/%s", newBot); f_rename(oldPath, newPath); strcpy(e.bottom, newBot); }
        _previewDirty = true;
    }
    if (_previewDirty)
        LoadPreview();
}

void ScreenshotsProcess::Update()
{
    HandleInput();
}

void ScreenshotsProcess::Draw()
{
    gx_reset();
    Gx::Viewport(0, 0, 255, 191);
    Gx::MtxMode(GX_MTX_MODE_POSITION_VECTOR);
    Gx::MtxIdentity();
    GraphicsContext context { &_mainOam, &_mainObjPltt, &_rgb6Palette };
    _mainOam.Clear();
    _mainObjPltt.Reset();
    context.SetPriority(3);
    const auto& scheme = _theme->GetMaterialColorScheme();
    auto setLabel = [&] (const SharedPtr<Label2DView>& label, int x, int y, const char* text,
        const Rgb<8, 8, 8>& color)
    {
        label->SetPosition(x, y);
        label->SetBackgroundColor(scheme.GetColor(md::sys::color::surfaceContainerLow));
        label->SetForegroundColor(color);
        label->SetText(text);
        label->Draw(context);
    };
    setLabel(_titleLabel, 8, 6, "Screenshots", scheme.onSurface);
    static const char* sortNames[] = { "Name A-Z", "Name Z-A", "Newest", "Oldest" };
    setLabel(_sortLabel, 136, 6, sortNames[_sortMode], scheme.onSurfaceVariant);
    char status[64];
    mini_snprintf(status, sizeof(status), "%s | Game: unknown", _showTop ? "Top" : "Bottom");
    setLabel(_statusLabel, 8, 24, status, scheme.onSurfaceVariant);
    for (int i = 0; i < kVisibleRows; i++)
    {
        char text[64];
        int idx = _scroll + i;
        if (idx < _entryCount)
        {
            u32 d = _entries[idx].date;
            mini_snprintf(text, sizeof(text), "%s  %02u-%02u-%04u",
                _entries[idx].base, (d & 0x1F), ((d >> 5) & 0xF),
                1980 + ((d >> 9) & 0x7F));
        }
        else text[0] = 0;
        setLabel(_rows[i], 8, 48 + i * 20, text,
            idx == _selected ? scheme.primary : scheme.onSurfaceVariant);
    }
    _mainObjPltt.EndOfFrame();
    Gx::SwapBuffers(GX_XLU_SORT_MANUAL, GX_DEPTH_MODE_Z);
}

void ScreenshotsProcess::VBlank()
{
    _inputProvider.Sample();
    _inputRepeater.Update();
    _mainOam.Apply(GFX_OAM_MAIN);
    _subOam.Apply(GFX_OAM_SUB);
    _subObjPltt.Apply(GFX_PLTT_OBJ_SUB);
    if (_previewDirty)
    {
        dma_ntrCopy32(3, _preview, (void*)0x06200000, 256 * 192 * 2);
        _previewDirty = false;
    }
    _mainObjPltt.VBlank();
}

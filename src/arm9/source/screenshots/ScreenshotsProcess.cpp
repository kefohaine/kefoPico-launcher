#include "common.h"
#include <string.h>
#include <libtwl/sys/sysPower.h>
#include <libtwl/dma/dmaNitro.h>
#include <libtwl/gfx/gfx.h>
#include <libtwl/gfx/gfx3d.h>
#include <libtwl/gfx/gfxBackground.h>
#include <libtwl/gfx/gfxOam.h>
#include <libtwl/gfx/gfxPalette.h>
#include <libtwl/gfx/gfxWindow.h>
#include <libtwl/mem/memVram.h>
#include <nds/arm9/cache.h>
#include "core/math/ColorConverter.h"
#include "core/math/RgbMixer.h"
#include "core/mini-printf.h"
#include <libtwl/rtos/rtosIrq.h>
#include "fat/Directory.h"
#include "fat/File.h"
#include "gui/GraphicsContext.h"
#include "gui/Gx.h"
#include "gui/input/InputProvider.h"
#include "themes/ThemeInfoFactory.h"
#include "themes/ThemeFactory.h"
#include "i18n/I18n.h"
#include "backIcon.h"
#include "App.h"
#include "ScreenshotsProcess.h"

#define SHOT_DIR "/_pico/custom/screenshots"

namespace
{
    // Mode 5's 256x256 bitmap. The 256x192 capture is anchored at the top and
    // the spare 64 rows stay black instead of showing stale vram.
    u16 sPreview[256 * 256] alignas(32);

    class ScreenshotListView : public ViewContainer
    {
    public:
        Rectangle GetBounds() const override { return Rectangle(0, 0, 256, 192); }
    };
}

ScreenshotsProcess::ScreenshotsProcess(IAppSettingsService& appSettingsService)
    : _mainObjVram(GFX_OBJ_MAIN)
    , _subObjVram(GFX_OBJ_SUB)
    , _textureVram((vu16*)0x06860000)
    , _texturePaletteVram((vu16*)0x6880000)
    , _mainVramContext(nullptr, &_mainObjVram, &_textureVram, &_texturePaletteVram)
    , _subVramContext(nullptr, &_subObjVram, nullptr, nullptr)
    , _appSettingsService(appSettingsService)
    , _inputProvider(&_keyInputSource, &_touchInputSource)
    , _inputRepeater(&_inputProvider,
        InputKey::DpadLeft | InputKey::DpadRight | InputKey::DpadUp | InputKey::DpadDown,
        25, 8) { }

void ScreenshotsProcess::Run()
{
    InitVramMapping();
    gx_init();
    sys_setMainEngineToBottomScreen();

    mem_setVramEMapping(MEM_VRAM_E_LCDC);
    _rgb6Palette.UploadGraphics(_mainVramContext);
    mem_setVramEMapping(MEM_VRAM_E_TEX_PLTT_SLOT_0123);

    // The App may have left the Library/Preferences sheet's BG1/BG2 and its
    // scrim configured. This process has no sheet, so disable those layers;
    // otherwise a blank panel covers the list.
    REG_DISPCNT = 0x211F1B & ~0x0E00;
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    REG_BG0CNT = 3;
    REG_BG1CNT = 0;
    REG_BG2CNT = 0;
    REG_BG3CNT = 0;
    REG_BG1HOFS = 0;
    REG_BG1VOFS = 0;
    REG_BG2HOFS = 0;
    REG_BG2VOFS = 0;
    REG_BG3HOFS = 0;
    REG_BG3VOFS = 0;
    REG_WININ = 0;
    REG_WINOUT = 0;
    REG_BLDCNT = 0;
    REG_BLDALPHA = 0;
    REG_MASTER_BRIGHT = 0;
    REG_MASTER_BRIGHT_SUB = 0;
    // The App's top-screen windows/blend/mosaic would also clip the preview.
    REG_WININ_SUB = 0;
    REG_WINOUT_SUB = 0;
    REG_BLDCNT_SUB = 0;
    REG_BLDALPHA_SUB = 0;
    REG_BLDY_SUB = 0;
    REG_MOSAIC_SUB = 0;
    REG_DISPCNT_SUB = 0x40211015;

    LoadTheme();

    const auto& scheme = _theme->GetMaterialColorScheme();
    const auto& fonts = _theme->GetFontRepository();

    _titleLabel = Label2DView::CreateShared(108, 16, 32, fonts->GetFont(FontType::Medium11));
    _titleLabel->SetText(I18n::Get(Str::Screenshots));
    _rangeLabel = Label2DView::CreateShared(84, 16, 24, fonts->GetFont(FontType::Regular10));
    _rangeLabel->SetHorizontalAlignment(Alignment::End);

    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _rows[i] = Label2DView::CreateShared(224, 16, NAME_LENGTH, fonts->GetFont(FontType::Regular10));
        _rows[i]->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    }

    _buttonVram = IconButton2DView::UploadGraphics(_mainObjVram);
    _backButton = IconButton2DView::CreateShared(IconButtonView::Type::Standard,
        IconButtonView::State::NoToggle, md::sys::color::inverseOnSurface, &scheme);
    _backButton->SetGraphics(_buttonVram);
    _backButton->SetPosition(8, 8);
    _backIconVram = _mainObjVram.Alloc(backIconTilesLen);
    dma_ntrCopy32(3, backIconTiles, _mainObjVram.GetVramAddress(_backIconVram), backIconTilesLen);
    _backButton->SetIconVramOffset(_backIconVram);
    _backButton->SetAction([] (IconButtonView* sender, void* arg)
    {
        gProcessManager.Goto<App>();
    }, nullptr);

    _listView = std::make_unique<ScreenshotListView>();
    _listView->AddChildTail(_backButton.GetPointer());
    _listView->AddChildTail(_titleLabel.GetPointer());
    _listView->AddChildTail(_rangeLabel.GetPointer());
    for (auto& row : _rows)
        _listView->AddChildTail(row.GetPointer());
    _listView->InitVram(_mainVramContext);

    ScanFiles();
    Select(0);
    if (!_previewDirty)
    {
        // Loud magenta instead of stale vram when the shot can't be read, so a
        // failed load cannot be mistaken for a dark screenshot.
        for (u32 i = 0; i < 256 * 256; i++)
            sPreview[i] = 0x7C1F;
        DC_FlushRange(sPreview, sizeof(sPreview));
        _previewDirty = true;
    }

    auto scrimBlendColor = Rgb<8, 8, 8>(
        scheme.inverseOnSurface.r + (scheme.scrim.r - scheme.inverseOnSurface.r) * 5 / 16,
        scheme.inverseOnSurface.g + (scheme.scrim.g - scheme.inverseOnSurface.g) * 5 / 16,
        scheme.inverseOnSurface.b + (scheme.scrim.b - scheme.inverseOnSurface.b) * 5 / 16);
    RgbMixer::MakeGradientPalette((u16*)GFX_PLTT_BG_MAIN, scrimBlendColor,
        scheme.GetColor(md::sys::color::surfaceContainerLow));
    GFX_PLTT_BG_MAIN[0] = ColorConverter::ToGBGR565(scheme.inverseOnSurface);
    GFX_PLTT_BG_MAIN[31] = ColorConverter::ToGBGR565(scheme.scrim);
    // BG1/BG2/BG3 stay off: no sheet or scrim from the App may cover the list.
    REG_DISPCNT = 0x211F1B & ~0x0E00;
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    REG_BG0CNT = 3;
    REG_DISPCNT_SUB = 0x40211015;

    Gx::MtxMode(GX_MTX_MODE_PROJECTION);
    mtx43_t orthoMtx =
    {
        2048, 0, 0,
        0, -21845, 0,
        0, 0, 4096 >> 5,
        -4096, 4096, 0
    };
    Gx::MtxLoad43(&orthoMtx);

    _fadeAnimator = Animator(16, 0, 16, &md::sys::motion::easing::linear);

    while (true)
    {
        Update();
        Draw();
        VBlank::Wait();
        VBlank();
        if (_exit)
        {
            bool fadeComplete = _fadeAnimator.Update();
            REG_MASTER_BRIGHT = 0x4000 | _fadeAnimator.GetValue();
            REG_MASTER_BRIGHT_SUB = 0x4000 | _fadeAnimator.GetValue();
            if (fadeComplete)
                break;
        }
        else
        {
            bool fadeComplete = _fadeAnimator.Update();
            if (fadeComplete)
            {
                REG_BLDCNT_SUB = 0;
                REG_MASTER_BRIGHT = 0;
                REG_MASTER_BRIGHT_SUB = 0;
            }
            else
            {
                int fade = _fadeAnimator.GetValue();
                REG_MASTER_BRIGHT = 0x4000 | fade;
                REG_MASTER_BRIGHT_SUB = 0x4000 | fade;
            }
        }
    }

    rtos_disableIrqMask(RTOS_IRQ_VCOUNT);
    rtos_setIrqFunc(RTOS_IRQ_VCOUNT, nullptr);
}

void ScreenshotsProcess::Exit()
{
    _fadeAnimator.Goto(16, 16, &md::sys::motion::easing::linear);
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
    // Drawn as Material with the active theme's colors, so the raw list stays
    // readable whatever custom artwork the active theme brings.
    ThemeInfoFactory themeInfoFactory;
    auto activeThemeInfo = themeInfoFactory.CreateFromThemeFolder(
        _appSettingsService.GetAppSettings().theme);
    std::unique_ptr<ThemeInfo> themeInfo;
    if (activeThemeInfo)
    {
        themeInfo = std::make_unique<ThemeInfo>("", ThemeType::Material, "", "", "",
            activeThemeInfo->GetPrimaryColor(), activeThemeInfo->GetIsDarkTheme());
    }
    else
    {
        themeInfo = themeInfoFactory.CreateFallbackTheme();
    }
    activeThemeInfo.reset();
    _theme = ThemeFactory().CreateFromThemeInfo(themeInfo.get());
    themeInfo.reset();
    _theme->LoadRomBrowserResources(_mainVramContext, _subVramContext);
    _bottomBackground = _theme->CreateRomBrowserBottomBackground();
    _bottomBackground->LoadResources(*_theme, _mainVramContext);
}

void ScreenshotsProcess::ScanFiles()
{
    _count = 0;
    Directory directory;
    if (directory.Open(SHOT_DIR) != FR_OK)
        return;

    FILINFO info;
    while (directory.Read(&info) == FR_OK && info.fname[0] != 0)
    {
        if ((info.fattrib & AM_DIR) || info.fname[0] == '.')
            continue;
        if (_count >= MAX_FILES)
            break;
        strncpy(_names[_count], info.fname, NAME_LENGTH - 1);
        _names[_count][NAME_LENGTH - 1] = 0;
        _count++;
    }
}

void ScreenshotsProcess::Select(int selected)
{
    if (_count == 0)
    {
        _selected = 0;
        _scroll = 0;
        return;
    }
    if (selected < 0)
        selected = 0;
    if ((u32)selected >= _count)
        selected = (int)_count - 1;
    _selected = selected;
    LoadPreview();
    EnsureVisible();
}

void ScreenshotsProcess::EnsureVisible()
{
    if (_selected < _scroll)
        _scroll = _selected;
    else if (_selected >= _scroll + VISIBLE_ROWS)
        _scroll = _selected - VISIBLE_ROWS + 1;
    if (_scroll > (int)_count - VISIBLE_ROWS)
        _scroll = (int)_count - VISIBLE_ROWS;
    if (_scroll < 0)
        _scroll = 0;
}

void ScreenshotsProcess::LoadPreview()
{
    _previewDirty = false;
    if (_count == 0 || _selected < 0 || (u32)_selected >= _count)
        return;

    char path[128];
    mini_snprintf(path, sizeof(path), SHOT_DIR "/%s", _names[_selected]);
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

    u32 rowBytes = (width * 3 + 3) & ~3;
    u8 row[256 * 3 + 4];
    for (u32 y = 0; y < height; y++)
    {
        if (!file.ReadExact(row, rowBytes))
            return;
        u32 outY = height - 1 - y;
        for (u32 x = 0; x < width; x++)
        {
            u8 b = row[x * 3], g = row[x * 3 + 1], r = row[x * 3 + 2];
            sPreview[outY * width + x] = ColorConverter::ToXBGR555(Rgb<5, 5, 5>(Rgb8(r, g, b)));
        }
    }
    DC_FlushRange(sPreview, sizeof(sPreview));
    _previewDirty = true;
}

void ScreenshotsProcess::HandleInput()
{
    if (_inputRepeater.Triggered(InputKey::B))
    {
        // Goto both asks this process to fade out and queues the App after it;
        // without it the manager would rebuild the viewer over and over.
        gProcessManager.Goto<App>();
        return;
    }
    if (_inputRepeater.Triggered(InputKey::DpadUp))
        Select(_selected - 1);
    else if (_inputRepeater.Triggered(InputKey::DpadDown))
        Select(_selected + 1);

    Point touchPoint;
    if (_inputRepeater.Triggered(InputKey::Touch) &&
        _inputRepeater.GetCurrentTouchPoint(touchPoint))
    {
        _backButton->HandlePenDown(touchPoint, _focusManager);
        _lastTouchPoint = touchPoint;
    }
    else if (_inputRepeater.Released(InputKey::Touch))
    {
        _backButton->HandlePenUp(_lastTouchPoint, _focusManager);
    }
    else if (_inputRepeater.Current(InputKey::Touch) &&
        _inputRepeater.GetCurrentTouchPoint(touchPoint))
    {
        _backButton->HandlePenMove(touchPoint, _focusManager);
        _lastTouchPoint = touchPoint;
    }
}

void ScreenshotsProcess::Update()
{
    if (!_exit)
        HandleInput();

    if (_bottomBackground)
        _bottomBackground->Update();

    const auto& scheme = _theme->GetMaterialColorScheme();
    auto back = scheme.GetColor(md::sys::color::surfaceContainerLow);
    auto selectedBack = scheme.GetColor(md::sys::color::surfaceContainerHighest);
    _titleLabel->SetPosition(48, 12);
    _titleLabel->SetBackgroundColor(back);
    _titleLabel->SetForegroundColor(scheme.onSurface);
    char range[24];
    if (_count == 0)
        mini_snprintf(range, sizeof(range), "0/0");
    else
    {
        int first = _scroll + 1;
        int last = _scroll + VISIBLE_ROWS;
        if (last > (int)_count)
            last = (int)_count;
        mini_snprintf(range, sizeof(range), "%d-%d/%u", first, last, _count);
    }
    _rangeLabel->SetPosition(160, 12);
    _rangeLabel->SetBackgroundColor(back);
    _rangeLabel->SetForegroundColor(scheme.onSurfaceVariant);
    _rangeLabel->SetText(range);
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        int idx = _scroll + i;
        _rows[i]->SetPosition(16, 40 + i * 24);
        if (_count == 0)
            _rows[i]->SetText(i == 0 ? "No screenshots" : "");
        else
            _rows[i]->SetText(idx < (int)_count ? _names[idx] : "");
        bool selected = idx == _selected;
        _rows[i]->SetBackgroundColor(selected ? selectedBack : back);
        _rows[i]->SetForegroundColor(selected ? scheme.onSurface : scheme.onSurfaceVariant);
    }
    _listView->Update();
}

void ScreenshotsProcess::Draw()
{
    gx_reset();
    Gx::Viewport(0, 0, 255, 191);
    Gx::MtxMode(GX_MTX_MODE_POSITION_VECTOR);
    Gx::MtxIdentity();

    GraphicsContext mainGraphicsContext { &_mainOam, &_mainObjPltt, &_rgb6Palette };

    _mainOam.Clear();
    _mainObjPltt.Reset();
    mainGraphicsContext.SetPriority(3);

    if (_bottomBackground)
        _bottomBackground->Draw(mainGraphicsContext);

    _listView->Draw(mainGraphicsContext);

    Gx::SwapBuffers(GX_XLU_SORT_MANUAL, GX_DEPTH_MODE_Z);
}

void ScreenshotsProcess::VBlank()
{
    dma_ntrStopDirect(0);
    _inputProvider.Sample();
    _inputRepeater.Update();
    _mainOam.Apply(GFX_OAM_MAIN);
    _mainObjPltt.Apply(GFX_PLTT_OBJ_MAIN);
    // Wipe the App's top-screen sprites (the selected game's logo) instead of
    // letting them sit over the preview bitmap.
    _subOam.Apply(GFX_OAM_SUB);

    if (_bottomBackground)
        _bottomBackground->VBlank();

    _listView->VBlank();

    // TEMPORARY: the backdrop proved the sub engine drives the upper screen.
    // Check that its BG vram window is readable, then try BG3 (App's cover
    // layer) instead of BG2 for the bitmap.
    GFX_BG_SUB[0] = 0x7C1F;
    bool vramMapped = (GFX_BG_SUB[0] == 0x7C1F);
    u32 subCnt = REG_DISPCNT_SUB;
    subCnt &= ~((1 << 8) | (1 << 9) | (1 << 10) | (1 << 11) | (1 << 12) | (1 << 13) | (1 << 15));
    if (!vramMapped)
    {
        REG_DISPCNT_SUB = subCnt & ~0xF;
        GFX_PLTT_BG_SUB[0] = 0x001F; // red: sub BG vram window unusable
        return;
    }
    // TEMPORARY: green at the buffer start, blue where a base-2 bitmap would
    // start (0x8000 bytes in).
    for (u32 i = 0; i < 256 * 16; i++)
    {
        sPreview[i] = 0x03E0;              // green: base 0
        sPreview[32 * 256 + i] = 0x03FF;   // yellow: base 0x4000
        sPreview[64 * 256 + i] = 0x7C00;   // blue: base 0x8000
    }
    memcpy((void*)GFX_BG_SUB, sPreview, sizeof(sPreview));
    _previewDirty = false;

    REG_DISPCNT_SUB = (subCnt & ~0xF) | 5 | (1 << 11);
    REG_BG3CNT_SUB = 0x4084;
    REG_BG3HOFS_SUB = 0;
    REG_BG3VOFS_SUB = 0;
    REG_BG3PA_SUB = 0x100;
    REG_BG3PB_SUB = 0;
    REG_BG3PC_SUB = 0;
    REG_BG3PD_SUB = 0x100;
    REG_BG3X_SUB = 0;
    REG_BG3Y_SUB = 0;
}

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
    // 256x192, written at the same 0x8000 offset the custom top background
    // uses (BG2 map base 2), so it anchors at the top of the screen.
    u16 sPreview[256 * 192] alignas(32);
    constexpr u32 kPreviewVramOffset = 0x8000;

    class ScreenshotListView : public ViewContainer
    {
    public:
        Rectangle GetBounds() const override { return Rectangle(0, 0, 256, 192); }
    };
}

ScreenshotsProcess::ScreenshotsProcess(IAppSettingsService& appSettingsService)
    : _mainObjPltt(GFX_PLTT_OBJ_MAIN)
    , _mainObjVram(GFX_OBJ_MAIN)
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
    REG_DISPCNT_SUB = 0x40211015;

    _buttonVram = IconButton2DView::UploadGraphics(_mainObjVram);

    mem_setVramEMapping(MEM_VRAM_E_LCDC);
    _rgb6Palette.UploadGraphics(_mainVramContext);
    mem_setVramEMapping(MEM_VRAM_E_TEX_PLTT_SLOT_0123);

    LoadTheme();

    const auto& scheme = _theme->GetMaterialColorScheme();
    const auto& fonts = _theme->GetFontRepository();

    _titleLabel = Label2DView::CreateShared(180, 16, 32, fonts->GetFont(FontType::Medium11));
    _titleLabel->SetText(I18n::Get(Str::Screenshots));

    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _rows[i] = Label2DView::CreateShared(224, 16, NAME_LENGTH, fonts->GetFont(FontType::Regular10));
        _rows[i]->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    }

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
    for (auto& row : _rows)
        _listView->AddChildTail(row.GetPointer());
    _listView->InitVram(_mainVramContext);

    ScanFiles();
    Select(0);

    auto scrimBlendColor = Rgb<8, 8, 8>(
        scheme.inverseOnSurface.r + (scheme.scrim.r - scheme.inverseOnSurface.r) * 5 / 16,
        scheme.inverseOnSurface.g + (scheme.scrim.g - scheme.inverseOnSurface.g) * 5 / 16,
        scheme.inverseOnSurface.b + (scheme.scrim.b - scheme.inverseOnSurface.b) * 5 / 16);
    RgbMixer::MakeGradientPalette((u16*)GFX_PLTT_BG_MAIN, scrimBlendColor,
        scheme.GetColor(md::sys::color::surfaceContainerLow));
    GFX_PLTT_BG_MAIN[0] = ColorConverter::ToGBGR565(scheme.inverseOnSurface);
    GFX_PLTT_BG_MAIN[31] = ColorConverter::ToGBGR565(scheme.scrim);
    REG_DISPCNT = 0x211F1B;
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

    _vcountIrqStarted = false;
    rtos_disableIrqMask(RTOS_IRQ_VCOUNT);
    rtos_setIrqFunc(RTOS_IRQ_VCOUNT, [] (u32 mask)
    {
        ((ScreenshotsProcess*)gProcessManager.GetRunningProcess())->VCountIrq();
    });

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
        Exit();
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
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        int idx = _scroll + i;
        _rows[i]->SetPosition(16, 48 + i * 22);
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

    _mainObjPltt.EndOfFrame();
    Gx::SwapBuffers(GX_XLU_SORT_MANUAL, GX_DEPTH_MODE_Z);
}

void ScreenshotsProcess::VCountIrq()
{
    _mainObjPltt.VCount();
}

void ScreenshotsProcess::VBlank()
{
    dma_ntrStopDirect(0);
    _inputProvider.Sample();
    _inputRepeater.Update();
    _mainOam.Apply(GFX_OAM_MAIN);
    if (!_vcountIrqStarted)
    {
        rtos_ackIrqMask(RTOS_IRQ_VCOUNT);
        rtos_enableIrqMask(RTOS_IRQ_VCOUNT);
        _mainObjPltt.VBlank();
        _vcountIrqStarted = true;
    }
    _mainObjPltt.VBlank();

    if (_bottomBackground)
        _bottomBackground->VBlank();

    _listView->VBlank();

    // The selected image fills the top screen in mode 5, like the theme
    // selector's preview.
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0xF) | 5 | (4 << 8);
    REG_BG2CNT_SUB = 0x4284; // 256x256 16bpp bitmap at sub BG VRAM + 0x8000
    REG_BG2HOFS_SUB = 0;
    REG_BG2VOFS_SUB = 0;
    gfx_setSubBg2Affine(256, 0, 0, 256, 0, 0);
    if (_previewDirty)
    {
        dma_ntrCopy32(3, sPreview, (u8*)GFX_BG_SUB + kPreviewVramOffset,
            256 * 192 * 2);
        _previewDirty = false;
    }
}

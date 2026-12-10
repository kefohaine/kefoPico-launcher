#include "common.h"
#include <algorithm>
#include <ctype.h>
#include <nds/arm9/cache.h>
#include <libtwl/mem/memVram.h>
#include <libtwl/gfx/gfx.h>
#include <libtwl/gfx/gfxOam.h>
#include <libtwl/gfx/gfxPalette.h>
#include <libtwl/gfx/gfxBackground.h>
#include <libtwl/gfx/gfxWindow.h>
#include <libtwl/gfx/gfxStatus.h>
#include <libtwl/gfx/gfx3d.h>
#include <libtwl/gfx/gfx3dCmd.h>
#include <libtwl/sys/sysPower.h>
#include "animation/Animator.h"
#include "gui/materialDesign.h"
#include "themes/material/MaterialColorSchemeFactory.h"
#include "core/math/ColorConverter.h"
#include "core/mini-printf.h"
#include "themes/DefaultFontRepository.h"
#include "Version.h"
#include "core/math/RgbMixer.h"
#include "i18n/I18n.h"
#include "gui/GraphicsContext.h"
#include "picoLoaderBootstrap.h"
#include "romBrowser/DisplayMode/RomBrowserDisplayModeFactory.h"
#include "romBrowser/Theme/Material/MaterialThemeFileIconFactory.h"
#include "romBrowser/views/cheats/CheatsBottomSheetView.h"
#include "romBrowser/views/filters/FiltersBottomSheetView.h"
#include "romBrowser/views/about/AboutBottomSheetView.h"
#include "romBrowser/views/about/KeybindsBottomSheetView.h"
#include "romBrowser/views/SettingsBottomSheetView.h"
#include "romBrowser/views/DisplaySettingsBottomSheetView.h"
#include "romBrowser/views/GameActionsBottomSheetView.h"
#include "romBrowser/views/BadgeUtils.h"
#include "romBrowser/views/SoundBottomSheetView.h"
#include "services/settings/RomBrowserSortMode.h"
#include "settings/SettingsProcess.h"
#include "bgm/AudioStreamPlayer.h"
#include "bgm/BgmService.h"
#include "themes/ThemeInfoFactory.h"
#include "themes/ThemeFactory.h"
#include "gui/Gx.h"
#include "splashTop.h"
#include "App.h"

#define SPLASH_FRAMES       44

// Display control for the browser, and for the boot page under it: the same
// mode with every background off, so only the version sprite shows over the
// white backdrop until the browser takes over.
#define BROWSER_DISPCNT         0x211F1B
#define SPLASH_BOTTOM_DISPCNT   (BROWSER_DISPCNT & ~(0x0F << 8))
#define SPLASH_VERSION_WIDTH    128

App::App(IAppSettingsService& appSettingsService, IBgmService& bgmService, IGameDataService& gameDataService)
    : _mainObjPltt(GFX_PLTT_OBJ_MAIN)
    , _mainObjVram(GFX_OBJ_MAIN)
    , _mainObjDialogVram(GFX_OBJ_MAIN, 128 * 1024)
    , _subObjVram(GFX_OBJ_SUB)
    , _textureVram((vu16*)0x06860000)
    , _texturePaletteVram((vu16*)0x6880000)
    , _mainVramContext(nullptr, &_mainObjVram, &_textureVram, &_texturePaletteVram)
    , _subVramContext(nullptr, &_subObjVram, nullptr, nullptr)
    , _screenshot(&_ioTaskQueue, &_mainObjVram, &_mainObjDialogVram, &_subObjVram)
    , _appSettingsService(appSettingsService)
    , _bgmService(bgmService)
    , _inputProvider(&_keyInputSource, &_touchInputSource)
    , _inputRepeater(&_inputProvider,
        InputKey::DpadLeft | InputKey::DpadRight | InputKey::DpadUp | InputKey::DpadDown | InputKey::L | InputKey::R,
        25, 8)
    , _romBrowserController(&appSettingsService, &gameDataService, &bgmService, &_ioTaskQueue, &_bgTaskQueue)
    , _displaySettingsBottomSheetViewModel(&_romBrowserController)
    , _romBrowserBottomScreenViewModel(&_romBrowserController)
    , _dialogPresenter(&_focusManager, &_mainObjDialogVram) { I18n::Initialize(appSettingsService.GetAppSettings().uiLanguage.GetString()); }

void App::InitVramMapping() const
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

void App::DisplaySplashScreen() const
{
    dma_ntrCopy32(3, splashTopTiles, GFX_BG_SUB, splashTopTilesLen);
    dma_ntrCopy32(3, splashTopMap, (u8*)GFX_BG_SUB + 0x3000, splashTopMapLen);
    mem_setVramHMapping(MEM_VRAM_H_LCDC);
    dma_ntrCopy32(3, splashTopPal, (void*)0x0689A000, splashTopPalLen);
    mem_setVramHMapping(MEM_VRAM_H_SUB_BG_EXT_PLTT_SLOT_0123);

    VBlank::Wait();

    sys_setMainEngineToBottomScreen();
    REG_DISPCNT_SUB = 0x40211015;
    REG_BG1HOFS_SUB = 0;
    REG_BG1VOFS_SUB = 0;
    REG_BG1CNT_SUB = 0x0680;
    REG_DISPCNT_SUB |= 1 << 9;
    REG_BLDCNT_SUB = 0x3D42;
    REG_BLDALPHA_SUB = 0x10;
    REG_MASTER_BRIGHT_SUB = 0;
}

// The bottom screen is white from power-on until the browser fades in. This
// puts the version and build on it meanwhile, small, bottom-right, so a boot
// says which launcher it is - for the time the theme takes to load, and then
// for the frames the splash holds. Drawn once here by hand, straight to the
// hardware, because the main loop and the palette manager's scanline machinery
// are not running yet; and left untouched by the loop until EndSplashBottom,
// so the page looks the same for the whole of its time on screen.
void App::ShowSplashVersion()
{
    static DefaultFontRepository sFonts;

    char text[48];
    FormatLauncherVersion(text, sizeof(text), true);

    _splashVersionLabel = Label2DView::CreateShared(SPLASH_VERSION_WIDTH, 16, 32, sFonts.GetFont(FontType::Medium10));
    _splashVersionLabel->SetHorizontalAlignment(Alignment::End);
    _splashVersionLabel->SetPosition(256 - 8 - SPLASH_VERSION_WIDTH, 192 - 8 - 16);
    _splashVersionLabel->SetBackgroundColor(Rgb<8, 8, 8>(255, 255, 255));
    _splashVersionLabel->SetForegroundColor(Rgb<8, 8, 8>(110, 112, 120));
    _splashVersionLabel->InitVram(_mainVramContext);
    _splashVersionLabel->SetText(text);
    _splashVersionLabel->VBlank();

    // Static, not a local: Apply copies the rows to palette ram with dma, and
    // dma cannot read the stack, which lives in dtcm - a local here handed the
    // sprite a row of garbage and the text came out as a smear of dark pixels.
    // Row 15 only, since Apply writes every row from the offset up.
    static SimplePaletteManager sPalette;
    sPalette.Reset(15);
    GraphicsContext context
    {
        &_mainOam,
        &sPalette,
        &_rgb6Palette
    };
    _mainOam.Clear();
    _splashVersionLabel->Draw(context);
    VBlank::Wait();
    _mainOam.Apply(GFX_OAM_MAIN);
    sPalette.Apply(GFX_PLTT_OBJ_MAIN);
    GFX_PLTT_BG_MAIN[0] = ColorConverter::ToGBGR565(Rgb<8, 8, 8>(255, 255, 255));
    REG_DISPCNT = SPLASH_BOTTOM_DISPCNT;
    REG_MASTER_BRIGHT = 0;
}

// The boot page hands the bottom screen to the browser: backgrounds on, colour
// 0 the browser's, and master brightness at full white for the fade to start
// from - the same white the page was, so nothing is seen to change until the
// browser comes through it.
void App::EndSplashBottom()
{
    _splashBottom = false;
    GFX_PLTT_BG_MAIN[0] = ColorConverter::ToGBGR565(_theme->GetMaterialColorScheme().inverseOnSurface);
    REG_DISPCNT = BROWSER_DISPCNT;
    REG_MASTER_BRIGHT = 0x4010;
}

void App::LoadTheme()
{
    ThemeInfoFactory themeInfoFactory;
    auto themeInfo = themeInfoFactory.CreateFromThemeFolder(_appSettingsService.GetAppSettings().theme);
    if (!themeInfo)
    {
        LOG_DEBUG("Failed to load theme '%s'. Using fallback theme.\n", _appSettingsService.GetAppSettings().theme.GetString());
        themeInfo = themeInfoFactory.CreateFallbackTheme();
    }
    _theme = ThemeFactory().CreateFromThemeInfo(themeInfo.get());
    themeInfo.reset();
    _theme->LoadRomBrowserResources(_mainVramContext, _subVramContext);
    _topBackground = _theme->CreateRomBrowserTopBackground();
    _topBackground->LoadResources(*_theme, _subVramContext);
    _bottomBackground = _theme->CreateRomBrowserBottomBackground();
    _bottomBackground->LoadResources(*_theme, _mainVramContext);
}

void App::VCountIrq()
{
    _mainObjPltt.VCount();
}

void App::VBlankIrq()
{
    // left alone only while the main engine holds the top screen's palettes for a screenshot
    if (!_screenshot.IsMirrorInPlace())
    {
        // a vcount still pending here is the last frame's, and would run after this walk
        rtos_ackIrqMask(RTOS_IRQ_VCOUNT);
        _mainObjPltt.VBlank();
    }
    VBlank::NotifyIrq();
}

void App::Run()
{
    _uiSounds.SetProfile(ParseSoundProfile(_appSettingsService.GetAppSettings().uiSounds.GetString()));

    // The hardware OAM still holds whatever the firmware or the previous
    // process left in it, and the splash turns the screens on before the
    // first VBlank copy of our (all-disabled) shadow tables. Without this,
    // a chunk of stale sprite flashes at the top-left during boot and on
    // slow theme loads (likely one half of upstream #82).
    _mainOam.Apply(GFX_OAM_MAIN);
    _subOam.Apply(GFX_OAM_SUB);

    InitVramMapping();
    DisplaySplashScreen();
    ShowSplashVersion();
    gx_init();

    _iconButtonViewVram = IconButton2DView::UploadGraphics(_mainObjVram);

    mem_setVramEMapping(MEM_VRAM_E_LCDC);
    _rgb6Palette.UploadGraphics(_mainVramContext);
    mem_setVramEMapping(MEM_VRAM_E_TEX_PLTT_SLOT_0123);

    _dialogPresenter.InitVram();

    LoadTheme();

    // Made before the vram states are stored, so the texture behind its text is
    // part of what a display mode change restores instead of being dropped by it.
    _toast = ToastView::CreateShared(&_theme->GetMaterialColorScheme(),
        _theme->GetFontRepository(), &_vblankTextureLoader);
    _toast->InitVram(_mainVramContext);

    _ioTaskQueue.StartThread(1, _ioTaskThreadStack, sizeof(_ioTaskThreadStack));
    _bgTaskQueue.StartThread(2, _bgTaskThreadStack, sizeof(_bgTaskThreadStack));

    StoreVramState(_vramStateBeforeMakeBottomScreenView);

    _romBrowserBottomScreenView = RomBrowserBottomScreenView::CreateShared(
        &_romBrowserBottomScreenViewModel,
        RomBrowserDisplayModeFactory().GetRomBrowserDisplayMode(
            _romBrowserController.GetRomBrowserDisplaySettings().layout),
        _theme->GetThemeFileIconFactory(),
        _theme->GetRomBrowserViewFactory(),
        &_vblankTextureLoader);
    _romBrowserBottomScreenView->InitVram(_mainVramContext);

    StoreVramState(_vramStateAfterMakeBottomScreenView);

    const auto& materialColorScheme = _theme->GetMaterialColorScheme();

    auto scrimBlendColor = Rgb<8, 8, 8>(
        materialColorScheme.inverseOnSurface.r + (materialColorScheme.scrim.r - materialColorScheme.inverseOnSurface.r) * 5 / 16,
        materialColorScheme.inverseOnSurface.g + (materialColorScheme.scrim.g - materialColorScheme.inverseOnSurface.g) * 5 / 16,
        materialColorScheme.inverseOnSurface.b + (materialColorScheme.scrim.b - materialColorScheme.inverseOnSurface.b) * 5 / 16);

    RgbMixer::MakeGradientPalette((u16*)GFX_PLTT_BG_MAIN, scrimBlendColor, materialColorScheme.GetColor(md::sys::color::surfaceContainerLow));

    // Colour 0 stays the boot page's white for now, and the backgrounds stay
    // off: EndSplashBottom gives both to the browser when the page hands over.
    GFX_PLTT_BG_MAIN[0] = ColorConverter::ToGBGR565(Rgb<8, 8, 8>(255, 255, 255));
    GFX_PLTT_BG_MAIN[31] = ColorConverter::ToGBGR565(materialColorScheme.scrim);
    REG_DISPCNT = SPLASH_BOTTOM_DISPCNT;
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    REG_BG0CNT = 3;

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
    rtos_setIrqFunc(RTOS_IRQ_VCOUNT, [] (u32 mask) { ((App*)gProcessManager.GetRunningProcess())->VCountIrq(); });

    LOG_DEBUG("Amount of main obj vram used: %d\n", _mainObjVram.GetState());

    _ioTaskQueue.Enqueue([this] (const vu8& cancelRequested)
    {
        _bgmService.StartBgmFromConfig();
        return TaskResult<void>::Completed();
    });

    _fadeAnimator = Animator(16, 0, 16, &md::sys::motion::easing::linear);

    MainLoop();
    // ~App frees the controller before the views, so nothing may still run on io
    _ioTaskQueue.WaitForQueued();

    _bgmService.StopBgm();
    rtos_disableIrqMask(RTOS_IRQ_VCOUNT);
    rtos_setIrqFunc(RTOS_IRQ_VCOUNT, nullptr);
}

void App::MainLoop()
{
    int fadeWaitFrames = SPLASH_FRAMES;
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
            {
                break;
            }
        }
        else if (_fadeIn)
        {
            if (fadeWaitFrames)
            {
                fadeWaitFrames--;
                REG_BLDALPHA_SUB = 16;
                // The bottom screen is the boot page at full brightness; the
                // white the fade will start from is the page's own.
                REG_MASTER_BRIGHT = 0;
            }
            else
            {
                if (_splashBottom)
                    EndSplashBottom();
                bool fadeComplete = _fadeAnimator.Update();
                if (fadeComplete)
                {
                    _fadeIn = false;
                    REG_BLDCNT_SUB = 0;
                    REG_DISPCNT_SUB &= ~(1 << 9);
                    REG_MASTER_BRIGHT = 0;
                }
                else
                {
                    int fade = _fadeAnimator.GetValue();
                    REG_BLDALPHA_SUB = ((16 - fade) << 8) | fade;
                    REG_MASTER_BRIGHT = 0x4000 | fade;
                }
            }
        }
    }
}

void App::Exit()
{
    _fadeAnimator.Goto(16, 16, &md::sys::motion::easing::linear);
    _exit = true;
}

void App::HandleTrigger(RomBrowserStateTrigger trigger, RomBrowserState newState)
{
    switch (trigger)
    {
        case RomBrowserStateTrigger::None:
        {
            break;
        }
        case RomBrowserStateTrigger::Launch:
        {
            // the save picker or the filters sheet goes with the launch: a
            // refused one comes back to the browser, and the sheet must not
            // stay up over it
            auto previousState = _romBrowserController.GetStateMachine().GetPreviousState();
            if (previousState == RomBrowserState::Filters)
                _dialogPresenter.CloseDialog();
            break;
        }
        case RomBrowserStateTrigger::LaunchRefused:
        {
            // the browser is back where it was, so say why the game did not start
            if (_toast)
                _toast->Show(_romBrowserController.GetLaunchRefusedText());
            break;
        }
        case RomBrowserStateTrigger::ShowGameInfo:
        {
            HandleShowGameInfoTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowGameActions:
        {
            HandleShowGameActionsTrigger();
            break;
        }
        case RomBrowserStateTrigger::HideGameActions:
        {
            HandleHideGameActionsTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowCheats:
        {
            HandleShowCheatsTrigger();
            break;
        }
        case RomBrowserStateTrigger::HideGameInfo:
        {
            HandleHideGameInfoTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowDisplaySettings:
        {
            HandleShowDisplaySettingsTrigger();
            break;
        }
        case RomBrowserStateTrigger::HideDisplaySettings:
        {
            HandleHideDisplaySettingsTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowSound:
        {
            HandleShowSoundTrigger();
            break;
        }
        case RomBrowserStateTrigger::HideSound:
        {
            HandleHideSoundTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowDisplay:
        {
            HandleShowDisplayTrigger();
            break;
        }
        case RomBrowserStateTrigger::HideDisplay:
        {
            HandleHideDisplayTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowAppearance:
        {
            HandleShowAppearanceTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowFilters:
        {
            HandleShowFiltersTrigger();
            break;
        }
        case RomBrowserStateTrigger::HideFilters:
        {
            HandleHideFiltersTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowAbout:
        {
            HandleShowAboutTrigger();
            break;
        }
        case RomBrowserStateTrigger::HideAbout:
        {
            HandleHideAboutTrigger();
            break;
        }
        case RomBrowserStateTrigger::ShowKeybinds:
        {
            HandleShowKeybindsTrigger();
            break;
        }
        case RomBrowserStateTrigger::HideKeybinds:
        {
            HandleHideKeybindsTrigger();
            break;
        }
        case RomBrowserStateTrigger::Navigate:
        {
            if (_dialogPresenter.IsBottomSheetVisible())
                _dialogPresenter.CloseDialog();
            HandleNavigateTrigger();
            break;
        }
        case RomBrowserStateTrigger::FolderLoadDone:
        {
            HandleFolderLoadDoneTrigger();
            break;
        }
        case RomBrowserStateTrigger::ChangeDisplayMode:
        {
            // A filter change rebuilds the browser behind its sheet, which
            // stays up; other sheets still close on a display change.
            if (newState != RomBrowserState::Filters)
                CloseSheetIfLeavingFilters();
            _changeDisplayMode = true;
            break;
        }
    }
}

void App::HandleShowGameInfoTrigger()
{
    auto cheatsViewModel = SharedPtr<CheatsViewModel>::MakeShared(_romBrowserController.GetTriggerFileInfo(), &_romBrowserController);
    auto cheatsDialog = CheatsBottomSheetView::CreateShared(
        std::move(cheatsViewModel), &_theme->GetMaterialColorScheme(), _theme->GetFontRepository(), &_focusManager);
    _dialogPresenter.ShowDialog(std::move(cheatsDialog));
}

void App::HandleShowCheatsTrigger()
{
    auto cheatsViewModel = SharedPtr<CheatsViewModel>::MakeShared(&_romBrowserController);
    auto cheatsDialog = CheatsBottomSheetView::CreateShared(
        std::move(cheatsViewModel), &_theme->GetMaterialColorScheme(), _theme->GetFontRepository(),
        &_focusManager);
    _dialogPresenter.ShowDialog(std::move(cheatsDialog));
}

void App::HandleHideGameInfoTrigger()
{
    _dialogPresenter.CloseDialog();
    _romBrowserBottomScreenView->Focus(_focusManager);
}

static bool IsNdsExtension(const char* extension)
{
    return extension &&
        extension[0] == '.' &&
        (extension[1] == 'n' || extension[1] == 'N') &&
        (extension[2] == 'd' || extension[2] == 'D') &&
        (extension[3] == 's' || extension[3] == 'S') &&
        extension[4] == 0;
}

/// @brief The game's name for the actions sheet: extension dropped, the
///        parenthesised region tags removed, and the gaps they leave tidied.
static void BuildGameActionsTitle(const char* fileName, char* out, u32 size)
{
    if (!fileName || size == 0)
    {
        if (size > 0)
            out[0] = 0;
        return;
    }
    u32 length = 0;
    while (fileName[length] && length + 1 < size)
    {
        out[length] = fileName[length];
        length++;
    }
    out[length] = 0;

    char* extension = strrchr(out, '.');
    if (IsNdsExtension(extension))
        *extension = 0;

    char* read = out;
    char* write = out;
    while (*read)
    {
        if (*read == '(')
        {
            while (*read && *read != ')')
                read++;
            if (*read == ')')
                read++;
            continue;
        }
        *write++ = *read++;
    }
    *write = 0;

    char* start = out;
    while (*start == ' ')
        start++;
    char* src = start;
    char* dst = start;
    bool lastWasSpace = false;
    while (*src)
    {
        if (*src == ' ')
        {
            if (!lastWasSpace)
                *dst++ = ' ';
            lastWasSpace = true;
        }
        else
        {
            *dst++ = *src;
            lastWasSpace = false;
        }
        src++;
    }
    if (dst > start && dst[-1] == ' ')
        dst--;
    *dst = 0;
    if (start != out)
        memmove(out, start, strlen(start) + 1);
}

void App::HandleShowGameActionsTrigger()
{
    char title[128];
    BuildGameActionsTitle(_romBrowserController.GetTriggerFileInfo().GetFileName(),
        title, sizeof(title));
    auto gameActionsDialog = GameActionsBottomSheetView::CreateShared(
        &_romBrowserController, title,
        &_theme->GetMaterialColorScheme(), _theme->GetFontRepository());
    _dialogPresenter.ShowDialog(std::move(gameActionsDialog));
}

void App::HandleHideGameActionsTrigger()
{
    _dialogPresenter.CloseDialog();
    _romBrowserBottomScreenView->Focus(_focusManager);
}

void App::HandleShowDisplaySettingsTrigger()
{
    auto settingsDialog = SettingsBottomSheetView::CreateShared(
        &_displaySettingsBottomSheetViewModel, &_appSettingsService,
        &_theme->GetMaterialColorScheme(), _theme->GetFontRepository());
    _dialogPresenter.ShowDialog(std::move(settingsDialog));
}

void App::HandleHideDisplaySettingsTrigger()
{
    _dialogPresenter.CloseDialog();
    _romBrowserBottomScreenView->Focus(_focusManager);
}

void App::HandleShowSoundTrigger()
{
    auto soundDialog = SoundBottomSheetView::CreateShared(
        &_romBrowserController, &_appSettingsService,
        _displaySettingsBottomSheetViewModel.GetIoTaskQueue(), &_uiSounds,
        &_theme->GetMaterialColorScheme(), _theme->GetFontRepository());
    _dialogPresenter.ShowDialog(std::move(soundDialog));
}

void App::HandleHideSoundTrigger()
{
    _dialogPresenter.CloseDialog();
    _romBrowserBottomScreenView->Focus(_focusManager);
}

void App::HandleShowDisplayTrigger()
{
    auto displayDialog = DisplaySettingsBottomSheetView::CreateShared(
        &_displaySettingsBottomSheetViewModel, &_theme->GetMaterialColorScheme(),
        _theme->GetFontRepository());
    displayDialog->SetGraphics(_iconButtonViewVram);
    _dialogPresenter.ShowDialog(std::move(displayDialog));
}

void App::HandleHideDisplayTrigger()
{
    _dialogPresenter.CloseDialog();
    _romBrowserBottomScreenView->Focus(_focusManager);
}

void App::HandleShowAppearanceTrigger()
{
    // The theme selector is its own process, as it was before the sheet.
    gProcessManager.Goto<SettingsProcess>();
}

void App::HandleShowFiltersTrigger()
{
    auto filtersViewModel = SharedPtr<FiltersViewModel>::MakeShared(&_romBrowserController);
    auto filtersDialog = FiltersBottomSheetView::CreateShared(
        std::move(filtersViewModel), &_theme->GetMaterialColorScheme(), _theme->GetFontRepository());
    _dialogPresenter.ShowDialog(std::move(filtersDialog));
}

void App::HandleShowAboutTrigger()
{
    auto aboutViewModel = SharedPtr<AboutViewModel>::MakeShared(&_romBrowserController);
    auto aboutDialog = AboutBottomSheetView::CreateShared(
        std::move(aboutViewModel), &_theme->GetMaterialColorScheme(), _theme->GetFontRepository());
    _dialogPresenter.ShowDialog(std::move(aboutDialog));
}

void App::HandleHideAboutTrigger()
{
    _dialogPresenter.CloseDialog();
    _romBrowserBottomScreenView->Focus(_focusManager);
}

void App::HandleShowKeybindsTrigger()
{
    auto dialog = KeybindsBottomSheetView::CreateShared(&_romBrowserController,
        &_theme->GetMaterialColorScheme(), _theme->GetFontRepository());
    _dialogPresenter.ShowDialog(std::move(dialog));
}

void App::HandleHideKeybindsTrigger()
{
    _dialogPresenter.CloseDialog();
    _romBrowserBottomScreenView->Focus(_focusManager);
}

void App::HandleHideFiltersTrigger()
{
    _dialogPresenter.CloseDialog();
    _romBrowserBottomScreenView->Focus(_focusManager);
}

// An entry picked from the filters sheet takes the sheet with it. Closing it and
// showing the next sheet in the same frame is fine: the presenter keeps the
// new one waiting until the old one has slid out, and Update holds input off
// meanwhile, so nothing can navigate away under a sheet that is still queued.
void App::CloseSheetIfLeavingFilters()
{
    if (_romBrowserController.GetStateMachine().GetPreviousState() == RomBrowserState::Filters)
        _dialogPresenter.CloseDialog();
}

void App::HandleNavigateTrigger()
{
    if (!_romBrowserBottomScreenView->IsAppBarFocused(_focusManager))
    {
        _focusManager.Unfocus();
    }
    else
    {
        // The app bar already holds focus, so the clear above is skipped and the
        // handoff below would never fire: FolderLoadDone only takes over when
        // focus is null. That is how stepping out of an EMPTY folder used to
        // strand the highlight on the back button - an empty listing has no row
        // to focus, so Focus() had fallen back to the app bar on the way in.
        // Flag it instead of nulling here, for the same reason as the panels.
        _focusListAfterFolderLoad = true;
    }
}

void App::HandleFolderLoadDoneTrigger()
{
    _romBrowserTopScreenView.Reset();
    RestoreVramState(_vramStateAfterMakeBottomScreenView);
    auto displayMode = RomBrowserDisplayModeFactory().GetRomBrowserDisplayMode(
        _romBrowserController.GetRomBrowserDisplaySettings().layout);
    _romBrowserTopScreenView = RomBrowserTopScreenView::CreateShared(
        _romBrowserController.GetRomBrowserViewModel(),
        displayMode,
        _theme->GetThemeFileIconFactory(),
        _theme->GetRomBrowserViewFactory(),
        &_theme->GetMaterialColorScheme());
    _romBrowserTopScreenView->InitVram(_subVramContext);
    _romBrowserBottomScreenView->RomBrowserViewModelInvalidated(_mainVramContext);
    // Normally focus is null here (the navigated-from list row was destroyed) and
    // this puts it on the newly loaded folder. When the navigation started with
    // the app bar focused - from a panel, from the back arrow, or from a folder
    // whose listing was empty - focus is still on that button, so the flag makes
    // us move it onto the entry instead: a straight app-bar -> list handoff,
    // never through null. Focus() falls back to the app bar on its own if the
    // folder that just loaded has nothing to put the highlight on.
    if (_focusListAfterFolderLoad || !_focusManager.GetCurrentFocus())
        _romBrowserBottomScreenView->Focus(_focusManager);
    _focusListAfterFolderLoad = false;
}

void App::HandleChangeDisplayModeTrigger(RomBrowserState newState)
{
    _dialogPresenter.ClearOldFocus();
    RestoreVramState(_vramStateBeforeMakeBottomScreenView);
    auto displayMode = RomBrowserDisplayModeFactory().GetRomBrowserDisplayMode(
        _romBrowserController.GetRomBrowserDisplaySettings().layout);
    _romBrowserBottomScreenView = RomBrowserBottomScreenView::CreateShared(
        &_romBrowserBottomScreenViewModel,
        displayMode,
        _theme->GetThemeFileIconFactory(),
        _theme->GetRomBrowserViewFactory(),
        &_vblankTextureLoader);
    _romBrowserBottomScreenView->InitVram(_mainVramContext);
    StoreVramState(_vramStateAfterMakeBottomScreenView);
    _romBrowserTopScreenView = RomBrowserTopScreenView::CreateShared(
        _romBrowserController.GetRomBrowserViewModel(),
        displayMode,
        _theme->GetThemeFileIconFactory(),
        _theme->GetRomBrowserViewFactory(),
        &_theme->GetMaterialColorScheme());
    _romBrowserTopScreenView->InitVram(_subVramContext);
    _romBrowserBottomScreenView->RomBrowserViewModelInvalidated(_mainVramContext);
    if (newState == RomBrowserState::Browser)
        _romBrowserBottomScreenView->Focus(_focusManager);
}

void App::Update()
{
    // Copying the captured frame out of vram is far too long for vblank, so it
    // happens here, in the visible period.
    _screenshot.Update();

    // The io thread is what finishes a capture, so the answer turns up a few
    // frames after the shutter. Saying so only once it is on the card means the
    // message is true, and it also puts it safely outside the picture.
    if (_toast)
    {
        switch (Screenshot::TakeResult())
        {
            case Screenshot::Result::Saved:
                _toast->Show(I18n::Get(Str::ScreenshotSaved));
                break;
            case Screenshot::Result::Failed:
                _toast->Show(I18n::Get(Str::ScreenshotSaveFailed));
                break;
            case Screenshot::Result::Busy:
                _toast->Show(I18n::Get(Str::ScreenshotBusy));
                break;
            case Screenshot::Result::None:
                break;
        }
        _toast->Update();
    }

    const auto& stateMachine = _romBrowserController.GetStateMachine();
    _romBrowserController.Update();
    auto curState = stateMachine.GetCurrentState();
    if (_changeDisplayMode)
    {
        HandleChangeDisplayModeTrigger(curState);
        _changeDisplayMode = false;
    }
    if (stateMachine.HasStateChanged())
    {
        HandleTrigger(stateMachine.GetLastTrigger(), curState);
    }

    bool isRomBrowserVisible = _romBrowserBottomScreenViewModel.IsRomBrowserVisible();
    if (isRomBrowserVisible && !_exit &&
        curState != RomBrowserState::Launching)
    {
        HandleInput();
    }

    if (_topBackground)
        _topBackground->Update();
    if (_bottomBackground)
        _bottomBackground->Update();

    _dialogPresenter.Update();

    _romBrowserBottomScreenView->Update();
    if (isRomBrowserVisible)
    {
        _romBrowserTopScreenView->Update();
        _romBrowserController.GetRomBrowserViewModel()->SetIconFrameCounter(
            _romBrowserController.GetRomBrowserViewModel()->GetIconFrameCounter() + 1);
    }
}

void App::Draw()
{
    gx_reset();
    Gx::Viewport(0, 0, 255, 191);
    Gx::MtxMode(GX_MTX_MODE_POSITION_VECTOR);
    Gx::MtxIdentity();

    GraphicsContext mainGraphicsContext
    {
        &_mainOam,
        &_mainObjPltt,
        &_rgb6Palette
    };
    GraphicsContext subGraphicsContext
    {
        &_subOam,
        &_subObjPltt,
        nullptr
    };

    _mainOam.Clear();
    _subOam.Clear();
    _mainObjPltt.Reset();
    _subObjPltt.Reset();
    badges::BeginFrame();
    mainGraphicsContext.SetPriority(3);
    subGraphicsContext.SetPriority(2);

    if (_topBackground)
        _topBackground->Draw(subGraphicsContext);
    if (!_changeDisplayMode && _romBrowserBottomScreenViewModel.IsRomBrowserVisible())
    {
        _romBrowserTopScreenView->Draw(subGraphicsContext);
    }

    if (_splashBottom)
    {
        // The boot page is what ShowSplashVersion put in the hardware oam and
        // palette, and it stays exactly that until EndSplashBottom: nothing is
        // drawn on this engine and VBlank leaves its oam and palette alone, so
        // the page cannot change its look between the theme loading and the
        // splash holding. The browser is not drawn either: with the
        // backgrounds off, its sprites would be the only part of it to show.
    }
    else
    {
        if (_bottomBackground)
            _bottomBackground->Draw(mainGraphicsContext);

        _dialogPresenter.ApplyClipArea(mainGraphicsContext);
        if (!_changeDisplayMode)
        {
            _romBrowserBottomScreenView->Draw(mainGraphicsContext);
        }
        mainGraphicsContext.ResetClipArea();

        _dialogPresenter.Draw(mainGraphicsContext);
    }

    // Last, so nothing the browser draws afterwards can land on top of it. And
    // not at all while a screenshot has this engine: on the frame it is actually
    // mirrored, anything of ours drawn here would end up in that picture instead
    // of on this one.
    //
    // The test is deliberately wider than that one frame - it is true from the
    // moment the top half is queued until the mirror is handed back. Being too
    // wide costs a frame or two of a message that is inside the capture's flash
    // anyway; being too narrow puts the message inside a saved screenshot.
    if (_toast)
    {
        if (_screenshot.IsMirroringMainEngine())
            _toast->Suppress();
        else
            _toast->Draw(mainGraphicsContext);
    }

    _mainObjPltt.EndOfFrame();

    Gx::SwapBuffers(GX_XLU_SORT_MANUAL, GX_DEPTH_MODE_Z);
}

void App::VBlank()
{
    dma_ntrStopDirect(0); // stop hblank dma
    // Arms a pending bottom screen capture for the frame whose sprites go up a
    // few lines down, so the saved image is the one the player asked for.
    _screenshot.VBlankBegin();
    _inputProvider.Sample();
    _inputRepeater.Update();
    // The main engine keeps the boot page as drawn until the fade begins.
    if (!_splashBottom)
        _mainOam.Apply(GFX_OAM_MAIN);
    _subOam.Apply(GFX_OAM_SUB);
    _subObjPltt.Apply(GFX_PLTT_OBJ_SUB);

    if (!_vcountIrqStarted)
    {
        rtos_ackIrqMask(RTOS_IRQ_VCOUNT);
        rtos_enableIrqMask(RTOS_IRQ_VCOUNT);
        // the boot page's empty scheme, so the vcount irq has one if the theme selector left a match on
        _mainObjPltt.VBlank();
        // from the next vblank the irq walks the palettes, so a frame the main loop misses keeps its colors
        rtos_setIrqFunc(RTOS_IRQ_VBLANK, [] (u32 mask) { ((App*)gProcessManager.GetRunningProcess())->VBlankIrq(); });
        _vcountIrqStarted = true;
    }

    if (_topBackground)
        _topBackground->VBlank();
    if (_bottomBackground)
        _bottomBackground->VBlank();

    _dialogPresenter.VBlank();

    // Above the mirroring below, and it has to stay there: this writes the main
    // engine's window and display control registers, which from the next
    // statement on belong to the capture.
    if (_toast)
        _toast->VBlank();

    // While a screenshot borrows sub background vram, the top screen view has
    // to sit out: it uploads the selected cover there and marks it done, so an
    // upload during those frames would be lost for good. Skipping means it
    // simply retries once the block is back.
    if (_romBrowserBottomScreenViewModel.IsRomBrowserVisible() && !_screenshot.IsBusy())
    {
        _romBrowserTopScreenView->VBlank();
    }
    _romBrowserBottomScreenView->VBlank();

    _vblankTextureLoader.VBlank();

    // Mirroring the sub engine onto the main one has to be the last word on the
    // frame: it needs this frame's sub sprites uploaded, and every register it
    // copies would otherwise be written over again below. The cover's matrix and
    // window cannot be read back off the sub engine, so the view that computes
    // them restates them in between.
    if (_screenshot.MirrorSubEngineIfPending())
    {
        if (_romBrowserTopScreenView)
            _romBrowserTopScreenView->MirrorToMainEngine();
        _screenshot.ArmMirroredCapture();
    }
}

void App::StoreVramState(VramState& vramState) const
{
    vramState._mainObjVramState = _mainObjVram.GetState();
    vramState._texVramState = _textureVram.GetState();
    vramState._texPlttVramState = _texturePaletteVram.GetState();
    vramState._subObjVramState = _subObjVram.GetState();
}

void App::RestoreVramState(const VramState& vramState)
{
    _mainObjVram.SetState(vramState._mainObjVramState);
    _textureVram.SetState(vramState._texVramState);
    _texturePaletteVram.SetState(vramState._texPlttVramState);
    _subObjVram.SetState(vramState._subObjVramState);
}

void App::HandleInput()
{
    // SELECT's random pick owns the controls until it starts, so a stray press
    // can't navigate away from the game it is showing.
    if (_romBrowserController.IsRandomLaunchPending())
        return;

    // A sheet that just replaced another can be left without focus for a
    // frame; put it back before the input goes anywhere.
    if (_dialogPresenter.IsBottomSheetVisible())
        _dialogPresenter.EnsureFocus();
    else if (!_focusManager.GetCurrentFocus())
    {
        // A sheet that was opened over a rebuilt browser can leave nothing
        // focused; put the browser back before the next frame's input.
        _romBrowserBottomScreenView->Focus(_focusManager);
    }

    // START takes a screenshot on press. The armed flag waits for START to be
    // seen released once after boot, so a key held from the home menu cannot
    // fire a capture before the player touches it. Nothing fires during the
    // opening fade: its brightness writes would be saved and then restored.
    if (!_inputRepeater.Current(InputKey::Start))
        _screenshotArmed = true;
    else if (_screenshotArmed && !_fadeIn && _inputRepeater.Triggered(InputKey::Start))
    {
        _screenshotArmed = false;
        _screenshot.RequestBothScreens();
    }

    // Leaping by initial only makes sense in name order. Under most recent
    // sorting the triggers do nothing but say so.
    const bool leapBlocked =
        _romBrowserController.GetRomBrowserDisplaySettings().sortMode == RomBrowserSortMode::RecentlyPlayed
        && !_dialogPresenter.IsBottomSheetVisible()
        && (_inputRepeater.Triggered(InputKey::L) || _inputRepeater.Triggered(InputKey::R));

    if (leapBlocked)
    {
        if (_toast)
            _toast->Show(I18n::Get(Str::Unavailable));
    }
    else if (!_dialogPresenter.IsBottomSheetVisible() &&
        _inputRepeater.Triggered(InputKey::Select))
    {
        // SELECT picks a random game, as the Keybinds sheet says. Show it in
        // the browser first: the controller waits a second, then launches it.
        // Claim the frame before the focused view sees it.
        int randomIndex = _romBrowserBottomScreenViewModel.PickRandomGame();
        if (randomIndex >= 0)
        {
            _romBrowserBottomScreenView->SelectItem(randomIndex);
            _romBrowserBottomScreenView->Focus(_focusManager);
        }
    }
    else
    {
        _focusManager.Update(_inputRepeater);
    }
    Point touchPoint;
    if (_inputRepeater.Triggered(InputKey::Touch) &&
        _inputRepeater.GetCurrentTouchPoint(touchPoint))
    {
        // pen down
        if (_dialogPresenter.IsBottomSheetVisible())
        {
            _dialogPresenter.HandlePenDown(touchPoint, _focusManager);
        }
        else
        {
            _romBrowserBottomScreenView->HandlePenDown(touchPoint, _focusManager);
        }
        _lastTouchPoint = touchPoint;
    }
    else if (_inputRepeater.Released(InputKey::Touch))
    {
        // pen up
        if (_dialogPresenter.IsBottomSheetVisible())
        {
            _dialogPresenter.HandlePenUp(_lastTouchPoint, _focusManager);
        }
        else
        {
            _romBrowserBottomScreenView->HandlePenUp(_lastTouchPoint, _focusManager);
        }
    }
    else if (_inputRepeater.Current(InputKey::Touch)
        && _inputRepeater.GetCurrentTouchPoint(touchPoint))
    {
        // pen move
        if (_dialogPresenter.IsBottomSheetVisible())
        {
            _dialogPresenter.HandlePenMove(touchPoint, _focusManager);
        }
        else
        {
            _romBrowserBottomScreenView->HandlePenMove(touchPoint, _focusManager);
        }
        _lastTouchPoint = touchPoint;
    }

    // Short menu cues. A confirms, B backs out, and anything that moves the
    // selection or opens something gets the lighter move sound.
    if (_inputRepeater.Triggered(InputKey::A) || _inputRepeater.Triggered(InputKey::Start))
        _uiSounds.Play(UiSound::Confirm);
    else if (_inputRepeater.Triggered(InputKey::B))
        _uiSounds.Play(UiSound::Cancel);
    else if (_inputRepeater.Triggered(InputKey::DpadUp) ||
        _inputRepeater.Triggered(InputKey::DpadDown) ||
        _inputRepeater.Triggered(InputKey::DpadLeft) ||
        _inputRepeater.Triggered(InputKey::DpadRight) ||
        _inputRepeater.Triggered(InputKey::L) ||
        _inputRepeater.Triggered(InputKey::R) ||
        _inputRepeater.Triggered(InputKey::X) ||
        _inputRepeater.Triggered(InputKey::Y) ||
        _inputRepeater.Triggered(InputKey::Select) ||
        _inputRepeater.Triggered(InputKey::Touch))
    {
        _uiSounds.Play(UiSound::Move);
    }
}

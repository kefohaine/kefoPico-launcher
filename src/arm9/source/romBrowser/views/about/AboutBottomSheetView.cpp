#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/OamBuilder.h"
#include "gui/palette/GradientPalette.h"
#include "gui/palette/DirectPalette.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "lnhChipLogo.h"
#include "kefohaineIcon.h"
#include "settingsIcon.h"
#include "checkboxChecked.h"
#include "Version.h"
#include "i18n/I18n.h"
#include "rtcIpc.h"
#include "backlightIpc.h"
#include "romBrowser/views/SheetUtils.h"
#include "AboutBottomSheetView.h"

#define COLUMN_WIDTH        128
#define LEFT_X              0
#define RIGHT_X             128
#define LOGO_ART            32
#define LOGO_X              (LEFT_X + (COLUMN_WIDTH - LOGO_ART) / 2)
#define KEFO_ICON_X         (RIGHT_X + (COLUMN_WIDTH - LOGO_ART) / 2)
#define LOGO_Y              10
#define NAME_Y              46
#define BY_Y                58
#define BUILD_X             sheet::Border
#define BUILD_WIDTH         168
#define BUILD_Y             70
#define COMMIT_X            184
#define COMMIT_WIDTH        56
#define SUBTITLE_Y          (BUILD_Y + sheet::RowHeight)
#define ROWS_Y              (SUBTITLE_Y + 18)
#define ROW_SPACING         sheet::MenuRowHeight

AboutBottomSheetView::AboutBottomSheetView(SharedPtr<AboutViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(nullptr, materialColorScheme, fontRepository,
        Geometry { 0, ROWS_Y, ROW_SPACING, sheet::ContentWidth })
    , _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
{
    char text[96];
    _upstreamName = sheet::AddLabel(*this, fontRepository, FontType::Medium10,
        COLUMN_WIDTH, 16, "Pico Launcher", Alignment::Center);
    _upstreamBy = sheet::AddLabel(*this, fontRepository, FontType::Regular10,
        COLUMN_WIDTH, 24, I18n::Get(Str::ByLnh), Alignment::Center);
    char version[16];
    FormatLauncherVersion(version, sizeof(version), false);
    mini_snprintf(text, sizeof(text), "kefoPico %s", version);
    strcpy(_forkNameText, text);
    _forkName = sheet::AddLabel(*this, fontRepository, FontType::Medium10,
        COLUMN_WIDTH, 24, text, Alignment::Center);
    _forkBy = sheet::AddLabel(*this, fontRepository, FontType::Regular10,
        COLUMN_WIDTH, 24, I18n::Get(Str::ByKefo), Alignment::Center);

    if (kLauncherRepo[0] != 0)
        mini_snprintf(text, sizeof(text), "github.com/%s", kLauncherRepo);
    else
        text[0] = 0;
    strcpy(_buildText, text);
    _buildLabel = sheet::AddLabel(*this, fontRepository, FontType::Medium7_5,
        BUILD_WIDTH, 80, text, Alignment::Start);

    if (kLauncherBuild[0] != 0)
        mini_snprintf(_commitText, sizeof(_commitText), "(%s)", kLauncherBuild);
    _commitLabel = sheet::AddLabel(*this, fontRepository, FontType::Medium7_5,
        COMMIT_WIDTH, 16, _commitText, Alignment::End);
    _subtitleLabel = sheet::AddLabel(*this, fontRepository, FontType::Regular10,
        sheet::ContentWidth, 48, "", Alignment::Start);

    static const Icon kIcons[ITEM_COUNT] =
    {
        { settingsIconTiles, settingsIconTilesLen },
        { checkboxCheckedTiles, checkboxCheckedTilesLen }
    };
    AddItem(I18n::Get(Str::Settings), nullptr, MenuItemView::Layout::Menu, &kIcons[0]);
    AddItem(I18n::Get(Str::Cheats), nullptr, MenuItemView::Layout::Menu, &kIcons[1]);
    for (int i = 0; i < ITEM_COUNT; i++)
        GetItem(i)->SetPlaysNavigationCue(true);
}

void AboutBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _logoVramOffset = sheet::LoadSprite(*objVramManager,
        lnhChipLogoTiles, lnhChipLogoTilesLen);
    _kefoIconVramOffset = sheet::LoadSprite(*objVramManager,
        kefohaineIconTiles, kefohaineIconTilesLen);
}

void AboutBottomSheetView::Update()
{
    int y = _position.y;
    _upstreamName->SetText("Pico Launcher");
    _upstreamBy->SetText(I18n::Get(Str::ByLnh));
    _forkName->SetText(_forkNameText);
    _forkBy->SetText(I18n::Get(Str::ByKefo));
    _buildLabel->SetText(_buildText);
    _commitLabel->SetText(_commitText);

    rtc_datetime_t dateTime;
    rtc_readDateTime(&dateTime);
    auto bcd = [] (u8 value) { return (value >> 4) * 10 + (value & 0xF); };
    char subtitle[96];
    int length = mini_snprintf(subtitle, sizeof(subtitle), "20%02d-%02d-%02d %02d:%02d",
        bcd(dateTime.date.year), bcd(dateTime.date.month), bcd(dateTime.date.monthDay),
        bcd(dateTime.time.hour), bcd(dateTime.time.minute));
    if (++_batteryQueryFrames >= 60)
    {
        _batteryQueryFrames = 0;
        battery_query();
    }
    if (battery_isKnown())
    {
        const char* battery = battery_isExternalPower() ? I18n::Get(Str::ExternalPower)
            : (battery_isLow() ? I18n::Get(Str::BatteryLow) : I18n::Get(Str::BatteryOk));
        mini_snprintf(subtitle + length, sizeof(subtitle) - length, "  %s", battery);
    }
    _subtitleLabel->SetText(subtitle);

    _upstreamName->SetPosition(LEFT_X, y + NAME_Y);
    _upstreamBy->SetPosition(LEFT_X, y + BY_Y);
    _forkName->SetPosition(RIGHT_X, y + NAME_Y);
    _forkBy->SetPosition(RIGHT_X, y + BY_Y);
    _buildLabel->SetPosition(BUILD_X, y + BUILD_Y);
    _commitLabel->SetPosition(COMMIT_X, y + BUILD_Y);
    _subtitleLabel->SetPosition(BUILD_X, y + SUBTITLE_Y);
    MenuSheetView::Update();
}

void AboutBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        const auto back = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
        const auto& bright = _materialColorScheme->onSurface;
        const auto& body = _materialColorScheme->onSurfaceVariant;
        const auto& faint = _materialColorScheme->outline;
        auto paint = [&](const SharedPtr<Label2DView>& label, const Rgb<8, 8, 8>& color)
        {
            label->SetBackgroundColor(back);
            label->SetForegroundColor(color);
        };
        paint(_upstreamName, bright);
        paint(_upstreamBy, body);
        paint(_forkName, bright);
        paint(_forkBy, body);
        paint(_buildLabel, faint);
        paint(_commitLabel, faint);
        paint(_subtitleLabel, faint);
        BottomSheetView::Draw(graphicsContext);

        int logoY = _position.y + LOGO_Y;
        if (graphicsContext.IsVisible(Rectangle(LOGO_X, logoY, LOGO_ART, LOGO_ART)))
        {
            u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
                GradientPalette(back, body), logoY, logoY + LOGO_ART);
            auto oams = graphicsContext.GetOamManager().AllocOams(1);
            OamBuilder::OamWithSize<LOGO_ART, LOGO_ART>(LOGO_X, logoY, _logoVramOffset >> 7)
                .WithPalette16(paletteRow).WithPriority(graphicsContext.GetPriority()).Build(oams[0]);
        }
        if (graphicsContext.IsVisible(Rectangle(KEFO_ICON_X, logoY, LOGO_ART, LOGO_ART)))
        {
            u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(
                DirectPalette(kefohaineIconPal), logoY, logoY + LOGO_ART);
            auto oams = graphicsContext.GetOamManager().AllocOams(1);
            OamBuilder::OamWithSize<LOGO_ART, LOGO_ART>(KEFO_ICON_X, logoY, _kefoIconVramOffset >> 7)
                .WithPalette16(paletteRow).WithPriority(graphicsContext.GetPriority()).Build(oams[0]);
        }
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

void AboutBottomSheetView::Activate(int index)
{
    if (index == 0)
        _viewModel->ShowSettings();
    else if (index == 1)
        _viewModel->ShowCheats();
}

void AboutBottomSheetView::Close()
{
    _viewModel->Close();
}

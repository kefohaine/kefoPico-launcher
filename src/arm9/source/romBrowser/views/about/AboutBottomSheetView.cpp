#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/OamBuilder.h"
#include "gui/palette/GradientPalette.h"
#include "gui/palette/DirectPalette.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "lnhChipLogo.h"
#include "kefoPicoIcon.h"
#include "settingsIcon.h"
#include "controllerIcon.h"
#include "cheatSelector.h"
#include "Version.h"
#include "i18n/I18n.h"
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
#define BUILD_Y             74
#define COMMIT_X            184
#define COMMIT_WIDTH        56
#define ROWS_Y              sheet::Below(BUILD_Y, sheet::RowHeight)
#define ROW_SPACING         sheet::MenuRowHeight

static const Str kItemNames[2] = { Str::Preferences, Str::Keybinds };

AboutBottomSheetView::AboutBottomSheetView(SharedPtr<AboutViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
{
    char text[96];
    _upstreamName = AddLabel(fontRepository, FontType::Medium10, COLUMN_WIDTH, 16, "Pico Launcher", Alignment::Center);
    _upstreamBy = AddLabel(fontRepository, FontType::Regular10, COLUMN_WIDTH, 24,
        I18n::Get(Str::ByLnh), Alignment::Center);
    char version[16];
    FormatLauncherVersion(version, sizeof(version), false);
    mini_snprintf(text, sizeof(text), "kefoPico %s", version);
    strcpy(_forkNameText, text);
    _forkName = AddLabel(fontRepository, FontType::Medium10, COLUMN_WIDTH, 24, text, Alignment::Center);
    _forkBy = AddLabel(fontRepository, FontType::Regular10, COLUMN_WIDTH, 24,
        I18n::Get(Str::ByKefo), Alignment::Center);

    if (kLauncherRepo[0] != 0)
        mini_snprintf(text, sizeof(text), "github.com/%s", kLauncherRepo);
    else
        text[0] = 0;
    strcpy(_buildText, text);
    _buildLabel = AddLabel(fontRepository, FontType::Medium7_5, BUILD_WIDTH, 80, text, Alignment::Start);

    if (kLauncherBuild[0] != 0)
        mini_snprintf(_commitText, sizeof(_commitText), "(%s)", kLauncherBuild);
    _commitLabel = AddLabel(fontRepository, FontType::Medium7_5, COMMIT_WIDTH, 16,
        _commitText, Alignment::End);

    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _items[i] = MenuItemView::CreateShared(this, i, sheet::ContentWidth,
            I18n::Get(kItemNames[i]), nullptr,
            materialColorScheme->primary, materialColorScheme, fontRepository);
        AddChildTail(_items[i].GetPointer());
    }
}

SharedPtr<Label2DView> AboutBottomSheetView::AddLabel(const IFontRepository* fontRepository,
    FontType fontType, u32 width, u32 maxChars, const char* text, Alignment alignment)
{
    auto label = Label2DView::CreateShared(width, 16, maxChars, fontRepository->GetFont(fontType));
    label->SetHorizontalAlignment(alignment);
    label->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    label->SetText(text);
    AddChildTail(label.GetPointer());
    return label;
}

void AboutBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);
    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _logoVramOffset = LoadSprite(*objVramManager, lnhChipLogoTiles, lnhChipLogoTilesLen);
    _kefoIconVramOffset = LoadSprite(*objVramManager, kefoPicoIconTiles, kefoPicoIconTilesLen);

    _items[0]->SetIconVramOffset(LoadSprite(*objVramManager, settingsIconTiles, settingsIconTilesLen));
    _items[1]->SetIconVramOffset(LoadSprite(*objVramManager, controllerIconTiles, controllerIconTilesLen));
    u32 selectorOffset = LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetSelectorVramOffset(selectorOffset);
}

u32 AboutBottomSheetView::LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const
{
    u32 vramOffset = vramManager.Alloc(tilesLength);
    dma_ntrCopy32(3, tiles, vramManager.GetVramAddress(vramOffset), tilesLength);
    return vramOffset;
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
    _upstreamName->SetPosition(LEFT_X, y + NAME_Y);
    _upstreamBy->SetPosition(LEFT_X, y + BY_Y);
    _forkName->SetPosition(RIGHT_X, y + NAME_Y);
    _forkBy->SetPosition(RIGHT_X, y + BY_Y);
    _buildLabel->SetPosition(BUILD_X, y + BUILD_Y);
    _commitLabel->SetPosition(COMMIT_X, y + BUILD_Y);
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetPosition(sheet::Border, y + ROWS_Y + i * ROW_SPACING);
    BottomSheetView::Update();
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
                DirectPalette(kefoPicoIconPal), logoY, logoY + LOGO_ART);
            auto oams = graphicsContext.GetOamManager().AllocOams(1);
            OamBuilder::OamWithSize<LOGO_ART, LOGO_ART>(KEFO_ICON_X, logoY, _kefoIconVramOffset >> 7)
                .WithPalette16(paletteRow).WithPriority(graphicsContext.GetPriority()).Build(oams[0]);
        }
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool AboutBottomSheetView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        Close();
        return true;
    }
    return false;
}

SharedPtr<View> AboutBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    int idx = -1;
    for (int i = 0; i < ITEM_COUNT; i++)
        if (currentFocus.GetPointer() == _items[i].GetPointer()) idx = i;
    if (idx < 0) return nullptr;
    if (direction == FocusMoveDirection::Down && idx + 1 < ITEM_COUNT)
        return _items[idx + 1];
    if (direction == FocusMoveDirection::Up && idx > 0)
        return _items[idx - 1];
    return nullptr;
}

void AboutBottomSheetView::Activate(int index)
{
    if (index == 0)
        _viewModel->ShowPreferences();
    else if (index == 1)
        _viewModel->ShowKeybinds();
}

void AboutBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_items[0]);
}

void AboutBottomSheetView::Close()
{
    _viewModel->Close();
}

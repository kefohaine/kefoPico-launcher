#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/OamBuilder.h"
#include "gui/palette/GradientPalette.h"
#include "gui/palette/DirectPalette.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "lnhChipLogo.h"
#include "kefoPicoIcon.h"
#include "settingsIcon.h"
#include "folderIcon.h"
#include "picturesIcon.h"
#include "Version.h"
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
#define BUILD_X             16
#define BUILD_WIDTH         180
#define BUILD_Y             74
#define RANGE_X             200
#define RANGE_WIDTH         40
#define ROWS_Y              94
#define ROW_SPACING         24
#define BUTTON_X            20
#define BUTTON_WIDTH        72
#define DESCRIPTION_X       96
#define DESCRIPTION_WIDTH   144
#define SAVE_X              20
#define SAVE_WIDTH          204

static const struct { const char* button; const char* action; } kCommands[] =
{
    { "X",        "favorite. hold: completed" },
    { "Y",        "cheats for this game" },
    { "L R",      "previous or next initial" },
    { "SELECT+A", "random game in this folder" },
    { "START",    "hold: save a screenshot" },
    { "B",        "folder up, or close a panel" },
    { "X",        "in cheats: every cheat off" },
};
static const int kCommandCount = sizeof(kCommands) / sizeof(kCommands[0]);

static const char* const kItemNames[3] = { "Keybinds", "Saves", "Screenshots" };

AboutBottomSheetView::AboutBottomSheetView(SharedPtr<AboutViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
{
    char text[96];
    _upstreamName = AddLabel(fontRepository, FontType::Medium10, COLUMN_WIDTH, 16, "Pico Launcher", Alignment::Center);
    _upstreamBy = AddLabel(fontRepository, FontType::Regular10, COLUMN_WIDTH, 24, "by the LNH team", Alignment::Center);
    char version[16];
    FormatLauncherVersion(version, sizeof(version), false);
    mini_snprintf(text, sizeof(text), "kefoPico %s", version);
    _forkName = AddLabel(fontRepository, FontType::Medium10, COLUMN_WIDTH, 24, text, Alignment::Center);
    _forkBy = AddLabel(fontRepository, FontType::Regular10, COLUMN_WIDTH, 24, "by kefohaine", Alignment::Center);

    if (kLauncherRepo[0] != 0 && kLauncherBuild[0] != 0)
        mini_snprintf(text, sizeof(text), "%s @ %s", kLauncherRepo, kLauncherBuild);
    else if (kLauncherRepo[0] != 0)
        mini_snprintf(text, sizeof(text), "%s", kLauncherRepo);
    else if (kLauncherBuild[0] != 0)
        mini_snprintf(text, sizeof(text), "build %s", kLauncherBuild);
    else
        text[0] = 0;
    _buildLabel = AddLabel(fontRepository, FontType::Medium7_5, BUILD_WIDTH, 80, text, Alignment::Start);

    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _items[i] = MenuItemView::CreateShared(this, i, 224, kItemNames[i], nullptr,
            materialColorScheme->primary, materialColorScheme, fontRepository);
        AddChildTail(_items[i].GetPointer());
    }
    _items[2]->SetEnabled(false);

    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _commandButtons[i] = AddLabel(fontRepository, FontType::Medium10, BUTTON_WIDTH, 10, "", Alignment::Start);
        _commandLabels[i] = AddLabel(fontRepository, FontType::Regular10, DESCRIPTION_WIDTH, 40, "", Alignment::Start);
        _saveLabels[i] = AddLabel(fontRepository, FontType::Regular10, SAVE_WIDTH, 80, "", Alignment::Start);
    }
    _rangeLabel = AddLabel(fontRepository, FontType::Medium7_5, RANGE_WIDTH, 16, "", Alignment::End);
    ShowPage(Page::Main);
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

void AboutBottomSheetView::ShowPage(Page page)
{
    _page = page;
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetVisible(page == Page::Main);
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _commandButtons[i]->SetText("");
        _commandLabels[i]->SetText("");
        _saveLabels[i]->SetText("");
    }
    if (page == Page::Keybinds)
        ShowCommandsFrom(_commandScroll);
    else if (page == Page::Saves)
        ShowSavesFrom(_saveScroll);
    else
        _rangeLabel->SetText("");
}

void AboutBottomSheetView::ShowCommandsFrom(int scroll)
{
    int maxScroll = kCommandCount > VISIBLE_ROWS ? kCommandCount - VISIBLE_ROWS : 0;
    if (scroll > maxScroll) scroll = maxScroll;
    if (scroll < 0) scroll = 0;
    _commandScroll = scroll;
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        int idx = scroll + i;
        _commandButtons[i]->SetText(idx < kCommandCount ? kCommands[idx].button : "");
        _commandLabels[i]->SetText(idx < kCommandCount ? kCommands[idx].action : "");
    }
    char text[16];
    int last = scroll + VISIBLE_ROWS;
    if (last > kCommandCount) last = kCommandCount;
    mini_snprintf(text, sizeof(text), "%d-%d of %d", scroll + 1, last, kCommandCount);
    _rangeLabel->SetText(text);
}

void AboutBottomSheetView::ShowSavesFrom(int scroll)
{
    int count = (int)_viewModel->GetSaveFileCount();
    int maxScroll = count > VISIBLE_ROWS ? count - VISIBLE_ROWS : 0;
    if (scroll > maxScroll) scroll = maxScroll;
    if (scroll < 0) scroll = 0;
    _saveScroll = scroll;
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        int idx = scroll + i;
        _saveLabels[i]->SetText(idx < count ? _viewModel->GetSaveFile(idx) : "");
    }
    char text[16];
    int last = scroll + VISIBLE_ROWS;
    if (last > count) last = count;
    mini_snprintf(text, sizeof(text), "%d-%d of %d", count == 0 ? 0 : scroll + 1, last, count);
    _rangeLabel->SetText(text);
}

void AboutBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);
    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _logoVramOffset = LoadSprite(*objVramManager, lnhChipLogoTiles, lnhChipLogoTilesLen);
    _kefoIconVramOffset = LoadSprite(*objVramManager, kefoPicoIconTiles, kefoPicoIconTilesLen);

    static const unsigned int* const kIcons[ITEM_COUNT] =
        { settingsIconTiles, folderIconTiles, picturesIconTiles };
    static const u32 kIconLengths[ITEM_COUNT] =
        { settingsIconTilesLen, folderIconTilesLen, picturesIconTilesLen };
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetIconVramOffset(LoadSprite(*objVramManager, kIcons[i], kIconLengths[i]));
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
    _upstreamName->SetPosition(LEFT_X, y + NAME_Y);
    _upstreamBy->SetPosition(LEFT_X, y + BY_Y);
    _forkName->SetPosition(RIGHT_X, y + NAME_Y);
    _forkBy->SetPosition(RIGHT_X, y + BY_Y);
    _buildLabel->SetPosition(BUILD_X, y + BUILD_Y);
    _rangeLabel->SetPosition(RANGE_X, y + BUILD_Y);
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetPosition(16, y + ROWS_Y + i * ROW_SPACING);
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _commandButtons[i]->SetPosition(BUTTON_X, y + ROWS_Y + i * ROW_SPACING + 4);
        _commandLabels[i]->SetPosition(DESCRIPTION_X, y + ROWS_Y + i * ROW_SPACING + 4);
        _saveLabels[i]->SetPosition(SAVE_X, y + ROWS_Y + i * ROW_SPACING + 4);
    }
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
        for (int i = 0; i < VISIBLE_ROWS; i++)
        {
            paint(_commandButtons[i], bright);
            paint(_commandLabels[i], body);
            paint(_saveLabels[i], body);
        }
        paint(_rangeLabel, faint);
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
        if (_page != Page::Main)
            ShowPage(Page::Main);
        else
            _viewModel->Close();
        return true;
    }
    return false;
}

SharedPtr<View> AboutBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    if (_page != Page::Main)
    {
        if (direction == FocusMoveDirection::Up)
            _page == Page::Keybinds ? ShowCommandsFrom(_commandScroll - 1) : ShowSavesFrom(_saveScroll - 1);
        else if (direction == FocusMoveDirection::Down)
            _page == Page::Keybinds ? ShowCommandsFrom(_commandScroll + 1) : ShowSavesFrom(_saveScroll + 1);
        return nullptr;
    }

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
        ShowPage(Page::Keybinds);
    else if (index == 1)
        ShowPage(Page::Saves);
}

void AboutBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_items[0]);
}

void AboutBottomSheetView::Close()
{
    _viewModel->Close();
}

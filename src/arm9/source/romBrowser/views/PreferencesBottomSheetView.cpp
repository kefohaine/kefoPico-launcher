#include "common.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "themeIcon.h"
#include "coverflowIcon.h"
#include "checkboxChecked.h"
#include "cheatSelector.h"
#include "languageIcon.h"
#include "i18n/I18n.h"
#include "PreferencesBottomSheetView.h"

#define TITLE_X             sheet::TitleX
#define TITLE_Y             sheet::Padding
#define TITLE_WIDTH         sheet::TitleWidth

#define ITEMS_X             sheet::Border
#define ITEM_WIDTH          sheet::ContentWidth
#define ITEMS_Y             sheet::Below(TITLE_Y, sheet::TitleHeight)
#define ITEM_SPACING        sheet::MenuRowHeight

PreferencesBottomSheetView::PreferencesBottomSheetView(DisplaySettingsViewModel* viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(viewModel)
    , _materialColorScheme(materialColorScheme)
{
    _titleLabel = Label2DView::CreateShared(sheet::TitleWidth, sheet::TitleHeight, 25,
        fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetText(I18n::Get(Str::Preferences));
    AddChildTail(_titleLabel.GetPointer());

    const char* names[ITEM_COUNT] =
    {
        I18n::Get(Str::Appearance),
        I18n::Get(Str::Display),
        I18n::Get(Str::Cheats),
        I18n::Get(Str::Language)
    };
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _items[i] = MenuItemView::CreateShared(this, i, ITEM_WIDTH, names[i], nullptr,
            materialColorScheme->primary, materialColorScheme, fontRepository);
        AddChildTail(_items[i].GetPointer());
    }
}

void PreferencesBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;

    static const unsigned int* const kTiles[ITEM_COUNT] =
        { themeIconTiles, coverflowIconTiles, checkboxCheckedTiles, languageIconTiles };
    static const u32 kTilesLength[ITEM_COUNT] =
        { themeIconTilesLen, coverflowIconTilesLen, checkboxCheckedTilesLen, languageIconTilesLen };
    u32 selectorVramOffset = LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        _items[i]->SetIconVramOffset(LoadSprite(*objVramManager, kTiles[i], kTilesLength[i]));
        _items[i]->SetSelectorVramOffset(selectorVramOffset);
    }
}

u32 PreferencesBottomSheetView::LoadSprite(IVramManager& vramManager,
    const unsigned int* tiles, u32 tilesLength) const
{
    u32 vramOffset = vramManager.Alloc(tilesLength);
    dma_ntrCopy32(3, tiles, vramManager.GetVramAddress(vramOffset), tilesLength);
    return vramOffset;
}

void PreferencesBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetPosition(ITEMS_X, y + ITEMS_Y + i * ITEM_SPACING);
    BottomSheetView::Update();
}

void PreferencesBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        _titleLabel->SetBackgroundColor(_materialColorScheme->GetColor(md::sys::color::surfaceContainerLow));
        _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
        BottomSheetView::Draw(graphicsContext);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool PreferencesBottomSheetView::HandleInput(
    const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        _viewModel->Close();
        return true;
    }
    return false;
}

SharedPtr<View> PreferencesBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    int idx = -1;
    for (int i = 0; i < ITEM_COUNT; i++)
        if (currentFocus.GetPointer() == _items[i].GetPointer()) idx = i;
    if (idx < 0)
        return nullptr;
    if (direction == FocusMoveDirection::Down && idx + 1 < ITEM_COUNT)
        return _items[idx + 1];
    if (direction == FocusMoveDirection::Up && idx > 0)
        return _items[idx - 1];
    return nullptr;
}

void PreferencesBottomSheetView::Activate(int index)
{
    if (index == ITEM_APPEARANCE)
        _viewModel->ShowAppearance();
    else if (index == ITEM_DISPLAY)
        _viewModel->ShowDisplay();
    else if (index == ITEM_CHEATS)
        _viewModel->ShowCheats();
    else if (index == ITEM_LANGUAGE)
        _viewModel->ShowLanguage();
}

void PreferencesBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_items[ITEM_APPEARANCE]);
}

void PreferencesBottomSheetView::Close()
{
    _viewModel->Close();
}

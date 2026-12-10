#include "common.h"
#include <string.h>
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/settings/IAppSettingsService.h"
#include "core/task/TaskQueue.h"
#include "cheatSelector.h"
#include "App.h"
#include "../IRomBrowserController.h"
#include "LanguageBottomSheetView.h"

#define TITLE_X             sheet::TitleX
// Six rows need to fit the 160 px below the sheet's open position, so this
// sheet uses a slightly tighter rhythm than the others.
#define TITLE_Y             8
#define TITLE_WIDTH         sheet::TitleWidth

#define ITEMS_X             sheet::Border
#define ITEM_WIDTH          sheet::ContentWidth
#define ITEMS_Y             (TITLE_Y + sheet::TitleHeight + 4)
#define ITEM_SPACING        20

LanguageBottomSheetView::LanguageBottomSheetView(IAppSettingsService* settings,
    IRomBrowserController* controller, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : _settings(settings)
    , _controller(controller)
    , _materialColorScheme(materialColorScheme)
    , _currentItem(FindCurrentItem())
{
    _titleLabel = Label2DView::CreateShared(TITLE_WIDTH, sheet::TitleHeight, 25,
        fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetText(I18n::Get(Str::Language));
    AddChildTail(_titleLabel.GetPointer());

    for (int i = 0; i < ITEM_COUNT; i++)
    {
        const char* name = i == 0
            ? I18n::Get(Str::System)
            : I18n::LanguageName((Language)(i - 1));
        _items[i] = MenuItemView::CreateShared(this, i, ITEM_WIDTH, name, nullptr,
            materialColorScheme->primary, materialColorScheme, fontRepository);
        if (i == _currentItem)
            _items[i]->SetActive(true);
        AddChildTail(_items[i].GetPointer());
    }
}

int LanguageBottomSheetView::FindCurrentItem() const
{
    const char* setting = _settings->GetAppSettings().uiLanguage.GetString();
    if (!setting || setting[0] == 0 || !strcasecmp(setting, "system"))
        return 0;
    for (u32 i = 0; i < (u32)Language::Count; i++)
    {
        if (!strcasecmp(setting, I18n::LanguageSetting((Language)i)))
            return (int)i + 1;
    }
    return 0;
}

void LanguageBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;

    u32 selectorVramOffset = objVramManager->Alloc(cheatSelectorTilesLen);
    dma_ntrCopy32(3, cheatSelectorTiles,
        objVramManager->GetVramAddress(selectorVramOffset), cheatSelectorTilesLen);
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetSelectorVramOffset(selectorVramOffset);
}

void LanguageBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    for (int i = 0; i < ITEM_COUNT; i++)
        _items[i]->SetPosition(ITEMS_X, y + ITEMS_Y + i * ITEM_SPACING);
    BottomSheetView::Update();
}

void LanguageBottomSheetView::Draw(GraphicsContext& graphicsContext)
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

bool LanguageBottomSheetView::HandleInput(
    const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        Close();
        return true;
    }
    return false;
}

SharedPtr<View> LanguageBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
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

void LanguageBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_items[_currentItem]);
}

void LanguageBottomSheetView::Activate(int index)
{
    if (index < 0 || index >= ITEM_COUNT)
        return;
    if (index == _currentItem)
    {
        Close();
        return;
    }
    Select(index);
}

void LanguageBottomSheetView::Select(int index)
{
    _settings->GetAppSettings().uiLanguage = index == 0
        ? "system"
        : I18n::LanguageSetting((Language)(index - 1));

    // Queue the write on the browser's io queue, then restart without waiting.
    // The running App waits for its queue after the exit fade, so the next App
    // reads the new setting from disk; blocking here instead would freeze the
    // sheet behind whatever else the io thread is doing.
    IAppSettingsService* settings = _settings;
    _controller->GetIoTaskQueue()->Enqueue([settings] (const vu8& cancelRequested)
    {
        settings->Save();
        return TaskResult<void>::Completed();
    });

    gProcessManager.Goto<App>();
}

void LanguageBottomSheetView::Close()
{
    _controller->HideLanguage();
}

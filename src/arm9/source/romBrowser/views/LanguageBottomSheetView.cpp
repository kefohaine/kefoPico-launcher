#include "common.h"
#include <string.h>
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/settings/IAppSettingsService.h"
#include "core/task/TaskQueue.h"
#include "App.h"
#include "../IRomBrowserController.h"
#include "LanguageBottomSheetView.h"

LanguageBottomSheetView::LanguageBottomSheetView(IAppSettingsService* settings,
    IRomBrowserController* controller, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Language), materialColorScheme, fontRepository,
        Geometry { 8, 8 + sheet::TitleHeight + 4, 20, sheet::ContentWidth })
    , _settings(settings)
    , _controller(controller)
    , _currentItem(FindCurrentItem())
{
    AddItem(I18n::Get(Str::System), nullptr, MenuItemView::Layout::Menu);
    for (u32 i = 0; i < (u32)Language::Count; i++)
        AddItem(I18n::LanguageName((Language)i), nullptr, MenuItemView::Layout::Menu);

    GetItem(_currentItem)->SetActive(true);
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

void LanguageBottomSheetView::Update()
{
    MenuSheetView::Update();
    if (_pendingRestart)
    {
        _pendingRestart = false;
        gProcessManager.Goto<App>();
    }
}

void LanguageBottomSheetView::Focus(FocusManager& focusManager)
{
    auto item = GetItem(_currentItem);
    if (!item)
        item = GetItem(0);
    if (item)
        focusManager.Focus(item);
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

    // Restart from Update rather than from the input handler: calling Goto
    // while the focus manager is walking the sheet can leave the process
    // half-torn-down.
    _pendingRestart = true;
}

void LanguageBottomSheetView::Close()
{
    _controller->HideLanguage();
}

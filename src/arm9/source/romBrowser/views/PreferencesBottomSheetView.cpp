#include "common.h"
#include <string.h>
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/settings/IAppSettingsService.h"
#include "core/task/TaskQueue.h"
#include "App.h"
#include "themeIcon.h"
#include "coverflowIcon.h"
#include "checkboxChecked.h"
#include "languageIcon.h"
#include "i18n/I18n.h"
#include "PreferencesBottomSheetView.h"

PreferencesBottomSheetView::PreferencesBottomSheetView(DisplaySettingsViewModel* viewModel,
    IAppSettingsService* settings, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Preferences), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _viewModel(viewModel)
    , _settings(settings)
{
    _selectedLanguageIndex = CurrentLanguageIndex();

    static const Icon kIcons[ITEM_COUNT] =
    {
        { languageIconTiles, languageIconTilesLen },
        { themeIconTiles, themeIconTilesLen },
        { coverflowIconTiles, coverflowIconTilesLen },
        { checkboxCheckedTiles, checkboxCheckedTilesLen }
    };

    AddItem(I18n::Get(Str::Language), "", MenuItemView::Layout::Menu, &kIcons[ITEM_LANGUAGE]);
    AddItem(I18n::Get(Str::Appearance), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_APPEARANCE]);
    AddItem(I18n::Get(Str::Display), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_DISPLAY]);
    AddItem(I18n::Get(Str::Cheats), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_CHEATS]);
}

int PreferencesBottomSheetView::CurrentLanguageIndex() const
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

const char* PreferencesBottomSheetView::SelectedLanguageLabel() const
{
    if (_selectedLanguageIndex == 0)
        return I18n::Get(Str::System);
    return I18n::LanguageName((Language)(_selectedLanguageIndex - 1));
}

void PreferencesBottomSheetView::Update()
{
    MenuSheetView::Update();
    GetItem(ITEM_LANGUAGE)->SetStateText(SelectedLanguageLabel());

    if (_pendingRestart)
    {
        _pendingRestart = false;
        gProcessManager.Goto<App>();
    }
}

void PreferencesBottomSheetView::Activate(int index)
{
    if (index == ITEM_LANGUAGE)
    {
        CycleLanguage();
        return;
    }

    // Leaving for another sheet applies the pending language; if it changed,
    // the restart wins and the other sheet is not opened.
    if (ApplyLanguageIfChanged())
        return;

    if (index == ITEM_APPEARANCE)
        _viewModel->ShowAppearance();
    else if (index == ITEM_DISPLAY)
        _viewModel->ShowDisplay();
    else if (index == ITEM_CHEATS)
        _viewModel->ShowCheats();
}

void PreferencesBottomSheetView::CycleLanguage()
{
    int count = 1 + (int)Language::Count;
    _selectedLanguageIndex = (_selectedLanguageIndex + 1) % count;
}

bool PreferencesBottomSheetView::ApplyLanguageIfChanged()
{
    if (_selectedLanguageIndex == CurrentLanguageIndex())
        return false;

    _settings->GetAppSettings().uiLanguage = _selectedLanguageIndex == 0
        ? "system"
        : I18n::LanguageSetting((Language)(_selectedLanguageIndex - 1));

    IAppSettingsService* settings = _settings;
    _viewModel->GetIoTaskQueue()->Enqueue([settings] (const vu8& cancelRequested)
    {
        settings->Save();
        return TaskResult<void>::Completed();
    });
    _pendingRestart = true;
    return true;
}

void PreferencesBottomSheetView::Close()
{
    if (!ApplyLanguageIfChanged())
        _viewModel->Close();
}

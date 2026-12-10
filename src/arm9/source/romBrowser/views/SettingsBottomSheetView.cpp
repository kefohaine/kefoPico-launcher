#include "common.h"
#include <string.h>
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/settings/IAppSettingsService.h"
#include "core/task/TaskQueue.h"
#include "App.h"
#include "themeIcon.h"
#include "coverflowIcon.h"
#include "controllerIcon.h"
#include "musicIcon.h"
#include "languageIcon.h"
#include "i18n/I18n.h"
#include "audio/UiSoundService.h"
#include "core/task/TaskQueue.h"
#include "SettingsBottomSheetView.h"

SettingsBottomSheetView::SettingsBottomSheetView(DisplaySettingsViewModel* viewModel,
    IAppSettingsService* settings, UiSoundService* uiSounds,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Settings), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _viewModel(viewModel)
    , _settings(settings)
    , _uiSounds(uiSounds)
{
    _selectedLanguageIndex = CurrentLanguageIndex();

    static const Icon kIcons[ITEM_COUNT] =
    {
        { languageIconTiles, languageIconTilesLen },
        { musicIconTiles, musicIconTilesLen },
        { coverflowIconTiles, coverflowIconTilesLen },
        { themeIconTiles, themeIconTilesLen },
        { controllerIconTiles, controllerIconTilesLen }
    };

    AddItem(I18n::Get(Str::Language), "", MenuItemView::Layout::Menu, &kIcons[ITEM_LANGUAGE]);
    AddItem(I18n::Get(Str::AudioFeedback), "", MenuItemView::Layout::Menu, &kIcons[ITEM_AUDIO_FEEDBACK]);
    AddItem(I18n::Get(Str::Display), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_DISPLAY]);
    AddItem(I18n::Get(Str::Appearance), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_APPEARANCE]);
    AddItem(I18n::Get(Str::Keybinds), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_KEYBINDS]);
}

int SettingsBottomSheetView::CurrentLanguageIndex() const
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

const char* SettingsBottomSheetView::SelectedLanguageLabel() const
{
    if (_selectedLanguageIndex == 0)
        return I18n::Get(Str::System);
    return I18n::LanguageName((Language)(_selectedLanguageIndex - 1));
}

void SettingsBottomSheetView::Update()
{
    MenuSheetView::Update();
    GetItem(ITEM_LANGUAGE)->SetStateText(SelectedLanguageLabel());
    GetItem(ITEM_AUDIO_FEEDBACK)->SetStateText(SoundProfileName(_uiSounds->GetProfile()));

    if (_pendingRestart)
    {
        _pendingRestart = false;
        gProcessManager.Goto<App>();
    }
}

void SettingsBottomSheetView::Activate(int index)
{
    if (index == ITEM_LANGUAGE)
    {
        CycleLanguage();
        PlayUiSound(UiSound::On);
        return;
    }

    // Leaving for another sheet applies the pending language; if it changed,
    // the restart wins and the other sheet is not opened.
    if (ApplyLanguageIfChanged())
        return;

    if (index == ITEM_KEYBINDS)
        _viewModel->ShowKeybinds();
    else if (index == ITEM_DISPLAY)
        _viewModel->ShowDisplay();
    else if (index == ITEM_APPEARANCE)
        _viewModel->ShowAppearance();
    else if (index == ITEM_AUDIO_FEEDBACK)
    {
        SoundProfile next = _uiSounds->GetProfile() == SoundProfile::On
            ? SoundProfile::Off : SoundProfile::On;
        if (next == SoundProfile::Off)
        {
            // The off cue plays while interactions are still on.
            PlayUiSound(UiSound::Off);
            _uiSounds->SetProfile(SoundProfile::Off);
        }
        else
        {
            _uiSounds->SetProfile(SoundProfile::On);
            PlayUiSound(UiSound::On);
        }
        _settings->GetAppSettings().uiSounds = SoundProfileSetting(next);
        IAppSettingsService* settings = _settings;
        _viewModel->GetIoTaskQueue()->Enqueue([settings] (const vu8& cancelRequested)
        {
            settings->Save();
            return TaskResult<void>::Completed();
        });
    }
}

void SettingsBottomSheetView::CycleLanguage()
{
    int count = 1 + (int)Language::Count;
    _selectedLanguageIndex = (_selectedLanguageIndex + 1) % count;
}

bool SettingsBottomSheetView::ApplyLanguageIfChanged()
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

void SettingsBottomSheetView::Close()
{
    if (!ApplyLanguageIfChanged())
        _viewModel->Close();
}

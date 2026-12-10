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
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "romBrowser/views/SheetUtils.h"
#include "flagUk.h"
#include "flagFrance.h"
#include "flagGermany.h"
#include "flagItaly.h"
#include "flagSpain.h"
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
    _audioFeedback = _uiSounds->GetProfile() == SoundProfile::On;

    static const Icon kIcons[ITEM_COUNT] =
    {
        { languageIconTiles, languageIconTilesLen },
        { musicIconTiles, musicIconTilesLen },
        { coverflowIconTiles, coverflowIconTilesLen },
        { themeIconTiles, themeIconTilesLen },
        { controllerIconTiles, controllerIconTilesLen }
    };

    AddItem(I18n::Get(Str::Language), "", MenuItemView::Layout::Menu, nullptr);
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

void SettingsBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _languageIconVram = sheet::LoadSprite(*objVramManager,
        languageIconTiles, languageIconTilesLen);
    _flagVram[0] = sheet::LoadSprite(*objVramManager, flagUkTiles, flagUkTilesLen);
    _flagVram[1] = sheet::LoadSprite(*objVramManager, flagFranceTiles, flagFranceTilesLen);
    _flagVram[2] = sheet::LoadSprite(*objVramManager, flagGermanyTiles, flagGermanyTilesLen);
    _flagVram[3] = sheet::LoadSprite(*objVramManager, flagItalyTiles, flagItalyTilesLen);
    _flagVram[4] = sheet::LoadSprite(*objVramManager, flagSpainTiles, flagSpainTilesLen);
}

void SettingsBottomSheetView::Update()
{
    MenuSheetView::Update();

    static const u16* const kFlagPalettes[5] =
    {
        flagUkPal, flagFrancePal, flagGermanyPal, flagItalyPal, flagSpainPal
    };
    auto languageItem = GetItem(ITEM_LANGUAGE);
    if (_selectedLanguageIndex == 0)
    {
        languageItem->SetIconVramOffset(_languageIconVram);
        languageItem->ClearIconPalette();
        languageItem->SetStateText(I18n::Get(Str::System));
    }
    else
    {
        languageItem->SetIconVramOffset(_flagVram[_selectedLanguageIndex - 1]);
        languageItem->SetIconPalette(kFlagPalettes[_selectedLanguageIndex - 1]);
        languageItem->SetStateText("");
    }
    GetItem(ITEM_AUDIO_FEEDBACK)->SetStateText(I18n::Get(_audioFeedback ? Str::Yes : Str::No));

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

    if (index == ITEM_AUDIO_FEEDBACK)
    {
        _audioFeedback = !_audioFeedback;
        if (!_audioFeedback)
            PlayUiSound(UiSound::Off);
        return;
    }

    // Leaving for another sheet applies the pending changes; a language change
    // restarts and wins over the other sheet.
    ApplyAudioFeedbackIfChanged(false);
    if (ApplyLanguageIfChanged())
        return;

    if (index == ITEM_KEYBINDS)
        _viewModel->ShowKeybinds();
    else if (index == ITEM_DISPLAY)
        _viewModel->ShowDisplay();
    else if (index == ITEM_APPEARANCE)
        _viewModel->ShowAppearance();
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

void SettingsBottomSheetView::ApplyAudioFeedbackIfChanged(bool playCue)
{
    SoundProfile wanted = _audioFeedback ? SoundProfile::On : SoundProfile::Off;
    if (wanted == _uiSounds->GetProfile())
        return;
    _uiSounds->SetProfile(wanted);
    if (playCue && wanted == SoundProfile::On)
        PlayUiSound(UiSound::On);
    _settings->GetAppSettings().uiSounds = SoundProfileSetting(wanted);
    IAppSettingsService* settings = _settings;
    _viewModel->GetIoTaskQueue()->Enqueue([settings] (const vu8& cancelRequested)
    {
        settings->Save();
        return TaskResult<void>::Completed();
    });
}

void SettingsBottomSheetView::Close()
{
    ApplyAudioFeedbackIfChanged(true);
    if (!ApplyLanguageIfChanged())
        _viewModel->Close();
}

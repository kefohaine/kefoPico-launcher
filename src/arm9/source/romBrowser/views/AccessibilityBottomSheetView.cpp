#include "common.h"
#include <string.h>
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/settings/IAppSettingsService.h"
#include "core/task/TaskQueue.h"
#include "App.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "audio/UiSoundService.h"
#include "controllerIcon.h"
#include "flagUk.h"
#include "flagFrance.h"
#include "flagGermany.h"
#include "flagItaly.h"
#include "flagSpain.h"
#include "checkboxChecked.h"
#include "checkboxUnchecked.h"
#include "i18n/I18n.h"
#include "romBrowser/views/SheetUtils.h"
#include "AccessibilityBottomSheetView.h"

AccessibilityBottomSheetView::AccessibilityBottomSheetView(DisplaySettingsViewModel* viewModel,
    IAppSettingsService* settings, UiSoundService* uiSounds,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Accessibility), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _viewModel(viewModel)
    , _settings(settings)
    , _uiSounds(uiSounds)
    , _selectedLanguageIndex(CurrentLanguageIndex())
    , _audioFeedback(uiSounds->GetProfile() == SoundProfile::On)
{
    static const Icon kKeybindsIcon = { controllerIconTiles, controllerIconTilesLen };
    AddItem(I18n::Get(Str::Keybinds), "", MenuItemView::Layout::Menu, &kKeybindsIcon);
    AddItem(I18n::Get(Str::AudioFeedback), "", MenuItemView::Layout::MenuIconRight, nullptr);
    AddItem(I18n::Get(Str::Language), "", MenuItemView::Layout::MenuIconRightWide, nullptr);
    for (int i = 0; i < ITEM_COUNT; i++)
        GetItem(i)->SetPlaysNavigationCue(true);
}

int AccessibilityBottomSheetView::CurrentLanguageIndex() const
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

void AccessibilityBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _flagVram[0] = sheet::LoadSprite(*objVramManager, flagUkTiles, flagUkTilesLen);
    _flagVram[1] = sheet::LoadSprite(*objVramManager, flagFranceTiles, flagFranceTilesLen);
    _flagVram[2] = sheet::LoadSprite(*objVramManager, flagGermanyTiles, flagGermanyTilesLen);
    _flagVram[3] = sheet::LoadSprite(*objVramManager, flagItalyTiles, flagItalyTilesLen);
    _flagVram[4] = sheet::LoadSprite(*objVramManager, flagSpainTiles, flagSpainTilesLen);
    _uncheckedIconVram = sheet::LoadSprite(*objVramManager,
        checkboxUncheckedTiles, checkboxUncheckedTilesLen);
    _checkedIconVram = sheet::LoadSprite(*objVramManager,
        checkboxCheckedTiles, checkboxCheckedTilesLen);
    GetItem(ITEM_AUDIO_FEEDBACK)->SetIconVramOffset(
        _audioFeedback ? _checkedIconVram : _uncheckedIconVram);
    GetItem(ITEM_AUDIO_FEEDBACK)->SetIconVisible(true);
}

void AccessibilityBottomSheetView::Update()
{
    MenuSheetView::Update();

    static const u16* const kFlagPalettes[5] =
    {
        flagUkPal, flagFrancePal, flagGermanyPal, flagItalyPal, flagSpainPal
    };
    // System shows the console's own language flag; a chosen language shows
    // its flag. The country name stays out of the row.
    int flagIndex = _selectedLanguageIndex == 0
        ? (int)I18n::DetectSystemLanguage() : _selectedLanguageIndex - 1;
    if (flagIndex < 0 || flagIndex >= (int)Language::Count)
        flagIndex = 0;
    auto languageItem = GetItem(ITEM_LANGUAGE);
    languageItem->SetIconVramOffset(_flagVram[flagIndex]);
    languageItem->SetIconPalette(kFlagPalettes[flagIndex]);
    languageItem->SetStateText(_selectedLanguageIndex == 0 ? I18n::Get(Str::System) : "");

    auto audioItem = GetItem(ITEM_AUDIO_FEEDBACK);
    audioItem->SetIconVramOffset(
        _audioFeedback ? _checkedIconVram : _uncheckedIconVram);
    audioItem->SetIconVisible(true);
    audioItem->SetStateText(I18n::Get(_audioFeedback ? Str::Yes : Str::No));

    if (_pendingRestart)
    {
        _pendingRestart = false;
        gProcessManager.Goto<App>();
    }
}

void AccessibilityBottomSheetView::Activate(int index)
{
    if (index == ITEM_LANGUAGE)
    {
        CycleLanguage();
        PlayUiSound(UiSound::Action);
        return;
    }

    if (index == ITEM_AUDIO_FEEDBACK)
    {
        // A plain toggle: on gives the action cue, off is silent, and the
        // setting is written when the sheet closes.
        _audioFeedback = !_audioFeedback;
        if (_audioFeedback)
            PlayUiSound(UiSound::Action);
        return;
    }

    // Keybinds leaves this sheet; a language change restarts and wins.
    if (ApplyLanguageIfChanged())
        return;
    if (index == ITEM_KEYBINDS)
        _viewModel->ShowKeybinds();
}

void AccessibilityBottomSheetView::CycleLanguage()
{
    int count = 1 + (int)Language::Count;
    _selectedLanguageIndex = (_selectedLanguageIndex + 1) % count;
}

bool AccessibilityBottomSheetView::ApplyLanguageIfChanged()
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

void AccessibilityBottomSheetView::Close()
{
    _uiSounds->SetProfile(_audioFeedback ? SoundProfile::On : SoundProfile::Off);
    _settings->GetAppSettings().uiSounds = SoundProfileSetting(
        _audioFeedback ? SoundProfile::On : SoundProfile::Off);

    if (!ApplyLanguageIfChanged())
    {
        IAppSettingsService* settings = _settings;
        _viewModel->GetIoTaskQueue()->Enqueue([settings] (const vu8& cancelRequested)
        {
            settings->Save();
            return TaskResult<void>::Completed();
        });
        _viewModel->CloseAccessibility();
    }
}

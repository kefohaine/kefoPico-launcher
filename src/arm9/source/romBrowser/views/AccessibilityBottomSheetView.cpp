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
#include "languageIcon.h"
#include "controllerIcon.h"
#include "flagUk.h"
#include "flagFrance.h"
#include "flagGermany.h"
#include "flagItaly.h"
#include "flagSpain.h"
#include "speakerActiveIcon.h"
#include "speakerMutedIcon.h"
#include "i18n/I18n.h"
#include "romBrowser/views/SheetUtils.h"
#include "AccessibilityBottomSheetView.h"

static const char* const kCountryNames[5] =
{
    "United Kingdom", "France", "Germany", "Italy", "Spain"
};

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
    AddItem(I18n::Get(Str::Language), "", MenuItemView::Layout::MenuIconRightWide, nullptr);
    AddItem(I18n::Get(Str::AudioFeedback), "", MenuItemView::Layout::MenuStateIcon, nullptr);
    AddItem(I18n::Get(Str::Keybinds), "", MenuItemView::Layout::MenuIconRight, &kKeybindsIcon);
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
    _languageIconVram = sheet::LoadSprite(*objVramManager,
        languageIconTiles, languageIconTilesLen);
    _flagVram[0] = sheet::LoadSprite(*objVramManager, flagUkTiles, flagUkTilesLen);
    _flagVram[1] = sheet::LoadSprite(*objVramManager, flagFranceTiles, flagFranceTilesLen);
    _flagVram[2] = sheet::LoadSprite(*objVramManager, flagGermanyTiles, flagGermanyTilesLen);
    _flagVram[3] = sheet::LoadSprite(*objVramManager, flagItalyTiles, flagItalyTilesLen);
    _flagVram[4] = sheet::LoadSprite(*objVramManager, flagSpainTiles, flagSpainTilesLen);
    _speakerActiveVram = sheet::LoadSprite(*objVramManager,
        speakerActiveIconTiles, speakerActiveIconTilesLen);
    _speakerMutedVram = sheet::LoadSprite(*objVramManager,
        speakerMutedIconTiles, speakerMutedIconTilesLen);
}

void AccessibilityBottomSheetView::Update()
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
        languageItem->SetStateText(kCountryNames[_selectedLanguageIndex - 1]);
    }

    auto audioItem = GetItem(ITEM_AUDIO_FEEDBACK);
    audioItem->SetIconVramOffset(_audioFeedback ? _speakerActiveVram : _speakerMutedVram);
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
        // Live. Turning it on gives the action cue; turning it off is silent.
        _audioFeedback = !_audioFeedback;
        _uiSounds->SetProfile(_audioFeedback ? SoundProfile::On : SoundProfile::Off);
        if (_audioFeedback)
            PlayUiSound(UiSound::Action);
        _settings->GetAppSettings().uiSounds = SoundProfileSetting(
            _audioFeedback ? SoundProfile::On : SoundProfile::Off);
        IAppSettingsService* settings = _settings;
        _viewModel->GetIoTaskQueue()->Enqueue([settings] (const vu8& cancelRequested)
        {
            settings->Save();
            return TaskResult<void>::Completed();
        });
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
    if (!ApplyLanguageIfChanged())
        _viewModel->CloseAccessibility();
}

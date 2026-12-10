#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "../viewModels/DisplaySettingsViewModel.h"
#include "services/settings/SoundProfile.h"

class MaterialColorScheme;
class IFontRepository;
class IAppSettingsService;
class TaskQueueBase;
class UiSoundService;
class VramContext;

/// @brief The Settings sheet: Language, Keybinds, Display and Appearance as
///        standard menu rows. Language cycles in place.
class SettingsBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SettingsBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_LANGUAGE = 0,
        ITEM_AUDIO_FEEDBACK,
        ITEM_DISPLAY,
        ITEM_APPEARANCE,
        ITEM_KEYBINDS,
        ITEM_COUNT
    };

    DisplaySettingsViewModel* _viewModel;
    IAppSettingsService* _settings;
    UiSoundService* _uiSounds;
    u32 _languageIconVram = 0;
    u32 _flagVram[5] = {};
    int _selectedLanguageIndex = 0;
    bool _audioFeedback = false;
    bool _pendingRestart = false;

    SettingsBottomSheetView(DisplaySettingsViewModel* viewModel,
        IAppSettingsService* settings, UiSoundService* uiSounds,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    int CurrentLanguageIndex() const;
    void CycleLanguage();
    bool ApplyLanguageIfChanged();
    void ApplyAudioFeedbackIfChanged(bool playCue);
};

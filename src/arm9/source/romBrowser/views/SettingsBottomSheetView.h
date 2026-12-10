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

/// @brief The Settings sheet: Language, Keybinds, Display and Appearance as
///        standard menu rows. Language cycles in place.
class SettingsBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SettingsBottomSheetView)

public:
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
    int _selectedLanguageIndex = 0;
    bool _pendingRestart = false;

    SettingsBottomSheetView(DisplaySettingsViewModel* viewModel,
        IAppSettingsService* settings, UiSoundService* uiSounds,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    int CurrentLanguageIndex() const;
    const char* SelectedLanguageLabel() const;
    void CycleLanguage();
    bool ApplyLanguageIfChanged();
};

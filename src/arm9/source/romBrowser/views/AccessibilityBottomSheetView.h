#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "SheetUtils.h"
#include "../viewModels/DisplaySettingsViewModel.h"
#include "services/settings/SoundProfile.h"

class MaterialColorScheme;
class IFontRepository;
class IAppSettingsService;
class UiSoundService;
class VramContext;

/// @brief The Accessibility sheet under Settings: Language, Audio Feedback and
///        Keybinds in one place.
class AccessibilityBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(AccessibilityBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_KEYBINDS = 0,
        ITEM_AUDIO_FEEDBACK,
        ITEM_LANGUAGE,
        ITEM_COUNT
    };

    DisplaySettingsViewModel* _viewModel;
    IAppSettingsService* _settings;
    UiSoundService* _uiSounds;
    u32 _flagVram[5] = {};
    sheet::CheckboxSprites _checkbox;
    int _selectedLanguageIndex = 0;
    bool _audioFeedback = false;
    bool _pendingRestart = false;

    AccessibilityBottomSheetView(DisplaySettingsViewModel* viewModel,
        IAppSettingsService* settings, UiSoundService* uiSounds,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    int CurrentLanguageIndex() const;
    void CycleLanguage();
    bool ApplyLanguageIfChanged();
};

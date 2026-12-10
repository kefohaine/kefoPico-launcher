#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "../viewModels/DisplaySettingsViewModel.h"

class MaterialColorScheme;
class IFontRepository;
class IAppSettingsService;
class TaskQueueBase;

/// @brief The Preferences sheet: Language, Appearance, Display and Cheats as
///        standard menu rows. Language cycles in place.
class PreferencesBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(PreferencesBottomSheetView)

public:
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_LANGUAGE = 0,
        ITEM_APPEARANCE,
        ITEM_DISPLAY,
        ITEM_CHEATS,
        ITEM_COUNT
    };

    DisplaySettingsViewModel* _viewModel;
    IAppSettingsService* _settings;
    int _selectedLanguageIndex = 0;
    bool _pendingRestart = false;

    PreferencesBottomSheetView(DisplaySettingsViewModel* viewModel,
        IAppSettingsService* settings, const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);

    int CurrentLanguageIndex() const;
    const char* SelectedLanguageLabel() const;
    void CycleLanguage();
    bool ApplyLanguageIfChanged();
};

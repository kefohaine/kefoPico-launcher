#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "../viewModels/DisplaySettingsViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The Preferences sheet: Language, Appearance, Display and Cheats as
///        standard menu rows.
class PreferencesBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(PreferencesBottomSheetView)

public:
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

    PreferencesBottomSheetView(DisplaySettingsViewModel* viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
};

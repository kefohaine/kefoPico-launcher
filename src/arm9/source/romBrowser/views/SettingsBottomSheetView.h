#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "../viewModels/DisplaySettingsViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The Settings sheet: Accessibility, Display and Appearance.
class SettingsBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SettingsBottomSheetView)

public:
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_ACCESSIBILITY = 0,
        ITEM_DISPLAY,
        ITEM_APPEARANCE,
        ITEM_COUNT
    };

    DisplaySettingsViewModel* _viewModel;

    SettingsBottomSheetView(DisplaySettingsViewModel* viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
};

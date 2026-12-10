#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "i18n/I18n.h"

class MaterialColorScheme;
class IFontRepository;
class IAppSettingsService;
class IRomBrowserController;

/// @brief Picks the interface language: System (the console's language) or
///        one of the languages the bundled fonts can draw.
class LanguageBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(LanguageBottomSheetView)

public:
    void Focus(FocusManager& focusManager) override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    // "System" plus every value of Language.
    static constexpr int ITEM_COUNT = 1 + (int)Language::Count;

    IAppSettingsService* _settings;
    IRomBrowserController* _controller;
    int _currentItem;

    LanguageBottomSheetView(IAppSettingsService* settings, IRomBrowserController* controller,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    int FindCurrentItem() const;
    void Select(int index);
};

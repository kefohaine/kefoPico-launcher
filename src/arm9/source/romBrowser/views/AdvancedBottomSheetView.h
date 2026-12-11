#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief Per-game Advanced settings: language and custom cheat file.
class AdvancedBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(AdvancedBottomSheetView)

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
        ITEM_CUSTOM_CHEATS,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;
    u32 _flagVram[5] = {};
    int _languageIndex = 0;
    bool _languageChanged = false;

    void SaveLanguage();

    AdvancedBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "SheetUtils.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief Favorite and Completed marks for the selected game, applied when the
///        sheet closes.
class AttributesBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(AttributesBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_FAVORITE = 0,
        ITEM_COMPLETED,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;
    bool _favorite;
    bool _completed;
    sheet::CheckboxSprites _checkbox;

    AttributesBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

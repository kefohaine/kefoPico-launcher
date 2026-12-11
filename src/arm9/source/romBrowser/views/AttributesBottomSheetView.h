#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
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
    bool _initialFavorite;
    bool _initialCompleted;
    u32 _checkedIconVram = 0;
    u32 _uncheckedIconVram = 0;

    AttributesBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

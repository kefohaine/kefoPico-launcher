#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The Actions sheet A opens on a game: Favorite and Complete
///        toggles with checkboxes and a Yes/No state. Both toggle live and
///        persist with the rest of the game's marks.
class QuickActionsBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(QuickActionsBottomSheetView)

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
        ITEM_SPEEDRUN,
        ITEM_MANAGE,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;
    u32 _uncheckedIconVram = 0;
    u32 _checkedIconVram = 0;
    bool _favorite = false;
    bool _completed = false;
    bool _initialFavorite = false;
    bool _initialCompleted = false;
    bool _hasManage = false;

    void ApplyPending();

    QuickActionsBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

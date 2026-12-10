#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The sheet Y opens on a game. Empty for now: the game's name as the
///        title and nothing to act on yet; B closes it.
class GameActionsBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(GameActionsBottomSheetView)

public:
    void Activate(int index) override { }

protected:
    void Close() override;

private:
    IRomBrowserController* _romBrowserController;

    GameActionsBottomSheetView(IRomBrowserController* romBrowserController,
        const char* title, const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};

#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "services/gamedata/IGameDataService.h"

class IRomBrowserController;
class MaterialColorScheme;
class IFontRepository;

/// @brief Picks which of the selected game's eight saves is the active .sav.
///        The other saves are renamed with .off; an empty slot turns them all
///        off so the game starts on a fresh save.
class SaveSlotsBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SaveSlotsBottomSheetView)

public:
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    static constexpr int ITEM_COUNT = IGameDataService::kMaxSaveSlot + 1;

    IRomBrowserController* _controller;

    SaveSlotsBottomSheetView(IRomBrowserController* controller,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
};

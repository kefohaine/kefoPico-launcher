#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "services/gamedata/GameDataEntry.h"
#include "../FileInfo.h"

class IRomBrowserController;
class IGameDataService;
class MaterialColorScheme;
class IFontRepository;

/// @brief Y: the selected ROM's maker, marks, statistics and save manager.
class RomManagerBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(RomManagerBottomSheetView)

public:
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_MAKER = 0,
        ITEM_FAVORITE,
        ITEM_COMPLETE,
        ITEM_LAST_PLAYED,
        ITEM_COMBO,
        ITEM_SAVES,
        ITEM_COUNT
    };

    IRomBrowserController* _controller;
    IGameDataService* _gameDataService;
    FileInfo _fileInfo;
    char _maker[3] = {};
    bool _infoApplied = false;

    RomManagerBottomSheetView(IRomBrowserController* controller,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    const GameDataEntry* GetEntry() const;
    const char* GetGameCode() const;
};

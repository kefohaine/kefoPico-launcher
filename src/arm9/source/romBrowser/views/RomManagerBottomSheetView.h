#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "services/gamedata/GameDataEntry.h"
#include "../FileInfo.h"

class IRomBrowserController;
class IGameDataService;
class MaterialColorScheme;
class IFontRepository;

/// @brief Y: the selected ROM's name, marks, statistics and save manager.
class RomManagerBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(RomManagerBottomSheetView)

public:
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_FAVORITE = 0,
        ITEM_COMPLETED,
        ITEM_LAST_PLAYED,
        ITEM_TIMES_PLAYED,
        ITEM_SAVES,
        ITEM_COUNT
    };

    IRomBrowserController* _controller;
    IGameDataService* _gameDataService;
    FileInfo _fileInfo;
    SharedPtr<Label2DView> _nameLabel;
    SharedPtr<Label2DView> _fileLabel;

    RomManagerBottomSheetView(IRomBrowserController* controller,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    const GameDataEntry* GetEntry() const;
    const char* GetGameCode() const;
};

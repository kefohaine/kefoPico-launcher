#pragma once
#include "core/SharedPtr.h"
#include "BottomSheetView.h"
#include "MenuItemView.h"
#include "gui/views/Label2DView.h"
#include "services/gamedata/GameDataEntry.h"
#include "../FileInfo.h"

class IRomBrowserController;
class IGameDataService;
class MaterialColorScheme;
class IFontRepository;

/// @brief Y: the selected ROM's title and publisher, last-played/combo stats,
///        Favorite/Complete split buttons, and its saves.
class RomManagerBottomSheetView : public BottomSheetView, public IMenuItemHost
{
    SHARED_ONLY(RomManagerBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus,
        FocusMoveDirection direction, View* source) override;
    void Focus(FocusManager& focusManager) override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_FAVORITE = 0,
        ITEM_COMPLETE,
        ITEM_SAVES,
        ITEM_COUNT
    };

    IRomBrowserController* _controller;
    IGameDataService* _gameDataService;
    const MaterialColorScheme* _materialColorScheme;
    FileInfo _fileInfo;
    char _maker[3] = {};

    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _subtitleLabel;
    SharedPtr<Label2DView> _lastPlayedValue;
    SharedPtr<Label2DView> _lastPlayedCaption;
    SharedPtr<Label2DView> _comboValue;
    SharedPtr<Label2DView> _comboCaption;
    SharedPtr<MenuItemView> _items[ITEM_COUNT];

    RomManagerBottomSheetView(IRomBrowserController* controller,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    const GameDataEntry* GetEntry() const;
    const char* GetGameCode() const;
    void ReadMaker();
};

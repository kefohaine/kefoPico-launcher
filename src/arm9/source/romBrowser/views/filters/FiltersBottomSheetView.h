#pragma once
#include "core/SharedPtr.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/views/MenuItemView.h"
#include "romBrowser/viewModels/FiltersViewModel.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;

/// @brief The filters sheet behind the app bar's funnel button.
///
/// Favorites, completed and played in one list, each with its state at the end;
/// the filters are applied when the sheet closes. New save lives here too, as a
/// launch row for a DS game.
class FiltersBottomSheetView : public BottomSheetView, public IMenuItemHost
{
    SHARED_ONLY(FiltersBottomSheetView)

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
        ITEM_FAVORITES = 0,
        ITEM_COMPLETED,
        ITEM_PLAYED,
        ITEM_NEW_SAVE,
        ITEM_COUNT
    };

    SharedPtr<FiltersViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<MenuItemView> _items[ITEM_COUNT];
    bool _isDsGame = false;

    FiltersBottomSheetView(SharedPtr<FiltersViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    u32 LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const;
    bool IsShown(int index) const;
    int FindEntry(int row) const;
};

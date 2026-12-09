#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the menu the app bar's "more" button opens. The panels
///        replace the sheet with their own, New save launches the highlighted game.
///        The filters only change here, and Close applies them.
class MenuViewModel
{
public:
    /// @brief Finds the save New save would start once, as the highlighted game
    ///        can't change while the menu is open.
    explicit MenuViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
        , _isDsGame(romBrowserController->SelectedHasSaveSlots())
        , _newSaveSlot(_isDsGame ? romBrowserController->FindNewSaveSlotOfSelected() : 0)
        , _favoritesFilter(romBrowserController->IsFavoritesFilterEnabled())
        , _completedFilter(romBrowserController->GetCompletedFilter()) { }

    /// @brief Whether the highlighted entry is a DS game: only then is New save
    ///        in the menu.
    bool IsDsGame() const { return _isDsGame; }
    /// @brief The save New save starts, 0 when it can't start one.
    u32 GetNewSaveSlot() const { return _newSaveSlot; }
    void StartNewSave()
    {
        if (_newSaveSlot != 0)
            _romBrowserController->LaunchSelectedOnSaveSlot(_newSaveSlot);
    }

    void ShowRecents() { _romBrowserController->ShowRecents(); }
    void ShowFavorites() { _romBrowserController->ShowFavorites(); }
    void ShowStatistics() { _romBrowserController->ShowStatistics(); }
    void ToggleFavoritesFilter() { _favoritesFilter = !_favoritesFilter; }
    bool IsFavoritesFilterEnabled() const { return _favoritesFilter; }
    /// @brief Moves the completed filter from All to Hidden to Only and back to All.
    void PickNextCompletedFilter()
    {
        _completedFilter = _completedFilter == CompletedFilter::All ? CompletedFilter::Hidden
            : _completedFilter == CompletedFilter::Hidden ? CompletedFilter::Only
            : CompletedFilter::All;
    }
    CompletedFilter GetCompletedFilter() const { return _completedFilter; }

    void ShowAbout() { _romBrowserController->ShowAbout(); }

    /// @brief Applies the filters when they changed, which rebuilds the browser's list and
    ///        closes the menu too. Applying them while it is open could move the highlight
    ///        to another game. Leaving through another entry drops the change.
    void Close()
    {
        if (_favoritesFilter != _romBrowserController->IsFavoritesFilterEnabled()
            || _completedFilter != _romBrowserController->GetCompletedFilter())
            _romBrowserController->SetFilters(_favoritesFilter, _completedFilter);
        else
            _romBrowserController->HideMenu();
    }

private:
    IRomBrowserController* _romBrowserController;
    bool _isDsGame;
    u32 _newSaveSlot;
    bool _favoritesFilter;
    CompletedFilter _completedFilter;
};

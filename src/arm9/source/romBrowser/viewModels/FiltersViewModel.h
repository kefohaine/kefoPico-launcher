#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the filters sheet. The three filters change here and
///        are applied when the sheet closes, like the old menu. The favorites
///        panel and New save live in the same sheet, the first as an action and
///        the second for the highlighted DS game.
class FiltersViewModel
{
public:
    explicit FiltersViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
        , _favoritesFilter(romBrowserController->IsFavoritesFilterEnabled())
        , _completedFilter(romBrowserController->GetCompletedFilter())
        , _playedFilter(romBrowserController->GetPlayedFilter())
        , _isDsGame(romBrowserController->SelectedHasSaveSlots())
        , _newSaveSlot(_isDsGame ? romBrowserController->FindNewSaveSlotOfSelected() : 0) { }

    bool IsFavoritesFilterEnabled() const { return _favoritesFilter; }
    CompletedFilter GetCompletedFilter() const { return _completedFilter; }
    PlayedFilter GetPlayedFilter() const { return _playedFilter; }

    void ToggleFavoritesFilter() { _favoritesFilter = !_favoritesFilter; }

    /// @brief Moves a three-state filter from All to Hidden to Only and back.
    static CompletedFilter NextCompletedFilter(CompletedFilter filter)
    {
        return filter == CompletedFilter::All ? CompletedFilter::Hidden
            : filter == CompletedFilter::Hidden ? CompletedFilter::Only
            : CompletedFilter::All;
    }

    void PickNextCompletedFilter() { _completedFilter = NextCompletedFilter(_completedFilter); }

    static PlayedFilter NextPlayedFilter(PlayedFilter filter)
    {
        return filter == PlayedFilter::All ? PlayedFilter::Hidden
            : filter == PlayedFilter::Hidden ? PlayedFilter::Only
            : PlayedFilter::All;
    }

    void PickNextPlayedFilter() { _playedFilter = NextPlayedFilter(_playedFilter); }

    bool IsDsGame() const { return _isDsGame; }
    u32 GetNewSaveSlot() const { return _newSaveSlot; }

    void StartNewSave()
    {
        if (_newSaveSlot != 0)
            _romBrowserController->LaunchSelectedOnSaveSlot(_newSaveSlot);
    }

    /// @brief Applies the filters when they changed, which rebuilds the
    ///        browser's list and closes the sheet too.
    void Close()
    {
        if (_favoritesFilter != _romBrowserController->IsFavoritesFilterEnabled()
            || _completedFilter != _romBrowserController->GetCompletedFilter()
            || _playedFilter != _romBrowserController->GetPlayedFilter())
            _romBrowserController->SetFilters(_favoritesFilter, _completedFilter, _playedFilter);
        else
            _romBrowserController->HideFilters();
    }

private:
    IRomBrowserController* _romBrowserController;
    bool _favoritesFilter;
    CompletedFilter _completedFilter;
    PlayedFilter _playedFilter;
    bool _isDsGame;
    u32 _newSaveSlot;
};

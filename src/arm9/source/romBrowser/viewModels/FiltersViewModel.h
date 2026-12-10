#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the filters sheet. Favorites, Completed, Played and
///        New are each On or Off; an On filter shows only the games matching
///        it, and several On filters show the union. Changes apply on close.
class FiltersViewModel
{
public:
    explicit FiltersViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
        , _favoritesFilter(romBrowserController->IsFavoritesFilterEnabled())
        , _completedFilter(romBrowserController->IsCompletedFilterEnabled())
        , _playedFilter(romBrowserController->IsPlayedFilterEnabled())
        , _newFilter(romBrowserController->IsNewFilterEnabled()) { }

    bool IsFavoritesFilterEnabled() const { return _favoritesFilter; }
    bool IsCompletedFilterEnabled() const { return _completedFilter; }
    bool IsPlayedFilterEnabled() const { return _playedFilter; }
    bool IsNewFilterEnabled() const { return _newFilter; }

    void ToggleFavorites()
    {
        _favoritesFilter = !_favoritesFilter;
        Apply();
    }

    void ToggleCompleted()
    {
        _completedFilter = !_completedFilter;
        Apply();
    }

    void TogglePlayed()
    {
        _playedFilter = !_playedFilter;
        Apply();
    }

    void ToggleNew()
    {
        _newFilter = !_newFilter;
        Apply();
    }

    void Close()
    {
        _romBrowserController->HideFilters();
    }

private:
    void Apply()
    {
        _romBrowserController->SetFilters(_favoritesFilter, _completedFilter,
            _playedFilter, _newFilter);
    }

    IRomBrowserController* _romBrowserController;
    bool _favoritesFilter;
    bool _completedFilter;
    bool _playedFilter;
    bool _newFilter;
};

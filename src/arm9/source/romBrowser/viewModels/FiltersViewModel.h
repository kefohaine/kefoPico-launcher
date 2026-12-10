#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the filters sheet. Favorites, Completed and Unplayed
///        are each On or Off; an On filter shows only the games matching it,
///        and several On filters show the union. Changes apply on close.
class FiltersViewModel
{
public:
    explicit FiltersViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
        , _favoritesFilter(romBrowserController->IsFavoritesFilterEnabled())
        , _completedFilter(romBrowserController->IsCompletedFilterEnabled())
        , _unplayedFilter(romBrowserController->IsUnplayedFilterEnabled()) { }

    bool IsFavoritesFilterEnabled() const { return _favoritesFilter; }
    bool IsCompletedFilterEnabled() const { return _completedFilter; }
    bool IsUnplayedFilterEnabled() const { return _unplayedFilter; }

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

    void ToggleUnplayed()
    {
        _unplayedFilter = !_unplayedFilter;
        Apply();
    }

    void Close()
    {
        _romBrowserController->HideFilters();
    }

private:
    void Apply()
    {
        _romBrowserController->SetFilters(_favoritesFilter, _completedFilter, _unplayedFilter);
    }

    IRomBrowserController* _romBrowserController;
    bool _favoritesFilter;
    bool _completedFilter;
    bool _unplayedFilter;
};

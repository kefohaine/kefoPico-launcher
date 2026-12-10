#pragma once
#include "../IRomBrowserController.h"
#include "audio/UiSoundService.h"

/// @brief View model for the filters sheet. Favorites, Completed and New are
///        each On or Off; an On filter shows only the games matching it, and
///        several On filters show the union. Changes apply on close.
class FiltersViewModel
{
public:
    explicit FiltersViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
        , _favoritesFilter(romBrowserController->IsFavoritesFilterEnabled())
        , _completedFilter(romBrowserController->IsCompletedFilterEnabled())
        , _newFilter(romBrowserController->IsNewFilterEnabled()) { }

    bool IsFavoritesFilterEnabled() const { return _favoritesFilter; }
    bool IsCompletedFilterEnabled() const { return _completedFilter; }
    bool IsNewFilterEnabled() const { return _newFilter; }

    void ToggleFavorites()
    {
        _favoritesFilter = !_favoritesFilter;
        PlayUiSound(_favoritesFilter ? UiSound::Confirm : UiSound::Off);
        Apply();
    }

    void ToggleCompleted()
    {
        _completedFilter = !_completedFilter;
        PlayUiSound(_completedFilter ? UiSound::Confirm : UiSound::Off);
        Apply();
    }

    void ToggleNew()
    {
        _newFilter = !_newFilter;
        PlayUiSound(_newFilter ? UiSound::Confirm : UiSound::Off);
        Apply();
    }

    void Close()
    {
        _romBrowserController->HideFilters();
    }

private:
    void Apply()
    {
        _romBrowserController->SetFilters(_favoritesFilter, _completedFilter, _newFilter);
    }

    IRomBrowserController* _romBrowserController;
    bool _favoritesFilter;
    bool _completedFilter;
    bool _newFilter;
};

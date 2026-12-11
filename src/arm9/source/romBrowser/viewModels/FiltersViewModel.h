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
        _changed = true;
        if (_favoritesFilter)
            PlayUiSound(UiSound::Action);
    }

    void ToggleCompleted()
    {
        _completedFilter = !_completedFilter;
        _changed = true;
        if (_completedFilter)
            PlayUiSound(UiSound::Action);
    }

    void ToggleNew()
    {
        _newFilter = !_newFilter;
        _changed = true;
        if (_newFilter)
            PlayUiSound(UiSound::Action);
    }

    void Close()
    {
        if (_changed)
        {
            _changed = false;
            _romBrowserController->SetFilters(_favoritesFilter, _completedFilter, _newFilter);
        }
        else
        {
            _romBrowserController->HideFilters();
        }
    }

private:
    IRomBrowserController* _romBrowserController;
    bool _favoritesFilter;
    bool _completedFilter;
    bool _newFilter;
    bool _changed = false;
};

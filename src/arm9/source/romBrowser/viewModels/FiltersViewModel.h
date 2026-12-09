#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the filters sheet. Mode picks Include or Exclude; the
///        three tags are On/Off. Changes are applied when the sheet closes.
class FiltersViewModel
{
public:
    explicit FiltersViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
        , _filterMode(romBrowserController->GetFilterMode())
        , _favoritesFilter(romBrowserController->IsFavoritesFilterEnabled())
        , _completedFilter(romBrowserController->IsCompletedFilterEnabled())
        , _playedFilter(romBrowserController->IsPlayedFilterEnabled()) { }

    FilterMode GetFilterMode() const { return _filterMode; }
    bool IsFavoritesFilterEnabled() const { return _favoritesFilter; }
    bool IsCompletedFilterEnabled() const { return _completedFilter; }
    bool IsPlayedFilterEnabled() const { return _playedFilter; }

    void ToggleFilterMode()
    {
        _filterMode = _filterMode == FilterMode::Include ? FilterMode::Exclude : FilterMode::Include;
    }
    void ToggleFavoritesFilter() { _favoritesFilter = !_favoritesFilter; }
    void ToggleCompletedFilter() { _completedFilter = !_completedFilter; }
    void TogglePlayedFilter() { _playedFilter = !_playedFilter; }

    void Close()
    {
        if (_filterMode != _romBrowserController->GetFilterMode()
            || _favoritesFilter != _romBrowserController->IsFavoritesFilterEnabled()
            || _completedFilter != _romBrowserController->IsCompletedFilterEnabled()
            || _playedFilter != _romBrowserController->IsPlayedFilterEnabled())
            _romBrowserController->SetFilters(_filterMode, _favoritesFilter,
                _completedFilter, _playedFilter);
        else
            _romBrowserController->HideFilters();
    }

private:
    IRomBrowserController* _romBrowserController;
    FilterMode _filterMode;
    bool _favoritesFilter;
    bool _completedFilter;
    bool _playedFilter;
};

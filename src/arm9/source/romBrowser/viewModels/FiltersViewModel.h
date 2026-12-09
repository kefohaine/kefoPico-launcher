#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the filters sheet. Favorites, Completed and Played
///        are each Hide or Show; changes are applied when the sheet closes.
class FiltersViewModel
{
public:
    explicit FiltersViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
        , _favoritesHidden(romBrowserController->IsFavoritesHidden())
        , _completedHidden(romBrowserController->IsCompletedHidden())
        , _playedHidden(romBrowserController->IsPlayedHidden()) { }

    bool IsFavoritesHidden() const { return _favoritesHidden; }
    bool IsCompletedHidden() const { return _completedHidden; }
    bool IsPlayedHidden() const { return _playedHidden; }

    void ToggleFavorites() { _favoritesHidden = !_favoritesHidden; }
    void ToggleCompleted() { _completedHidden = !_completedHidden; }
    void TogglePlayed() { _playedHidden = !_playedHidden; }

    void Close()
    {
        if (_favoritesHidden != _romBrowserController->IsFavoritesHidden()
            || _completedHidden != _romBrowserController->IsCompletedHidden()
            || _playedHidden != _romBrowserController->IsPlayedHidden())
            _romBrowserController->SetFilters(_favoritesHidden, _completedHidden, _playedHidden);
        else
            _romBrowserController->HideFilters();
    }

private:
    IRomBrowserController* _romBrowserController;
    bool _favoritesHidden;
    bool _completedHidden;
    bool _playedHidden;
};

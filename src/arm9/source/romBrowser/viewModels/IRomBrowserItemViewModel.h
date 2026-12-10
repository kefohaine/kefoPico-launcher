#pragma once
#include "core/task/TaskQueue.h"

class IRomBrowserItemViewModel
{
public:
    virtual ~IRomBrowserItemViewModel() = default;

    virtual void Activate() = 0;
    virtual void ShowGameInfo() = 0;
    /// @brief Opens the game actions sheet; folders and non-game rows ignore it.
    virtual void ShowGameActions() { }
    /// @brief Badge state for the item's cell; folders and untracked files
    ///        report false.
    virtual bool IsFavorite() const { return false; }
    virtual bool IsCompleted() const { return false; }
    virtual bool IsMostPlayed() const { return false; }
    virtual bool IsNew() const { return false; }
    virtual void ToggleFavorite() = 0;
    virtual void ToggleCompleted() = 0;
    virtual void SetIndex(int index) = 0;
    /// @brief Item index this view model is currently bound to, -1 when
    ///        unbound. Views are pooled: input state armed on one item must
    ///        be revalidated against this after any rebind.
    virtual int GetIndex() const = 0;
    virtual void SetQueueTask(QueueTask<void> queueTask) = 0;
    virtual void CancelQueueTask() = 0;
    virtual void DisposeQueueTaskWhenComplete() = 0;

protected:
    IRomBrowserItemViewModel() = default;
};

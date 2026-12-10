#pragma once
#include "IRomBrowserItemViewModel.h"

class IRomBrowserController;
class FileInfoManager;

class RomBrowserItemViewModel : public IRomBrowserItemViewModel
{
public:
    explicit RomBrowserItemViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController) { }

    void Activate() override;
    void ShowGameInfo() override;
    void ShowGameActions() override;
    bool IsFavorite() const override;
    bool IsCompleted() const override;
    bool IsMostPlayed() const override;
    bool IsNew() const override;
    void ToggleFavorite() override;
    void ToggleCompleted() override;

    void SetIndex(int index) override
    {
        _index = index;
    }

    int GetIndex() const override
    {
        return _index;
    }

    void SetQueueTask(QueueTask<void> queueTask) override
    {
        _queueTask = std::move(queueTask);
    }

    void CancelQueueTask() override
    {
        _queueTask.CancelTask();
    }

    void DisposeQueueTaskWhenComplete() override
    {
        if (_queueTask.GetTask().IsCompleted())
        {
            _queueTask.Dispose();
        }
    }

private:
    int _index = -1;
    QueueTask<void> _queueTask;
    /// @brief Cached badge flags, refreshed when the binding or the game data
    ///        version changes.
    mutable u32 _badgeVersion = 0xFFFFFFFF;
    mutable int _badgeIndex = -1;
    mutable bool _favorite = false;
    mutable bool _completed = false;
    mutable bool _mostPlayed = false;
    mutable bool _isNew = false;

    IRomBrowserController* _romBrowserController;

    const char* GetGameCode(FileInfoManager& fileInfoManager) const;
    void RefreshBadges() const;
};

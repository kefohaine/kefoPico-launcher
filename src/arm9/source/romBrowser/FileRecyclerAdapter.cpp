#include "common.h"
#include <ctype.h>
#include "core/task/TaskQueue.h"
#include "IRomBrowserController.h"
#include "FileType/FileType.h"
#include "services/settings/RomBrowserDisplaySettings.h"
#include "FileInfoManager.h"
#include "viewModels/IRomBrowserItemViewModel.h"
#include "FileRecyclerAdapter.h"

/// @brief The character a name is filed under. Folded the same way the sort
///        compares names, so the groups match the order on screen.
static char GetInitial(const FileInfo& fileInfo)
{
    return toupper((unsigned char)fileInfo.GetFileName()[0]);
}

u32 FileRecyclerAdapter::GetItemCount() const
{
    return _fileInfoManager->GetItemCount();
}

int FileRecyclerAdapter::GetBigStepTarget(int fromIdx, int direction) const
{
    auto sortMode = _romBrowserController->GetRomBrowserDisplaySettings().sortMode;
    if (sortMode != RomBrowserSortMode::NameAscending && sortMode != RomBrowserSortMode::NameDescending)
    {
        return -1; // sorted by date, where initials are in no particular order
    }

    int itemCount = (int)_fileInfoManager->GetItemCount();
    if (fromIdx < 0 || fromIdx >= itemCount)
    {
        return -1;
    }

    auto isGame = [this] (int index)
    {
        return _fileInfoManager->GetItem(index).GetFileType()->GetClassification()
            == FileTypeClassification::Game;
    };
    auto initialOf = [this] (int index)
    {
        return GetInitial(_fileInfoManager->GetItem(index));
    };

    const char initial = initialOf(fromIdx);

    // Walk the folder's games in their straight display order and land on the
    // neighbouring initial in one step: forward takes the first game of the
    // next run, backward the first game of the previous one.
    if (direction > 0)
    {
        for (int i = fromIdx + 1; i < itemCount; i++)
        {
            if (isGame(i) && initialOf(i) != initial)
                return i;
        }
        return -1;
    }

    int i = fromIdx - 1;
    while (i >= 0 && (!isGame(i) || initialOf(i) == initial))
        i--;
    if (i < 0)
        return -1;
    const char previousInitial = initialOf(i);
    int groupStart = i;
    while (groupStart > 0 && initialOf(groupStart - 1) == previousInitial)
        groupStart--;
    while (groupStart < i && !isGame(groupStart))
        groupStart++;
    return groupStart;
}

void FileRecyclerAdapter::OnBigStepJump(int itemIndex) const
{
    _romBrowserController->NotifyBigStepJump(itemIndex);
}

void FileRecyclerAdapter::BindView(SharedPtr<View> view, int index) const
{
    LOG_DEBUG("Binding %d\n", index);
    auto queueTask = _taskQueue->Enqueue([=, this] (const vu8& cancelRequested)
    {
        if (cancelRequested)
        {
            LOG_DEBUG("Task to load %d was canceled\n", index);
            return TaskResult<void>::Canceled();
        }

        LOG_DEBUG("Started task to load %d\n", index);
        _bindingView = view.GetPointer();
        _bindingIndex = index;
        _fileInfoManager->LoadFileInfo(index);
        if (!cancelRequested)
        {
            GetViewModel(view).SetIndex(index);
            BindView(view, index, _fileInfoManager->GetInternalFileInfo(index));
        }
        // IRQs off: a cancel between this check and clearing the marks would leave nobody to unbind.
        u32 irqs = rtos_disableIrqs();
        bool canceled = cancelRequested;
        if (canceled)
        {
            rtos_restoreIrqs(irqs);
            UnbindView(view, index);
            GetViewModel(view).SetIndex(-1);
            irqs = rtos_disableIrqs();
        }
        _bindingView = nullptr;
        _bindingIndex = -1;
        rtos_restoreIrqs(irqs);
        return canceled ? TaskResult<void>::Canceled() : TaskResult<void>::Completed();
    });
    GetViewModel(view).SetQueueTask(std::move(queueTask));
}

void FileRecyclerAdapter::ReleaseView(SharedPtr<View> view, int index) const
{
    LOG_DEBUG("Releasing %d\n", index);
    auto& viewModel = GetViewModel(view);
    viewModel.SetIndex(-1);
    viewModel.CancelQueueTask();
    if (view.GetPointer() != _bindingView && index != _bindingIndex)
    {
        UnbindView(view, index); // else the canceled bind task unbinds them
    }
}

void FileRecyclerAdapter::ViewsReleased() const
{
    // a canceled bind can still be running on io with this adapter and its file infos
    _taskQueue->WaitForQueued();
}

#pragma once
#include "core/SharedPtr.h"
#include "gui/views/ViewContainer.h"
#include "settings/viewModels/ThemeListViewModel.h"

class ThemeListTopView : public ViewContainer
{
    SHARED_ONLY(ThemeListTopView)

public:
    explicit ThemeListTopView(SharedPtr<ThemeListViewModel> viewModel);

    void VBlank() override;

    Rectangle GetBounds() const override
    {
        return Rectangle(0, 0, 256, 192);
    }

private:
    SharedPtr<ThemeListViewModel> _viewModel;
    int _lastSelectedItem = -1;
};

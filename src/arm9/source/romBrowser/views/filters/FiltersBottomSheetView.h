#pragma once
#include "core/SharedPtr.h"
#include "romBrowser/views/MenuSheetView.h"
#include "romBrowser/viewModels/FiltersViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The filters sheet behind the app bar's funnel button.
class FiltersBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(FiltersBottomSheetView)

public:
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_FAVORITES = 0,
        ITEM_COMPLETED,
        ITEM_PLAYED,
        ITEM_NEW,
        ITEM_COUNT
    };

    SharedPtr<FiltersViewModel> _viewModel;

    FiltersBottomSheetView(SharedPtr<FiltersViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
};

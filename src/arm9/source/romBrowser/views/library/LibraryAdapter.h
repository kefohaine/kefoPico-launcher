#pragma once
#include "gui/views/RecyclerAdapter.h"
#include "romBrowser/viewModels/LibraryViewModel.h"
#include "LibraryItemView.h"

/// @brief Recycler adapter for the library list.
class LibraryAdapter : public RecyclerAdapter
{
public:
    LibraryAdapter(SharedPtr<LibraryViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
        const LibraryItemView::VramOffsets& vramOffsets)
        : _viewModel(std::move(viewModel)), _materialColorScheme(materialColorScheme)
        , _fontRepository(fontRepository), _vramOffsets(vramOffsets) { }

    u32 GetItemCount() const override
    {
        return _viewModel->GetGameCount();
    }

    void GetViewSize(int& width, int& height) const override
    {
        width = 224;
        height = 24;
    }

    SharedPtr<View> CreateView() const override
    {
        return LibraryItemView::CreateShared(_vramOffsets, _materialColorScheme, _fontRepository);
    }

    void BindView(SharedPtr<View> view, int index) const override
    {
        auto item = static_cast<LibraryItemView*>(view.GetPointer());
        item->SetGame(&_viewModel->GetGame(index), index);
        item->SetPinned(_viewModel->IsMostPlayed(index));
    }

    void ReleaseView(SharedPtr<View> view, int index) const override { }

private:
    SharedPtr<LibraryViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    const IFontRepository* _fontRepository;
    LibraryItemView::VramOffsets _vramOffsets;
};

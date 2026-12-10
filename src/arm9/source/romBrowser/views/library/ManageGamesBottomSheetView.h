#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "gui/Alignment.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "gui/views/RecyclerView.h"
#include "romBrowser/viewModels/LibraryViewModel.h"
#include "LibraryAdapter.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;
class FocusManager;

/// @brief The Games sheet: the scan's list of every game on the card,
///        with favorite, completed and played badges. X toggles favorite and
///        holding X toggles completed, as in the browser.
class ManageGamesBottomSheetView : public BottomSheetView, public ILibraryItemHost
{
    SHARED_ONLY(ManageGamesBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    void Focus(FocusManager& focusManager) override;

    void ToggleFavorite(int index) override;
    void ToggleCompleted(int index) override;

protected:
    void Close() override;

private:
    SharedPtr<LibraryViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    const IFontRepository* _fontRepository;
    FocusManager* _focusManager;

    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _scanningLabel;
    SharedPtr<Label2DView> _emptyLabel;

    SharedPtr<RecyclerView> _recycler;
    SharedPtr<LibraryAdapter> _adapter;
    LibraryItemView::VramOffsets _listOffsets;
    IVramManager* _objVramManager = nullptr;
    bool _listBuilt = false;

    int _xHeldFrames = 0;
    int _xArmedIndex = -1;

    ManageGamesBottomSheetView(SharedPtr<LibraryViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
        FocusManager* focusManager);

    SharedPtr<Label2DView> AddLabel(const IFontRepository* fontRepository, FontType fontType,
        u32 width, u32 maxChars, const char* text, Alignment alignment = Alignment::Start);
    u32 LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const;
};

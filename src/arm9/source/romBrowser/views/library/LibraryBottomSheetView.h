#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "gui/Alignment.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "gui/views/RecyclerView.h"
#include "romBrowser/viewModels/LibraryViewModel.h"
#include "LibraryAdapter.h"
#include "romBrowser/views/IconButton2DView.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;
class FocusManager;

/// @brief The library sheet: four figures (games in storage, played,
///        favorites, completed) over a scrollable list of every game found on
///        the SD card, with favorite/completed/played badges.
class LibraryBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(LibraryBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    void Focus(FocusManager& focusManager) override;

protected:
    void Close() override;

private:
    static constexpr u32 TILE_COUNT = 4;

    SharedPtr<LibraryViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    const IFontRepository* _fontRepository;
    FocusManager* _focusManager;

    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<IconButton2DView> _screenshotButton;
    SharedPtr<Label2DView> _tileNumbers[TILE_COUNT];
    SharedPtr<Label2DView> _tileCaptions[TILE_COUNT];
    u32 _tileIconVramOffsets[TILE_COUNT] = {};
    SharedPtr<Label2DView> _scanningLabel;
    SharedPtr<Label2DView> _emptyLabel;

    SharedPtr<RecyclerView> _recycler;
    SharedPtr<LibraryAdapter> _adapter;
    LibraryItemView::VramOffsets _listOffsets;
    IVramManager* _objVramManager = nullptr;
    bool _listBuilt = false;

    LibraryBottomSheetView(SharedPtr<LibraryViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
        FocusManager* focusManager);

    SharedPtr<Label2DView> AddLabel(const IFontRepository* fontRepository, FontType fontType,
        u32 width, u32 maxChars, const char* text, Alignment alignment = Alignment::Start);
    u32 LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const;
    void DrawIcon(GraphicsContext& graphicsContext, int x, int y, u32 vramOffset,
        const Rgb<8, 8, 8>& backColor, const Rgb<8, 8, 8>& tint) const;
    void UpdateTileNumbers();
};

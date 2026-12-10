#include "common.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "folderIcon.h"
#include "gamesIcon.h"
#include "smallHeartIconFilled.h"
#include "checkIcon.h"
#include "cheatSelector.h"
#include "starMarker.h"
#include "libraryOutlineH.h"
#include "libraryOutlineV.h"
#include "ManageGamesBottomSheetView.h"

#define TITLE_X             sheet::TitleX
#define TITLE_Y             sheet::Padding
#define TITLE_WIDTH         sheet::TitleWidth

#define MESSAGE_X           sheet::TitleX
#define MESSAGE_Y           LIST_Y
#define MESSAGE_WIDTH       200

#define LIST_X              sheet::Border
#define LIST_Y              sheet::Below(TITLE_Y, sheet::TitleHeight)
#define LIST_WIDTH          sheet::ContentWidth
#define LIST_HEIGHT         136

#define LONG_PRESS_FRAMES   30

ManageGamesBottomSheetView::ManageGamesBottomSheetView(SharedPtr<LibraryViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
    FocusManager* focusManager)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
    , _fontRepository(fontRepository)
    , _focusManager(focusManager)
{
    _titleLabel = AddLabel(fontRepository, FontType::Medium11, TITLE_WIDTH, 25, "Games");
    _scanningLabel = AddLabel(fontRepository, FontType::Regular10, MESSAGE_WIDTH, 32,
        "Scanning the SD card...");
    _emptyLabel = AddLabel(fontRepository, FontType::Regular10, MESSAGE_WIDTH, 32, "");

    _recycler = RecyclerView::CreateShared(LIST_X, LIST_Y, LIST_WIDTH, LIST_HEIGHT,
        RecyclerView::Mode::VerticalList);
    AddChildTail(_recycler.GetPointer());
}

SharedPtr<Label2DView> ManageGamesBottomSheetView::AddLabel(const IFontRepository* fontRepository,
    FontType fontType, u32 width, u32 maxChars, const char* text, Alignment alignment)
{
    auto label = Label2DView::CreateShared(width, 16, maxChars, fontRepository->GetFont(fontType));
    label->SetHorizontalAlignment(alignment);
    label->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    label->SetText(text);
    AddChildTail(label.GetPointer());
    return label;
}

void ManageGamesBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _objVramManager = objVramManager;

    _listOffsets.selectorVramOffset = LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);
    _listOffsets.favoriteVramOffset = LoadSprite(*objVramManager,
        smallHeartIconFilledTiles, smallHeartIconFilledTilesLen);
    _listOffsets.completedVramOffset = LoadSprite(*objVramManager, checkIconTiles, checkIconTilesLen);
    _listOffsets.playedVramOffset = LoadSprite(*objVramManager, gamesIconTiles, gamesIconTilesLen);
    _listOffsets.starVramOffset = LoadSprite(*objVramManager, starMarkerTiles, starMarkerTilesLen);
    _listOffsets.outlineHVramOffset = LoadSprite(*objVramManager,
        libraryOutlineHTiles, libraryOutlineHTilesLen);
    _listOffsets.outlineVVramOffset = LoadSprite(*objVramManager,
        libraryOutlineVTiles, libraryOutlineVTilesLen);
}

u32 ManageGamesBottomSheetView::LoadSprite(IVramManager& vramManager,
    const unsigned int* tiles, u32 tilesLength) const
{
    u32 vramOffset = vramManager.Alloc(tilesLength);
    dma_ntrCopy32(3, tiles, vramManager.GetVramAddress(vramOffset), tilesLength);
    return vramOffset;
}

void ManageGamesBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    _scanningLabel->SetPosition(MESSAGE_X, y + MESSAGE_Y);
    _emptyLabel->SetPosition(MESSAGE_X, y + MESSAGE_Y);
    if (_recycler)
        _recycler->SetPosition(LIST_X, y + LIST_Y);

    if (_viewModel->Poll())
    {
        _scanningLabel->SetText("");
        if (_viewModel->GetGameCount() == 0)
            _emptyLabel->SetText("No game found.");
    }

    if (!_listBuilt && !_viewModel->IsScanning() && _viewModel->GetGameCount() > 0 && _objVramManager)
    {
        _listBuilt = true;
        _adapter = SharedPtr<LibraryAdapter>::MakeShared(
            _viewModel, _materialColorScheme, _fontRepository, _listOffsets, this);
        _recycler->SetAdapter(_adapter);
        _recycler->InitVram(VramContext(nullptr, _objVramManager, nullptr, nullptr));
        _recycler->Focus(*_focusManager);
    }

    BottomSheetView::Update();
}

void ManageGamesBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);

        if (_listBuilt)
        {
            graphicsContext.SetClipArea(_recycler->GetBounds());
            _recycler->Draw(graphicsContext);
            graphicsContext.SetClipArea(GetBounds());
        }

        const Rgb<8, 8, 8>& bright = _materialColorScheme->onSurface;
        const Rgb<8, 8, 8>& body = _materialColorScheme->onSurfaceVariant;
        auto paint = [&](const SharedPtr<Label2DView>& label, const Rgb<8, 8, 8>& color)
        {
            if (!label)
                return;
            label->SetBackgroundColor(backColor);
            label->SetForegroundColor(color);
            label->Draw(graphicsContext);
        };

        paint(_titleLabel, bright);
        if (_viewModel->IsScanning())
            paint(_scanningLabel, body);
        if (!_viewModel->IsScanning() && _viewModel->GetGameCount() == 0)
            paint(_emptyLabel, body);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool ManageGamesBottomSheetView::HandleInput(
    const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        _viewModel->HideManageGames();
        return true;
    }

    int selected = _recycler ? _recycler->GetSelectedItem() : -1;
    if (inputProvider.Triggered(InputKey::X))
    {
        _xHeldFrames = 1;
        _xArmedIndex = selected;
        return true;
    }
    if (_xHeldFrames > 0 && (selected != _xArmedIndex || selected < 0))
    {
        _xHeldFrames = 0;
        return false;
    }
    if (_xHeldFrames > 0 && inputProvider.Current(InputKey::X))
    {
        if (++_xHeldFrames >= LONG_PRESS_FRAMES)
        {
            _viewModel->ToggleCompleted((u32)_xArmedIndex);
            _xHeldFrames = 0;
            return true;
        }
        return false;
    }
    if (_xHeldFrames > 0 && inputProvider.Released(InputKey::X))
    {
        _viewModel->ToggleFavorite((u32)_xArmedIndex);
        _xHeldFrames = 0;
        return true;
    }
    _xHeldFrames = 0;
    return false;
}

void ManageGamesBottomSheetView::Focus(FocusManager& focusManager)
{
    if (_listBuilt)
        _recycler->Focus(focusManager);
    else
        focusManager.Focus(_titleLabel->SharedFromThis());
}

void ManageGamesBottomSheetView::ToggleFavorite(int index)
{
    if (index >= 0)
        _viewModel->ToggleFavorite((u32)index);
}

void ManageGamesBottomSheetView::ToggleCompleted(int index)
{
    if (index >= 0)
        _viewModel->ToggleCompleted((u32)index);
}

void ManageGamesBottomSheetView::Close()
{
    _viewModel->HideManageGames();
}

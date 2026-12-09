#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "ScreenshotsBottomSheetView.h"

#define TITLE_X             20
#define TITLE_Y             16
#define TITLE_WIDTH         128

#define SORT_X              140
#define SORT_Y              16
#define SORT_WIDTH          96

#define STATUS_X            20
#define STATUS_Y            36
#define STATUS_WIDTH        200

#define ROWS_Y              54
#define ROW_SPACING         20
#define ROW_WIDTH           224
#define ROW_MAX_CHARS       64

#define HINT_X              20
#define HINT_Y              174
#define HINT_WIDTH          224

ScreenshotsBottomSheetView::ScreenshotsBottomSheetView(SharedPtr<ScreenshotsViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
{
    _titleLabel = AddLabel(fontRepository, FontType::Medium11, TITLE_WIDTH, 25, "Screenshots", Alignment::Start);
    _sortLabel = AddLabel(fontRepository, FontType::Regular10, SORT_WIDTH, 20, "", Alignment::End);
    _statusLabel = AddLabel(fontRepository, FontType::Regular10, STATUS_WIDTH, 40, "", Alignment::Start);
    _hintLabel = AddLabel(fontRepository, FontType::Medium7_5, HINT_WIDTH, 40,
        "A: favorite.   L/R: sort.", Alignment::Start);
    for (int i = 0; i < VISIBLE_ROWS; i++)
        _rows[i] = AddLabel(fontRepository, FontType::Regular10, ROW_WIDTH, ROW_MAX_CHARS, "", Alignment::Start);
}

SharedPtr<Label2DView> ScreenshotsBottomSheetView::AddLabel(const IFontRepository* fontRepository,
    FontType fontType, u32 width, u32 maxChars, const char* text, Alignment alignment)
{
    auto label = Label2DView::CreateShared(width, 16, maxChars, fontRepository->GetFont(fontType));
    label->SetHorizontalAlignment(alignment);
    label->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    label->SetText(text);
    AddChildTail(label.GetPointer());
    return label;
}

void ScreenshotsBottomSheetView::RefreshRows()
{
    char text[ROW_MAX_CHARS];
    int count = _ready ? (int)_viewModel->GetCount() : 0;
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        int idx = _scroll + i;
        if (idx < count)
        {
            const auto& entry = _viewModel->GetEntry(idx);
            mini_snprintf(text, sizeof(text), "%s%s  %s",
                entry.favorite ? "* " : "", entry.base, entry.date);
        }
        else
        {
            text[0] = 0;
        }
        _rows[i]->SetText(text);
    }
}

void ScreenshotsBottomSheetView::EnsureVisible()
{
    int count = (int)_viewModel->GetCount();
    if (_selected < _scroll)
        _scroll = _selected;
    else if (_selected >= _scroll + VISIBLE_ROWS)
        _scroll = _selected - VISIBLE_ROWS + 1;
    int maxScroll = count > VISIBLE_ROWS ? count - VISIBLE_ROWS : 0;
    if (_scroll > maxScroll)
        _scroll = maxScroll;
    if (_scroll < 0)
        _scroll = 0;
}

void ScreenshotsBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    _sortLabel->SetPosition(SORT_X, y + SORT_Y);
    _statusLabel->SetPosition(STATUS_X, y + STATUS_Y);
    _hintLabel->SetPosition(HINT_X, y + HINT_Y);
    for (int i = 0; i < VISIBLE_ROWS; i++)
        _rows[i]->SetPosition(TITLE_X, y + ROWS_Y + i * ROW_SPACING);

    if (_viewModel->Poll())
    {
        _ready = true;
        _selected = 0;
        _scroll = 0;
        RefreshRows();
    }

    _sortLabel->SetText(_viewModel->GetSortName());
    if (!_ready)
        _statusLabel->SetText("Scanning the SD card...");
    else if (_viewModel->GetCount() == 0)
        _statusLabel->SetText("No screenshots.");
    else
        _statusLabel->SetText("");

    BottomSheetView::Update();
}

void ScreenshotsBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
        const Rgb<8, 8, 8>& bright = _materialColorScheme->onSurface;
        const Rgb<8, 8, 8>& body = _materialColorScheme->onSurfaceVariant;
        const Rgb<8, 8, 8>& faint = _materialColorScheme->outline;

        auto paint = [&](const SharedPtr<Label2DView>& label, const Rgb<8, 8, 8>& color)
        {
            if (!label)
                return;
            label->SetBackgroundColor(backColor);
            label->SetForegroundColor(color);
            label->Draw(graphicsContext);
        };

        paint(_titleLabel, bright);
        paint(_sortLabel, body);
        paint(_statusLabel, body);
        paint(_hintLabel, faint);
        for (int i = 0; i < VISIBLE_ROWS; i++)
        {
            int idx = _scroll + i;
            paint(_rows[i], idx == _selected ? _materialColorScheme->primary : body);
        }
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool ScreenshotsBottomSheetView::HandleInput(
    const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        _viewModel->Hide();
        return true;
    }
    if (!_ready)
        return false;
    if (inputProvider.Triggered(InputKey::L))
    {
        _viewModel->CycleSort(-1);
        _selected = 0;
        _scroll = 0;
        RefreshRows();
        return true;
    }
    if (inputProvider.Triggered(InputKey::R))
    {
        _viewModel->CycleSort(1);
        _selected = 0;
        _scroll = 0;
        RefreshRows();
        return true;
    }
    if (inputProvider.Triggered(InputKey::A) && _viewModel->GetCount() > 0)
    {
        _viewModel->ToggleFavorite((u32)_selected);
        RefreshRows();
        return true;
    }
    return false;
}

SharedPtr<View> ScreenshotsBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    if (!_ready)
        return nullptr;
    int count = (int)_viewModel->GetCount();
    if (direction == FocusMoveDirection::Up && _selected > 0)
        --_selected;
    else if (direction == FocusMoveDirection::Down && _selected + 1 < count)
        ++_selected;
    else
        return nullptr;
    int oldScroll = _scroll;
    EnsureVisible();
    if (_scroll != oldScroll)
        RefreshRows();
    return nullptr;
}

void ScreenshotsBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_titleLabel->SharedFromThis());
}

void ScreenshotsBottomSheetView::Close()
{
    _viewModel->Hide();
}

#include "common.h"
#include <string.h>
#include "gui/GraphicsContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "i18n/I18n.h"
#include "SavesBottomSheetView.h"

#define TITLE_X             sheet::TitleX
#define TITLE_Y             sheet::Padding
#define TITLE_WIDTH         sheet::TitleWidth

#define STATUS_X            sheet::TitleX
#define STATUS_Y            sheet::Below(TITLE_Y, sheet::TitleHeight)
#define STATUS_WIDTH        200

#define ROWS_X              sheet::Border
#define ROWS_Y              sheet::Below(STATUS_Y, sheet::RowHeight)
#define ROW_SPACING         20
#define ROW_WIDTH           180
#define ROW_MAX_CHARS       255

#define STATE_X             200
#define STATE_WIDTH         40

SavesBottomSheetView::SavesBottomSheetView(SharedPtr<SavesViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
{
    _titleLabel = AddLabel(fontRepository, FontType::Medium11, TITLE_WIDTH, 25,
        I18n::Get(Str::Saves), Alignment::Start);
    _statusLabel = AddLabel(fontRepository, FontType::Regular10, STATUS_WIDTH, 40, "", Alignment::Start);
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _rows[i] = AddLabel(fontRepository, FontType::Regular10, ROW_WIDTH, ROW_MAX_CHARS, "", Alignment::Start);
        _states[i] = AddLabel(fontRepository, FontType::Regular10, STATE_WIDTH, 8, "", Alignment::End);
    }
}

SharedPtr<Label2DView> SavesBottomSheetView::AddLabel(const IFontRepository* fontRepository,
    FontType fontType, u32 width, u32 maxChars, const char* text, Alignment alignment)
{
    auto label = Label2DView::CreateShared(width, 16, maxChars, fontRepository->GetFont(fontType));
    label->SetHorizontalAlignment(alignment);
    label->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    label->SetText(text);
    AddChildTail(label.GetPointer());
    return label;
}

void SavesBottomSheetView::RefreshRows()
{
    char display[256];
    int count = _ready ? (int)_viewModel->GetCount() : 0;
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        int idx = _scroll + i;
        if (idx < count)
        {
            const auto& entry = _viewModel->GetEntry(idx);
            strcpy(display, entry.relative);
            if (entry.disabled)
                display[strlen(display) - 4] = 0;
            _rows[i]->SetText(display);
            _states[i]->SetText(entry.disabled ? I18n::Get(Str::Off) : I18n::Get(Str::On));
        }
        else
        {
            _rows[i]->SetText("");
            _states[i]->SetText("");
        }
    }
}

void SavesBottomSheetView::EnsureVisible()
{
    int count = (int)_viewModel->GetCount();
    int selected = _viewModel->GetSelected();
    if (selected < _scroll)
        _scroll = selected;
    else if (selected >= _scroll + VISIBLE_ROWS)
        _scroll = selected - VISIBLE_ROWS + 1;
    int maxScroll = count > VISIBLE_ROWS ? count - VISIBLE_ROWS : 0;
    if (_scroll > maxScroll)
        _scroll = maxScroll;
    if (_scroll < 0)
        _scroll = 0;
}

void SavesBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    _statusLabel->SetPosition(STATUS_X, y + STATUS_Y);
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _rows[i]->SetPosition(ROWS_X, y + ROWS_Y + i * ROW_SPACING);
        _states[i]->SetPosition(STATE_X, y + ROWS_Y + i * ROW_SPACING);
    }

    if (_viewModel->Poll())
    {
        _ready = true;
        _scroll = 0;
        RefreshRows();
    }

    if (!_ready)
        _statusLabel->SetText(I18n::Get(Str::Scanning));
    else if (_viewModel->GetCount() == 0)
        _statusLabel->SetText(I18n::Get(Str::NoSaveFound));
    else
        _statusLabel->SetText(I18n::Get(Str::TurnOnOff));

    BottomSheetView::Update();
}

void SavesBottomSheetView::Draw(GraphicsContext& graphicsContext)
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
        paint(_statusLabel, body);
        int selected = _viewModel->GetSelected();
        int count = (int)_viewModel->GetCount();
        for (int i = 0; i < VISIBLE_ROWS; i++)
        {
            int idx = _scroll + i;
            if (idx >= count)
            {
                paint(_rows[i], body);
                paint(_states[i], body);
                continue;
            }
            bool disabled = _viewModel->GetEntry(idx).disabled;
            paint(_rows[i], idx == selected ? _materialColorScheme->primary : body);
            paint(_states[i], idx == selected ? _materialColorScheme->primary
                : (disabled ? faint : body));
        }
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool SavesBottomSheetView::HandleInput(
    const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        _viewModel->Hide();
        return true;
    }
    if (!_ready)
        return false;
    if (inputProvider.Triggered(InputKey::A) && _viewModel->GetCount() > 0)
    {
        _viewModel->Toggle((u32)_viewModel->GetSelected());
        RefreshRows();
        return true;
    }
    return false;
}

SharedPtr<View> SavesBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    if (!_ready)
        return nullptr;
    int count = (int)_viewModel->GetCount();
    int selected = _viewModel->GetSelected();
    if (direction == FocusMoveDirection::Up && selected > 0)
        --selected;
    else if (direction == FocusMoveDirection::Down && selected + 1 < count)
        ++selected;
    else
        return nullptr;
    _viewModel->SetSelected(selected);
    int oldScroll = _scroll;
    EnsureVisible();
    if (_scroll != oldScroll)
        RefreshRows();
    return nullptr;
}

void SavesBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_titleLabel->SharedFromThis());
}

void SavesBottomSheetView::Close()
{
    _viewModel->Hide();
}

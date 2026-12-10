#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "i18n/I18n.h"
#include "audio/UiSoundService.h"
#include "romBrowser/views/SheetUtils.h"
#include "../../IRomBrowserController.h"
#include "KeybindsBottomSheetView.h"

#define TITLE_X             sheet::TitleX
#define TITLE_Y             sheet::Padding
// Start the list just under the title, then step by one standard menu row.
#define ROWS_Y              sheet::Below(TITLE_Y, sheet::TitleHeight)
#define ROW_SPACING         sheet::MenuRowHeight
#define BUTTON_X            20
#define BUTTON_WIDTH        72
#define ACTION_X            96
#define ACTION_WIDTH        144
#define RANGE_X             96
#define RANGE_WIDTH         120

static const struct { const char* button; Str buttonText; Str action; } kCommands[] =
{
    { "A",       Str::Count,           Str::KeyOpen },
    { "B",       Str::Count,           Str::KeyClose },
    { "X",       Str::Count,           Str::FavoriteChip },
    { "Y",       Str::Count,           Str::GameActions },
    { nullptr,   Str::BindingArrows,   Str::KeyNavigate },
    { nullptr,   Str::BindingTriggers, Str::KeyInitials },
    { "START",   Str::Count,           Str::KeyScreenshot },
    { "SELECT",  Str::Count,           Str::KeyRandom },
};
static const int kCommandCount = sizeof(kCommands) / sizeof(kCommands[0]);

KeybindsBottomSheetView::KeybindsBottomSheetView(IRomBrowserController* controller,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _controller(controller)
    , _materialColorScheme(materialColorScheme)
{
    _titleLabel = sheet::AddLabel(*this,fontRepository, FontType::Medium11, sheet::TitleWidth, 25,
        I18n::Get(Str::Keybinds), Alignment::Start);
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _buttons[i] = sheet::AddLabel(*this,fontRepository, FontType::Regular10, BUTTON_WIDTH, 10, "", Alignment::Start);
        _actions[i] = sheet::AddLabel(*this,fontRepository, FontType::Regular10, ACTION_WIDTH, 40, "", Alignment::Start);
    }
    _rangeLabel = sheet::AddLabel(*this,fontRepository, FontType::Medium7_5, RANGE_WIDTH, 32, "", Alignment::End);
    _backButton = SheetBackButton::CreateShared(materialColorScheme);
    _backButton->SetAction([] (void* arg)
    {
        static_cast<KeybindsBottomSheetView*>(arg)->Close();
    }, this);
    AddChildTail(_backButton.GetPointer());
    ShowFrom(0);
}

void KeybindsBottomSheetView::ShowFrom(int scroll)
{
    int maxScroll = kCommandCount > VISIBLE_ROWS ? kCommandCount - VISIBLE_ROWS : 0;
    if (scroll > maxScroll) scroll = maxScroll;
    if (scroll < 0) scroll = 0;
    _scroll = scroll;
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        int idx = scroll + i;
        const char* button = idx < kCommandCount
            ? (kCommands[idx].button ? kCommands[idx].button : I18n::Get(kCommands[idx].buttonText))
            : "";
        _buttons[i]->SetText(button);
        _actions[i]->SetText(idx < kCommandCount ? I18n::Get(kCommands[idx].action) : "");
    }
    char text[64];
    int last = scroll + VISIBLE_ROWS;
    if (last > kCommandCount) last = kCommandCount;
    mini_snprintf(text, sizeof(text), I18n::Get(Str::ShowingRange), scroll + 1, last, kCommandCount);
    _rangeLabel->SetText(text);
}

void KeybindsBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    _rangeLabel->SetPosition(RANGE_X, y + TITLE_Y + 4);
    _backButton->SetPosition(256 - 8 - 24, y + 4);
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        int rowY = y + ROWS_Y + i * ROW_SPACING;
        _buttons[i]->SetPosition(BUTTON_X, rowY);
        _actions[i]->SetPosition(ACTION_X, rowY);
    }
    BottomSheetView::Update();
}

void KeybindsBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    const auto back = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
    _titleLabel->SetBackgroundColor(back);
    _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
    _rangeLabel->SetBackgroundColor(back);
    _rangeLabel->SetForegroundColor(_materialColorScheme->outline);
    for (int i = 0; i < VISIBLE_ROWS; i++)
    {
        _buttons[i]->SetBackgroundColor(back);
        _buttons[i]->SetForegroundColor(_materialColorScheme->onSurface);
        _actions[i]->SetBackgroundColor(back);
        _actions[i]->SetForegroundColor(_materialColorScheme->onSurfaceVariant);
    }
    BottomSheetView::Draw(graphicsContext);
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool KeybindsBottomSheetView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        Close();
        return true;
    }
    return false;
}

SharedPtr<View> KeybindsBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    int before = _scroll;
    if (direction == FocusMoveDirection::Up)
        ShowFrom(_scroll - 1);
    else if (direction == FocusMoveDirection::Down)
        ShowFrom(_scroll + 1);
    if (_scroll != before)
        PlayUiSound(UiSound::Action);
    return nullptr;
}

void KeybindsBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_titleLabel->SharedFromThis());
}

void KeybindsBottomSheetView::Close()
{
    _controller->HideKeybinds();
}

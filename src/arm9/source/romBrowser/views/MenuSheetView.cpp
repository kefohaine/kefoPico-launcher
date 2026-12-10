#include "common.h"
#include "gui/GraphicsContext.h"
#include "gui/IVramManager.h"
#include "gui/VramContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "cheatSelector.h"
#include "SheetUtils.h"
#include "MenuSheetView.h"

MenuSheetView::MenuSheetView(const char* title, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository, const Geometry& geometry)
    : _materialColorScheme(materialColorScheme)
    , _fontRepository(fontRepository)
    , _geometry(geometry)
{
    for (auto& icon : _icons)
        icon = { nullptr, 0 };

    if (title)
    {
        _titleLabel = Label2DView::CreateShared(sheet::ContentWidth, sheet::TitleHeight, 64,
            fontRepository->GetFont(FontType::Medium11));
        _titleLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
        _titleLabel->SetText(title);
        AddChildTail(_titleLabel.GetPointer());
    }

    _backButton = SheetBackButton::CreateShared(materialColorScheme);
    _backButton->SetAction([] (void* arg)
    {
        static_cast<MenuSheetView*>(arg)->Close();
    }, this);
    AddChildTail(_backButton.GetPointer());
}

void MenuSheetView::AddItem(const char* name, const char* stateText,
    MenuItemView::Layout layout, const Icon* icon)
{
    if (_itemCount >= kMaxItems)
        return;

    _items[_itemCount] = MenuItemView::CreateShared(this, _itemCount, _geometry.itemWidth,
        name, stateText, _materialColorScheme->primary, _materialColorScheme, _fontRepository,
        layout);
    _icons[_itemCount] = icon ? *icon : Icon { nullptr, 0 };
    AddChildTail(_items[_itemCount].GetPointer());
    _itemCount++;
}

SharedPtr<MenuItemView> MenuSheetView::GetItem(int index) const
{
    if (index < 0 || index >= _itemCount)
        return SharedPtr<MenuItemView>();
    return _items[index];
}

void MenuSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;

    u32 selectorVramOffset = sheet::LoadSprite(*objVramManager,
        cheatSelectorTiles, cheatSelectorTilesLen);
    for (int i = 0; i < _itemCount; i++)
    {
        if (_icons[i].tiles)
            _items[i]->SetIconVramOffset(sheet::LoadSprite(*objVramManager,
                _icons[i].tiles, _icons[i].length));
        _items[i]->SetSelectorVramOffset(selectorVramOffset);
    }
}

void MenuSheetView::Update()
{
    int y = _position.y;
    if (_titleLabel)
        _titleLabel->SetPosition(sheet::TitleX, y + _geometry.titleY);
    for (int i = 0; i < _itemCount; i++)
        _items[i]->SetPosition(sheet::Border, y + _geometry.itemsY + i * _geometry.itemSpacing);
    if (_backButton)
        _backButton->SetPosition(256 - 8 - 24, y + 4);
    BottomSheetView::Update();
}

void MenuSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        if (_titleLabel)
        {
            _titleLabel->SetBackgroundColor(_materialColorScheme->GetColor(
                md::sys::color::surfaceContainerLow));
            _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
        }
        BottomSheetView::Draw(graphicsContext);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool MenuSheetView::HandleInput(const InputProvider& inputProvider,
    FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        Close();
        return true;
    }
    return false;
}

SharedPtr<View> MenuSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    int idx = -1;
    for (int i = 0; i < _itemCount; i++)
    {
        if (currentFocus.GetPointer() == _items[i].GetPointer())
        {
            idx = i;
            break;
        }
    }
    if (idx < 0)
        return nullptr;
    if (direction == FocusMoveDirection::Down && idx + 1 < _itemCount)
        return _items[idx + 1];
    if (direction == FocusMoveDirection::Up && idx > 0)
        return _items[idx - 1];
    return nullptr;
}

void MenuSheetView::Focus(FocusManager& focusManager)
{
    // A sheet whose rows are all optional (or that has none yet) still needs a
    // focus inside itself, or B would go to the screen behind it.
    if (_itemCount > 0)
        focusManager.Focus(_items[0]);
    else if (_titleLabel)
        focusManager.Focus(_titleLabel->SharedFromThis());
    else
        focusManager.Focus(SharedFromThis());
}

void MenuSheetView::DisableBackButton()
{
    if (!_backButton)
        return;
    RemoveChild(_backButton.GetPointer());
    _backButton.Reset();
}

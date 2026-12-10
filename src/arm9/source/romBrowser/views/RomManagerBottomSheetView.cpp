#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "gui/IVramManager.h"
#include "gui/VramContext.h"
#include "gui/views/SheetLayout.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "romBrowser/FileType/InternalFileInfo.h"
#include "romBrowser/viewModels/RomBrowserViewModel.h"
#include "romBrowser/FileInfoManager.h"
#include "services/gamedata/IGameDataService.h"
#include "i18n/I18n.h"
#include "cheatSelector.h"
#include "SheetUtils.h"
#include "../IRomBrowserController.h"
#include "RomManagerBottomSheetView.h"

RomManagerBottomSheetView::RomManagerBottomSheetView(IRomBrowserController* controller,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _controller(controller)
    , _gameDataService(controller->GetGameDataService())
    , _materialColorScheme(materialColorScheme)
    , _fileInfo(controller->GetTriggerFileInfo())
{
    _titleLabel = Label2DView::CreateShared(140, 16, 48,
        fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    _titleLabel->SetText(_fileInfo.GetFileName());
    AddChildTail(_titleLabel.GetPointer());

    _subtitleLabel = sheet::AddLabel(*this, fontRepository, FontType::Regular10,
        76, 24, "Maker -", Alignment::Start);

    _lastPlayedValue = sheet::AddLabel(*this, fontRepository, FontType::Medium11,
        100, 16, "", Alignment::Start);
    _lastPlayedCaption = sheet::AddLabel(*this, fontRepository, FontType::Medium7_5,
        100, 16, I18n::Get(Str::LastPlayed), Alignment::Start);
    _comboValue = sheet::AddLabel(*this, fontRepository, FontType::Medium11,
        100, 16, "", Alignment::Start);
    _comboCaption = sheet::AddLabel(*this, fontRepository, FontType::Medium7_5,
        100, 16, I18n::Get(Str::Combo), Alignment::Start);

    _items[ITEM_FAVORITE] = MenuItemView::CreateShared(this, ITEM_FAVORITE, 108,
        I18n::Get(Str::FavoriteChip), "", materialColorScheme->primary,
        materialColorScheme, fontRepository, MenuItemView::Layout::MenuShortState);
    _items[ITEM_COMPLETE] = MenuItemView::CreateShared(this, ITEM_COMPLETE, 108,
        I18n::Get(Str::Complete), "", materialColorScheme->primary,
        materialColorScheme, fontRepository, MenuItemView::Layout::MenuShortState);
    _items[ITEM_SAVES] = MenuItemView::CreateShared(this, ITEM_SAVES, sheet::ContentWidth,
        I18n::Get(Str::Saves), nullptr, materialColorScheme->primary,
        materialColorScheme, fontRepository, MenuItemView::Layout::Menu);
    for (auto& item : _items)
        AddChildTail(item.GetPointer());
}

const GameDataEntry* RomManagerBottomSheetView::GetEntry() const
{
    return _gameDataService ? _gameDataService->GetEntry(_fileInfo.GetFileName()) : nullptr;
}

const char* RomManagerBottomSheetView::GetGameCode() const
{
    const GameDataEntry* entry = GetEntry();
    return entry && entry->gameCode.GetString()[0] != 0 ? entry->gameCode.GetString() : nullptr;
}

void RomManagerBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;

    u32 selectorOffset = sheet::LoadSprite(*objVramManager,
        cheatSelectorTiles, cheatSelectorTilesLen);
    for (auto& item : _items)
        item->SetSelectorVramOffset(selectorOffset);
}

void RomManagerBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(sheet::TitleX, y + 6);
    _subtitleLabel->SetPosition(sheet::TitleX + 144, y + 8);
    _lastPlayedValue->SetPosition(sheet::Border, y + 26);
    _lastPlayedCaption->SetPosition(sheet::Border, y + 42);
    _comboValue->SetPosition(sheet::Border + 112, y + 26);
    _comboCaption->SetPosition(sheet::Border + 112, y + 42);

    _items[ITEM_FAVORITE]->SetPosition(sheet::Border, y + 62);
    _items[ITEM_COMPLETE]->SetPosition(sheet::Border + 116, y + 62);
    _items[ITEM_SAVES]->SetPosition(sheet::Border, y + 90);

    // The browser already read this game's banner on the io thread; use that
    // cached info instead of touching the card from the main thread.
    if (!_infoApplied)
    {
        auto& viewModel = _controller->GetRomBrowserViewModel();
        int index = viewModel->GetSelectedItem();
        if (index >= 0)
        {
            auto& fileInfoManager = viewModel->GetFileInfoManager();
            if (fileInfoManager.IsFileInfoLoaded(index))
            {
                const InternalFileInfo* info = fileInfoManager.GetInternalFileInfo(index);
                const char16_t* title = info ? info->GetGameTitle() : nullptr;
                if (title && title[0] != 0)
                    _titleLabel->SetText(title);
                const char* maker = info ? info->GetMakerCode() : nullptr;
                char subtitle[24];
                if (maker && maker[0] && maker[1])
                    mini_snprintf(subtitle, sizeof(subtitle), "Maker %c%c", maker[0], maker[1]);
                else
                    mini_snprintf(subtitle, sizeof(subtitle), "Maker -");
                _subtitleLabel->SetText(subtitle);
                _infoApplied = true;
            }
        }
    }

    const GameDataEntry* entry = GetEntry();
    _items[ITEM_FAVORITE]->SetStateText(I18n::Get(entry && entry->favorite ? Str::On : Str::Off));
    _items[ITEM_COMPLETE]->SetStateText(I18n::Get(entry && entry->completed ? Str::On : Str::Off));

    char value[24];
    const char* lastPlayed = entry ? entry->lastPlayed.GetString() : "";
    if (strlen(lastPlayed) >= 10)
        mini_snprintf(value, sizeof(value), "%.10s", lastPlayed);
    else
        mini_snprintf(value, sizeof(value), "%s", I18n::Get(Str::Never));
    _lastPlayedValue->SetText(value);

    mini_snprintf(value, sizeof(value), "%ux", entry ? entry->launchCount : 0);
    _comboValue->SetText(value);

    BottomSheetView::Update();
}

void RomManagerBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    if (!graphicsContext.IsVisible(GetBounds()))
        return;

    auto back = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
    auto paint = [&] (const SharedPtr<Label2DView>& label, const Rgb<8, 8, 8>& color)
    {
        label->SetBackgroundColor(back);
        label->SetForegroundColor(color);
    };
    paint(_titleLabel, _materialColorScheme->onSurface);
    paint(_subtitleLabel, _materialColorScheme->onSurfaceVariant);
    paint(_lastPlayedValue, _materialColorScheme->onSurface);
    paint(_lastPlayedCaption, _materialColorScheme->outline);
    paint(_comboValue, _materialColorScheme->onSurface);
    paint(_comboCaption, _materialColorScheme->outline);

    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    BottomSheetView::Draw(graphicsContext);
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool RomManagerBottomSheetView::HandleInput(const InputProvider& inputProvider,
    FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        Close();
        return true;
    }
    return false;
}

SharedPtr<View> RomManagerBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    int idx = -1;
    for (int i = 0; i < ITEM_COUNT; i++)
        if (currentFocus.GetPointer() == _items[i].GetPointer()) idx = i;

    if (idx == ITEM_FAVORITE || idx == ITEM_COMPLETE)
    {
        if (direction == FocusMoveDirection::Left)
            return _items[ITEM_FAVORITE];
        if (direction == FocusMoveDirection::Right)
            return _items[ITEM_COMPLETE];
        if (direction == FocusMoveDirection::Down)
            return _items[ITEM_SAVES];
    }
    if (idx == ITEM_SAVES && direction == FocusMoveDirection::Up)
        return _items[ITEM_FAVORITE];
    return nullptr;
}

void RomManagerBottomSheetView::Focus(FocusManager& focusManager)
{
    focusManager.Focus(_items[ITEM_FAVORITE]);
}

void RomManagerBottomSheetView::Activate(int index)
{
    if (index == ITEM_FAVORITE)
        _controller->ToggleFavorite(_fileInfo, GetGameCode());
    else if (index == ITEM_COMPLETE)
        _controller->ToggleCompleted(_fileInfo, GetGameCode());
    else if (index == ITEM_SAVES)
        _controller->ShowSaves();
}

void RomManagerBottomSheetView::Close()
{
    _controller->HideRomManager();
}

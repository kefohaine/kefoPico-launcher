#include "common.h"
#include "core/mini-printf.h"
#include "gui/GraphicsContext.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/gamedata/IGameDataService.h"
#include "romBrowser/FileType/InternalFileInfo.h"
#include "i18n/I18n.h"
#include "SheetUtils.h"
#include "../IRomBrowserController.h"
#include "RomManagerBottomSheetView.h"

RomManagerBottomSheetView::RomManagerBottomSheetView(IRomBrowserController* controller,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(nullptr, materialColorScheme, fontRepository,
        Geometry { 0, 46, 22, sheet::ContentWidth })
    , _controller(controller)
    , _gameDataService(controller->GetGameDataService())
    , _fileInfo(controller->GetTriggerFileInfo())
{
    const char* fileName = _fileInfo.GetFileName();
    auto internalInfo = _fileInfo.CreateInternalFileInfo();
    const char16_t* gameTitle = internalInfo ? internalInfo->GetGameTitle() : nullptr;

    _nameLabel = Label2DView::CreateShared(sheet::ContentWidth, 16, 48,
        fontRepository->GetFont(FontType::Medium10));
    _nameLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    if (gameTitle)
        _nameLabel->SetText(gameTitle);
    else
        _nameLabel->SetText(fileName);
    AddChildTail(_nameLabel.GetPointer());

    _fileLabel = sheet::AddLabel(*this, fontRepository, FontType::Regular10,
        sheet::ContentWidth, 64, fileName, Alignment::Start);

    AddItem(I18n::Get(Str::FavoriteChip), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::Completed), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::LastPlayed), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::TimesPlayed), "", MenuItemView::Layout::Menu);
    AddItem(I18n::Get(Str::Saves), nullptr, MenuItemView::Layout::Menu);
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

void RomManagerBottomSheetView::Update()
{
    int y = _position.y;
    _nameLabel->SetPosition(sheet::TitleX, y + 8);
    _fileLabel->SetPosition(sheet::TitleX, y + 24);
    MenuSheetView::Update();

    const GameDataEntry* entry = GetEntry();
    GetItem(ITEM_FAVORITE)->SetStateText(I18n::Get(entry && entry->favorite ? Str::On : Str::Off));
    GetItem(ITEM_COMPLETED)->SetStateText(I18n::Get(entry && entry->completed ? Str::On : Str::Off));

    char value[24];
    const char* lastPlayed = entry ? entry->lastPlayed.GetString() : "";
    if (strlen(lastPlayed) >= 10)
        mini_snprintf(value, sizeof(value), "%c%c/%c%c",
            lastPlayed[8], lastPlayed[9], lastPlayed[5], lastPlayed[6]);
    else
        mini_snprintf(value, sizeof(value), "-");
    GetItem(ITEM_LAST_PLAYED)->SetStateText(value);

    mini_snprintf(value, sizeof(value), "%ux", entry ? entry->launchCount : 0);
    GetItem(ITEM_TIMES_PLAYED)->SetStateText(value);
}

void RomManagerBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    auto back = GetMaterialColorScheme()->GetColor(md::sys::color::surfaceContainerLow);
    _nameLabel->SetBackgroundColor(back);
    _nameLabel->SetForegroundColor(GetMaterialColorScheme()->onSurface);
    _fileLabel->SetBackgroundColor(back);
    _fileLabel->SetForegroundColor(GetMaterialColorScheme()->onSurfaceVariant);
    MenuSheetView::Draw(graphicsContext);
}

void RomManagerBottomSheetView::Activate(int index)
{
    if (index == ITEM_FAVORITE)
        _controller->ToggleFavorite(_fileInfo, GetGameCode());
    else if (index == ITEM_COMPLETED)
        _controller->ToggleCompleted(_fileInfo, GetGameCode());
    else if (index == ITEM_SAVES)
        _controller->ShowSaves();
}

void RomManagerBottomSheetView::Close()
{
    _controller->HideRomManager();
}

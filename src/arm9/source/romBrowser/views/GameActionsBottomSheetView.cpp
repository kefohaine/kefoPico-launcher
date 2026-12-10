#include "common.h"
#include "gui/GraphicsContext.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "heartIcon.h"
#include "checkOutlineIcon.h"
#include "i18n/I18n.h"
#include "services/gamedata/IGameDataService.h"
#include "romBrowser/views/SheetUtils.h"
#include "GameActionsBottomSheetView.h"

#define TITLE_Y         sheet::Padding
#define SUBTITLE_Y      (TITLE_Y + sheet::TitleHeight)
#define ROWS_Y          (SUBTITLE_Y + sheet::RowHeight + 2)

GameActionsBottomSheetView::GameActionsBottomSheetView(IRomBrowserController* romBrowserController,
    const char16_t* gameTitle, const char* fileName, const char* makerCode,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(nullptr, materialColorScheme, fontRepository,
        Geometry { 0, ROWS_Y, sheet::MenuRowHeight, sheet::ContentWidth })
    , _romBrowserController(romBrowserController)
    , _materialColorScheme(materialColorScheme)
    , _fileInfo(romBrowserController->GetTriggerFileInfo())
{
    _titleLabel = sheet::AddLabel(*this, fontRepository, FontType::Medium11,
        sheet::TitleWidth, 64, "", Alignment::Start);
    if (gameTitle && gameTitle[0] != 0)
        _titleLabel->SetText(gameTitle);
    else
        _titleLabel->SetText(fileName);
    _subtitleLabel = sheet::AddLabel(*this, fontRepository, FontType::Regular10,
        sheet::TitleWidth, 32, makerCode && makerCode[0] != 0 ? makerCode : fileName,
        Alignment::Start);

    static const Icon kIcons[ITEM_COUNT] =
    {
        { heartIconTiles, heartIconTilesLen },
        { checkOutlineIconTiles, checkOutlineIconTilesLen }
    };
    AddItem(I18n::Get(Str::FavoriteChip), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_FAVORITE]);
    AddItem(I18n::Get(Str::Complete), nullptr, MenuItemView::Layout::Menu, &kIcons[ITEM_COMPLETE]);
}

void GameActionsBottomSheetView::Update()
{
    MenuSheetView::Update();

    _titleLabel->SetPosition(sheet::TitleX, _position.y + TITLE_Y);
    _subtitleLabel->SetPosition(sheet::TitleX, _position.y + SUBTITLE_Y);

    const auto* entry = _romBrowserController->GetGameDataService()
        ->GetEntry(_fileInfo.GetFileName());
    GetItem(ITEM_FAVORITE)->SetStateText(I18n::Get(
        entry && entry->favorite ? Str::On : Str::Off));
    GetItem(ITEM_COMPLETE)->SetStateText(I18n::Get(
        entry && entry->completed ? Str::On : Str::Off));
}

void GameActionsBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        const auto back = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
        _titleLabel->SetBackgroundColor(back);
        _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
        _subtitleLabel->SetBackgroundColor(back);
        _subtitleLabel->SetForegroundColor(_materialColorScheme->onSurfaceVariant);
        BottomSheetView::Draw(graphicsContext);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

void GameActionsBottomSheetView::Activate(int index)
{
    if (index == ITEM_FAVORITE)
        _romBrowserController->ToggleFavorite(_fileInfo);
    else if (index == ITEM_COMPLETE)
        _romBrowserController->ToggleCompleted(_fileInfo);
}

void GameActionsBottomSheetView::Close()
{
    _romBrowserController->HideGameActions();
}

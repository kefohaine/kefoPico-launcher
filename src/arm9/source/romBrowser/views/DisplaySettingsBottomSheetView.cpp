#include "common.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "hGridIcon.h"
#include "vGridIcon.h"
#include "bannerListIcon.h"
#include "listIcon.h"
#include "sortNameAscendingIcon.h"
#include "sortNameDescendingIcon.h"
#include "brightness1Icon.h"
#include "brightness2Icon.h"
#include "brightness3Icon.h"
#include "brightness4Icon.h"
#include "brightness5Icon.h"
#include "recentIcon.h"
#include "releaseDateIcon.h"
#include "recentIcon.h"
#include "releaseDateIcon.h"
#include "picturesIcon.h"
#include "musicIcon.h"
#include "moviesIcon.h"
#include "unknownIcon.h"
#include "coverflowIcon.h"
#include "themeIcon.h"
#include "../IRomBrowserController.h"
#include "gui/input/InputProvider.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "i18n/I18n.h"
#include "DisplaySettingsBottomSheetView.h"

#define TITLE_LABEL_X       sheet::TitleX
#define TITLE_LABEL_Y       sheet::Padding

// Each section is one menu row: the label sits centred in the row and the
// next section starts one row plus the standard spacing below. Row positions
// are runtime values because the brightness row disappears on consoles
// without backlight levels, and the rows below it then move up.
#define LABEL_DY            8
#define LAYOUT_LABEL_X      sheet::TitleX
#define SORTING_LABEL_X     sheet::TitleX
#define BRIGHTNESS_LABEL_X  sheet::TitleX

#define FILTERS_LABEL_X     20
#define FILTERS_LABEL_Y     112

static RomBrowserLayout sRomBrowserDisplayModes[4] =
{
    [0] = RomBrowserLayout::HorizontalIconGrid,
    [1] = RomBrowserLayout::VerticalIconGrid,
    [2] = RomBrowserLayout::BannerList,
    [3] = RomBrowserLayout::CoverFlow
};

static RomBrowserSortMode sRomBrowserSortModes[4] =
{
    [0] = RomBrowserSortMode::NameAscending,
    [1] = RomBrowserSortMode::NameDescending,
    [2] = RomBrowserSortMode::RecentlyPlayed,
    [3] = RomBrowserSortMode::ReleaseDate
};

DisplaySettingsBottomSheetView::DisplaySettingsBottomSheetView(
    DisplaySettingsViewModel* viewModel, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : _viewModel(viewModel)
    , _backlightLevelCount(viewModel->GetBacklightLevelCount())
    , _titleLabel(Label2DView::CreateShared(sheet::TitleWidth, sheet::TitleHeight, 25,
        fontRepository->GetFont(FontType::Medium11)))
    , _layoutLabel(Label2DView::CreateShared(64, 16, 25, fontRepository->GetFont(FontType::Regular10)))
    , _sortingLabel(Label2DView::CreateShared(64, 16, 25, fontRepository->GetFont(FontType::Regular10)))
    , _brightnessLabel(Label2DView::CreateShared(64, 16, 25, fontRepository->GetFont(FontType::Regular10)))
    , _materialColorScheme(materialColorScheme)
{
    int rowY = sheet::Below(TITLE_LABEL_Y, sheet::TitleHeight);
    if (_backlightLevelCount > 0)
    {
        _brightnessRowY = rowY;
        rowY = sheet::Below(rowY, sheet::MenuRowHeight);
    }
    _layoutRowY = rowY;
    _sortingRowY = sheet::Below(rowY, sheet::MenuRowHeight);

    _titleLabel->SetText(I18n::Get(Str::Display));
    AddChildTail(_titleLabel.GetPointer());

    _layoutLabel->SetText(I18n::Get(Str::Layout));
    AddChildTail(_layoutLabel.GetPointer());
    _sortingLabel->SetText(I18n::Get(Str::Sorting));
    AddChildTail(_sortingLabel.GetPointer());
    // On a console without levels the brightness row is left out rather than
    // offering buttons that do nothing. The label and all five buttons are
    // still made, so the vram and layout code need no special case; the extra
    // ones are just never added and MoveFocus never moves down to them.
    _brightnessLabel->SetText(I18n::Get(Str::Light));
    if (_backlightLevelCount > 0)
        AddChildTail(_brightnessLabel.GetPointer());

    for (auto& layoutOption : _layoutOptions)
    {
        layoutOption = CreateLayoutOptionIconButton();
        AddChildTail(layoutOption.GetPointer());
    }

    for (auto& sortOption : _sortOptions)
    {
        sortOption = CreateSortOptionIconButton();
        AddChildTail(sortOption.GetPointer());
    }

    for (u32 i = 0; i < _brightnessOptions.size(); i++)
    {
        _brightnessOptions[i] = CreateBrightnessOptionIconButton();
        if (i < (u32)_backlightLevelCount)
            AddChildTail(_brightnessOptions[i].GetPointer());
    }
}

SharedPtr<IconButton2DView> DisplaySettingsBottomSheetView::CreateLayoutOptionIconButton()
{
    auto layoutOption = IconButton2DView::CreateShared(
        IconButtonView::Type::Tonal,
        IconButtonView::State::ToggleUnselected,
        md::sys::color::surfaceContainerLow,
        _materialColorScheme
    );
    layoutOption->SetAction([] (IconButtonView* sender, void* arg)
    {
        auto self = reinterpret_cast<DisplaySettingsBottomSheetView*>(arg);
        for (u32 i = 0; i < self->_layoutOptions.size(); i++)
        {
            if (self->_layoutOptions[i].GetPointer() == sender)
            {
                self->_viewModel->SetRomBrowserDisplayMode(sRomBrowserDisplayModes[i]);
                break;
            }
        }
    }, this);
    return layoutOption;
}

SharedPtr<IconButton2DView> DisplaySettingsBottomSheetView::CreateSortOptionIconButton()
{
    auto sortOption = IconButton2DView::CreateShared(
        IconButtonView::Type::Tonal,
        IconButtonView::State::ToggleUnselected,
        md::sys::color::surfaceContainerLow,
        _materialColorScheme
    );
    sortOption->SetAction([] (IconButtonView* sender, void* arg)
    {
        auto self = reinterpret_cast<DisplaySettingsBottomSheetView*>(arg);
        for (u32 i = 0; i < self->_sortOptions.size(); i++)
        {
            if (self->_sortOptions[i].GetPointer() == sender)
            {
                self->_viewModel->SetRomBrowserSortMode(sRomBrowserSortModes[i]);
                break;
            }
        }
    }, this);
    return sortOption;
}

SharedPtr<IconButton2DView> DisplaySettingsBottomSheetView::CreateBrightnessOptionIconButton()
{
    auto brightnessOption = IconButton2DView::CreateShared(
        IconButtonView::Type::Tonal,
        IconButtonView::State::ToggleUnselected,
        md::sys::color::surfaceContainerLow,
        _materialColorScheme
    );
    brightnessOption->SetAction([] (IconButtonView* sender, void* arg)
    {
        auto self = reinterpret_cast<DisplaySettingsBottomSheetView*>(arg);
        for (u32 i = 0; i < self->_brightnessOptions.size(); i++)
        {
            if (self->_brightnessOptions[i].GetPointer() == sender)
            {
                self->_viewModel->SetBacklightLevel(i);
                break;
            }
        }
    }, this);
    return brightnessOption;
}

void DisplaySettingsBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (objVramManager)
    {
        // layout options
        _layoutOptions[0]->SetIconVramOffset(LoadIcon(*objVramManager, hGridIconTiles, hGridIconTilesLen));
        _layoutOptions[1]->SetIconVramOffset(LoadIcon(*objVramManager, vGridIconTiles, vGridIconTilesLen));
        _layoutOptions[2]->SetIconVramOffset(LoadIcon(*objVramManager, bannerListIconTiles, bannerListIconTilesLen));
        _layoutOptions[3]->SetIconVramOffset(LoadIcon(*objVramManager, coverflowIconTiles, coverflowIconTilesLen));

        // sort options
        _sortOptions[0]->SetIconVramOffset(LoadIcon(*objVramManager, sortNameAscendingIconTiles, sortNameAscendingIconTilesLen));
        _sortOptions[1]->SetIconVramOffset(LoadIcon(*objVramManager, sortNameDescendingIconTiles, sortNameDescendingIconTilesLen));
        _sortOptions[2]->SetIconVramOffset(LoadIcon(*objVramManager, recentIconTiles, recentIconTilesLen));
        _sortOptions[3]->SetIconVramOffset(LoadIcon(*objVramManager, releaseDateIconTiles, releaseDateIconTilesLen));

        // brightness options (DS Lite and DSi backlight levels)
        _brightnessOptions[0]->SetIconVramOffset(LoadIcon(*objVramManager, brightness1IconTiles, brightness1IconTilesLen));
        _brightnessOptions[1]->SetIconVramOffset(LoadIcon(*objVramManager, brightness2IconTiles, brightness2IconTilesLen));
        _brightnessOptions[2]->SetIconVramOffset(LoadIcon(*objVramManager, brightness3IconTiles, brightness3IconTilesLen));
        _brightnessOptions[3]->SetIconVramOffset(LoadIcon(*objVramManager, brightness4IconTiles, brightness4IconTilesLen));
        _brightnessOptions[4]->SetIconVramOffset(LoadIcon(*objVramManager, brightness5IconTiles, brightness5IconTilesLen));
    }
}

void DisplaySettingsBottomSheetView::UpdateLabels()
{
    _titleLabel->SetPosition(TITLE_LABEL_X, _position.y + TITLE_LABEL_Y);
    _brightnessLabel->SetPosition(BRIGHTNESS_LABEL_X, _position.y + _brightnessRowY + LABEL_DY);
    _layoutLabel->SetPosition(LAYOUT_LABEL_X, _position.y + _layoutRowY + LABEL_DY);
    _sortingLabel->SetPosition(SORTING_LABEL_X, _position.y + _sortingRowY + LABEL_DY);
}

void DisplaySettingsBottomSheetView::Update()
{
    BottomSheetView::Update();
    UpdateLabels();
    // Option rows are right-anchored: the last button ends at the row's right
    // edge, so a shorter row (three sorts, four levels) still touches it.
    const int rightEdge = sheet::Border + sheet::ContentWidth - sheet::Spacing;
    auto selectedDisplayMode = _viewModel->GetRomBrowserDisplayMode();
    int x = rightEdge - (int)_layoutOptions.size() * 32;
    u32 idx = 0;
    for (auto& layoutOption : _layoutOptions)
    {
        layoutOption->SetPosition(x, _position.y + _layoutRowY);
        layoutOption->SetState(sRomBrowserDisplayModes[idx] == selectedDisplayMode
            ? IconButtonView::State::ToggleSelected
            : IconButtonView::State::ToggleUnselected);
        x += 32;
        idx++;
    }
    auto selectedSortMode = _viewModel->GetRomBrowserSortMode();
    x = rightEdge - (int)_sortOptions.size() * 32;
    idx = 0;
    for (auto& sortOption : _sortOptions)
    {
        sortOption->SetPosition(x, _position.y + _sortingRowY);
        sortOption->SetState(sRomBrowserSortModes[idx] == selectedSortMode
            ? IconButtonView::State::ToggleSelected
            : IconButtonView::State::ToggleUnselected);
        x += 32;
        idx++;
    }
    // no option lights up while the level is -1 (firmware level untouched)
    int backlightLevel = _viewModel->GetBacklightLevel();
    x = rightEdge - _backlightLevelCount * 32;
    for (int i = 0; i < _backlightLevelCount; i++)
    {
        auto& brightnessOption = _brightnessOptions[i];
        brightnessOption->SetPosition(x, _position.y + _brightnessRowY);
        brightnessOption->SetState(i == backlightLevel
            ? IconButtonView::State::ToggleSelected
            : IconButtonView::State::ToggleUnselected);
        x += 32;
    }
}

void DisplaySettingsBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        _titleLabel->SetBackgroundColor(_materialColorScheme->GetColor(md::sys::color::surfaceContainerLow));
        _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
        _layoutLabel->SetBackgroundColor(_materialColorScheme->GetColor(md::sys::color::surfaceContainerLow));
        _layoutLabel->SetForegroundColor(_materialColorScheme->onSurfaceVariant);
        _sortingLabel->SetBackgroundColor(_materialColorScheme->GetColor(md::sys::color::surfaceContainerLow));
        _sortingLabel->SetForegroundColor(_materialColorScheme->onSurfaceVariant);
        _brightnessLabel->SetBackgroundColor(_materialColorScheme->GetColor(md::sys::color::surfaceContainerLow));
        _brightnessLabel->SetForegroundColor(_materialColorScheme->onSurfaceVariant);
        BottomSheetView::Draw(graphicsContext);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool DisplaySettingsBottomSheetView::HandleInput(
    const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        _viewModel->CloseDisplay();
        return true;
    }
    return false;
}

namespace
{
    /// @brief The button in the target row closest to the source button's x,
    ///        so up/down follows the right-anchored columns.
    int NearestButton(int sourceX, int targetStart, int targetCount)
    {
        if (targetCount <= 0)
            return -1;
        int index = (sourceX - targetStart + 16) / 32;
        if (index < 0)
            index = 0;
        if (index >= targetCount)
            index = targetCount - 1;
        return index;
    }
}

SharedPtr<View> DisplaySettingsBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    const int rightEdge = sheet::Border + sheet::ContentWidth - sheet::Spacing;
    const int layoutStart = rightEdge - (int)_layoutOptions.size() * 32;
    const int sortStart = rightEdge - (int)_sortOptions.size() * 32;
    const int brightnessStart = rightEdge - _backlightLevelCount * 32;
    int idx = 0;
    for (auto& layoutOption : _layoutOptions)
    {
        if (currentFocus.GetPointer() == layoutOption.GetPointer())
        {
            if (direction == FocusMoveDirection::Left)
            {
                if (--idx < 0)
                    idx += _layoutOptions.size();
                return _layoutOptions[idx];
            }
            else if (direction == FocusMoveDirection::Right)
            {
                if (++idx >= (int)_layoutOptions.size())
                    idx = 0;
                return _layoutOptions[idx];
            }
            else if (direction == FocusMoveDirection::Up)
            {
                // Brightness is the first row when the console has levels.
                if (_backlightLevelCount == 0)
                    return nullptr;
                int target = NearestButton(layoutStart + idx * 32,
                    brightnessStart, _backlightLevelCount);
                return _brightnessOptions[target];
            }
            else //if (direction == FocusMoveDirection::Down)
            {
                int target = NearestButton(layoutStart + idx * 32,
                    sortStart, (int)_sortOptions.size());
                return _sortOptions[target];
            }
        }
        idx++;
    }
    idx = 0;
    for (auto& sortOption : _sortOptions)
    {
        if (currentFocus.GetPointer() == sortOption.GetPointer())
        {
            if (direction == FocusMoveDirection::Left)
            {
                if (--idx < 0)
                    idx += _sortOptions.size();
                return _sortOptions[idx];
            }
            else if (direction == FocusMoveDirection::Right)
            {
                if (++idx >= (int)_sortOptions.size())
                    idx = 0;
                return _sortOptions[idx];
            }
            else if (direction == FocusMoveDirection::Up)
            {
                int target = NearestButton(sortStart + idx * 32,
                    layoutStart, (int)_layoutOptions.size());
                return _layoutOptions[target];
            }
            else //if (direction == FocusMoveDirection::Down)
            {
                // Sorting is the last row.
                return nullptr;
            }
        }
        idx++;
    }
    for (int i = 0; i < _backlightLevelCount; i++)
    {
        if (currentFocus.GetPointer() == _brightnessOptions[i].GetPointer())
        {
            if (direction == FocusMoveDirection::Left)
            {
                if (--i < 0)
                    i += _backlightLevelCount;
                return _brightnessOptions[i];
            }
            else if (direction == FocusMoveDirection::Right)
            {
                if (++i >= _backlightLevelCount)
                    i = 0;
                return _brightnessOptions[i];
            }
            else if (direction == FocusMoveDirection::Up)
            {
                return nullptr;
            }
            else //if (direction == FocusMoveDirection::Down)
            {
                int target = NearestButton(brightnessStart + i * 32,
                    layoutStart, (int)_layoutOptions.size());
                return _layoutOptions[target];
            }
        }
    }
    return nullptr;
}

void DisplaySettingsBottomSheetView::SetGraphics(
    const IconButton2DView::VramToken& iconButtonVramToken)
{
    for (auto& layoutOption : _layoutOptions)
    {
        layoutOption->SetGraphics(iconButtonVramToken);
    }
    for (auto& sortOption : _sortOptions)
    {
        sortOption->SetGraphics(iconButtonVramToken);
    }
    for (auto& brightnessOption : _brightnessOptions)
    {
        brightnessOption->SetGraphics(iconButtonVramToken);
    }
}

void DisplaySettingsBottomSheetView::Focus(FocusManager& focusManager)
{
    // open on the layout in use, the option Update marks as selected
    u32 idx = _layoutOptions.size() - 1;
    while (idx > 0 && sRomBrowserDisplayModes[idx] != _viewModel->GetRomBrowserDisplayMode())
        idx--;
    focusManager.Focus(_layoutOptions[idx]);
}

void DisplaySettingsBottomSheetView::Close()
{
    _viewModel->CloseDisplay();
}

u32 DisplaySettingsBottomSheetView::LoadIcon(IVramManager& vramManager,
    const unsigned int* tiles, u32 tilesLength) const
{
    u32 vramOffset = vramManager.Alloc(tilesLength);
    dma_ntrCopy32(3, tiles, vramManager.GetVramAddress(vramOffset), tilesLength);
    return vramOffset;
}
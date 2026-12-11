#include "common.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "flagUk.h"
#include "flagFrance.h"
#include "flagGermany.h"
#include "flagItaly.h"
#include "flagSpain.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "romBrowser/views/SheetUtils.h"
#include "services/gamedata/IGameDataService.h"
#include "romBrowser/FileInfo.h"
#include "i18n/I18n.h"
#include "AdvancedBottomSheetView.h"

AdvancedBottomSheetView::AdvancedBottomSheetView(
    IRomBrowserController* romBrowserController,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Advanced), materialColorScheme, fontRepository,
        DefaultGeometry())
    , _romBrowserController(romBrowserController)
{
    AddItem(I18n::Get(Str::Language), "", MenuItemView::Layout::MenuIconRightWide, nullptr);
    AddItem(I18n::Get(Str::CustomCheats), "", MenuItemView::Layout::MenuIconRightWide, nullptr);
    GetItem(ITEM_CUSTOM_CHEATS)->SetPlaysNavigationCue(true);

    const auto* entry = _romBrowserController->GetGameDataService()->GetEntry(
        _romBrowserController->GetTriggerFileInfo().GetFileName());
    const char* setting = entry ? entry->customLanguage.GetString() : "";
    _languageIndex = 0;
    if (setting && setting[0] != 0 && strcasecmp(setting, "system") != 0)
    {
        for (u32 i = 0; i < (u32)Language::Count; i++)
        {
            if (!strcasecmp(setting, I18n::LanguageSetting((Language)i)))
            {
                _languageIndex = (int)i + 1;
                break;
            }
        }
    }
}

void AdvancedBottomSheetView::InitVram(const VramContext& vramContext)
{
    MenuSheetView::InitVram(vramContext);
    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    _flagVram[0] = sheet::LoadSprite(*objVramManager, flagUkTiles, flagUkTilesLen);
    _flagVram[1] = sheet::LoadSprite(*objVramManager, flagFranceTiles, flagFranceTilesLen);
    _flagVram[2] = sheet::LoadSprite(*objVramManager, flagGermanyTiles, flagGermanyTilesLen);
    _flagVram[3] = sheet::LoadSprite(*objVramManager, flagItalyTiles, flagItalyTilesLen);
    _flagVram[4] = sheet::LoadSprite(*objVramManager, flagSpainTiles, flagSpainTilesLen);
}

void AdvancedBottomSheetView::Update()
{
    MenuSheetView::Update();

    static const u16* const kFlagPalettes[5] =
    {
        flagUkPal, flagFrancePal, flagGermanyPal, flagItalyPal, flagSpainPal
    };
    int flagIndex = _languageIndex == 0
        ? (int)I18n::DetectSystemLanguage() : _languageIndex - 1;
    if (flagIndex < 0 || flagIndex >= (int)Language::Count)
        flagIndex = 0;
    auto languageItem = GetItem(ITEM_LANGUAGE);
    languageItem->SetIconVramOffset(_flagVram[flagIndex]);
    languageItem->SetIconPalette(kFlagPalettes[flagIndex]);
    languageItem->SetStateText(_languageIndex == 0 ? I18n::Get(Str::System) : "");

    const auto* entry = _romBrowserController->GetGameDataService()->GetEntry(
        _romBrowserController->GetTriggerFileInfo().GetFileName());
    const char* path = entry ? entry->customCheat.GetString() : "";
    const char* name = strrchr(path, '/');
    name = name ? name + 1 : path;
    GetItem(ITEM_CUSTOM_CHEATS)->SetStateText(name[0] ? name : I18n::Get(Str::Global));
}

void AdvancedBottomSheetView::Activate(int index)
{
    if (index == ITEM_LANGUAGE)
    {
        _languageIndex = (_languageIndex + 1) % (1 + (int)Language::Count);
        _languageChanged = true;
        PlayUiSound(UiSound::Action);
    }
    else if (index == ITEM_CUSTOM_CHEATS)
    {
        SaveLanguage();
        _romBrowserController->ShowCustomCheatPicker(
            _romBrowserController->GetTriggerFileInfo());
    }
}

void AdvancedBottomSheetView::SaveLanguage()
{
    if (!_languageChanged)
        return;
    _languageChanged = false;
    const char* setting = _languageIndex == 0
        ? "system" : I18n::LanguageSetting((Language)(_languageIndex - 1));
    if (_romBrowserController->GetGameDataService()->SetCustomLanguage(
        _romBrowserController->GetTriggerFileInfo().GetFileName(), setting))
    {
        _romBrowserController->GetGameDataService()->SaveAsync(
            _romBrowserController->GetIoTaskQueue());
    }
}

void AdvancedBottomSheetView::Close()
{
    SaveLanguage();
    _romBrowserController->HideAdvanced();
}

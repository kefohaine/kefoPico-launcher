#include "common.h"
#include "gui/input/InputProvider.h"
#include "services/settings/IAppSettingsService.h"
#include "romBrowser/IRomBrowserController.h"
#include "audio/UiSoundService.h"
#include "musicIcon.h"
#include "i18n/I18n.h"
#include "SoundBottomSheetView.h"

SoundBottomSheetView::SoundBottomSheetView(IRomBrowserController* romBrowserController,
    IAppSettingsService* settings, TaskQueueBase* ioTaskQueue, UiSoundService* uiSounds,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : MenuSheetView(I18n::Get(Str::Sound), materialColorScheme, fontRepository, DefaultGeometry())
    , _romBrowserController(romBrowserController)
    , _settings(settings)
    , _ioTaskQueue(ioTaskQueue)
    , _uiSounds(uiSounds)
    , _profile(uiSounds->GetProfile())
{
    static const Icon kIcon = { musicIconTiles, musicIconTilesLen };
    AddItem(I18n::Get(Str::Interactions), "", MenuItemView::Layout::Menu, &kIcon);
}

void SoundBottomSheetView::Update()
{
    MenuSheetView::Update();
    GetItem(ITEM_SOUND)->SetStateText(SoundProfileName(_profile));
}

void SoundBottomSheetView::Activate(int index)
{
    if (index != ITEM_SOUND)
        return;
    SoundProfile next = (SoundProfile)(((u32)_profile + 1) % (u32)SoundProfile::Count);
    if (next == SoundProfile::Off)
    {
        // Same click for every press; it has to be heard before the style goes.
        PlayUiSound(UiSound::Action);
        _profile = next;
        _uiSounds->SetProfile(next);
    }
    else
    {
        _profile = next;
        _uiSounds->SetProfile(next);
        PlayUiSound(UiSound::Action);
    }
    _changed = true;
}

void SoundBottomSheetView::Close()
{
    if (_changed)
    {
        _settings->GetAppSettings().uiSounds = SoundProfileSetting(_profile);
        IAppSettingsService* settings = _settings;
        _ioTaskQueue->Enqueue([settings] (const vu8& cancelRequested)
        {
            settings->Save();
            return TaskResult<void>::Completed();
        });
        _changed = false;
    }
    _romBrowserController->HideSound();
}

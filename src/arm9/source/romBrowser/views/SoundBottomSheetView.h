#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "services/settings/SoundProfile.h"

class IRomBrowserController;
class IAppSettingsService;
class TaskQueueBase;
class UiSoundService;
class MaterialColorScheme;
class IFontRepository;

/// @brief Sound settings: the console whose menu cues the launcher imitates.
class SoundBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SoundBottomSheetView)

public:
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_SOUND = 0,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;
    IAppSettingsService* _settings;
    TaskQueueBase* _ioTaskQueue;
    UiSoundService* _uiSounds;
    SoundProfile _profile;
    bool _changed = false;

    SoundBottomSheetView(IRomBrowserController* romBrowserController,
        IAppSettingsService* settings, TaskQueueBase* ioTaskQueue, UiSoundService* uiSounds,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
};

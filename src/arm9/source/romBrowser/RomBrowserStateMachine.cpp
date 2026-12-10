#include "common.h"
#include "StateMachineTriggerChecker.h"
#include "RomBrowserStateMachine.h"

void RomBrowserStateMachine::Fire(RomBrowserStateTrigger trigger)
{
    LOG_DEBUG("Fire %d\n", trigger);
    _newTrigger = trigger;
}

bool RomBrowserStateMachine::FireDirect(RomBrowserStateTrigger trigger)
{
    LOG_DEBUG("FireDirect %d\n", trigger);
    RomBrowserState newState;
    if (StateMachineTriggerChecker(_curState, trigger)
        .In(RomBrowserState::Start)
            .Trigger(RomBrowserStateTrigger::Navigate).GoesTo(RomBrowserState::LoadingFolder)
        .In(RomBrowserState::Browser)
            .Trigger(RomBrowserStateTrigger::ChangeDisplayMode).GoesTo(RomBrowserState::Browser)
            .Trigger(RomBrowserStateTrigger::Navigate).GoesTo(RomBrowserState::LoadingFolder)
            .Trigger(RomBrowserStateTrigger::ShowGameInfo).GoesTo(RomBrowserState::GameInfo)
            .Trigger(RomBrowserStateTrigger::Launch).GoesTo(RomBrowserState::Launching)
            .Trigger(RomBrowserStateTrigger::ShowDisplaySettings).GoesTo(RomBrowserState::DisplaySettings)
            .Trigger(RomBrowserStateTrigger::ShowLibrary).GoesTo(RomBrowserState::Library)
            .Trigger(RomBrowserStateTrigger::ShowScreenshots).GoesTo(RomBrowserState::Screenshots)
            .Trigger(RomBrowserStateTrigger::ShowFilters).GoesTo(RomBrowserState::Filters)
            .Trigger(RomBrowserStateTrigger::ShowAbout).GoesTo(RomBrowserState::About)
            .Trigger(RomBrowserStateTrigger::ShowSavePicker).GoesTo(RomBrowserState::SavePicker)
            .Trigger(RomBrowserStateTrigger::ShowRomManager).GoesTo(RomBrowserState::RomManager)
        .In(RomBrowserState::SavePicker)
            .Trigger(RomBrowserStateTrigger::HideSavePicker).GoesTo(RomBrowserState::Browser)
            .Trigger(RomBrowserStateTrigger::Launch).GoesTo(RomBrowserState::Launching)
        .In(RomBrowserState::RomManager)
            .Trigger(RomBrowserStateTrigger::HideRomManager).GoesTo(RomBrowserState::Browser)
            .Trigger(RomBrowserStateTrigger::ShowSaves).GoesTo(RomBrowserState::Saves)
        // A filter toggle applies straight away: the browser behind the sheet
        // is rebuilt and the sheet stays up, so the next toggle lands on it.
        .In(RomBrowserState::Filters)
            .Trigger(RomBrowserStateTrigger::HideFilters).GoesTo(RomBrowserState::Browser)
            .Trigger(RomBrowserStateTrigger::Launch).GoesTo(RomBrowserState::Launching)
            .Trigger(RomBrowserStateTrigger::ChangeDisplayMode).GoesTo(RomBrowserState::Filters)
        .In(RomBrowserState::About)
            .Trigger(RomBrowserStateTrigger::HideAbout).GoesTo(RomBrowserState::Browser)
            .Trigger(RomBrowserStateTrigger::ShowDisplaySettings).GoesTo(RomBrowserState::DisplaySettings)
            .Trigger(RomBrowserStateTrigger::ShowKeybinds).GoesTo(RomBrowserState::Keybinds)
        .In(RomBrowserState::Keybinds)
            .Trigger(RomBrowserStateTrigger::HideKeybinds).GoesTo(RomBrowserState::Browser)
        .In(RomBrowserState::Library)
            .Trigger(RomBrowserStateTrigger::HideLibrary).GoesTo(RomBrowserState::Browser)
            .Trigger(RomBrowserStateTrigger::Navigate).GoesTo(RomBrowserState::LoadingFolder)
            .Trigger(RomBrowserStateTrigger::ShowSaves).GoesTo(RomBrowserState::Saves)
            .Trigger(RomBrowserStateTrigger::ShowScreenshots).GoesTo(RomBrowserState::Screenshots)
            .Trigger(RomBrowserStateTrigger::ShowGameInfo).GoesTo(RomBrowserState::GameInfo)
        .In(RomBrowserState::Saves)
            .Trigger(RomBrowserStateTrigger::HideSaves).GoesTo(RomBrowserState::Browser)
        .In(RomBrowserState::GameInfo)
            .Trigger(RomBrowserStateTrigger::HideGameInfo).GoesTo(RomBrowserState::Browser)
        .In(RomBrowserState::LoadingFolder)
            .Trigger(RomBrowserStateTrigger::FolderLoadDone).GoesTo(RomBrowserState::Browser)
        .In(RomBrowserState::DisplaySettings)
            .Trigger(RomBrowserStateTrigger::ChangeDisplayMode).GoesTo(RomBrowserState::DisplaySettings)
            .Trigger(RomBrowserStateTrigger::HideDisplaySettings).GoesTo(RomBrowserState::Browser)
            .Trigger(RomBrowserStateTrigger::ShowDisplay).GoesTo(RomBrowserState::Display)
            .Trigger(RomBrowserStateTrigger::ShowAppearance).GoesTo(RomBrowserState::Appearance)
            .Trigger(RomBrowserStateTrigger::ShowLanguage).GoesTo(RomBrowserState::Language)
            .Trigger(RomBrowserStateTrigger::ShowGameInfo).GoesTo(RomBrowserState::GameInfo)
            .Trigger(RomBrowserStateTrigger::ShowCheats).GoesTo(RomBrowserState::GameInfo)
        .In(RomBrowserState::Language)
            .Trigger(RomBrowserStateTrigger::HideLanguage).GoesTo(RomBrowserState::Browser)
        .In(RomBrowserState::Display)
            .Trigger(RomBrowserStateTrigger::ChangeDisplayMode).GoesTo(RomBrowserState::Display)
            .Trigger(RomBrowserStateTrigger::HideDisplay).GoesTo(RomBrowserState::Browser)
        // A launch that can't go as asked (a DSi-only game on a DS, or a save the
        // loader can't be pointed at) comes straight back, before anything about it
        // was recorded.
        .In(RomBrowserState::Launching)
            .Trigger(RomBrowserStateTrigger::LaunchRefused).GoesTo(RomBrowserState::Browser)
        .Check(newState))
    {
        _prevState = _curState;
        _curState = newState;
        _lastTrigger = trigger;
        return true;
    }
    return false;
}

void RomBrowserStateMachine::Update()
{
    _stateChanged = false;

    if (_newTrigger == RomBrowserStateTrigger::None)
        return;

    if (!FireDirect(_newTrigger))
    {
        LOG_ERROR("Trigger %d invalid in state %d\n", _newTrigger, _curState);
    }
    else
    {
        _stateChanged = true;
    }

    _newTrigger = RomBrowserStateTrigger::None;
}
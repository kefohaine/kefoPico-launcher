#pragma once
#include "common.h"
#include "soundIpcCommand.h"
#include "services/settings/SoundProfile.h"

enum class UiSound : u8
{
    Action = 0,     ///< An option, cycle, toggle, movement or folder change.
    Cancel,         ///< A sheet closed or the browser went up a folder.
    Launch,         ///< A game is actually starting.
    Count
};

/// @brief Short generated menu cues. Plays on spare sound channels 2 and 3,
///        so it mixes with the streaming background music on 0 and 1.
class alignas(32) UiSoundService
{
public:
    void SetProfile(SoundProfile profile);
    SoundProfile GetProfile() const { return _profile; }
    void Play(UiSound sound);
    u32 GetPlayCount() const { return _playCount; }

private:
    static constexpr u32 SAMPLE_RATE = 16384;
    static constexpr u32 MAX_SAMPLES = 8192;
    static constexpr u32 SOUND_COUNT = (u32)UiSound::Count;

    struct ChannelCommand
    {
        snd_ipc_cmd_setup_channel_t left;
        snd_ipc_cmd_setup_channel_t right;
    };

    struct alignas(32) CommandList
    {
        u32 cmdCount;
        ChannelCommand channels;
        u32 startChannels;
    };

    SoundProfile _profile = SoundProfile::Off;
    u32 _playCount = 0;
    s16 _samples[SOUND_COUNT][MAX_SAMPLES] alignas(32) = {};
    CommandList _commands[SOUND_COUNT] alignas(32) = {};

    void Build();
    u32 Generate(UiSound sound, u32 baseFrequency, bool square, u32 dutyPercent);
};

/// @brief The active service, or null while no App is running.
extern UiSoundService* gUiSoundService;

/// @brief Plays \p sound when the active service has a style selected.
void PlayUiSound(UiSound sound);

/// @brief The shared cue rule for on/off controls: on speaks, off stays quiet.
inline void PlayToggleCue(bool on)
{
    if (on)
        PlayUiSound(UiSound::Action);
}

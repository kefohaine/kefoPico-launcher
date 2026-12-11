#include "common.h"
#include <string.h>
#include <nds/arm9/cache.h>
#include <libtwl/ipc/ipcFifoSystem.h>
#include <../../libtwl7/include/libtwl/sound/soundChannel.h>
#include "ipcChannels.h"
#include "UiSoundService.h"

UiSoundService* gUiSoundService = nullptr;

void PlayUiSound(UiSound sound)
{
    if (gUiSoundService)
        gUiSoundService->Play(sound);
}

// 64-step signed sine, scaled to +-32767.
static const s16 sSine[64] =
{
    0, 3212, 6393, 9512, 12539, 15446, 18204, 20787,
    23170, 25329, 27245, 28898, 30273, 31356, 32137, 32609,
    32767, 32609, 32137, 31356, 30273, 28898, 27245, 25329,
    23170, 20787, 18204, 15446, 12539, 9512, 6393, 3212,
    0, -3212, -6393, -9512, -12539, -15446, -18204, -20787,
    -23170, -25329, -27245, -28898, -30273, -31356, -32137, -32609,
    -32767, -32609, -32137, -31356, -30273, -28898, -27245, -25329,
    -23170, -20787, -18204, -15446, -12539, -9512, -6393, -3212
};

void UiSoundService::SetProfile(SoundProfile profile)
{
    if (profile == _profile)
        return;
    _profile = profile;
    if (_profile != SoundProfile::Off)
        Build();
}

void UiSoundService::Play(UiSound sound)
{
    if (_profile == SoundProfile::Off || (u32)sound >= SOUND_COUNT)
        return;
    _playCount++;
    ipc_sendFifoMessage(IPC_CHANNEL_SOUND, (u32)&_commands[(u32)sound]);
}

// A smooth, click-free ramp from 0 to 1 (Q16), shaped like a raised cosine.
static u32 SmoothStepQ16(u32 pos, u32 length)
{
    if (length == 0 || pos >= length)
        return 65536;
    u32 t = (u32)(((u64)pos << 16) / length);
    u32 curved = (u32)(((u64)t * t * (3u * 65536u - 2u * t)) >> 32);
    return curved;
}

u32 UiSoundService::Generate(UiSound sound, u32 baseFrequency, bool square, u32 dutyPercent)
{
    s16* out = _samples[(u32)sound];
    u32 duration;
    s32 amplitude;
    u32 releaseStart;

    switch (sound)
    {
        case UiSound::Action:
            // A short, soft note that leans upward: a confirmation, not a beep.
            duration = 1200; // ~73 ms
            amplitude = 9500;
            releaseStart = duration * 2 / 5;
            break;
        case UiSound::Cancel:
            // The same voice stepping down, so cancel reads as an inverse.
            duration = 1000; // ~61 ms
            amplitude = 7500;
            releaseStart = duration * 3 / 10;
            break;
        case UiSound::Launch:
        default:
            // A warm four-note arpeggio that resolves on the octave.
            duration = 7600; // ~464 ms
            amplitude = 12000;
            releaseStart = duration * 7 / 10;
            break;
    }

    u32 attack = SAMPLE_RATE / 500; // 2 ms
    if (attack < 1)
        attack = 1;

    // Phase is tracked and accumulated instead of recomputed from the sample
    // index, so a pitch bend or a new arpeggio note never jumps the waveform
    // and clicks. The frequency itself is smoothed for the same reason.
    u32 phase = 0;
    s32 frequency = (s32)(sound == UiSound::Cancel ? baseFrequency * 3 / 4
        : sound == UiSound::Launch ? baseFrequency * 2 / 3
        : baseFrequency);

    for (u32 i = 0; i < duration; i++)
    {
        s32 target;
        if (sound == UiSound::Action)
        {
            // A whole tone up, eased over the whole cue.
            target = (s32)baseFrequency +
                (s32)(((u64)(baseFrequency / 8) * SmoothStepQ16(i, duration)) >> 16);
        }
        else if (sound == UiSound::Cancel)
        {
            // Down a fourth, easing out toward a softer pitch.
            target = (s32)(baseFrequency * 3 / 4) -
                (s32)(((u64)(baseFrequency / 4) * SmoothStepQ16(i, duration)) >> 16);
        }
        else
        {
            // Notes at 2/3, 5/6, 1 and 4/3 of the base, the last one held.
            u32 step = i * 20 / duration;
            target = step < 4 ? (s32)(baseFrequency * 2 / 3)
                : step < 8 ? (s32)(baseFrequency * 5 / 6)
                : step < 11 ? (s32)baseFrequency
                : (s32)(baseFrequency * 4 / 3);
        }
        frequency += (target - frequency) >> 3;

        u32 increment = (u32)(((u64)(u32)frequency * 64 * 65536) / SAMPLE_RATE);
        phase += increment;

        s32 wave;
        if (square)
        {
            u32 position = (phase >> 16) & 63;
            wave = (position * 100 < 64 * dutyPercent) ? 32767 : -32767;
        }
        else
        {
            // Linear interpolation between the 64 sine steps keeps the high
            // notes smooth instead of stepping from one table entry to the next.
            u32 position = (phase >> 16) & 63;
            u32 frac = phase & 0xFFFF;
            s32 s0 = sSine[position];
            s32 s1 = sSine[(position + 1) & 63];
            wave = s0 + (s32)(((s64)(s1 - s0) * frac) >> 16);
        }

        u32 attackQ16 = SmoothStepQ16(i, attack);
        u32 releaseQ16 = i >= releaseStart
            ? SmoothStepQ16(duration - 1 - i, duration - releaseStart)
            : 65536;
        u32 envelope = (u32)(((u64)attackQ16 * releaseQ16) >> 16);

        s32 gain = (s32)(((s64)amplitude * envelope) >> 16);
        out[i] = (s16)((s32)wave * gain / 32767);
    }

    return duration;
}

void UiSoundService::Build()
{
    // The On style is the Mellow cue: a low, soft sine.
    const u32 baseFrequency = 880;
    const bool square = false;
    const u32 dutyPercent = 50;

    for (u32 i = 0; i < SOUND_COUNT; i++)
    {
        u32 count = Generate((UiSound)i, baseFrequency, square, dutyPercent);
        u32 lengthWords = (count + 1) / 2;
        if (lengthWords < 4)
            lengthWords = 4;

        auto& channels = _commands[i].channels;
        for (u32 side = 0; side < 2; side++)
        {
            auto& cmd = side == 0 ? channels.left : channels.right;
            memset(&cmd, 0, sizeof(cmd));
            cmd.cmd = SND_IPC_CMD_SETUP_CHANNEL;
            cmd.channel = side == 0 ? 2 : 5;
            cmd.sourceAddress = _samples[i];
            cmd.timer = (u32)-(33513982 / (SAMPLE_RATE * 2));
            cmd.loopStart = 0;
            cmd.length = lengthWords;
            cmd.control = SOUNDCNT_VOLUME(100) | SOUNDCNT_MODE_ONCE |
                SOUNDCNT_FORMAT_PCM16 | SOUNDCNT_PAN(side == 0 ? 0 : 127);
        }
        _commands[i].cmdCount = 3;
        _commands[i].startChannels = (((1u << 2) | (1u << 5)) << 8) | SND_IPC_CMD_START_CHANNELS;
    }

    DC_FlushRange(_samples, sizeof(_samples));
    DC_FlushRange(_commands, sizeof(_commands));
}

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
    ipc_sendFifoMessage(IPC_CHANNEL_SOUND, (u32)&_commands[(u32)sound]);
}

u32 UiSoundService::Generate(UiSound sound, u32 baseFrequency, bool square, u32 dutyPercent)
{
    s16* out = _samples[(u32)sound];
    u32 duration;
    s32 amplitude;
    u32 frequency = baseFrequency;
    u32 frequency2 = baseFrequency;
    u32 secondHalf = 0;

    switch (sound)
    {
        case UiSound::Confirm:
            duration = 1638; // ~100 ms
            amplitude = 9000;
            frequency2 = baseFrequency + baseFrequency / 4;
            secondHalf = duration * 11 / 20;
            break;
        case UiSound::Off:
            duration = 983; // ~60 ms
            amplitude = 6500;
            frequency = baseFrequency * 3 / 5;
            frequency2 = frequency;
            break;
        case UiSound::Cancel:
            duration = 1310; // ~80 ms
            amplitude = 7500;
            frequency = baseFrequency * 3 / 4;
            frequency2 = frequency;
            break;
        case UiSound::Launch:
            duration = 3604; // ~220 ms, three rising notes
            amplitude = 10000;
            break;
    }

    u32 attack = SAMPLE_RATE / 500; // 2 ms
    if (attack < 1)
        attack = 1;

    for (u32 i = 0; i < duration; i++)
    {
        u32 freq = (secondHalf && i >= secondHalf) ? frequency2 : frequency;
        if (sound == UiSound::Cancel)
            freq = freq - freq * i / (duration * 3);
        else if (sound == UiSound::Launch)
        {
            // Three equal steps: below, at, above the base.
            u32 step = i * 3 / duration;
            freq = step == 0 ? baseFrequency * 3 / 4
                : step == 1 ? baseFrequency
                : baseFrequency * 3 / 2;
        }

        s32 wave;
        u32 phase = (i * freq) % SAMPLE_RATE;
        if (square)
            wave = (phase * 100 < SAMPLE_RATE * dutyPercent) ? 32767 : -32767;
        else
            wave = sSine[phase * 64 / SAMPLE_RATE];

        s32 envelope = (s32)(duration - i) * 256 / (s32)duration;
        if (i < attack)
            envelope = envelope * (s32)i / (s32)attack;
        out[i] = (s16)(wave * amplitude / 32767 * envelope / 256);
    }

    return duration;
}

void UiSoundService::Build()
{
    u32 baseFrequency;
    bool square;
    u32 dutyPercent;
    switch (_profile)
    {
        case SoundProfile::Retro:
            baseFrequency = 1046;
            square = true;
            dutyPercent = 50;
            break;
        case SoundProfile::Mellow:
            baseFrequency = 880;
            square = false;
            dutyPercent = 50;
            break;
        case SoundProfile::Airy:
            baseFrequency = 1318;
            square = false;
            dutyPercent = 50;
            break;
        case SoundProfile::Crisp:
        default:
            baseFrequency = 1174;
            square = true;
            dutyPercent = 25;
            break;
    }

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

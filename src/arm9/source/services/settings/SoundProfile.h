#pragma once
#include "common.h"
#include <string.h>

/// @brief Style of the generated menu cues. The names describe the sound,
///        they do not claim to be a console's own audio.
enum class SoundProfile : u8
{
    Off = 0,
    Retro,
    Mellow,
    Airy,
    Crisp,
    Count
};

inline const char* SoundProfileName(SoundProfile profile)
{
    switch (profile)
    {
        case SoundProfile::Retro: return "Retro";
        case SoundProfile::Mellow: return "Mellow";
        case SoundProfile::Airy: return "Airy";
        case SoundProfile::Crisp: return "Crisp";
        default: return "Off";
    }
}

inline const char* SoundProfileSetting(SoundProfile profile)
{
    switch (profile)
    {
        case SoundProfile::Retro: return "retro";
        case SoundProfile::Mellow: return "mellow";
        case SoundProfile::Airy: return "airy";
        case SoundProfile::Crisp: return "crisp";
        default: return "off";
    }
}

inline SoundProfile ParseSoundProfile(const char* value)
{
    if (!value)
        return SoundProfile::Off;
    if (!strcasecmp(value, "retro"))
        return SoundProfile::Retro;
    if (!strcasecmp(value, "mellow"))
        return SoundProfile::Mellow;
    if (!strcasecmp(value, "airy"))
        return SoundProfile::Airy;
    if (!strcasecmp(value, "crisp"))
        return SoundProfile::Crisp;
    // The first build named the styles after consoles; keep those saved values.
    if (!strcasecmp(value, "ds"))
        return SoundProfile::Retro;
    if (!strcasecmp(value, "dslite"))
        return SoundProfile::Mellow;
    if (!strcasecmp(value, "dsi"))
        return SoundProfile::Airy;
    if (!strcasecmp(value, "dsixl"))
        return SoundProfile::Crisp;
    return SoundProfile::Off;
}

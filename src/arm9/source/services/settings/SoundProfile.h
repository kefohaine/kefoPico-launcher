#pragma once
#include "common.h"
#include <string.h>

/// @brief Which console's menu cues the launcher imitates. The sounds are
///        generated, not sampled from the consoles.
enum class SoundProfile : u8
{
    Off = 0,
    Ds,
    DsLite,
    Dsi,
    DsiXl,
    Count
};

inline const char* SoundProfileName(SoundProfile profile)
{
    switch (profile)
    {
        case SoundProfile::Ds: return "DS";
        case SoundProfile::DsLite: return "DS Lite";
        case SoundProfile::Dsi: return "DSi";
        case SoundProfile::DsiXl: return "DSi XL";
        default: return "Off";
    }
}

inline const char* SoundProfileSetting(SoundProfile profile)
{
    switch (profile)
    {
        case SoundProfile::Ds: return "ds";
        case SoundProfile::DsLite: return "dslite";
        case SoundProfile::Dsi: return "dsi";
        case SoundProfile::DsiXl: return "dsixl";
        default: return "off";
    }
}

inline SoundProfile ParseSoundProfile(const char* value)
{
    if (!value)
        return SoundProfile::Off;
    if (!strcasecmp(value, "ds"))
        return SoundProfile::Ds;
    if (!strcasecmp(value, "dslite"))
        return SoundProfile::DsLite;
    if (!strcasecmp(value, "dsi"))
        return SoundProfile::Dsi;
    if (!strcasecmp(value, "dsixl"))
        return SoundProfile::DsiXl;
    return SoundProfile::Off;
}

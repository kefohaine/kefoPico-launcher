#pragma once
#include "common.h"
#include <string.h>

/// @brief Whether the generated menu cues are on (the Mellow style) or off.
enum class SoundProfile : u8
{
    Off = 0,
    On,
    Count
};

inline const char* SoundProfileName(SoundProfile profile)
{
    return profile == SoundProfile::On ? "On" : "Off";
}

inline const char* SoundProfileSetting(SoundProfile profile)
{
    return profile == SoundProfile::On ? "on" : "off";
}

inline SoundProfile ParseSoundProfile(const char* value)
{
    if (!value || !strcasecmp(value, "off"))
        return SoundProfile::Off;
    // "on", and every earlier style name, means interactions are enabled.
    return SoundProfile::On;
}

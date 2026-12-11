#pragma once

/// @brief Sets a backlight level through the ARM7. \p level is a 0-based index
///        in the console's range (0 = lowest). Fire-and-forget: the ARM7 applies
///        it on its main thread (the PMIC/MCU bus is shared with the touch
///        screen) and only on hardware it has identified as able to take it.
///        The level is not stored by the launcher; on a DSi the hardware keeps
///        it as the system brightness.
void backlight_setLevel(unsigned int level);

/// @brief Registers the reply handler and asks the ARM7 for the level count and
///        the level the console is on right now. Call once after the ARM7 is up.
void backlight_init();

/// @brief Number of backlight levels: 4 on a DS Lite, 5 on a DSi, 0 on an
///        original DS or a 3DS. Returns 4 until the ARM7 answers, so nothing is
///        hidden by mistake.
int backlight_getLevelCount();

/// @brief The level the console is on right now, or -1 until the ARM7 answers
///        or when it has no levels. Read live; never persisted.
int backlight_getLevel();

/// @brief Whether the console has backlight levels at all.
bool backlight_hasLevels();

/// @brief Asks the ARM7 for battery state. The reply arrives asynchronously.
void battery_query();

/// @brief Last reported battery/charging state.
bool battery_isKnown();
bool battery_isLow();
bool battery_isExternalPower();

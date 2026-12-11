#pragma once

#define IPC_CHANNEL_DSI_SD  16
#define IPC_CHANNEL_DLDI    17
#define IPC_CHANNEL_LOADER  18
#define IPC_CHANNEL_SOUND   19
#define IPC_CHANNEL_RTC     20
#define IPC_CHANNEL_PMIC    21

// On IPC_CHANNEL_PMIC the ARM9 sends a 0-based backlight level, or this bit
// alone to ask about the panel. The ARM7 answers with the level count in the
// low byte (0, 4 on a DS Lite, or 5 on a DSi) and the level the console is on
// right now in the next byte. Nothing is stored between boots.
#define IPC_PMIC_ASK_LEVELS (1 << 7)
// Ask the ARM7 for battery state. The reply has this top bit set, with bit 0
// for "battery low" and bit 1 for "external power connected".
#define IPC_PMIC_ASK_BATTERY (1 << 6)
#define IPC_PMIC_BATTERY_REPLY (1u << 31)

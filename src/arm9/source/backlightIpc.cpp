#include "common.h"
#include <libtwl/ipc/ipcFifoSystem.h>
#include "ipcChannels.h"
#include "backlightIpc.h"

/// @brief -1 until the ARM7 answers, then the level count (0, 4 or 5).
static volatile s8 sLevelCount = -1;
/// @brief The level reported by the ARM7, or the one set since. -1 when unknown.
static volatile s8 sCurrentLevel = -1;
static volatile s8 sBatteryLow = -1;
static volatile bool sBatteryExternal = false;

static void ipcMessageHandler(u32 channel, u32 data, void* arg)
{
    if (data & IPC_PMIC_BATTERY_REPLY)
    {
        sBatteryLow = (data & 1) ? 1 : 0;
        sBatteryExternal = (data & 2) != 0;
        return;
    }
    u32 count = data & 0xFF;
    u32 level = (data >> 8) & 0xFF;
    sLevelCount = count <= 5 ? (s8)count : 0;
    sCurrentLevel = sLevelCount > 0 && level < (u32)sLevelCount ? (s8)level : -1;
}

void backlight_init()
{
    ipc_setChannelHandler(IPC_CHANNEL_PMIC, ipcMessageHandler, nullptr);
    ipc_sendFifoMessage(IPC_CHANNEL_PMIC, IPC_PMIC_ASK_LEVELS);
}

int backlight_getLevelCount()
{
    // 4 until the ARM7 has answered: the DS Lite row rather than none
    return sLevelCount < 0 ? 4 : sLevelCount;
}

int backlight_getLevel()
{
    return sCurrentLevel;
}

bool backlight_hasLevels()
{
    return backlight_getLevelCount() != 0;
}

void battery_query()
{
    ipc_sendFifoMessage(IPC_CHANNEL_PMIC, IPC_PMIC_ASK_BATTERY);
}

bool battery_isKnown()
{
    return sBatteryLow >= 0;
}

bool battery_isLow()
{
    return sBatteryLow > 0;
}

bool battery_isExternalPower()
{
    return sBatteryExternal;
}

void backlight_setLevel(unsigned int level)
{
    if (level > 4)
        return;
    // keep the selected option in step without waiting for another round trip
    if (sLevelCount != 0)
        sCurrentLevel = (s8)level;
    ipc_sendFifoMessage(IPC_CHANNEL_PMIC, level & 0x0F);
}

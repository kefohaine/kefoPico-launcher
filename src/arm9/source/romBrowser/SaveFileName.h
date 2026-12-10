#pragma once
#include <string.h>
#include "services/gamedata/IGameDataService.h"

/// @brief Builds the save file name for a rom file name: the name without its
///        extension plus ".sav". There is one save per game.
/// @param romFileName The rom file name, without a folder.
/// @param saveSlot Kept for call-site compatibility; always the single save.
/// @param buffer The buffer to write the save file name to.
/// @param bufferLength The length of \p buffer.
/// @return \c false when the name does not fit: a shortened name would be another file,
///         and a save must never end up somewhere unexpected.
inline bool BuildSaveFileName(const char* romFileName, u32 saveSlot, char* buffer, u32 bufferLength)
{
    (void)saveSlot;
    const char* extension = strrchr(romFileName, '.');
    u32 baseLength = extension ? extension - romFileName : strlen(romFileName);
    u32 length = baseLength + 4;
    if (length + 1 > bufferLength)
        return false;

    memcpy(buffer, romFileName, baseLength);
    memcpy(&buffer[baseLength], ".sav", 4);
    buffer[length] = 0;
    return true;
}

/// @brief The inverse of BuildSaveFileName: whether \p fileName is the game's
///        save file. Only the plain ".sav" counts; the extension is matched in
///        any case, as the card's names are.
/// @param fileName The file name, without a folder.
/// @param baseLength Set to the length of the name before the extension when it is a save.
/// @return 0 for a save, or -1 when \p fileName is not one.
inline int ParseSaveFileName(const char* fileName, u32& baseLength)
{
    const char* extension = strrchr(fileName, '.');
    if (!extension || strncasecmp(extension, ".sav", 4) != 0 || extension[4] != 0)
        return -1;

    baseLength = extension - fileName;
    return 0;
}

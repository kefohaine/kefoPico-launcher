#pragma once
#include <string.h>
#include "core/String.h"
#include "fat/ff.h"

/// @brief Persisted data for ONE rom file, keyed by its file name (same
///        convention as the /_pico/icons|covers/user folders). Marks and play
///        statistics belong to the file, so two copies of a game are tracked
///        separately and renaming a rom starts it over.
struct GameDataEntry
{
    /// @brief Whole: FatFs returns names of up to FF_LFN_BUF bytes.
    String<char, FF_LFN_BUF> fileName;
    /// @brief Internal game code (NDS/GBA header), empty when the file has
    ///        none. Stored as information only - it is never used to look an
    ///        entry up, because the browser filter only ever sees file names and
    ///        the two would then disagree (issue #7).
    String<char, 8> gameCode;
    u32 launchCount = 0;
    bool favorite = false;
    /// @brief Marked as finished by the user (long-press X in the browser).
    bool completed = false;
    /// @brief Release date parsed from the file name: YYYY, YYYY-MM or
    ///        YYYY-MM-DD. Empty when the name carries no valid date.
    String<char, 11> releaseDate;
    /// @brief Per-game language override ("system" or a language setting).
    String<char, 16> customLanguage;
    /// @brief Per-game usrcheat.dat path; empty uses the global file.
    String<char, 256> customCheat;
    /// @brief "YYYY-MM-DD HH:MM", empty when never launched. Lexicographic
    ///        order equals chronological order.
    String<char, 20> lastPlayed;
    /// @brief Full path of the file at its last launch, empty when never
    ///        launched. Used by the recents list to navigate back to it.
    String<char, 256> path;
};

/// @brief Orders games by launches, ties by file name regardless of case, for
///        the most-launched star on the top screen.
inline bool LaunchedMoreThan(const GameDataEntry& a, const GameDataEntry& b)
{
    return a.launchCount > b.launchCount ||
        (a.launchCount == b.launchCount &&
            strcasecmp(a.fileName.GetString(), b.fileName.GetString()) < 0);
}

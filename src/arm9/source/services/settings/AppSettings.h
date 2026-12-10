#pragma once
#include <memory>
#include "core/String.h"
#include "RomBrowserDisplaySettings.h"
#include "FileAssociation.h"

class AppSettings
{
public:
    String<char, 16> language = "english";
    /// @brief Interface language: "system" follows the console, otherwise
    ///        "english", "french", "german", "italian" or "spanish".
    String<char, 16> uiLanguage = "system";
    String<char, 64> theme = "material";
    /// @brief Menu cue style: "off", "retro", "mellow", "airy" or "crisp".
    String<char, 16> uiSounds = "off";
    String<char, 256> lastUsedFilePath = "";
    /// @brief Whether a launch is recorded in the game data (launch count
    ///        and last played). Off, nothing about launches is written;
    ///        favorites and completed marks keep working.
    bool launchTracking = true;
    RomBrowserDisplaySettings romBrowserDisplaySettings;

    std::unique_ptr<FileAssociation[]> fileAssociations;
    u32 numberOfFileAssociations = 0;
};
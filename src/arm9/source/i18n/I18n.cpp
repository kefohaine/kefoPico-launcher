#include "common.h"
#include <string.h>
#include "I18n.h"

namespace
{
    // The DS/DSi firmware's personal data, copied to main RAM by the ARM7's
    // readUserSettings() at boot. The language bitfield follows the fields
    // laid out in libnds' PERSONAL_DATA (RESERVED0[2] first, so +100).
    constexpr u32 kPersonalDataAddress = 0x02FFFC80;
    constexpr u32 kLanguageFlagsOffset = 100;
    constexpr u32 kSettingsLostBit = 1u << 9;

    constexpr u32 kLanguageCount = (u32)Language::Count;
    constexpr u32 kStrCount = (u32)Str::Count;

    struct Row
    {
        Str id;
        const char* text[kLanguageCount];
    };

    // Order of the columns: English, French, German, Italian, Spanish.
    const Row kRows[] =
    {
        { Str::Preferences, { "Preferences", "Préférences", "Einstellungen", "Preferenze", "Preferencias" } },
        { Str::Appearance, { "Appearance", "Apparence", "Darstellung", "Aspetto", "Apariencia" } },
        { Str::Display, { "Display", "Affichage", "Anzeige", "Schermo", "Pantalla" } },
        { Str::Layout, { "Layout", "Disposition", "Layout", "Disposizione", "Diseño" } },
        { Str::Sorting, { "Sorting", "Tri", "Sortierung", "Ordinamento", "Orden" } },
        { Str::Light, { "Light", "Luminosité", "Helligkeit", "Luminosità", "Brillo" } },
        { Str::Cheats, { "Cheats", "Codes", "Cheats", "Trucchi", "Trucos" } },
        { Str::Filter, { "Filter", "Filtre", "Filter", "Filtro", "Filtro" } },
        { Str::Library, { "Library", "Bibliothèque", "Bibliothek", "Libreria", "Biblioteca" } },
        { Str::Saves, { "Saves", "Sauvegardes", "Spielstände", "Salvataggi", "Partidas" } },
        { Str::Screenshots, { "Screenshots", "Captures", "Bildschirmfotos", "Schermate", "Capturas" } },
        { Str::About, { "About", "À propos", "Info", "Informazioni", "Acerca de" } },
        { Str::Keybinds, { "Keybinds", "Commandes", "Tasten", "Comandi", "Controles" } },
        { Str::Language, { "Language", "Langue", "Sprache", "Lingua", "Idioma" } },

        { Str::Favorites, { "Favorites", "Favoris", "Favoriten", "Preferiti", "Favoritos" } },
        { Str::Completed, { "Completed", "Terminés", "Abgeschlossen", "Completati", "Completados" } },
        { Str::Unplayed, { "Unplayed", "Non joués", "Ungespielt", "Mai giocati", "Sin jugar" } },
        { Str::On, { "On", "Oui", "Ein", "Sì", "Sí" } },
        { Str::Off, { "Off", "Non", "Aus", "No", "No" } },

        { Str::Total, { "total", "total", "gesamt", "totale", "total" } },
        { Str::PlayedCaption, { "played", "joués", "gespielt", "giocati", "jugados" } },
        { Str::FavoritesCaption, { "favorites", "favoris", "Favoriten", "preferiti", "favoritos" } },
        { Str::CompletedCaption, { "completed", "terminés", "fertig", "completati", "completados" } },
        { Str::NoGamePlayed, { "No game played", "Aucun jeu joué", "Kein Spiel gespielt", "Nessun gioco giocato", "Ningún juego jugado" } },
        { Str::PlayedTimes, { "Combo %ux", "Combo %ux", "Combo %ux", "Combo %ux", "Combo %ux" } },

        { Str::Scanning, { "Scanning the SD card...", "Analyse de la carte SD...", "SD-Karte wird gelesen...", "Lettura della scheda SD...", "Leyendo la tarjeta SD..." } },
        { Str::NoSaveFound, { "No save found.", "Aucune sauvegarde.", "Kein Spielstand gefunden.", "Nessun salvataggio trovato.", "No se encontró ninguna partida." } },
        { Str::NoScreenshotFound, { "No screenshot found.", "Aucune capture.", "Kein Bildschirmfoto gefunden.", "Nessuna schermata trovata.", "No se encontró ninguna captura." } },
        { Str::NoCheatFound, { "No cheat found.", "Aucun code trouvé.", "Kein Cheat gefunden.", "Nessun trucco trovato.", "No se encontró ningún truco." } },
        { Str::TurnOnOff, { "A: turn on/off", "A : activer/désactiver", "A: ein/aus", "A: attiva/disattiva", "A: activar/desactivar" } },
        { Str::AllOff, { "X: all off", "X : tout désactiver", "X: alle aus", "X: disattiva tutto", "X: desactivar todo" } },
        { Str::FavoriteChip, { "Favorite", "Favori", "Favorit", "Preferito", "Favorito" } },

        { Str::SortNameAsc, { "Name A-Z", "Nom A-Z", "Name A-Z", "Nome A-Z", "Nombre A-Z" } },
        { Str::SortNameDesc, { "Name Z-A", "Nom Z-A", "Name Z-A", "Nome Z-A", "Nombre Z-A" } },
        { Str::SortNewest, { "Newest", "Récentes", "Neueste", "Recenti", "Recientes" } },
        { Str::SortOldest, { "Oldest", "Anciennes", "Älteste", "Vecchie", "Antiguas" } },
        { Str::Top, { "Top", "Haut", "Oben", "Alto", "Arriba" } },
        { Str::Bottom, { "Bottom", "Bas", "Unten", "Basso", "Abajo" } },
        { Str::ScreenshotHint, { "Y: swap  A: favorite", "Y : échanger  A : favori", "Y: tauschen  A: Favorit", "Y: scambia  A: preferito", "Y: cambiar  A: favorito" } },
        { Str::ScreenshotSaved, { "Screenshot saved", "Capture enregistrée", "Bildschirmfoto gespeichert", "Schermata salvata", "Captura guardada" } },
        { Str::ScreenshotSaveFailed, { "Couldn't save the screenshot", "Échec de l'enregistrement", "Speichern fehlgeschlagen", "Salvataggio non riuscito", "No se pudo guardar" } },
        { Str::ScreenshotBusy, { "Still saving the last one", "Enregistrement en cours", "Speichert noch", "Salvataggio in corso", "Aún guardando" } },

        { Str::NeedsDsiOr3ds, { "Needs a DSi or 3DS", "Nécessite une DSi ou 3DS", "Braucht DSi oder 3DS", "Richiede DSi o 3DS", "Requiere DSi o 3DS" } },
        { Str::SaveNameTooLong, { "Name too long for Save %d", "Nom trop long pour la save %d", "Name zu lang für Speicher %d", "Nome troppo lungo per il salvataggio %d", "Nombre demasiado largo para la partida %d" } },
        { Str::FolderPathTooLong, { "Folder path too long", "Chemin de dossier trop long", "Ordnerpfad zu lang", "Percorso cartella troppo lungo", "Ruta de carpeta demasiado larga" } },
        { Str::SavesUnavailable, { "Couldn't use saves", "Sauvegardes inutilisables", "Spielstände nicht nutzbar", "Salvataggi non disponibili", "No se pueden usar las partidas" } },
        { Str::GameUnreadable, { "Couldn't read the game", "Jeu illisible", "Spiel nicht lesbar", "Gioco illeggibile", "No se puede leer el juego" } },

        { Str::MainSave, { "Main save", "Sauvegarde principale", "Hauptspielstand", "Salvataggio principale", "Partida principal" } },
        { Str::SaveNumber, { "Save %u", "Save %u", "Speicher %u", "Salvataggio %u", "Partida %u" } },
        { Str::NewSave, { "+ New save", "+ Nouvelle save", "+ Neu", "+ Nuovo", "+ Nueva" } },

        { Str::LastPlayed, { "Last played", "Dernière partie", "Zuletzt gespielt", "Ultima partita", "Última partida" } },
        { Str::TimesPlayed, { "Times played", "Parties jouées", "Anzahl Starts", "Volte giocate", "Veces jugado" } },
        { Str::ManageRom, { "Manage selected ROM", "Gérer la ROM sélectionnée", "Gewählte ROM verwalten", "Gestisci la ROM selezionata", "Gestionar la ROM seleccionada" } },
        { Str::Active, { "Active", "Active", "Aktiv", "Attiva", "Activa" } },
        { Str::Empty, { "Empty", "Vide", "Leer", "Vuoto", "Vacía" } },
        { Str::Combo, { "combo", "combo", "Combo", "combo", "combo" } },
        { Str::Complete, { "Complete", "Terminer", "Abschließen", "Completa", "Completar" } },
        { Str::Never, { "Never", "Jamais", "Nie", "Mai", "Nunca" } },
        { Str::Maker, { "Maker", "Éditeur", "Publisher", "Editore", "Editor" } },

        { Str::ByLnh, { "by the LNH Team", "par la LNH Team", "vom LNH Team", "dal team LNH", "por el equipo LNH" } },
        { Str::ByKefo, { "by kefohaine", "par kefohaine", "von kefohaine", "da kefohaine", "por kefohaine" } },

        { Str::KeyOpen, { "Open an item", "Ouvrir un élément", "Eintrag öffnen", "Apri un elemento", "Abrir un elemento" } },
        { Str::KeyClose, { "Close an item", "Fermer un élément", "Eintrag schließen", "Chiudi un elemento", "Cerrar un elemento" } },
        { Str::KeyComingSoon, { "Coming soon..", "Bientôt..", "Demnächst..", "In arrivo..", "Próximamente.." } },
        { Str::KeyNavigate, { "Navigate the menu", "Parcourir le menu", "Menü navigieren", "Naviga il menu", "Navegar por el menú" } },
        { Str::KeyInitials, { "Leap by initial", "Sauter par initiale", "Nach Initiale springen", "Salta per iniziale", "Saltar por inicial" } },
        { Str::KeyRandom, { "Random game in the folder", "Jeu aléatoire du dossier", "Zufallsspiel im Ordner", "Gioco casuale nella cartella", "Juego aleatorio de la carpeta" } },
        { Str::KeyScreenshot, { "Take a screenshot", "Prendre une capture", "Bildschirmfoto aufnehmen", "Fai una schermata", "Hacer una captura" } },
        { Str::BindingArrows, { "Arrows", "Flèches", "Richtungen", "Frecce", "Flechas" } },
        { Str::BindingTriggers, { "Triggers", "Gâchettes", "Schulter", "Grilletti", "Gatillos" } },
        { Str::ShowingRange, { "showing %d-%d of %d items", "éléments %d-%d sur %d", "Einträge %d-%d von %d", "elementi %d-%d di %d", "elementos %d-%d de %d" } },

        { Str::System, { "System", "Système", "System", "Sistema", "Sistema" } },
    };

    const char* const kLanguageNames[kLanguageCount] =
        { "English", "Français", "Deutsch", "Italiano", "Español" };

    const char* const kLanguageSettings[kLanguageCount] =
        { "english", "french", "german", "italian", "spanish" };

    const char* sStrings[kStrCount];
    Language sCurrentLanguage = Language::English;

    bool IsSystemSetting(const char* setting)
    {
        return !setting || setting[0] == 0 || !strcasecmp(setting, "system");
    }
}

Language I18n::DetectSystemLanguage()
{
    u32 flags = 0;
    memcpy(&flags, (const void*)(kPersonalDataAddress + kLanguageFlagsOffset), sizeof(flags));

    // Without a valid firmware copy (or on an unsupported language) English is
    // the safe answer. The Preferences row lets the player override it.
    if (flags & kSettingsLostBit)
        return Language::English;

    switch (flags & 7)
    {
        case 2: return Language::French;
        case 3: return Language::German;
        case 4: return Language::Italian;
        case 5: return Language::Spanish;
        default: return Language::English;
    }
}

void I18n::Initialize(const char* setting)
{
    if (IsSystemSetting(setting))
    {
        sCurrentLanguage = DetectSystemLanguage();
    }
    else
    {
        Language parsed;
        bool found = false;
        for (u32 i = 0; i < kLanguageCount; i++)
        {
            if (!strcasecmp(setting, kLanguageSettings[i]))
            {
                parsed = (Language)i;
                found = true;
                break;
            }
        }
        sCurrentLanguage = found ? parsed : DetectSystemLanguage();
    }

    Rebuild();
}

void I18n::SetLanguage(Language language)
{
    if ((u32)language >= kLanguageCount)
        return;
    sCurrentLanguage = language;
    Rebuild();
}

Language I18n::GetLanguage()
{
    return sCurrentLanguage;
}

const char* I18n::Get(Str id)
{
    u32 index = (u32)id;
    if (index >= kStrCount)
        return "";
    return sStrings[index] ? sStrings[index] : "";
}

const char* I18n::LanguageName(Language language)
{
    if ((u32)language >= kLanguageCount)
        return kLanguageNames[(u32)Language::English];
    return kLanguageNames[(u32)language];
}

const char* I18n::LanguageSetting(Language language)
{
    if ((u32)language >= kLanguageCount)
        return kLanguageSettings[(u32)Language::English];
    return kLanguageSettings[(u32)language];
}

void I18n::Rebuild()
{
    // Start from English so a row missing a translation still says something.
    for (u32 i = 0; i < kStrCount; i++)
        sStrings[i] = nullptr;
    for (const Row& row : kRows)
    {
        if ((u32)row.id < kStrCount)
            sStrings[(u32)row.id] = row.text[(u32)Language::English];
    }
    if (sCurrentLanguage != Language::English)
    {
        for (const Row& row : kRows)
        {
            const char* text = row.text[(u32)sCurrentLanguage];
            if (text && (u32)row.id < kStrCount)
                sStrings[(u32)row.id] = text;
        }
    }
}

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
        { Str::Settings, { "Settings", "Paramètres", "Einstellungen", "Impostazioni", "Ajustes" } },
        { Str::Appearance, { "Appearance", "Apparence", "Darstellung", "Aspetto", "Apariencia" } },
        { Str::Display, { "Display", "Affichage", "Anzeige", "Schermo", "Pantalla" } },
        { Str::Layout, { "Layout", "Disposition", "Layout", "Disposizione", "Diseño" } },
        { Str::Sorting, { "Sorting", "Tri", "Sortierung", "Ordinamento", "Orden" } },
        { Str::Light, { "Light", "Luminosité", "Helligkeit", "Luminosità", "Brillo" } },
        { Str::Cheats, { "Cheats", "Codes", "Cheats", "Trucchi", "Trucos" } },
        { Str::Filter, { "Filter", "Filtrer", "Filtern", "Filtra", "Filtrar" } },
        { Str::About, { "About", "À propos", "Info", "Informazioni", "Acerca de" } },
        { Str::Keybinds, { "Keybinds", "Commandes", "Tasten", "Comandi", "Controles" } },
        { Str::Language, { "Language", "Langue", "Sprache", "Lingua", "Idioma" } },
        { Str::AudioFeedback, { "Audio Feedback", "Retour audio", "Audio-Rückmeldung", "Riscontro audio", "Respuesta de audio" } },
        { Str::Accessibility, { "Accessibility", "Accessibilité", "Bedienungshilfen", "Accessibilità", "Accesibilidad" } },

        { Str::Favorites, { "Favorites", "Favoris", "Favoriten", "Preferiti", "Favoritos" } },
        { Str::Completed, { "Completed", "Terminés", "Abgeschlossen", "Completati", "Completados" } },
        { Str::CompletedAction, { "Completed", "Terminé", "Abgeschlossen", "Completato", "Completado" } },
        { Str::QuickActions, { "Actions", "Actions", "Aktionen", "Azioni", "Acciones" } },
        { Str::Attributes, { "Attributes", "Attributs", "Attribute", "Attributi", "Atributos" } },
        { Str::SaveSlot, { "Save Slot", "Emplacement de sauvegarde", "Speicherplatz", "Slot di salvataggio", "Ranura de guardado" } },
        { Str::Save, { "Save", "Sauvegarde", "Speicherstand", "Salvataggio", "Guardado" } },
        { Str::MainSlot, { "Default", "Par défaut", "Standard", "Predefinito", "Predeterminada" } },
        { Str::CanOnlyOneGame, { "Can only be selected for one game.", "Ne peut être sélectionné que pour un jeu.", "Kann nur für ein Spiel gewählt werden.", "Può essere selezionato per un solo gioco.", "Solo se puede seleccionar para un juego." } },
        { Str::TemporarySlot, { "Temporary", "Temporaire", "Temporär", "Temporaneo", "Temporal" } },
        { Str::Selected, { "Selected", "Sélectionné", "Ausgewählt", "Selezionato", "Seleccionado" } },
        { Str::MainSlotDescription, { "Useful for personal progression. Saves in a persistent slot.", "Utile pour la progression personnelle. Sauvegarde dans un emplacement persistant.", "Für den persönlichen Fortschritt. Speichert in einem dauerhaften Slot.", "Utile per la progressione personale. Salva in uno slot permanente.", "Útil para el progreso personal. Guarda en una ranura permanente." } },
        { Str::TemporarySlotDescription, { "Useful for speedrunning, testing and debugging. Saves in a slot that will be deleted at next boot.", "Utile pour le speedrun, les tests et le débogage. Sauvegarde dans un emplacement supprimé au prochain démarrage.", "Für Speedruns, Tests und Debugging. Speichert in einem beim nächsten Start gelöschten Slot.", "Utile per speedrun, test e debug. Salva in uno slot eliminato al prossimo avvio.", "Útil para speedrun, pruebas y depuración. Guarda en una ranura que se borra al próximo inicio." } },
        { Str::ErrorPrefix, { "Error: ", "Erreur : ", "Fehler: ", "Errore: ", "Error: " } },
        { Str::New, { "New", "Nouveaux", "Neu", "Nuovi", "Nuevos" } },
        { Str::On, { "On", "Oui", "Ein", "Sì", "Sí" } },
        { Str::Off, { "Off", "Non", "Aus", "No", "No" } },
        { Str::Yes, { "Yes", "Oui", "Ja", "Sì", "Sí" } },
        { Str::No, { "No", "Non", "Nein", "No", "No" } },


        { Str::Scanning, { "Scanning the SD card...", "Analyse de la carte SD...", "SD-Karte wird gelesen...", "Lettura della scheda SD...", "Leyendo la tarjeta SD..." } },
        { Str::NoSaveFound, { "No save found.", "Aucune sauvegarde.", "Kein Spielstand gefunden.", "Nessun salvataggio trovato.", "No se encontró ninguna partida." } },
        { Str::NoCheatFound, { "No cheat found.", "Aucun code trouvé.", "Kein Cheat gefunden.", "Nessun trucco trovato.", "No se encontró ningún truco." } },
        { Str::TurnOnOff, { "A: turn on/off", "A : activer/désactiver", "A: ein/aus", "A: attiva/disattiva", "A: activar/desactivar" } },
        { Str::AllOff, { "X: all off", "X : tout désactiver", "X: alle aus", "X: disattiva tutto", "X: desactivar todo" } },
        { Str::FavoriteChip, { "Favorite", "Favori", "Favorit", "Preferito", "Favorito" } },

        { Str::SortNameAsc, { "Name A-Z", "Nom A-Z", "Name A-Z", "Nome A-Z", "Nombre A-Z" } },
        { Str::SortNameDesc, { "Name Z-A", "Nom Z-A", "Name Z-A", "Nome Z-A", "Nombre Z-A" } },
        { Str::SortNewest, { "Recent", "Récent", "Aktuell", "Recente", "Reciente" } },
        { Str::SortOldest, { "Oldest", "Anciennes", "Älteste", "Vecchie", "Antiguas" } },
        { Str::Top, { "Top", "Haut", "Oben", "Alto", "Arriba" } },
        { Str::Bottom, { "Bottom", "Bas", "Unten", "Basso", "Abajo" } },
        { Str::Unavailable, { "Cannot Leap Recents", "Saut des récents impossible", "Sprung zu Rezenten nicht möglich", "Salto ai recenti impossibile", "Salto a recientes imposible" } },

        { Str::NeedsDsiOr3ds, { "Needs a DSi or 3DS", "Nécessite une DSi ou 3DS", "Braucht DSi oder 3DS", "Richiede DSi o 3DS", "Requiere DSi o 3DS" } },



        { Str::ByLnh, { "by the LNH Team", "par la LNH Team", "vom LNH Team", "dal team LNH", "por el equipo LNH" } },
        { Str::ByKefo, { "by kefohaine", "par kefohaine", "von kefohaine", "da kefohaine", "por kefohaine" } },

        { Str::KeyOpen, { "Open an item", "Ouvrir un élément", "Eintrag öffnen", "Apri un elemento", "Abrir un elemento" } },
        { Str::KeyClose, { "Close an item", "Fermer un élément", "Eintrag schließen", "Chiudi un elemento", "Cerrar un elemento" } },
        { Str::KeyNavigate, { "Navigate the menu", "Parcourir le menu", "Menü navigieren", "Naviga il menu", "Navegar por el menú" } },
        { Str::KeyInitials, { "Leap by initial", "Sauter par initiale", "Nach Initiale springen", "Salta per iniziale", "Saltar por inicial" } },
        { Str::KeyRandom, { "Random game in the folder", "Jeu aléatoire du dossier", "Zufallsspiel im Ordner", "Gioco casuale nella cartella", "Juego aleatorio de la carpeta" } },
        { Str::KeyComingSoon, { "Coming soon..", "Bientôt..", "Demnächst..", "In arrivo..", "Próximamente.." } },
        { Str::KeyStartGame, { "Launch game", "Lancer le jeu", "Spiel starten", "Avvia gioco", "Lanzar juego" } },
        { Str::BindingArrows, { "Arrows", "Flèches", "Richtungen", "Frecce", "Flechas" } },
        { Str::BindingTriggers, { "Triggers", "Gâchettes", "Schulter", "Grilletti", "Gatillos" } },
        { Str::ShowingRange, { "showing %d-%d of %d items", "éléments %d-%d sur %d", "Einträge %d-%d von %d", "elementi %d-%d di %d", "elementos %d-%d de %d" } },

        { Str::System, { "Automatic", "Automatique", "Automatisch", "Automatico", "Automático" } },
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
    // the safe answer. The Settings row lets the player override it.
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

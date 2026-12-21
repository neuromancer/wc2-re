/* Pilots from other games: an expansion takes a WC2 or SO1 pilot, and the
 * personnel database's [T]ransfer takes WC1's (issue #71). */
#include "game.h"

int SdlTryImportExpansionPilot(void)
{
    static const char *const sources[] = {
        "./savegame.so1", "./savegame.wc2"
    };
    PilotProfile pilot;
    unsigned short words;
    short occupied;
    int file;
    int slotBytes;
    int reply;
    int source;
    int valid;
    const char *question;
    char signature[36];
    char prompt[52];

    if (g_nSdlCampaign != 1 && g_nSdlCampaign != 2)
        return 0;
    file = _open("startglb.000", 0x8000);
    if (file < 0)
        return 0;
    reply = _read(file, &words, sizeof(words));
    _close(file);
    if (reply != sizeof(words) || words < sizeof(CampaignGlobals) / 2)
        return 0;
    slotBytes = words * 2 + 0x86;
    /* Explicit paths bypass campaign redirection. For SO2, prefer the SO1
     * Continue checkpoint; fall back to WC2 if SO1 has no valid checkpoint. */
    for (source = g_nSdlCampaign == 2 ? 0 : 1; source < 2; source++) {
        file = _open(sources[source], 0x8000);
        if (file < 0)
            continue;
        valid = _filelength(file) == slotBytes * 9 &&
            _lseek(file, slotBytes * 8, SEEK_SET) == slotBytes * 8 &&
            _read(file, &occupied, sizeof(occupied)) == sizeof(occupied) && occupied &&
            _read(file, &pilot, sizeof(pilot)) == sizeof(pilot) &&
            _read(file, signature, sizeof(signature)) == sizeof(signature) &&
            memcmp(signature, "Wing Commander II (c) 1991 Origin", 31) == 0;
        _close(file);
        /* An SO1 pilot is already a colonel, rank 5. */
        if (valid && pilot.rank >= 0 && pilot.rank < PILOT_RANK_COUNT)
            break;
    }
    if (source == 2)
        return 0;
    pilot.firstName[sizeof(pilot.firstName) - 1] = 0;
    pilot.lastName[sizeof(pilot.lastName) - 1] = 0;
    pilot.callsign[sizeof(pilot.callsign) - 1] = 0;
    if (g_nSdlCampaign == 1)
        question = _("Transfer WC2 pilot %s to SO1? (Y/N)");
    else if (source == 0)
        question = _("Transfer SO1 pilot %s to SO2? (Y/N)");
    else
        question = _("Transfer WC2 pilot %s to SO2? (Y/N)");
    /* ShowModalTextPanel also has a 52-byte formatting buffer. */
    snprintf(prompt, sizeof(prompt), question, pilot.callsign);
    if (!ShowModalTextPanel(1, "%s", prompt))
        return 0;
    FlushPendingInputPresses();
    FlushInputEvents();
    do {
        reply = toupper((unsigned char)WaitForQueuedInputPress());
    } while (reply != 'Y' && reply != 'N' && reply != 0x1b);
    FlushPendingInputPresses();
    FlushInputEvents();
    ReleaseModalTextPanel();
    if (reply != 'Y')
        return 0;

    LoadStartingCampaignGlobals(0);
    /* Both expansions make a transferred pilot a colonel, as they do a new
     * one (SO1.exe 0x404549, SO2.exe 0x466BCD). */
    pilot.rank = 5;
    pilot.series = g_pCampaignGlobals->series;
    pilot.mission = g_pCampaignGlobals->mission;
    pilot.missionScore = 0;
    pilot.playerShipType = g_stDefaultPilotProfile.playerShipType;
    g_stCurrentPilotProfile = pilot;
    SDL_strlcpy(g_stPilotNameVariables.firstName, pilot.firstName,
                sizeof(g_stPilotNameVariables.firstName));
    SDL_strlcpy(g_stPilotNameVariables.lastName, pilot.lastName,
                sizeof(g_stPilotNameVariables.lastName));
    SDL_strlcpy(g_stPilotNameVariables.callsign, pilot.callsign,
                sizeof(g_stPilotNameVariables.callsign));
    SaveAndFreeTemporaryCampaignGlobals();
    OpenDiskDataFile(1);
    return 1;
}

/* Issue #71: the personnel database's [T]ransfer takes a WC1 pilot from WC1's
 * SAVEGAME.WLD. With no registry to find it, look for WC1's GAMEDAT: wc1-re's
 * folder from its launcher.ini, then a Kilrathi Saga or, for [D]os, a DOS copy
 * beside WC2's install, before asking. */
#define SDL_LEGACY_PATH_SIZE 0x400

/* folder/SAVEGAME.WLD in any case: the folder as found, for the transfer to
 * append the file name to. */
static int SdlLegacySaveFolder(const char *folder, char *result, size_t size)
{
    char path[SDL_LEGACY_PATH_SIZE];
    char resolved[SDL_LEGACY_PATH_SIZE];
    char *leaf;
    FILE *file;

    if ((size_t)snprintf(path, sizeof(path), "%s/SAVEGAME.WLD", folder) >= sizeof(path) ||
        !SdlResolvePath(path, resolved, sizeof(resolved)))
        return 0;
    file = fopen(resolved, "rb");
    if (file == NULL)
        return 0;
    fclose(file);
    leaf = strrchr(resolved, '/');
    if (leaf == NULL || (size_t)(leaf - resolved) >= size)
        return 0;
    *leaf = '\0';
    strcpy(result, resolved);
    return 1;
}

static char *SdlSkipBlanks(char *text)
{
    while (*text == ' ' || *text == '\t')
        text++;
    return text;
}

/* wc1-re's launcher keeps the folder of the WC1 it plays in launcher.ini:
 * [launcher] game_directory="...", quoted, its backslashes literal. */
static int SdlReadWc1LauncherFolder(const char *preferences, char *folder, size_t size)
{
    char path[SDL_LEGACY_PATH_SIZE];
    char line[SDL_LEGACY_PATH_SIZE + 64];
    FILE *file;
    int inLauncher = 0;
    int found = 0;

    if ((size_t)snprintf(path, sizeof(path), "%slauncher.ini", preferences) >= sizeof(path))
        return 0;
    file = fopen(path, "rb");
    if (file == NULL)
        return 0;
    while (!found && fgets(line, sizeof(line), file) != NULL) {
        char *text = line;
        char *end;

        if ((unsigned char)text[0] == 0xef && (unsigned char)text[1] == 0xbb &&
            (unsigned char)text[2] == 0xbf)
            text += 3;
        text = SdlSkipBlanks(text);
        end = text + strlen(text);
        while (end > text && (end[-1] == '\n' || end[-1] == '\r' ||
                              end[-1] == ' ' || end[-1] == '\t'))
            *--end = '\0';
        if (*text == '[') {
            inLauncher = strcmp(text, "[launcher]") == 0;
            continue;
        }
        if (!inLauncher || strncmp(text, "game_directory", 14) != 0)
            continue;
        text = SdlSkipBlanks(text + 14);
        if (*text != '=')
            continue;
        text = SdlSkipBlanks(text + 1);
        if (end - text >= 2 && *text == '"' && end[-1] == '"') {
            text++;
            *--end = '\0';
        }
        if (*text != '\0' && (size_t)(end - text) < size) {
            memcpy(folder, text, (size_t)(end - text) + 1);
            found = 1;
        }
    }
    fclose(file);
    return found;
}

/* The last component of a path, after either separator. */
static char *SdlPathLeaf(char *path)
{
    char *leaf = path + strlen(path);

    while (leaf > path && leaf[-1] != '/' && leaf[-1] != '\\')
        leaf--;
    return leaf;
}

/* WC1 beside WC2's install, the folder that holds WC2's GAMEDAT. */
static int SdlFindBesideWc2(int dosVersion, const char *install, char *result, size_t size)
{
    static const char *const numerals[][2] = {
        { " II", " I" }, { " II", "" }, { " 2", " 1" }, { " 2", "" }
    };
    char product[SDL_LEGACY_PATH_SIZE];
    char candidate[SDL_LEGACY_PATH_SIZE];
    char *leaf;
    size_t length;
    size_t numeral;

    if (SDL_strlcpy(product, install, sizeof(product)) >= sizeof(product))
        return 0;
    length = strlen(product);
    while (length > 1 && (product[length - 1] == '/' || product[length - 1] == '\\'))
        product[--length] = '\0';
    leaf = SdlPathLeaf(product);
    /* The Kilrathi Saga installs each game in its own folder, wc1 beside wc2. */
    if (SDL_strcasecmp(leaf, "wc2") == 0) {
        leaf[2] = '1';
        return !dosVersion &&
            (size_t)snprintf(candidate, sizeof(candidate), "%s/GAMEDAT", product) <
                sizeof(candidate) &&
            SdlLegacySaveFolder(candidate, result, size);
    }
    /* GOG's Wing Commander II holds the DOS game, a DOS folder and the
     * Kilrathi Saga's; its Wing Commander I has a DOS and a Kilrathi_Saga. */
    if ((SDL_strcasecmp(leaf, "Kilrathi_Saga") == 0 || SDL_strcasecmp(leaf, "DOS") == 0) &&
        leaf > product) {
        leaf[-1] = '\0';
        leaf = SdlPathLeaf(product);
    }
    length = strlen(leaf);
    for (numeral = 0; numeral < SDL_arraysize(numerals); numeral++) {
        size_t suffix = strlen(numerals[numeral][0]);
        int written;

        if (length <= suffix ||
            SDL_strcasecmp(leaf + length - suffix, numerals[numeral][0]) != 0)
            continue;
        written = snprintf(candidate, sizeof(candidate), "%.*s%s/%s",
                           (int)(leaf - product + length - suffix), product,
                           numerals[numeral][1],
                           dosVersion ? "DOS/GAMEDAT" : "Kilrathi_Saga/GAMEDAT");
        if (written > 0 && (size_t)written < sizeof(candidate) &&
            SdlLegacySaveFolder(candidate, result, size))
            return 1;
        if (!dosVersion)
            continue;
        /* A DOS game can also sit in the product folder, as GOG's WC2 does. */
        written = snprintf(candidate, sizeof(candidate), "%.*s%s/GAMEDAT",
                           (int)(leaf - product + length - suffix), product,
                           numerals[numeral][1]);
        if (written > 0 && (size_t)written < sizeof(candidate) &&
            SdlLegacySaveFolder(candidate, result, size))
            return 1;
    }
    return 0;
}

/* The GAMEDAT that holds WC1's SAVEGAME.WLD: wc1-re's or the Kilrathi Saga's,
 * or with dosVersion a DOS one. preferences is this port's settings folder,
 * ending in a separator, and install the folder of WC2's GAMEDAT; either may
 * be NULL. */
int SdlFindLegacyGameData(int dosVersion, const char *preferences,
                          const char *install, char *result, size_t size)
{
    char folder[SDL_LEGACY_PATH_SIZE];
    char candidate[SDL_LEGACY_PATH_SIZE];

    if (!dosVersion && preferences != NULL &&
        SdlReadWc1LauncherFolder(preferences, folder, sizeof(folder)) &&
        (size_t)snprintf(candidate, sizeof(candidate), "%s/GAMEDAT", folder) <
            sizeof(candidate) &&
        SdlLegacySaveFolder(candidate, result, size))
        return 1;
    return install != NULL && SdlFindBesideWc2(dosVersion, install, result, size);
}

/* GetLegacyGameDataPath, and LocateLegacySaveGame for the DOS version: WC1's
 * GAMEDAT in g_15_szLegacyGameDataPath, or 0. The game runs in WC2's GAMEDAT. */
char *SdlLegacyGameDataPath(int dosVersion)
{
    char install[SDL_LEGACY_PATH_SIZE];
    char *preferences;
    char *leaf;
    int found;

    if (GetCurrentDirectoryA(sizeof(install), install) == 0)
        install[0] = '\0';
    leaf = SdlPathLeaf(install);
    if (SDL_strcasecmp(leaf, "gamedat") == 0 && leaf > install)
        leaf[-1] = '\0';
    preferences = SDL_GetPrefPath("Origin Systems", "WC Kilrathi Saga");
    found = SdlFindLegacyGameData(dosVersion, preferences,
                                  install[0] != '\0' ? install : NULL,
                                  g_15_szLegacyGameDataPath,
                                  sizeof(g_15_szLegacyGameDataPath));
    SDL_free(preferences);
    return found ? g_15_szLegacyGameDataPath : 0;
}

/* LocateLegacySaveGame's folder for the DOS version: WC1's GAMEDAT beside
 * WC2's install, else the folder the player picks, WC1's or its GAMEDAT
 * (issue #78). 1 with it in result, 0 when the player cancels, -1 when this
 * build has no picker, to ask for the path as the game does. */
int SdlLocateDosLegacyGameData(char *result, size_t size)
{
    char start[SDL_LEGACY_PATH_SIZE];
    char picked[SDL_LEGACY_PATH_SIZE];
    char candidate[SDL_LEGACY_PATH_SIZE];
    char *found;
    char *leaf;
    int status;

    found = SdlLegacyGameDataPath(1);
    if (found != 0 && strlen(found) < size) {
        strcpy(result, found);
        return 1;
    }
    /* The picker opens beside WC2's install, where a WC1 often is. */
    if (GetCurrentDirectoryA(sizeof(start), start) == 0)
        start[0] = '\0';
    leaf = SdlPathLeaf(start);
    if (SDL_strcasecmp(leaf, "gamedat") == 0 && leaf > start)
        leaf[-1] = '\0';
    leaf = SdlPathLeaf(start);
    if (leaf > start + 1)
        leaf[-1] = '\0';
    status = SdlPickFolder(start[0] != '\0' ? start : NULL, picked, sizeof(picked));
    /* The picker's keys and clicks were not the game's. */
    FlushInputEvents();
    if (status <= 0)
        return status;
    if (SdlLegacySaveFolder(picked, result, size))
        return 1;
    if ((size_t)snprintf(candidate, sizeof(candidate), "%s/GAMEDAT", picked) <
            sizeof(candidate) &&
        SdlLegacySaveFolder(candidate, result, size))
        return 1;
    /* The transfer reports a folder without saved games, as a wrong path. */
    if (strlen(picked) >= size)
        return 0;
    strcpy(result, picked);
    return 1;
}

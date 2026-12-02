/* The campaign being played, WC2 or a Special Operations expansion: its
 * files, and the expansions' own behaviour where their executables differ. */
#include "game.h"

int g_nSdlCampaign;
/* SO2.exe's flag at 0x49B2B0: the campaign script set arcade state 4, so a
 * scene has already shown the player's death. */
short g_bSdlScriptedDeath;

/* SO2.exe 0x4389C5: capital ships and bases load 37 views, but SO2's Ayer's
 * Rock (resource 48) has 62. The 25 beyond the usual set follow the four
 * records in sections 37-40, in sections 41-65. */
int SdlShipViewCount(short resourceType)
{
    return g_nSdlCampaign == 2 && resourceType == 0x30 ? 0x3e : 0x25;
}

/* SO1.exe 0x4509AB, 0x450A36 and 0x450AF9 (the same in SO2.exe): a Confed
 * ship with comm portrait 28, Thrakhath's in SO1 series 4 mission 3, is out of
 * contact while it flies to its warp point. */
int SdlIsDepartingCommContact(short ship)
{
    return g_nSdlCampaign != 0 && ship >= 0 &&
           ship < (short)SDL_arraysize(g_acShipPortrait) &&
           g_acShipPortrait[ship] == 0x1c &&
           g_asShipSide[ship] == SIDE_IMPERIAL &&
           g_asShipMissionType[ship] == MISSION_TYPE_GOTO_WARP;
}

/* The expansions use campaign slot zero, like WC2: give their bare file names
 * their own files, saves and temporary state included, then Japanese Towns
 * data its own; explicit paths are left alone. */
const char *SdlCampaignPath(const char *path)
{
    static const char *const names[][3] = {
        { "campaign.s00", "campaign.s01", "campaign.s02" },
        { "module.000", "module.001", "module.002" },
        { "altships.000", "altships.001", "altships.002" },
        { "startglb.000", "startglb.001", "startglb.002" },
        { "tempglob.000", "tempglob.001", "tempglob.002" },
        { "savegame.wc2", "savegame.so1", "savegame.so2" },
        /* SO1.exe 0x41E9A4 opens sector.001, which DOS data lacks; the
         * Kilrathi Saga copy reads "Vega", but SO1 is set in Enigma. */
        { "sector.000", "sector.000", "sector.002" },
        /* The player's radio lines: SO1.exe and SO2.exe change one taunt. */
        { "communic.you", "communic.yu2", "communic.yu3" }
    };
    size_t index;

    if (g_nSdlCampaign >= 1 && g_nSdlCampaign <= 2 && path != 0) {
        for (index = 0; index < SDL_arraysize(names); index++) {
            if (SDL_strcasecmp(path, names[index][0]) == 0)
                return SdlTownsFilename(names[index][g_nSdlCampaign]);
        }
    }
    return SdlTownsFilename(path);
}

static int SdlPrepareCampaignFiles(int campaign, const char *directory)
{
    static const char *const so1Required[] = {
        "CAMPAIGN.S01", "GAMEFLOW.S01", "MODULE.001", "SERIES.S01",
        "STARTGLB.001", "ALTSHIPS.001", "SHIP.V15", "PCSHIP.V15",
        "MUSIC.A01", "COMMUNIC.YU2"
    };
    static const char *const so2Required[] = {
        "CAMPAIGN.S02", "GAMEFLOW.S02", "MODULE.002", "SERIES.S02",
        "STARTGLB.002", "ALTSHIPS.002", "INCIDENT.S02", "SECTOR.002",
        "SHIP.V41", "PCSHIP.V41", "SHIP.V48", "NUKE.VGA",
        "MUSIC.A01", "MUSIC.A02", "COMMUNIC.YU3", "FIELD.V02"
    };
    const char *const *required;
    size_t requiredCount;
    size_t index;
    int file;
    unsigned char *initialState;
    size_t initialSize;
    char resolved[4096];
    char path[64];
    char temporary[64];

    if (campaign < 0 || campaign > 2)
        return 0;
    if (campaign != 0) {
        required = campaign == 1 ? so1Required : so2Required;
        requiredCount = campaign == 1 ? SDL_arraysize(so1Required) :
                                       SDL_arraysize(so2Required);
        for (index = 0; index < requiredCount; index++) {
            snprintf(path, sizeof(path), "%s/%s", directory, required[index]);
            file = _open(path, 0x8000);
            if (file < 0) {
                fprintf(stderr, "Special Operations %d requires %s.\n",
                        campaign, path);
                return 0;
            }
            _close(file);
        }
    }
    /* All campaigns need scratch state before the menu checks Continue.
     * Explicit paths bypass the active campaign's filename redirection. */
    snprintf(temporary, sizeof(temporary), "%s/TEMPGLOB.%03d", directory, campaign);
    file = _open(temporary, 0x8000);
    if (file >= 0) {
        _close(file);
    } else {
        snprintf(path, sizeof(path), "%s/STARTGLB.%03d", directory, campaign);
        if (!SdlResolvePath(path, resolved, sizeof(resolved)))
            return 0;
        initialState = SDL_LoadFile(resolved, &initialSize);
        if (initialState == 0) {
            fprintf(stderr, "Unable to read %s: %s\n", path, SDL_GetError());
            return 0;
        }
        file = _open(temporary, 0x8501, 0x180);
        if (file < 0 || _write(file, initialState, initialSize) != initialSize) {
            fprintf(stderr, "Unable to initialize %s.\n", temporary);
            if (file >= 0) {
                _close(file);
                _unlink(temporary);
            }
            SDL_free(initialState);
            return 0;
        }
        _close(file);
        SDL_free(initialState);
    }
    return 1;
}

int SdlSelectCampaign(int campaign)
{
    if (!SdlPrepareCampaignFiles(campaign, "GAMEDAT"))
        return 0;
    g_nSdlCampaign = campaign;
    return 1;
}

#ifndef WC2_SDL_SLINT_LAUNCHER_API_H
#define WC2_SDL_SLINT_LAUNCHER_API_H

#include "../input/joystick_calibration.h"
#include "../input/pad_bindings.h"
#include "../net/launch.h"

#include <stddef.h>

#define SDL_LAUNCHER_DIRECTORY_CAPACITY 4096
#define SDL_LAUNCHER_KEY_BINDINGS_CAPACITY 4096
#define SDL_LAUNCHER_PAD_BINDINGS_CAPACITY 4096

enum SdlLauncherResult {
    SDL_LAUNCHER_UNAVAILABLE = -2,
    SDL_LAUNCHER_ERROR = -1,
    SDL_LAUNCHER_CANCELLED = 0,
    SDL_LAUNCHER_ACCEPTED = 1
};

/* Game catalogs: none, translations/es.dat and translations/pl.dat; Japanese
 * plays an FM Towns install's own Japanese data. */
enum SdlLauncherLanguage {
    SDL_LAUNCHER_LANGUAGE_ENGLISH = 0,
    SDL_LAUNCHER_LANGUAGE_SPANISH = 1,
    SDL_LAUNCHER_LANGUAGE_POLISH = 2,
    SDL_LAUNCHER_LANGUAGE_JAPANESE = 3
};

enum SdlLauncherJoystickMode {
    SDL_LAUNCHER_JOYSTICK_ORIGINAL = 0,
    SDL_LAUNCHER_JOYSTICK_FOUR_BUTTON_TWO_AXIS = 1,
    SDL_LAUNCHER_JOYSTICK_FOUR_BUTTON_FOUR_AXIS = 2,
    SDL_LAUNCHER_JOYSTICK_CUSTOM = 3,
    SDL_LAUNCHER_JOYSTICK_STEAM_DECK = 4,
    SDL_LAUNCHER_JOYSTICK_STEAM_CONTROLLER = 5
};

enum SdlLauncherJoystickAxes {
    SDL_LAUNCHER_AXES_TWIN_STICK_ROLL = 0,
    SDL_LAUNCHER_AXES_TWIN_STICK_YAW = 1,
    SDL_LAUNCHER_AXES_HOTAS_YAW = 2,
    SDL_LAUNCHER_AXES_HOTAS_ROLL = 3,
    SDL_LAUNCHER_AXES_LINEAR_THROTTLE = 4,
    SDL_LAUNCHER_AXES_RUDDER_YAW = 5,
    SDL_LAUNCHER_AXES_RUDDER_ROLL = 6
};

/* Spaceflight's frame rate, which the game's speed follows, in half frames a
 * second: Normal is the Kilrathi Saga's 20 and Slow its frame timer's 15; in
 * flight, [ and ] set 8 to 32. */
enum SdlLauncherFlightFps {
    SDL_LAUNCHER_FLIGHT_FPS_MINIMUM = 16,
    SDL_LAUNCHER_FLIGHT_FPS_SLOW = 30,
    SDL_LAUNCHER_FLIGHT_FPS_NORMAL = 40,
    SDL_LAUNCHER_FLIGHT_FPS_MAXIMUM = 64
};

/* The music the game plays (SDL_PORT_MUSIC_* in audio/music.h). */
enum SdlLauncherMusic {
    SDL_LAUNCHER_MUSIC_DEFAULT = 0, /* Kilrathi Saga streams, DOS AdLib */
    SDL_LAUNCHER_MUSIC_ADLIB = 1,
    SDL_LAUNCHER_MUSIC_MT32 = 2
};

/* The sound effects the game plays (SDL_PORT_SOUND_* in audio/music.h).
 * Unset, as in settings saved before the choice existed, they follow MT-32
 * music onto the MT-32 and otherwise are the installation's own. */
enum SdlLauncherSound {
    SDL_LAUNCHER_SOUND_UNSET = -1,
    SDL_LAUNCHER_SOUND_DEFAULT = 0, /* Kilrathi Saga digital, DOS AdLib */
    SDL_LAUNCHER_SOUND_ADLIB = 1,
    SDL_LAUNCHER_SOUND_MT32 = 2
};

#define SDL_LAUNCHER_MT32_MODEL_CAPACITY 32

typedef struct SdlLauncherOptions {
    char gameDirectory[SDL_LAUNCHER_DIRECTORY_CAPACITY];
    int fullscreen;
    int language; /* SdlLauncherLanguage */
    int campaign; /* 0: WC2, 1: Special Operations 1, 2: Special Operations 2 */
    int enhancedRenderer;
    int egaDither;
    /* Cockpit text in a finer game font, with the enhanced renderer. */
    int hiResHudFonts;
    /* Spaceflight drawn at the display's refresh rate between the game's
     * steps (src/port/graphics/interpolation.c). */
    int frameInterpolation;
    int balancedDifficulty;
    int cheatMode;
    /* The mouse turns the ship in finer steps than the original's
     * (src/port/input/mouse_steering.c). */
    int smoothMouseSteering;
    int joystickRumble;
    int joystickMode;
    int joystickSource; /* SdlPadSource, used by Custom. */
    int joystickAxes;
    /* Percent of travel, 0 to SDL_JOYSTICK_DEAD_ZONE_MAXIMUM; the original's
     * is SDL_JOYSTICK_DEAD_ZONE_ORIGINAL. */
    int joystickDeadZone;
    int musicDevice;
    int soundDevice;
    int flightFpsHalves; /* SdlLauncherFlightFps */
    /* The player's MT-32 or CM-32L ROMs, and optionally the libmt32emu
     * machine to use (empty: the best one the folder has). */
    char mt32Roms[SDL_LAUNCHER_DIRECTORY_CAPACITY];
    char mt32Model[SDL_LAUNCHER_MT32_MODEL_CAPACITY];
    int netMode; /* SdlLauncherNetMode */
    /* The room code, or the host's address with an optional ":port". */
    char netWhere[SDL_LAUNCHER_NET_WHERE_CAPACITY];
    /* The callsign flown under in co-op; empty for the pilot's own. */
    char netCallsign[SDL_LAUNCHER_NET_CALLSIGN_CAPACITY];
    /* A co-op game's password, for this launch only: empty for none. */
    char netPassword[SDL_LAUNCHER_NET_PASSWORD_CAPACITY];
    /* The mission a room's host started from the launcher, for this launch
     * only: series from 1 and mission from 0; series 0 for the barracks. */
    int netSeries;
    int netMission;
    /* Instance IDs survive enumeration changes while the launcher is open.
     * GUID/path identify the device again if it is unplugged and reconnected. */
    int joystickInstanceId;
    int joystickGuidUnique;
    char joystickGuid[33];
    char joystickPath[SDL_LAUNCHER_DIRECTORY_CAPACITY];
    /* Flight keys and mouse buttons changed in the controls window, one
     * "action=bindings" line each (see src/port/input/keymap.c). */
    char keyBindings[SDL_LAUNCHER_KEY_BINDINGS_CAPACITY];
    /* The Custom joystick mode's bindings, one "control=function" line each
     * (see src/port/input/pad_bindings.h); empty for the defaults. */
    char padBindings[SDL_LAUNCHER_PAD_BINDINGS_CAPACITY];
    /* Bit n: the command line gave g_aSdlOptions[n] (platform/options.c),
     * which takes precedence over the saved settings. */
    unsigned int explicitOptions;
} SdlLauncherOptions;

/* A frame rate as written in the settings and on the command line, "20" or
 * "18.5", in half frames a second; -1 when it is not one. */
static inline int SdlParseFlightFps(const char *text)
{
    int whole = 0;
    int digits = 0;
    int halves;

    while (*text >= '0' && *text <= '9' && digits < 3) {
        whole = whole * 10 + (*text++ - '0');
        digits++;
    }
    if (digits == 0)
        return -1;
    halves = whole * 2;
    if (*text == '.') {
        text++;
        if (*text == '5')
            halves++;
        else if (*text != '0')
            return -1;
        text++;
    }
    if (*text != '\0' || halves < SDL_LAUNCHER_FLIGHT_FPS_MINIMUM ||
        halves > SDL_LAUNCHER_FLIGHT_FPS_MAXIMUM)
        return -1;
    return halves;
}

/* Without a Sound choice, as in settings saved before it existed, the
 * sound effects follow MT-32 music onto the MT-32. */
static inline void SdlResolveLauncherSound(SdlLauncherOptions *options)
{
    if (options->soundDevice == SDL_LAUNCHER_SOUND_UNSET)
        options->soundDevice = options->musicDevice == SDL_LAUNCHER_MUSIC_MT32
            ? SDL_LAUNCHER_SOUND_MT32 : SDL_LAUNCHER_SOUND_DEFAULT;
}

#ifdef __cplusplus
extern "C" {
#endif

/* Accepting also sets the working directory to the selected installation. */
int SdlRunLauncherGui(SdlLauncherOptions *options);
/* Keeps a frame rate set in flight with the launcher's settings, where its
 * Speed choice shows it. */
void SdlSaveLauncherFlightFps(int halves);
/* German UI strings in a player's German DOS WC2.EXE (0 for any other). */
int SdlCountGermanText(const char *path);
/* 1 when the folder has a playable MT-32 or CM-32L ROM pair, describing it;
 * otherwise 0 and the reason (src/port/audio/mt32.c). */
int SdlDescribeMt32Roms(const char *directory, const char *machine,
                        char *text, size_t textSize);
/* The host's folder picker, opened in start: 1 with the chosen folder in
 * path, as UTF-8; 0 when the player cancels; -1 when it fails. */
int SdlRunFolderPicker(const char *start, char *path, size_t size);

#ifdef __cplusplus
}
#endif

#endif

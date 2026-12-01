#include "game.h"

#include "video_internal.h"
#include "slint/launcher_api.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
extern __declspec(dllimport) BOOL __stdcall ImmDisableIME(DWORD threadId);
#endif

static jmp_buf g_stSdlCutsceneExit;
static int g_bSdlCutsceneExitArmed;

static const char *const g_apszSdlLauncherJoystickModes[] = {
    "original", "4button-2axis", "4button-4axis", "custom", "steam-deck"
};

static const char *const g_apszSdlLauncherMusic[] = {
    "default", "adlib", "mt32"
};

static const char *const g_apszSdlLauncherSound[] = {
    "default", "adlib", "mt32"
};

/* --mt32-check waits for every option, so a later --mt32-roms counts. */
static int g_bSdlMt32CheckRequested;

static const char *const g_apszSdlLauncherJoystickAxes[] = {
    "twin-stick-roll", "twin-stick-yaw", "hotas-yaw", "hotas-roll",
    "linear-throttle", "rudder-yaw", "rudder-roll"
};

static int SdlFindLauncherChoice(const char *name,
                                    const char *const *choices,
                                    size_t choiceCount)
{
    size_t choice;

    choice = 0;
    while (choice < choiceCount) {
        if (strcmp(name, choices[choice]) == 0)
            return (int)choice;
        choice++;
    }
    return 0;
}

/* The game later changes into GAMEDAT, so keep the ROM folder absolute. */
static int SdlSetMt32RomArgument(const char *directory, SdlLauncherOptions *options)
{
    char current[PATH_MAX];

    if (directory[0] == '\0')
        return 0;
    if (directory[0] == '/' || directory[0] == '\\' ||
        (directory[0] != '\0' && directory[1] == ':'))
        return SDL_strlcpy(options->mt32Roms, directory, sizeof(options->mt32Roms)) <
            sizeof(options->mt32Roms);
    return GetCurrentDirectoryA(sizeof(current), current) &&
        SDL_snprintf(options->mt32Roms, sizeof(options->mt32Roms), "%s/%s", current,
                     directory) < (int)sizeof(options->mt32Roms);
}

void SdlFinishCutsceneOnly(void)
{
    if (g_bSdlCutsceneExitArmed != 0)
        longjmp(g_stSdlCutsceneExit, 1);
}

static void SdlRunGameApplication(int argumentCount, char **arguments)
{
    if (g_bSdlCutsceneOnly != 0 &&
        setjmp(g_stSdlCutsceneExit) != 0) {
        g_bSdlCutsceneExitArmed = 0;
        return;
    }
    g_bSdlCutsceneExitArmed = g_bSdlCutsceneOnly;
    RunGameApplication((short)(argumentCount - 1), arguments);
    g_bSdlCutsceneExitArmed = 0;
}

static int SdlParsePortArguments(int *argumentCount, char **arguments,
                                    int *useEnhancedRenderer,
                                    int *cutsceneOnly,
                                    int *useLauncherGui,
                                    SdlLauncherOptions *launcherOptions)
{
    char *argument;
    int argumentIndex;
    int outputArgumentIndex;

    outputArgumentIndex = 1;
    *useEnhancedRenderer = 0;
    *cutsceneOnly = 0;
    *useLauncherGui = *argumentCount == 1;
    g_bSdlBalancedDifficulty = 0;
    argumentIndex = 1;
    while (argumentIndex < *argumentCount) {
        argument = arguments[argumentIndex];
        if (strcmp(argument, "--gui") == 0) {
            *useLauncherGui = 1;
        } else if (strncmp(argument, "--campaign=", 11) == 0) {
            if (strcmp(argument + 11, "wc2") && strcmp(argument + 11, "so1") &&
                strcmp(argument + 11, "so2")) {
                fprintf(stderr, "Unknown campaign: %s (expected wc2, so1 or so2)\n",
                        argument + 11);
                return 0;
            }
            launcherOptions->campaign = !strcmp(argument + 11, "so2") ? 2 :
                                        !strcmp(argument + 11, "so1");
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_CAMPAIGN;
        } else if (strncmp(argument, "--language=", 11) == 0) {
            if (strcmp(argument + 11, "en") == 0) {
                launcherOptions->language = SDL_LAUNCHER_LANGUAGE_ENGLISH;
            } else if (strcmp(argument + 11, "es") == 0) {
                launcherOptions->language = SDL_LAUNCHER_LANGUAGE_SPANISH;
            } else if (strcmp(argument + 11, "pl") == 0) {
                launcherOptions->language = SDL_LAUNCHER_LANGUAGE_POLISH;
            } else {
                fprintf(stderr, "Unknown language: %s (expected en, es or pl)\n",
                        argument + 11);
                return 0;
            }
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_LANGUAGE;
        } else if (strcmp(argument, "--fullscreen") == 0 ||
                   strcmp(argument, "--windowed") == 0) {
            launcherOptions->fullscreen = strcmp(argument, "--fullscreen") == 0;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_FULLSCREEN;
        } else if (strcmp(argument, "--enhanced") == 0) {
            *useEnhancedRenderer = 1;
            launcherOptions->enhancedRenderer = 1;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_ENHANCED;
        } else if (strcmp(argument, "--balanced-difficulty") == 0) {
            g_bSdlBalancedDifficulty = 1;
            launcherOptions->balancedDifficulty = 1;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_BALANCED;
        } else if (strcmp(argument, "--cheats") == 0) {
            launcherOptions->cheatMode = 1;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_CHEATS;
        } else if (strcmp(argument, "--cutscene-only") == 0) {
            *cutsceneOnly = 1;
        } else if (strcmp(argument, "--cutscene-only=postflight") == 0) {
            *cutsceneOnly = 2;
        } else if (strcmp(argument, "--joystick-debug") == 0) {
            SdlEnableJoystickDebug();
        } else if (strcmp(argument, "--joystick-rumble") == 0) {
            SdlSetJoystickRumbleEnabled(1);
            launcherOptions->joystickRumble = 1;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_RUMBLE;
        } else if (strncmp(argument, "--joystick-mode=", 16) == 0) {
            if (!SdlSetJoystickMode(argument + 16)) {
                fprintf(stderr, "Unknown joystick mode: %s\n",
                        argument + 16);
                return 0;
            }
            launcherOptions->joystickMode = SdlFindLauncherChoice(
                argument + 16, g_apszSdlLauncherJoystickModes,
                SDL_arraysize(g_apszSdlLauncherJoystickModes));
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_JOYSTICK_MODE;
        } else if (strncmp(argument, "--joystick-axes=", 16) == 0) {
            if (!SdlSetJoystickAxesMode(argument + 16)) {
                fprintf(stderr, "Unknown joystick axes mode: %s\n",
                        argument + 16);
                return 0;
            }
            launcherOptions->joystickAxes = SdlFindLauncherChoice(
                argument + 16, g_apszSdlLauncherJoystickAxes,
                SDL_arraysize(g_apszSdlLauncherJoystickAxes));
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_JOYSTICK_AXES;
        } else if (strncmp(argument, "--joystick-dead-zone=", 21) == 0) {
            char *end;
            long percent = strtol(argument + 21, &end, 10);

            if (end == argument + 21 || *end != '\0' || percent < 0 ||
                percent > SDL_JOYSTICK_DEAD_ZONE_MAXIMUM) {
                fprintf(stderr, "Invalid joystick dead zone: %s (use 0 to %d percent; "
                        "the original is %d).\n", argument + 21,
                        SDL_JOYSTICK_DEAD_ZONE_MAXIMUM, SDL_JOYSTICK_DEAD_ZONE_ORIGINAL);
                return 0;
            }
            SdlSetJoystickDeadZone((int)percent);
            launcherOptions->joystickDeadZone = (int)percent;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_JOYSTICK_DEAD_ZONE;
        } else if (strncmp(argument, "--music=", 8) == 0) {
            int music;

            for (music = 0; music < (int)SDL_arraysize(g_apszSdlLauncherMusic); music++) {
                if (strcmp(argument + 8, g_apszSdlLauncherMusic[music]) == 0)
                    break;
            }
            if (music == (int)SDL_arraysize(g_apszSdlLauncherMusic)) {
                fprintf(stderr, "Unknown music: %s (use default, adlib or mt32)\n",
                        argument + 8);
                return 0;
            }
            launcherOptions->musicDevice = music;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_MUSIC;
        } else if (strncmp(argument, "--sound=", 8) == 0) {
            int sound;

            for (sound = 0; sound < (int)SDL_arraysize(g_apszSdlLauncherSound); sound++) {
                if (strcmp(argument + 8, g_apszSdlLauncherSound[sound]) == 0)
                    break;
            }
            if (sound == (int)SDL_arraysize(g_apszSdlLauncherSound)) {
                fprintf(stderr, "Unknown sound: %s (use default, adlib or mt32)\n",
                        argument + 8);
                return 0;
            }
            launcherOptions->soundDevice = sound;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_SOUND;
        } else if (strncmp(argument, "--flight-fps=", 13) == 0) {
            launcherOptions->flightFpsHalves = SdlParseFlightFps(argument + 13);
            if (launcherOptions->flightFpsHalves < 0) {
                fprintf(stderr, "Invalid spaceflight frame rate: %s "
                        "(8 to 32, in half steps)\n", argument + 13);
                return 0;
            }
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_FLIGHT_FPS;
        } else if (strncmp(argument, "--mt32-roms=", 12) == 0) {
            if (!SdlSetMt32RomArgument(argument + 12, launcherOptions)) {
                fprintf(stderr, "Invalid MT-32 ROM folder: %s\n", argument + 12);
                return 0;
            }
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_MT32_ROMS;
            /* A ROM folder alone asks for the MT-32. */
            if (!(launcherOptions->explicitOptions & SDL_LAUNCHER_EXPLICIT_MUSIC)) {
                launcherOptions->musicDevice = SDL_LAUNCHER_MUSIC_MT32;
                launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_MUSIC;
            }
        } else if (strncmp(argument, "--mt32-model=", 13) == 0) {
            if (SDL_strlcpy(launcherOptions->mt32Model, argument + 13,
                            sizeof(launcherOptions->mt32Model)) >=
                sizeof(launcherOptions->mt32Model)) {
                fprintf(stderr, "Invalid MT-32 model: %s\n", argument + 13);
                return 0;
            }
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_MT32_MODEL;
        } else if (strcmp(argument, "--mt32-check") == 0) {
            g_bSdlMt32CheckRequested = 1;
        } else if (strcmp(argument, "--ega") == 0) {
            launcherOptions->egaDither = 1;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_EGA;
        } else if (strcmp(argument, "--hires-hud") == 0) {
            launcherOptions->hiResHudFonts = 1;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_HIRES_HUD;
        } else if (strcmp(argument, "--interpolate") == 0) {
            launcherOptions->frameInterpolation = 1;
            launcherOptions->explicitOptions |= SDL_LAUNCHER_EXPLICIT_INTERPOLATION;
        } else {
            arguments[outputArgumentIndex++] = argument;
        }
        argumentIndex++;
    }
    *argumentCount = outputArgumentIndex;
    arguments[outputArgumentIndex] = 0;
    return 1;
}

static void SdlInitializeLauncherOptions(SdlLauncherOptions *options)
{
    memset(options, 0, sizeof(*options));
    options->joystickInstanceId = -1;
    options->joystickDeadZone = SDL_JOYSTICK_DEAD_ZONE_ORIGINAL;
    options->soundDevice = SDL_LAUNCHER_SOUND_UNSET;
    options->flightFpsHalves = SDL_LAUNCHER_FLIGHT_FPS_NORMAL;
    if (GetCurrentDirectoryA(sizeof(options->gameDirectory),
                             options->gameDirectory) == 0)
        strcpy(options->gameDirectory, ".");
}

static int SdlOpenLauncherGui(SdlLauncherOptions *options)
{
#ifdef WC2_STATIC_GUI
    return SdlRunLauncherGui(options);
#else
    (void)options;
    fprintf(stderr,
            "The graphical launcher is not included in this build.\n"
            "Build it with 'make modern-gui'.\n");
    return SDL_LAUNCHER_UNAVAILABLE;
#endif
}

static int SdlApplyLauncherOptions(const SdlLauncherOptions *options,
                                      int *useEnhancedRenderer)
{
    if (options->joystickMode < SDL_LAUNCHER_JOYSTICK_ORIGINAL ||
        options->joystickMode >
            SDL_LAUNCHER_JOYSTICK_STEAM_DECK ||
        options->joystickAxes < SDL_LAUNCHER_AXES_TWIN_STICK_ROLL ||
        options->joystickAxes > SDL_LAUNCHER_AXES_RUDDER_ROLL) {
        fprintf(stderr, "The GUI returned invalid joystick options.\n");
        return 0;
    }
    *useEnhancedRenderer = options->enhancedRenderer;
    g_bSdlBalancedDifficulty = options->balancedDifficulty;
    SdlSetJoystickRumbleEnabled(options->joystickRumble);
    SdlSetPreferredJoystick(options->joystickInstanceId,
                             options->joystickGuid, options->joystickPath,
                             options->joystickGuidUnique);
    SdlSetJoystickMode(
        g_apszSdlLauncherJoystickModes[options->joystickMode]);
    if (!SdlSetJoystickSource(options->joystickSource)) {
        fprintf(stderr, "The GUI returned an invalid joystick source.\n");
        return 0;
    }
    SdlSetJoystickAxesMode(
        g_apszSdlLauncherJoystickAxes[options->joystickAxes]);
    SdlSetPadBindings(options->padBindings);
    if (!SdlSetJoystickDeadZone(options->joystickDeadZone)) {
        fprintf(stderr, "Invalid joystick dead zone.\n");
        return 0;
    }
    SdlSetKeyBindings(options->keyBindings);
    return 1;
}

/* The video code presents a 4:3 picture, so the window opens at that shape:
 * three times the 320x240 frame, or twice where the desktop is too short for
 * that and a title bar. */
static void SdlGetInitialWindowSize(int *width, int *height)
{
    SDL_Rect usable;
    int scale;

    scale = 3;
    if (SDL_GetDisplayUsableBounds(0, &usable) == 0 &&
        usable.h < 240 * scale + 64)
        scale = 2;
    *width = 320 * scale;
    *height = *width * SDL_DISPLAY_ASPECT_HEIGHT / SDL_DISPLAY_ASPECT_WIDTH;
}

static void SdlApplyLegacyArguments(int argumentCount, char **arguments)
{
    const char *argument;
    char command;
    int argumentIndex;

    argumentIndex = 1;
    while (argumentIndex < argumentCount) {
        argument = arguments[argumentIndex];
        if (strcmp(argument, "$#SAGA.EXE") == 0)
            g_bApplicationControllerActive = 1;
        command = argument[0] == '-' ? argument[1] : argument[0];
        switch (command) {
        case 'b':
            *(unsigned char *)&g_bPlayerCollisionEnabled = 0;
            break;
        case 'c':
            g_bCockpitEnabled = 0;
            break;
        case 'f':
            g_bShowFrameRate = 1;
            break;
        case 'k':
            *(unsigned char *)&g_bPlayerDamageEnabled = 0;
            break;
        case 'q':
            g_bConfigQuickModeEnabled = 0;
            break;
        default:
            break;
        }
        argumentIndex++;
    }
}

int main(int argumentCount, char **arguments)
{
    SDL_Window *window;
    Uint32 windowFlags;
    int windowWidth;
    int windowHeight;
    int cutsceneOnly;
    int launcherGuiImplicit;
    int launcherResult;
    int useEnhancedRenderer;
    int useLauncherGui;
    int usingDosData;
    SdlLauncherOptions launcherOptions;
    char germanExecutable[4096];

    launcherGuiImplicit = argumentCount == 1;
    SdlInitializeLauncherOptions(&launcherOptions);
    if (!SdlParsePortArguments(&argumentCount, arguments,
                                   &useEnhancedRenderer,
                                   &cutsceneOnly,
                                   &useLauncherGui,
                                   &launcherOptions))
        return 1;
    if (g_bSdlMt32CheckRequested) {
        char description[PATH_MAX + 256];
        int usable = SdlDescribeMt32Roms(launcherOptions.mt32Roms,
                                         launcherOptions.mt32Model,
                                         description, sizeof(description));

        printf("%s\n", description);
        return usable ? 0 : 1;
    }
    if (useLauncherGui) {
        launcherResult = SdlOpenLauncherGui(&launcherOptions);
        if (launcherResult == SDL_LAUNCHER_UNAVAILABLE &&
            launcherGuiImplicit)
            useLauncherGui = 0;
        else if (launcherResult == SDL_LAUNCHER_CANCELLED)
            return 0;
        else if (launcherResult != SDL_LAUNCHER_ACCEPTED)
            return 1;
        if (useLauncherGui &&
            !SetCurrentDirectoryA(launcherOptions.gameDirectory)) {
            fprintf(stderr, "Unable to enter game directory: %s\n",
                    launcherOptions.gameDirectory);
            return 1;
        }
        if (useLauncherGui &&
            !SdlApplyLauncherOptions(&launcherOptions,
                                     &useEnhancedRenderer))
            return 1;
    }
    /* Without the launcher, the Custom and Steam Deck modes still need their
     * default bindings, for the axis layout the command line gave. */
    if (!useLauncherGui)
        SdlSetPadBindings(launcherOptions.padBindings);
    if (!SdlSelectCampaign(launcherOptions.campaign))
        return 1;
    SdlSetEgaDitherEnabled(launcherOptions.egaDither);
    SdlSetHiResHudFonts(launcherOptions.hiResHudFonts);
    SdlSetFrameInterpolation(launcherOptions.frameInterpolation);
    /* The launcher or the command line chose the music and the sound
     * effects. */
    SdlResolveLauncherSound(&launcherOptions);
    if (launcherOptions.soundDevice < SDL_LAUNCHER_SOUND_DEFAULT ||
        launcherOptions.soundDevice > SDL_LAUNCHER_SOUND_MT32) {
        fprintf(stderr, "Invalid sound selection.\n");
        return 1;
    }
    SdlSetMusicDevice(launcherOptions.musicDevice);
    SdlSetSoundDevice(launcherOptions.soundDevice);
    SdlSetMt32Roms(launcherOptions.mt32Roms, launcherOptions.mt32Model);
    /* Spaceflight's frame rate, which the game's speed follows. */
    if (launcherOptions.flightFpsHalves < SDL_LAUNCHER_FLIGHT_FPS_MINIMUM ||
        launcherOptions.flightFpsHalves > SDL_LAUNCHER_FLIGHT_FPS_MAXIMUM) {
        fprintf(stderr, "Invalid spaceflight frame rate.\n");
        return 1;
    }
    SdlSetFlightFrameRate(launcherOptions.flightFpsHalves);
#ifdef WC2_STATIC_GUI
    /* A rate set in flight is kept for the launcher's Speed choice. */
    SdlSetFlightFpsSaver(SdlSaveLauncherFlightFps);
#endif
    /* A player's German patch for the DOS release brings its own UI text in
     * WC2.EXE; the selectable catalogs translate the English data. */
    if (SdlResolvePath("WC2.EXE", germanExecutable, sizeof(germanExecutable)) &&
        SdlLoadGermanText(germanExecutable) > 0) {
        fprintf(stderr, "Using the German text in WC2.EXE%s.\n",
                launcherOptions.language != SDL_LAUNCHER_LANGUAGE_ENGLISH ?
                    " instead of the selected language" : "");
        atexit(SdlShutdownGermanText);
    }
    if (!SdlSetLanguage(SdlUsingGermanText() ? SDL_LAUNCHER_LANGUAGE_ENGLISH :
                        launcherOptions.language)) {
        fprintf(stderr, "Cannot load translation: %s\n", SDL_GetError());
        return 1;
    }
    atexit(SdlShutdownTranslations);
    if (launcherOptions.cheatMode) {
        /* CheckLauncherAndConfig (0x453C95) uses the same combination for
         * Saga's Cheater setting. Both DOS and Saga data share these flags. */
        g_nOriginDevUnlock = 1;
        g_bPlayerDamageEnabled = 0;
        g_bPlayerCollisionEnabled = 0;
    }
#ifdef _WIN32
    ImmDisableIME((DWORD)-1);
#endif
    g_bSdlCutsceneOnly = cutsceneOnly;
    if (useEnhancedRenderer) {
        SdlSetVideoBackend(
            SDL_VIDEO_BACKEND_GL_SHARP_BILINEAR);
    }
    /* The build defines SDL_MAIN_HANDLED, so tell SDL the process is already
     * up rather than letting it rename main() out from under us. */
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER |
                 SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }

    windowFlags = SDL_WINDOW_RESIZABLE;
    if (launcherOptions.fullscreen)
        windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (!SdlConfigureVideoWindow(&windowFlags)) {
        fprintf(stderr, "SDL video configuration failed: %s\n",
                SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SdlGetInitialWindowSize(&windowWidth, &windowHeight);
    window =
        SDL_CreateWindow("Wing Commander SDL2 port", SDL_WINDOWPOS_CENTERED,
                         SDL_WINDOWPOS_CENTERED, windowWidth, windowHeight,
                         windowFlags);
    if (window == 0) {
        fprintf(stderr, "SDL window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    if (useLauncherGui) {
        /* Slint may create the macOS application before SDL. Cocoa's normal
         * show path does not reactivate an existing application, so transfer
         * focus explicitly when replacing the launcher with the game window. */
        SDL_ShowWindow(window);
        SDL_RaiseWindow(window);
        SDL_PumpEvents();
    }
    if (useEnhancedRenderer)
        fprintf(stderr,
                "Experimental enhanced rendering enabled "
                "(GL sharp bilinear).\n");

    DIBinstall((HWND)window);
    g_10_hMainWindow = (HWND)window;
    SdlStartEventPump();
    CheckLauncherAndConfig();
    usingDosData = SdlUsingDosData();
    if (!SdlInitializeOriginFxAudio(usingDosData)) {
        if (usingDosData) {
            fprintf(stderr, "DOS audio is unavailable.\n");
        } else if (launcherOptions.musicDevice != SDL_LAUNCHER_MUSIC_DEFAULT) {
            fprintf(stderr, "DOS music is unavailable.\n");
        } else if (launcherOptions.soundDevice != SDL_LAUNCHER_SOUND_DEFAULT) {
            fprintf(stderr, "DOS sound effects are unavailable.\n");
        } else {
            fprintf(stderr,
                    "Original orchestral intro music is unavailable.\n");
        }
    }
    SdlApplyLegacyArguments(argumentCount, arguments);
    MonoDebug_install();
    InitializeAudioSystem((HWND)window);
    InitializeAudioStreamer((HWND)window);
    srand((unsigned int)time(0));
    InitGameClockRandomEpoch();
    CreateDebugOverlayConsole(0, (HWND)window, 60, 20);
    g_11_dwGameZeroTime = (unsigned int)time(0);
    g_176_pfnCurrentInputPump = 0;
    SDL_ShowCursor(SDL_DISABLE);
    /* The same sequence WinMain runs once the window exists. */
    g_196_nInputTimerTicks = 0;
    AllocateApplicationScratchBuffer();
    g_bApplicationControllerActive = 1;
    /* RunGameApplication receives the number of arguments after argv[0].
     * Its recovered option loader starts copying at argv[1], then preserves
     * WC2's original one-token lookahead by exposing one fewer argument to
     * the game's parser. */
    SdlRunGameApplication(argumentCount, arguments);
    g_bApplicationShutdownStarted = 1;
    ReleaseApplicationScratchBuffer();
    SdlSetMouseGrab(0);
    SDL_ShowCursor(SDL_ENABLE);
    DestroyGlobalDebugOverlayConsole();
    if ((g_dwStreamerMode & 1) != 0)
        ix_streamer_destroy();
    ServiceAudioStream();
    SdlShutdownOriginFxAudio();

    DIBunInstall();
    SdlShutdownJoysticks();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

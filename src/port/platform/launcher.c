#include "game.h"

#include "graphics/video_internal.h"
#include "launcher/launcher_api.h"
#include "platform/options.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
extern __declspec(dllimport) BOOL __stdcall ImmDisableIME(DWORD threadId);
#endif

static jmp_buf g_stSdlCutsceneExit;
static int g_bSdlCutsceneExitArmed;

/* --mt32-check waits for every option, so a later --mt32-roms counts. */
static int g_bSdlMt32CheckRequested;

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
    int parsed;

    outputArgumentIndex = 1;
    *cutsceneOnly = 0;
    *useLauncherGui = *argumentCount == 1;
    argumentIndex = 1;
    while (argumentIndex < *argumentCount) {
        argument = arguments[argumentIndex];
        if (strcmp(argument, "--gui") == 0) {
            *useLauncherGui = 1;
        } else if (strcmp(argument, "--cutscene-only") == 0) {
            *cutsceneOnly = 1;
        } else if (strcmp(argument, "--cutscene-only=postflight") == 0) {
            *cutsceneOnly = 2;
        } else if (strcmp(argument, "--joystick-debug") == 0) {
            SdlEnableJoystickDebug();
        } else if (strcmp(argument, "--mt32-check") == 0) {
            g_bSdlMt32CheckRequested = 1;
        } else if ((parsed = SdlNetLauncherArgument(argument, launcherOptions)) != 0) {
            if (parsed < 0)
                return 0;
        } else if ((parsed = SdlParseOptionArgument(argument, launcherOptions)) != 0) {
            if (parsed < 0)
                return 0;
        } else {
            arguments[outputArgumentIndex++] = argument;
        }
        argumentIndex++;
    }
    /* A ROM folder alone asks for the MT-32. */
    if (SdlOptionGiven(launcherOptions, SDL_OPTION_FIELD(mt32Roms)) &&
        !SdlOptionGiven(launcherOptions, SDL_OPTION_FIELD(musicDevice))) {
        launcherOptions->musicDevice = SDL_LAUNCHER_MUSIC_MT32;
        SdlMarkOptionGiven(launcherOptions, SDL_OPTION_FIELD(musicDevice));
    }
    /* The joystick options take effect as given; the launcher applies its
     * own when it closes (SdlApplyLauncherOptions). */
    if (SdlOptionGiven(launcherOptions, SDL_OPTION_FIELD(joystickRumble)))
        SdlSetJoystickRumbleEnabled(launcherOptions->joystickRumble);
    if (SdlOptionGiven(launcherOptions, SDL_OPTION_FIELD(joystickMode)))
        SdlSetJoystickMode(SdlOptionChoice(SDL_OPTION_FIELD(joystickMode),
                                           launcherOptions->joystickMode));
    if (SdlOptionGiven(launcherOptions, SDL_OPTION_FIELD(joystickAxes)))
        SdlSetJoystickAxesMode(SdlOptionChoice(SDL_OPTION_FIELD(joystickAxes),
                                               launcherOptions->joystickAxes));
    if (SdlOptionGiven(launcherOptions, SDL_OPTION_FIELD(joystickDeadZone)))
        SdlSetJoystickDeadZone(launcherOptions->joystickDeadZone);
    g_bSdlBalancedDifficulty = launcherOptions->balancedDifficulty;
    *useEnhancedRenderer = launcherOptions->enhancedRenderer;
    *argumentCount = outputArgumentIndex;
    arguments[outputArgumentIndex] = 0;
    return 1;
}

static void SdlInitializeLauncherOptions(SdlLauncherOptions *options)
{
    SdlSetDefaultOptions(options);
    options->joystickInstanceId = -1;
    if (GetCurrentDirectoryA(sizeof(options->gameDirectory),
                             options->gameDirectory) == 0)
        strcpy(options->gameDirectory, ".");
}

int SdlPickFolder(const char *start, char *path, size_t size)
{
#ifdef WC2_STATIC_GUI
    SDL_Window *window = (SDL_Window *)g_10_hMainWindow;
    Uint32 fullscreen = 0;
    int result;

    /* A fullscreen game window can hide the picker. */
    if (window != 0)
        fullscreen = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (fullscreen != 0)
        SDL_SetWindowFullscreen(window, 0);
    result = SdlRunFolderPicker(start, path, size);
    if (fullscreen != 0)
        SDL_SetWindowFullscreen(window, fullscreen);
    if (window != 0)
        SDL_RaiseWindow(window);
    return result;
#else
    (void)start;
    (void)path;
    (void)size;
    return -1;
#endif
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
    const char *joystickMode;
    const char *joystickAxes;

    joystickMode = SdlOptionChoice(SDL_OPTION_FIELD(joystickMode), options->joystickMode);
    joystickAxes = SdlOptionChoice(SDL_OPTION_FIELD(joystickAxes), options->joystickAxes);
    if (joystickMode == NULL || joystickAxes == NULL) {
        fprintf(stderr, "The GUI returned invalid joystick options.\n");
        return 0;
    }
    *useEnhancedRenderer = options->enhancedRenderer;
    g_bSdlBalancedDifficulty = options->balancedDifficulty;
    SdlSetJoystickRumbleEnabled(options->joystickRumble);
    SdlSetPreferredJoystick(options->joystickInstanceId,
                             options->joystickGuid, options->joystickPath,
                             options->joystickGuidUnique);
    SdlSetJoystickMode(joystickMode);
    if (!SdlSetJoystickSource(options->joystickSource)) {
        fprintf(stderr, "The GUI returned an invalid joystick source.\n");
        return 0;
    }
    SdlSetJoystickAxesMode(joystickAxes);
    SdlSetPadBindings(options->padBindings);
    if (!SdlSetJoystickDeadZone(options->joystickDeadZone)) {
        fprintf(stderr, "Invalid joystick dead zone.\n");
        return 0;
    }
    SdlSetKeyBindings(options->keyBindings);
    return SdlNetApplyLauncherOptions(options);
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
    if (!useLauncherGui) {
        /* Without the launcher, the Custom mode and its Steam Deck and Steam
         * Controller presets still need their default bindings, for the axis
         * layout the command line gave. */
        SdlSetPadBindings(launcherOptions.padBindings);
        /* The co-op game the command line chose (--room, --join, --host-game,
         * --password, --callsign), which the launcher applies as it closes. */
        if (!SdlNetApplyLauncherOptions(&launcherOptions))
            return 1;
    }
    if (!SdlSelectCampaign(launcherOptions.campaign))
        return 1;
    SdlSetEgaDitherEnabled(launcherOptions.egaDither);
    SdlSetHiResHudFonts(launcherOptions.hiResHudFonts);
    SdlSetFrameInterpolation(launcherOptions.frameInterpolation);
    SdlSetSmoothMouseSteering(launcherOptions.smoothMouseSteering);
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
    /* The arguments after argv[0]; the option loader shows the game's parser
     * one fewer, as WC2's one-token lookahead expects. */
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

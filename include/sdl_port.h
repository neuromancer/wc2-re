/* SDL2 host declarations used only by the native port. */
#ifndef SDL_PORT_H
#define SDL_PORT_H

#ifndef SDL_PORT
#error "sdl_port.h is only for the SDL_PORT build"
#endif

#include <SDL.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef _WIN32
#include <conio.h>
#include <direct.h>
#include <io.h>
#else
#include <sys/types.h>
#include <unistd.h>
#endif

/* Keep the widths of Win32 scalar types even on LP64 hosts. */
typedef uint8_t BYTE;
typedef uint8_t BOOLEAN;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint32_t UINT;
typedef uint32_t COLORREF;
typedef int BOOL;
typedef int HRESULT;

typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;

typedef void *HANDLE;
typedef void *HINSTANCE;
typedef void *HWND;
typedef void *HDC;
typedef void *HCURSOR;
typedef void *HHOOK;
typedef void *HKEY;
typedef void *LPVOID;
typedef void *LPDIRECTSOUND;
typedef void *LPDIRECTSOUNDBUFFER;

typedef char *LPSTR;
typedef const char *LPCSTR;
typedef BYTE *LPBYTE;
typedef void (*LPTIMECALLBACK)(UINT, UINT, DWORD, DWORD, DWORD);
typedef DWORD (*LPTHREAD_START_ROUTINE)(LPVOID);
typedef void (*SdlAudioMixer)(void *, unsigned int);

struct DiskFileRecord;
struct PacketSectionHandle;
struct ScreenViewportGeometry;
struct Viewport;
typedef struct SdlOriginFxPlayer SdlOriginFxPlayer;

typedef struct GUID {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} GUID;
typedef GUID *LPGUID;

typedef union LARGE_INTEGER {
    struct {
        DWORD LowPart;
        LONG HighPart;
    };
    int64_t QuadPart;
} LARGE_INTEGER;

typedef struct JOYINFO {
    DWORD wXpos;
    DWORD wYpos;
    DWORD wZpos;
    DWORD wButtons;
} JOYINFO;

typedef struct CRITICAL_SECTION {
    SDL_mutex *mutex;
} CRITICAL_SECTION;

/* DirectDraw objects become SDL-owned port objects in the native build. */
typedef struct SdlDirectDraw2 *LPDIRECTDRAW2;
typedef struct SdlDirectDrawSurface *LPDIRECTDRAWSURFACE;
typedef struct SdlDirectDrawPalette *LPDIRECTDRAWPALETTE;

/* The port stands in for a slice of the Win32 API with SDL.  A native Windows
 * host already has kernel32, user32, gdi32, advapi32 and winmm exporting those
 * same names, and its idea of a HANDLE, an HWND or a CRITICAL_SECTION is not
 * the port's, so defining our own would either collide at link time or bind
 * the game to a real entry point that does not understand these structures.
 * Give the port's versions their own names on every host and let the game's
 * Win32 spellings reach them through these macros; the shims below are
 * declared after the renaming, so they carry the prefixed names too. */
#define CloseHandle SdlCloseHandle
#define CreateEventA SdlCreateEventA
#define CreateFileA SdlCreateFileA
#define CreateThread SdlCreateThread
#define DeviceIoControl SdlDeviceIoControl
#define GetCurrentDirectoryA SdlGetCurrentDirectoryA
#define GetCurrentThread SdlGetCurrentThread
#define GetDriveTypeA SdlGetDriveTypeA
#define GetVolumeInformationA SdlGetVolumeInformationA
#define MessageBoxA SdlMessageBoxA
#define QueryPerformanceCounter SdlQueryPerformanceCounter
#define ResetEvent SdlResetEvent
#define SetCurrentDirectoryA SdlSetCurrentDirectoryA
#define SetEvent SdlSetEvent
#define SetThreadPriority SdlSetThreadPriority
#define TextOutA SdlTextOutA
#define WaitForSingleObject SdlWaitForSingleObject
#define timeKillEvent SdlTimeKillEvent
#define timeSetEvent SdlTimeSetEvent
#define DeleteCriticalSection SdlDeleteCriticalSection
#define EnterCriticalSection SdlEnterCriticalSection
#define InitializeCriticalSection SdlInitializeCriticalSection
#define LeaveCriticalSection SdlLeaveCriticalSection
#define RegCloseKey SdlRegCloseKey
#define RegOpenKeyExA SdlRegOpenKeyExA
#define RegQueryValueExA SdlRegQueryValueExA
#define RegSetValueExA SdlRegSetValueExA

#ifdef __cplusplus
extern "C" {
#endif

BOOL CloseHandle(HANDLE handle);
HANDLE CreateEventA(LPVOID security, BOOL manualReset, BOOL initialState,
                    const char *name);
HANDLE CreateFileA(const char *path, DWORD desiredAccess, DWORD shareMode,
                   LPVOID security, DWORD creationDisposition,
                   DWORD flags, HANDLE templateFile);
HANDLE CreateThread(LPVOID attributes, size_t stackSize,
                    LPTHREAD_START_ROUTINE startRoutine, LPVOID parameter,
                    DWORD creationFlags, DWORD *threadId);
BOOL DeviceIoControl(HANDLE device, DWORD controlCode, LPVOID input,
                     DWORD inputBytes, LPVOID output, DWORD outputBytes,
                     DWORD *returnedBytes, LPVOID overlapped);
DWORD GetCurrentDirectoryA(DWORD size, char *path);
UINT GetDriveTypeA(const char *root);
BOOL GetVolumeInformationA(const char *root, char *volume,
                           DWORD volumeSize, DWORD *serial,
                           DWORD *maximumComponentLength, DWORD *flags,
                           char *filesystem, DWORD filesystemSize);
int MessageBoxA(HWND window, const char *text, const char *title,
                UINT type);
BOOL QueryPerformanceCounter(LARGE_INTEGER *counter);
BOOL ResetEvent(HANDLE event);
BOOL SetCurrentDirectoryA(const char *path);
BOOL SetEvent(HANDLE event);
BOOL SetThreadPriority(HANDLE thread, int priority);
BOOL TextOutA(HDC dc, int x, int y, const char *text, int length);
DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds);
HANDLE GetCurrentThread(void);
UINT timeKillEvent(UINT timerId);
UINT timeSetEvent(UINT delay, UINT resolution, LPTIMECALLBACK callback,
                  DWORD user, UINT eventType);
void DeleteCriticalSection(CRITICAL_SECTION *criticalSection);
void EnterCriticalSection(CRITICAL_SECTION *criticalSection);
void InitializeCriticalSection(CRITICAL_SECTION *criticalSection);
void LeaveCriticalSection(CRITICAL_SECTION *criticalSection);

DWORD RegCloseKey(HKEY key);
DWORD RegOpenKeyExA(HKEY root, const char *subkey, DWORD options,
                    DWORD access, HKEY *result);
DWORD RegQueryValueExA(HKEY key, const char *name, DWORD *reserved,
                       DWORD *type, BYTE *data, DWORD *size);
DWORD RegSetValueExA(HKEY key, const char *name, DWORD reserved,
                     DWORD type, const BYTE *data, DWORD size);

DWORD SdlGetTicks(void);
int SdlGetAsyncKeyState(int virtualKey);
void SdlSetKeyboardSnapshot(const Uint8 *keys);
int SdlStartAudio(SdlAudioMixer mixer,
                     CRITICAL_SECTION *criticalSection,
                     unsigned int *tick);
void SdlStopAudio(void);
void SdlOutputDebugString(const char *text);
void SdlPumpEvents(void);
int SdlServiceAutopilotInput(int allowSkip);
int SdlAutopilotSequenceRunning(void);
/* Spaceflight's frame rate cap, which the game's speed follows, in half
 * frames a second: 40 (20 FPS) by default, 16 to 64 (8 to 32 FPS). It also
 * sets RunSpaceFlight's frame timer so that the cap alone sets the pace. */
void SdlSetFlightFrameRate(int halves);
/* Keeps the rate the player sets in flight with [ and ], in half frames a
 * second; the GUI launcher saves it with its settings. */
void SdlSetFlightFpsSaver(void (*saver)(int halves));
void SdlPaceTitleFrame(int ticks);
int SdlConfirmContinueOverwrite(void);
extern int g_bSdlCutsceneOnly;
extern int g_bSdlBalancedDifficulty;
short SdlGetBalancedCollisionRadius(short object);
void SdlSetMouseGrab(int enabled);
void SdlDrawViewportStatic(struct Viewport *viewport, int effect,
                              unsigned short colour);
void SdlSuspendMouseGrab(void);
void SdlResumeMouseGrab(void);
/* Mouse steering's centre, the reticle (events.c, issue #72). */
void SdlCentreFlightMouse(void);
void SdlFlightMouseOffset(short x, short y, short *dx, short *dy);
int SdlCanDrawMenuCursor(void);
void SdlShowFrameRateText(const char *text);
int SdlInitializeVideo(SDL_Window *window);
int SdlPresentIndexedFrame(const unsigned char *pixels,
                              const unsigned char *palette);
void SdlBeginSpaceFrame(
    const struct ScreenViewportGeometry *geometry, int viewportMode,
    int fullViewportCopy, unsigned char clearColour);
void SdlCompleteSpaceFrame(void);
void SdlCancelSpaceFrame(void);
/* Spaceflight frame interpolation (src/port/graphics/interpolation.c). */
void SdlSetFrameInterpolation(int enabled);
void SdlResetFrameInterpolation(void);
void SdlCaptureFlightPoses(void);
void SdlSnapshotFlightChildren(int drawObjects);
void SdlCaptureFlightView(void);
void SdlDeferFlightFrame(int flightLoop);
int SdlFlightFrameDeferred(void);
int SdlDrawingInterpolatedFrame(void);
int SdlKeepStepShipView(short obj);
void SdlDrawInterpolatedFlightFrame(int alpha);
void SdlPresentInterpolatedFlightFrames(DWORD deadline, long interval);
void SdlSetThrusterScreenPosition(short object, float x, float y);
void SdlGetThrusterScreenPosition(short object, float *x, float *y);
void SdlSetObjectScreenScale(short object, short gameScale, double exactScale);
float SdlGetObjectScreenScale(short object, short gameScale);
int SdlRecordSpaceSprite(
    const struct Viewport *viewport, float x, float y,
    unsigned char *shape, short frame, short angle, float scale,
    short flip);
int SdlSetCursorPosition(int x, int y);
BOOL SdlReadJoystick(unsigned int device, JOYINFO *information);
BOOL SdlReadJoystickAxisRange(unsigned int device,
                                 unsigned int *xMinimum,
                                 unsigned int *xMaximum,
                                 unsigned int *yMinimum,
                                 unsigned int *yMaximum);
int SdlSetJoystickMode(const char *name);
int SdlSetJoystickSource(int source);
int SdlSetJoystickAxesMode(const char *name);
/* Custom buttons, hats and axes, serialized as control=function lines. */
void SdlSetPadBindings(const char *bindings);
const Uint8 *SdlPadKeyboardState(const Uint8 *keys);
void SdlQueuePadKeyPress(SDL_Scancode key, Uint16 modifiers);
void SdlSetPreferredJoystick(SDL_JoystickID instanceId,
                                 const char *guid, const char *path,
                                 int guidUnique);
int SdlHasPreferredJoystick(void);
/* The joystick dead zone, a percentage of travel (src/port/input/joystick_calibration.h). */
int SdlSetJoystickDeadZone(int percent);
short SdlGetJoystickDeadZoneSteps(void);
int SdlAcceptJoystickCalibration(short device,
                                 unsigned short minimumX, unsigned short minimumY,
                                 unsigned short maximumX, unsigned short maximumY,
                                 unsigned short centreX, unsigned short centreY);
void SdlRestoreJoystickCalibration(unsigned short minimumX, unsigned short minimumY,
                                   unsigned short maximumX, unsigned short maximumY,
                                   short horizontalRange, short verticalRange);
struct InputDeviceSample;
void SdlShapeJoystickDeadZone(struct InputDeviceSample *sample);
void SdlEnableJoystickDebug(void);
void SdlSetJoystickRumbleEnabled(int enabled);
void SdlLogJoystickEvent(const SDL_Event *event);
int SdlGetCommunicationMenuSelection(void);
void SdlQueueJoystickWeaponRumble(int weaponType);
void SdlQueueJoystickDamageRumble(int damage);
void SdlQueueJoystickCollisionRumble(int collisionSpeed);
void SdlApplyJoystickFlightControls(void);
void SdlSteerWithHeldKeys(void);
/* The afterburner, guns and throttle keys held in flight (events.c). */
void SdlSustainHeldFlightKeys(int controlHeld);
void SdlEndJoystickSpaceflight(void);
/* WC2 is flying and reading its flight controls (not a menu or the map). */
int SdlSpaceflightInputActive(void);
/* Keyboard and mouse rebinding (keymap.c): the launcher's changed bindings,
 * one "action=bindings" line each. */
void SdlSetKeyBindings(const char *bindings);
void SdlKeymapInvalidate(void);
/* The key the game should see for a key event, and in *modifiers the
 * modifiers it should see with it; SDL_SCANCODE_UNKNOWN drops the event. */
SDL_Scancode SdlKeymapTranslateKey(SDL_Scancode key, Uint16 *modifiers, int pressed);
/* The keys the game should see held, given the keys that are. */
const Uint8 *SdlKeymapKeyboardState(const Uint8 *keys);
/* 1 or 0 when the full-screen keys were changed, -1 when they were not. */
int SdlKeymapFullscreenShortcut(SDL_Scancode key, Uint16 modifiers);
/* In flight, whether an action the player bound takes this key press. */
int SdlKeymapBindsKey(SDL_Scancode key, Uint16 modifiers);
/* Mouse rebinding, in flight: whether the bindings use the mouse; whether a
 * button is one of the game's own two; the game's two buttons as the bound
 * buttons press them; and the key, with its modifiers, that another bound
 * button or a wheel step presses. */
int SdlKeymapMouseActive(void);
int SdlKeymapIsGameButton(Uint8 button);
void SdlKeymapGameButtons(Uint32 buttons, int *primary, int *secondary);
SDL_Scancode SdlKeymapMouseKey(Uint8 button, Uint16 *modifiers);
SDL_Scancode SdlKeymapWheelKey(int direction, Uint16 *modifiers);
void SdlHandleJoystickButtonEvent(SDL_JoystickID instanceId,
                                      int button, int pressed,
                                      int controllerEvent);
/* A mapped controller's trigger axis: in flight RT presses A and LT B. */
void SdlHandleJoystickTriggerEvent(SDL_JoystickID instanceId, Uint8 axis,
                                   Sint16 value);
void SdlHandleJoystickHatEvent(SDL_JoystickID instanceId,
                                  Uint8 hat, Uint8 value);
void SdlHandleJoystickDeviceEvent(Uint32 type, Sint32 which);
void SdlSleep(DWORD milliseconds);
void SdlStartEventPump(void);
void SdlShutdownJoysticks(void);
void SdlShutdownVideo(void);
int SdlTranslateScanCode(SDL_Scancode scanCode);
void SdlWaitForVerticalBlank(void);
int SdlUsingDosData(void);
extern int g_nSdlCampaign;
extern short g_bSdlScriptedDeath;
int SdlIsDepartingCommContact(short ship);
/* Fixes of the original's own bugs, shared by WC2 and both expansions in
 * their DOS and Kilrathi Saga releases (src/port/game/campaign.c, issue #9). */
void SdlLimitShipCloak(short ship);
int SdlShipCloakRecharged(short ship);
void SdlResetShipCloakRecharge(short ship);
int SdlObjectiveIsPendingReturn(short objective);
void SdlNoteQueuedSceneNavPoint(int mode);
int SdlQueuedSceneIsHere(void);
/* Ships sent home (src/port/game/campaign.c). */
void SdlLandShipAtHome(short obj);
void SdlReachAbsentHome(short obj);
/* Fixes of the star-system jumps (src/port/game/campaign.c). */
int SdlStarSystemJumpHasDestination(void);
int SdlShipAvoidsCollisions(short obj);
void SdlFreeObjectForJumpFlash(short ship);
int SdlShipViewCount(short resourceType);
short SdlUnclaimedShapeSlot(short slot);
const char *SdlCampaignPath(const char *path);
int SdlSelectCampaign(int campaign);
int SdlTryImportExpansionPilot(void);
/* WC1's saved games for the personnel database's transfer (issue #71). */
char *SdlLegacyGameDataPath(int dosVersion);
int SdlFindLegacyGameData(int dosVersion, const char *preferences,
                          const char *install, char *result, size_t size);
int SdlClipViewportCopy(struct Viewport *source, struct Viewport *destination);
int SdlPatchPacketSection(const char *filename, short section,
                          struct PacketSectionHandle *handle);
int SdlLoadTranslationCatalog(const char *path);
int SdlSetLanguage(int language);
void SdlShutdownTranslations(void);
char *SdlTranslateText(const char *context, const char *source);
/* A player's German DOS WC2.EXE, from the German patch for the DOS release. */
int SdlLoadGermanText(const char *path);
int SdlCountGermanText(const char *path);
int SdlUsingGermanText(void);
void SdlShutdownGermanText(void);
int SdlTranslatePacketSection(const char *filename, short section,
                              struct PacketSectionHandle *handle);
void SdlExpandCutsceneText(const unsigned char *source, char *destination);
short SdlCinematicFontCharacter(short character);
int SdlDecompressOriginLzw(const unsigned char *source,
                              size_t sourceSize,
                              unsigned char *destination,
                              size_t destinationSize,
                              size_t *writtenSize);
/* DrawFontGlyph's and CopyViewportContents's hooks for the enhanced
 * renderer's hi-res HUD text. */
void SdlResetHiResHudFont(void);
int SdlBeginHiResGlyph(const struct Viewport *view, int cursorX, int y,
                       int width, int height, unsigned char character,
                       unsigned char colour, unsigned char background,
                       int centered);
void SdlEndHiResGlyph(void);
void SdlCopyHiResGlyphs(const struct Viewport *source,
                        const struct Viewport *destination);
int SdlExtractOriginPacketSection(const unsigned char *archive,
                                     size_t archiveSize,
                                     unsigned int sectionIndex,
                                     unsigned char **section,
                                     size_t *sectionSize);
SdlOriginFxPlayer *SdlCreateOriginFxPlayer(
    const unsigned char *midi, size_t midiSize,
    const unsigned char *timbres, size_t timbreSize);
SdlOriginFxPlayer *SdlCreateOriginFxSoundPlayer(
    const unsigned char *records, unsigned int recordCount,
    const unsigned char *timbres, size_t timbreSize);
void SdlDestroyOriginFxPlayer(SdlOriginFxPlayer *player);
int SdlOriginFxPlayerFinished(const SdlOriginFxPlayer *player);
unsigned int SdlOriginFxPlayerSequencePosition(
    const SdlOriginFxPlayer *player);
void SdlLeaveOriginFxSongAtLoop(SdlOriginFxPlayer *player);
void SdlSetOriginFxMusicBranch(SdlOriginFxPlayer *player, int branch);
int SdlPlayOriginFxSoundEffect(
    SdlOriginFxPlayer *player, unsigned int soundNumber,
    int volume, int pan, int tag, int priority);
void SdlStopOriginFxSoundEffects(SdlOriginFxPlayer *player);
void SdlMixOriginFxSoundEffects(
    SdlOriginFxPlayer *player, short *samples,
    unsigned int frameCount, unsigned int gain);
void SdlRenderOriginFxPlayer(SdlOriginFxPlayer *player,
                                short *samples,
                                unsigned int frameCount,
                                unsigned int gain);
void SdlMixOriginFxPlayer(SdlOriginFxPlayer *player,
                             short *samples,
                             unsigned int frameCount,
                             unsigned int gain);
/* Roland MT-32 output through Munt's libmt32emu (src/port/audio/mt32.c). */
typedef struct SdlMt32Synth SdlMt32Synth;
/* The folder holding the player's ROMs and, optionally, a libmt32emu
 * machine id such as "mt32_1_07" (empty: the best the folder has). */
void SdlSetMt32Roms(const char *directory, const char *machine);
const char *SdlGetMt32RomDirectory(void);
const char *SdlGetMt32Machine(void);
/* 1 when the folder has a playable control and PCM ROM pair, describing
 * it; otherwise 0 and the reason. */
int SdlDescribeMt32Roms(const char *directory, const char *machine,
                        char *text, size_t textSize);
SdlMt32Synth *SdlCreateMt32Synth(unsigned int sampleRate,
                                 const unsigned char *timbres,
                                 size_t timbreSize,
                                 const unsigned char *records,
                                 unsigned int recordCount);
void SdlDestroyMt32Synth(SdlMt32Synth *synth);
/* WC2.EXE's sequencer on the MT-32: a channel event of the music, a raw
 * controller for channel 1-16, the start and the end of a song. */
void SdlMt32MusicEvent(SdlMt32Synth *synth, unsigned int status,
                       unsigned int data1, unsigned int data2);
void SdlMt32Controller(SdlMt32Synth *synth, unsigned int channel,
                       unsigned int controller, unsigned int value);
void SdlMt32RewindSong(SdlMt32Synth *synth);
void SdlMt32StopSong(SdlMt32Synth *synth);
/* Music and effects volumes, 256 being full. */
void SdlSetMt32Volumes(SdlMt32Synth *synth, int musicVolume, int effectsVolume);
int SdlStartMt32Effect(SdlMt32Synth *synth, unsigned int soundNumber, int volume,
                       int pan, int id, int priority);
void SdlStopMt32Effects(SdlMt32Synth *synth);
void SdlMixMt32(SdlMt32Synth *synth, short *samples, unsigned int frameCount,
                int addToOutput, void (*stepMusic)(void *context), void *context);
/* A song that drives an MT-32 instead of the OPL2, stepped a frame at a
 * time by SdlMixMt32; 0 once it has ended. */
SdlOriginFxPlayer *SdlCreateOriginFxMt32Player(
    const unsigned char *midi, size_t midiSize, SdlMt32Synth *synth);
int SdlStepOriginFxPlayer(SdlOriginFxPlayer *player);
/* The music the player chose: the installation's own (Kilrathi Saga
 * streams, or DOS AdLib), or the DOS scores on an AdLib or an MT-32. */
enum {
    SDL_PORT_MUSIC_INSTALLED = 0,
    SDL_PORT_MUSIC_ADLIB = 1,
    SDL_PORT_MUSIC_MT32 = 2
};
void SdlSetMusicDevice(int device);
int SdlGetMusicDevice(void);
/* The sound effects the player chose, apart from the music: the
 * installation's own (Kilrathi Saga's digital effects, or DOS AdLib), or
 * the DOS effects on an AdLib or an MT-32. */
enum {
    SDL_PORT_SOUND_INSTALLED = 0,
    SDL_PORT_SOUND_ADLIB = 1,
    SDL_PORT_SOUND_MT32 = 2
};
void SdlSetSoundDevice(int device);
int SdlInitializeOriginFxAudio(int usingDosData);
int SdlUsingOriginFxMusic(void);
int SdlUsingOriginFxSoundEffects(void);
int SdlHandlesGameSoundEffects(void);
/* WC2's DOS music commands (module 003 MusicCommand, 062 PlaySongNow and
 * QueueNextSong) for MUSIC.A00 tracks. */
int SdlOriginFxMusicCommand(int track, int command);
void SdlPlayOriginFxMusicNow(int track);
void SdlLeaveOriginFxMusicAtLoop(void);
void SdlStopOriginFxMusic(void);
void SdlMixOriginFxAudio(short *samples, unsigned int frameCount);
int SdlOriginalTitleMusicReady(void);
int SdlStartOriginalTitleMusic(void);
int SdlOriginalTitleSequenceAvailable(void);
void SdlRunSelectedCampaignCutscene(void);
void SdlFinishCutsceneOnly(void);
struct FixedVector;
int SdlSoundEffectPan(const struct FixedVector *direction);
int SdlPlayGameSoundEffect(int soundNumber, int sourceObject,
                              int looping);
void SdlPlayWaveWithPan(const char *filename, int looping,
                           int volume, int pan);
void SdlServiceOriginFxMusic(void);
void SdlStopDosSoundEffects(void);
void SdlShutdownOriginFxAudio(void);
void SdlCompleteDosInstallTable(struct DiskFileRecord *records);

#define GetTickCount SdlGetTicks
#define GetAsyncKeyState SdlGetAsyncKeyState
#define OutputDebugString SdlOutputDebugString
#define OutputDebugStringA SdlOutputDebugString
#define SetCursorPos SdlSetCursorPosition
#define Sleep SdlSleep
#define timeGetTime SdlGetTicks

int SdlChangeDirectory(const char *path);
const char *SdlDescribeWorkingDirectory(void);
int SdlUnlink(const char *path);
int SdlResolvePath(const char *path, char *resolved,
                      unsigned long resolvedSize);
int SdlOpen(const char *path, int flags, ...);

#ifdef _WIN32
FILE *SdlFopen(const char *path, const char *mode);
#endif

#define VK_CLEAR 0x0c
#define VK_ESCAPE 0x1b
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_F1 0x70
#define VK_F12 0x7b
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_INSERT 0x2d
#define VK_DELETE 0x2e
/* WC2 reads five more virtual keys than WC1 did: the numeric-keypad
 * speed controls and the two acknowledgement keys. */
#define VK_RETURN 0x0d
#define VK_SPACE 0x20
#define VK_NUMLOCK 0x90
#define VK_ADD 0x6b
#define VK_SUBTRACT 0x6d

#ifndef _WIN32
long SdlFileLength(int file);
char *SdlItoa(int value, char *text, int radix);
char *SdlLtoa(long value, char *text, int radix);
char *SdlUltoa(unsigned long value, char *text, int radix);
char *SdlStrupr(char *text);

/* MSVC's directory walk.  WC2 uses it to enumerate saved games and pilot
 * files; the shim wraps opendir/readdir and fills in the fields the game
 * actually reads. */
struct _finddata_t {
    unsigned int attrib;
    long time_create;
    long time_access;
    long time_write;
    long size;
    char name[260];
};

long SdlFindFirst(const char *pattern, struct _finddata_t *found);
int SdlFindNext(long handle, struct _finddata_t *found);
int SdlFindClose(long handle);

#else
intptr_t SdlFindFirst(const char *pattern, struct _finddata_t *found);
int SdlFindNext(intptr_t handle, struct _finddata_t *found);
int SdlFindClose(intptr_t handle);
#ifndef SDL_NATIVE_CRT_SEARCH
#undef _findfirst
#undef _findnext
#undef _findclose
#define _findfirst SdlFindFirst
#define _findnext SdlFindNext
#define _findclose SdlFindClose
#endif
#endif

/* None of what follows is POSIX-specific: a Windows host needs it too.  The
 * pointer widening is LLP64 there rather than LP64, and MinGW's C library
 * makes no more sense of MSVC's format modifiers than any other. */

/* The object-type records on disk are laid out the way the original's
 * ObjectTypeData is: 0xF3 bytes with four-byte pointer slots.  Anywhere a
 * pointer is wider than that, a packet cannot be read straight into one --
 * see SdlLoadObjectTypeRecord. */
struct ObjectTypeData;
void SdlLoadObjectTypeRecord(char *fileName, short section,
                                struct ObjectTypeData *record);

/* Console input.  There is no console under SDL on any host: MinGW does have
 * getch, but it would block a windowed game on console input that never
 * arrives.  The acknowledgement key wait goes to the event pump instead. */
int SdlGetChar(void);

/*  INPUT_TRACE=1 turns these on; they are silent otherwise.  Used to trace
 * input and firing through the port without disturbing the reference build. */
int SdlTraceEnabled(void);
void SdlTracef(const char *format, ...);

/* MSVC's far/near pointer size modifiers ("%Fs", "%Fp") are a no-op in a flat
 * model, but a modern compiler reads the F as a conversion of its own and
 * consumes an argument for it, which shifts every value after it.  These
 * wrappers rewrite the format and hand the rest to the C library unchanged. */
int SdlPrintf(const char *format, ...);
int SdlFprintf(FILE *stream, const char *format, ...);
int SdlSnprintf(char *buffer, size_t size, const char *format, ...);
int SdlVsnprintf(char *buffer, size_t size, const char *format,
                    va_list arguments);

#ifdef __cplusplus
}
#endif

#define _open SdlOpen
#define _unlink SdlUnlink
#define _chdir SdlChangeDirectory
/* Several units call the DOS-era names (the original link resolved them
 * through OLDNAMES.LIB); they share the implementations above. */
#define open SdlOpen
#define unlink SdlUnlink

#ifdef _WIN32
#define fopen SdlFopen
/* The Windows CRT exports the underscore spelling of this DOS-era name. */
#define ultoa _ultoa
#else
#define _close close
#define _read read
#define _write write
#define _lseek lseek
#define _filelength SdlFileLength
#define _cprintf printf
#define _itoa SdlItoa
#define itoa SdlItoa
#define _ltoa SdlLtoa
#define _ultoa SdlUltoa
#define _strupr SdlStrupr
#define filelength SdlFileLength
#define ltoa SdlLtoa
#define ultoa SdlUltoa
#define strupr SdlStrupr
#define _findfirst SdlFindFirst
#define _findnext SdlFindNext
#define _findclose SdlFindClose
#endif

#define getch SdlGetChar

#define CREATE_ALWAYS 2
#define DRIVE_CDROM 5
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_SUCCESS 0
#define FILE_FLAG_DELETE_ON_CLOSE 0x04000000
#define HKEY_LOCAL_MACHINE ((HKEY)(uintptr_t)1)
#define IDCANCEL 2
#define IDOK 1
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define INFINITE 0xffffffffU
#define KEY_ALL_ACCESS 0x000f003f
#define MB_ICONERROR 0x00000010
#define MB_ICONEXCLAMATION 0x00000030
#define MB_ICONHAND MB_ICONERROR
#define MB_OKCANCEL 0x00000001
#define OPAQUE 2
#define REG_DWORD 4
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define TRANSPARENT 1
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258

#ifndef __cdecl
#define __cdecl
#endif

#ifndef __stdcall
#define __stdcall
#endif

#ifndef __fastcall
#define __fastcall
#endif

#ifndef WINAPI
#define WINAPI
#endif

#ifndef CALLBACK
#define CALLBACK
#endif

#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE 1
#endif

#endif /* SDL_PORT_H */

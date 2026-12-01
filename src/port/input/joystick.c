/* Joysticks and game controllers: the devices in the game's two joystick
 * slots, the joystick modes, and their buttons, hats and axes in flight and
 * elsewhere. The Custom mode's bindings are in pad_controls.c, rumble in
 * rumble.c. */
#include "game.h"
#include "joystick_calibration.h"
#include "joystick_internal.h"
#include "pad_bindings.h"

typedef enum SdlJoystickButton {
    SDL_JOYSTICK_BUTTON_A,
    SDL_JOYSTICK_BUTTON_B,
    SDL_JOYSTICK_BUTTON_X,
    SDL_JOYSTICK_BUTTON_Y,
    SDL_JOYSTICK_BUTTON_LEFT_SHOULDER,
    SDL_JOYSTICK_BUTTON_RIGHT_SHOULDER,
    SDL_JOYSTICK_BUTTON_LEFT_TRIGGER,
    SDL_JOYSTICK_BUTTON_RIGHT_TRIGGER,
    SDL_JOYSTICK_BUTTON_BACK = 8,
    SDL_JOYSTICK_BUTTON_START,
    SDL_JOYSTICK_BUTTON_LEFT_STICK,
    SDL_JOYSTICK_BUTTON_RIGHT_STICK,
    SDL_JOYSTICK_BUTTON_DPAD_UP,
    SDL_JOYSTICK_BUTTON_DPAD_DOWN,
    SDL_JOYSTICK_BUTTON_DPAD_LEFT,
    SDL_JOYSTICK_BUTTON_DPAD_RIGHT
} SdlJoystickButton;

static SdlJoystickDevice g_aSdlJoystickDevices[2];
static int g_bSdlJoystickDebug;
static int g_bSdlJoystickInputStarted;
static int g_bSdlJoystickSpaceflightActive;
static int g_bSdlTwoAxisModifierActive;
static int g_nSdlCommunicationMenuSelection;
static SDL_JoystickID g_nSdlPreferredJoystickInstance = -1;
static SDL_JoystickGUID g_stSdlPreferredJoystickGuid;
static char *g_pszSdlPreferredJoystickPath;
static int g_bSdlPreferredJoystickGuidUnique;
static SdlJoystickMode g_eSdlJoystickMode;
/* A preset mode's source, the Steam Deck or the Steam Controller; Automatic
 * in the other modes. */
static int g_nSdlPadPreset;
static int g_nSdlJoystickSource;
static SdlJoystickAxesMode g_eSdlJoystickAxesMode;

static int g_nSdlJoystickDeadZone = SDL_JOYSTICK_DEAD_ZONE_ORIGINAL;

SdlJoystickDevice *SdlJoystickInSlot(int slot)
{
    return &g_aSdlJoystickDevices[slot];
}

SdlJoystickMode SdlJoystickModeSetting(void)
{
    return g_eSdlJoystickMode;
}

SdlJoystickAxesMode SdlJoystickAxesSetting(void)
{
    return g_eSdlJoystickAxesMode;
}

int SdlPadPreset(void)
{
    return g_nSdlPadPreset;
}

int SdlPadChosenSource(void)
{
    return g_nSdlJoystickSource;
}

int SdlJoystickDebugging(void)
{
    return g_bSdlJoystickDebug;
}

int SdlJoystickInFlight(void)
{
    return g_bSdlJoystickSpaceflightActive;
}

static void SdlCloseJoystick(SdlJoystickDevice *device);
static void SdlRefreshJoysticks(void);

int SdlSetJoystickDeadZone(int percent)
{
    if (percent < 0 || percent > SDL_JOYSTICK_DEAD_ZONE_MAXIMUM)
        return 0;
    g_nSdlJoystickDeadZone = percent;
    return 1;
}

/* LoadJoystickCalibrationFile's dead zone arguments. */
short SdlGetJoystickDeadZoneSteps(void)
{
    return (short)SdlJoystickDeadZoneSteps(g_nSdlJoystickDeadZone);
}

static void SdlRefreshJoysticks(void);

/* A missing joystick samples as 0xffff, a position, not as -1. A joystick
 * chosen in the launcher takes slot 0 (SdlRefreshJoysticks); a calibration
 * for the other slot must not make that one the stick instead. */
int SdlAcceptJoystickCalibration(short device,
                                 unsigned short minimumX, unsigned short minimumY,
                                 unsigned short maximumX, unsigned short maximumY,
                                 unsigned short centreX, unsigned short centreY)
{
    if (device < 0 || device >= 2 ||
        (SdlHasPreferredJoystick() && device != 0))
        return 0;
    SdlRefreshJoysticks();
    return g_aSdlJoystickDevices[device].joystick != 0 &&
        SdlJoystickAxisCalibrationValid(minimumX, centreX, maximumX) &&
        SdlJoystickAxisCalibrationValid(minimumY, centreY, maximumY);
}

void SdlRestoreJoystickCalibration(unsigned short minimumX, unsigned short minimumY,
                                   unsigned short maximumX, unsigned short maximumY,
                                   short horizontalRange, short verticalRange)
{
    SdlJoystickAxis axis;

    SdlCalibrateJoystickAxis(&axis, minimumX, g_1_nJoystickCentreXNumber,
                             maximumX, horizontalRange);
    g_12_nControllerLeftScaleValue = axis.lowScale;
    g_1_nJsRightScaleWord = axis.highScale;
    g_12_nJoystickMinimumXNumber = axis.minimum;
    g_4_nJoystickMaximumXValue = axis.maximum;
    SdlCalibrateJoystickAxis(&axis, minimumY, g_2_nJoystickCentreY,
                             maximumY, verticalRange);
    g_59_nJoystickUpScaleWord = axis.lowScale;
    g_12_nJoystickDownScaleWord = axis.highScale;
    g_2_nJsMinimumY = axis.minimum;
    g_nJoystickMaximumY = axis.maximum;
}

void SdlShapeJoystickDeadZone(InputDeviceSample *sample)
{
    SdlJoystickAxis axis;
    int custom = SdlPadBindingsActive();
    int stickX = 0;
    int stickY = 0;

    axis.centre = g_1_nJoystickCentreXNumber;
    axis.lowScale = g_12_nControllerLeftScaleValue;
    axis.highScale = g_1_nJsRightScaleWord;
    axis.minimum = g_12_nJoystickMinimumXNumber;
    axis.maximum = g_4_nJoystickMaximumXValue;
    sample->x = SdlShapeJoystickPosition(&axis, sample->x,
                                         g_nSdlJoystickDeadZone);
    if (custom) {
        /* Use the existing calibration hook to take the normalized stick
         * for Custom bindings. Retail's subsequent normalization sees the
         * centre, so it cannot also steer with these axes. */
        stickX = SdlJoystickAxisStep(&axis, sample->x, g_nJoystickHorizDeadZone);
        sample->x = axis.centre;
    }
    axis.centre = g_2_nJoystickCentreY;
    axis.lowScale = g_59_nJoystickUpScaleWord;
    axis.highScale = g_12_nJoystickDownScaleWord;
    axis.minimum = g_2_nJsMinimumY;
    axis.maximum = g_nJoystickMaximumY;
    sample->y = SdlShapeJoystickPosition(&axis, sample->y,
                                         g_nSdlJoystickDeadZone);
    if (custom) {
        stickY = SdlJoystickAxisStep(&axis, sample->y, g_nControllerVerticalDeadZoneWord);
        sample->y = axis.centre;
    }
    if (custom)
        SdlSetPadStick(stickX, stickY);
}

int SdlPadSource(void)
{
    return g_nSdlPadPreset != SDL_PAD_SOURCE_AUTO ? g_nSdlPadPreset : g_nSdlJoystickSource;
}

/* Whether the Custom mode binds a joystick's numbered inputs. */
static int SdlPadRawSource(void)
{
    return g_eSdlJoystickMode == SDL_JOYSTICK_CUSTOM &&
        SdlPadSource() == SDL_PAD_SOURCE_JOYSTICK;
}

/* SDL reads a Steam Controller itself only when asked, as Steam usually
 * does; its source asks. */
static void SdlUseSteamControllerDriver(void)
{
    if (g_eSdlJoystickMode == SDL_JOYSTICK_CUSTOM &&
        SdlPadSource() == SDL_PAD_SOURCE_STEAM_CONTROLLER)
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM, "1");
}

int SdlSetJoystickMode(const char *name)
{
    int wasRaw = SdlPadRawSource();
    int slot;

    if (strcmp(name, "original") == 0)
        g_eSdlJoystickMode = SDL_JOYSTICK_ORIGINAL;
    else if (strcmp(name, "4button-2axis") == 0)
        g_eSdlJoystickMode = SDL_JOYSTICK_FOUR_BUTTON_TWO_AXIS;
    else if (strcmp(name, "4button-4axis") == 0)
        g_eSdlJoystickMode = SDL_JOYSTICK_FOUR_BUTTON_FOUR_AXIS;
    else if (strcmp(name, "custom") == 0 || strcmp(name, "steam-deck") == 0 ||
             strcmp(name, "steam-controller") == 0)
        g_eSdlJoystickMode = SDL_JOYSTICK_CUSTOM;
    else
        return 0;
    g_nSdlPadPreset = strcmp(name, "steam-deck") == 0 ? SDL_PAD_SOURCE_STEAM_DECK
        : strcmp(name, "steam-controller") == 0 ? SDL_PAD_SOURCE_STEAM_CONTROLLER
        : SDL_PAD_SOURCE_AUTO;
    SdlUseSteamControllerDriver();
    if (wasRaw != SdlPadRawSource()) {
        for (slot = 0; slot < 2; slot++)
            SdlCloseJoystick(&g_aSdlJoystickDevices[slot]);
        if (g_bSdlJoystickInputStarted)
            SdlRefreshJoysticks();
    }
    return 1;
}

int SdlSetJoystickSource(int source)
{
    int wasRaw = SdlPadRawSource();
    int slot;

    if (source < SDL_PAD_SOURCE_AUTO || source > SDL_PAD_SOURCE_STEAM_CONTROLLER)
        return 0;
    g_nSdlJoystickSource = source;
    SdlUseSteamControllerDriver();
    if (wasRaw != SdlPadRawSource()) {
        for (slot = 0; slot < 2; slot++)
            SdlCloseJoystick(&g_aSdlJoystickDevices[slot]);
        if (g_bSdlJoystickInputStarted)
            SdlRefreshJoysticks();
    }
    return 1;
}

int SdlSetJoystickAxesMode(const char *name)
{
    if (strcmp(name, "twin-stick-roll") == 0)
        g_eSdlJoystickAxesMode =
            SDL_JOYSTICK_AXES_TWIN_STICK_ROLL;
    else if (strcmp(name, "twin-stick-yaw") == 0)
        g_eSdlJoystickAxesMode =
            SDL_JOYSTICK_AXES_TWIN_STICK_YAW;
    else if (strcmp(name, "hotas-yaw") == 0)
        g_eSdlJoystickAxesMode = SDL_JOYSTICK_AXES_HOTAS_YAW;
    else if (strcmp(name, "hotas-roll") == 0)
        g_eSdlJoystickAxesMode = SDL_JOYSTICK_AXES_HOTAS_ROLL;
    else if (strcmp(name, "linear-throttle") == 0)
        g_eSdlJoystickAxesMode =
            SDL_JOYSTICK_AXES_LINEAR_THROTTLE;
    else if (strcmp(name, "rudder-yaw") == 0)
        g_eSdlJoystickAxesMode = SDL_JOYSTICK_AXES_RUDDER_YAW;
    else if (strcmp(name, "rudder-roll") == 0)
        g_eSdlJoystickAxesMode = SDL_JOYSTICK_AXES_RUDDER_ROLL;
    else
        return 0;
    return 1;
}

void SdlEnableJoystickDebug(void)
{
    g_bSdlJoystickDebug = 1;
}

void SdlSetPreferredJoystick(SDL_JoystickID instanceId,
                                 const char *guid, const char *path,
                                 int guidUnique)
{
    g_nSdlPreferredJoystickInstance = instanceId;
    g_stSdlPreferredJoystickGuid = SDL_JoystickGetGUIDFromString(guid);
    SDL_free(g_pszSdlPreferredJoystickPath);
    g_pszSdlPreferredJoystickPath = path[0] != '\0' ? SDL_strdup(path) : 0;
    g_bSdlPreferredJoystickGuidUnique = guidUnique;
}

int SdlHasPreferredJoystick(void)
{
    return g_nSdlPreferredJoystickInstance >= 0;
}

void SdlLogJoystickEvent(const SDL_Event *event)
{
    const char *name;

    if (!g_bSdlJoystickDebug)
        return;

    switch (event->type) {
    case SDL_JOYAXISMOTION:
        printf("SDL joystick %d axis %u = %d\n",
               (int)event->jaxis.which, (unsigned int)event->jaxis.axis,
               (int)event->jaxis.value);
        break;
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP:
        printf("SDL joystick %d button %u %s\n",
               (int)event->jbutton.which,
               (unsigned int)event->jbutton.button,
               event->type == SDL_JOYBUTTONDOWN ? "down" : "up");
        break;
    case SDL_JOYHATMOTION:
        printf("SDL joystick %d hat %u = 0x%02x\n",
               (int)event->jhat.which, (unsigned int)event->jhat.hat,
               (unsigned int)event->jhat.value);
        break;
    case SDL_CONTROLLERAXISMOTION:
        name = SDL_GameControllerGetStringForAxis(
            (SDL_GameControllerAxis)event->caxis.axis);
        printf("SDL controller %d axis %s (%u) = %d\n",
               (int)event->caxis.which, name != 0 ? name : "unknown",
               (unsigned int)event->caxis.axis,
               (int)event->caxis.value);
        break;
    case SDL_CONTROLLERBUTTONDOWN:
    case SDL_CONTROLLERBUTTONUP:
        name = SDL_GameControllerGetStringForButton(
            (SDL_GameControllerButton)event->cbutton.button);
        printf("SDL controller %d button %s (%u) %s\n",
               (int)event->cbutton.which,
               name != 0 ? name : "unknown",
               (unsigned int)event->cbutton.button,
               event->type == SDL_CONTROLLERBUTTONDOWN ? "down" : "up");
        break;
    default:
        return;
    }
    fflush(stdout);
}

static void SdlCloseJoystick(SdlJoystickDevice *device)
{
    SdlCloseJoystickRumble((int)(device - g_aSdlJoystickDevices));
    if (device->controller != 0)
        SDL_GameControllerClose(device->controller);
    else if (device->joystick != 0)
        SDL_JoystickClose(device->joystick);
    device->controller = 0;
    device->joystick = 0;
    device->instanceId = -1;
    device->hatState = SDL_HAT_CENTERED;
    device->secondHatState = SDL_HAT_CENTERED;
    device->triggersHeld = 0;
    device->triggersPressed = 0;
}

static int SdlFindJoystick(SDL_JoystickID instanceId)
{
    int slot;

    slot = 0;
    while (slot < 2) {
        if (g_aSdlJoystickDevices[slot].joystick != 0 &&
            g_aSdlJoystickDevices[slot].instanceId == instanceId)
            return slot;
        slot++;
    }
    return -1;
}

static int SdlFindFreeJoystickSlot(void)
{
    int slot;

    slot = 0;
    while (slot < 2) {
        if (g_aSdlJoystickDevices[slot].joystick == 0)
            return slot;
        slot++;
    }
    return -1;
}

static void SdlOpenJoystick(int deviceIndex)
{
    SDL_GameController *controller;
    SDL_Joystick *joystick;
    SDL_JoystickID instanceId;
    SdlJoystickDevice *device;
    int slot;

    instanceId = SDL_JoystickGetDeviceInstanceID(deviceIndex);
    if (instanceId < 0 || SdlFindJoystick(instanceId) != -1)
        return;
    slot = SdlFindFreeJoystickSlot();
    if (slot == -1)
        return;

    controller = 0;
    joystick = 0;
    if (SDL_IsGameController(deviceIndex) &&
        !SdlPadRawSource()) {
        controller = SDL_GameControllerOpen(deviceIndex);
        if (controller != 0)
            joystick = SDL_GameControllerGetJoystick(controller);
    }
    if (joystick == 0) {
        if (controller != 0)
            SDL_GameControllerClose(controller);
        controller = 0;
        joystick = SDL_JoystickOpen(deviceIndex);
    }
    if (joystick == 0)
        return;

    device = &g_aSdlJoystickDevices[slot];
    device->controller = controller;
    device->joystick = joystick;
    device->instanceId = SDL_JoystickInstanceID(joystick);
    device->hatState = SDL_HAT_CENTERED;
    device->secondHatState = SDL_HAT_CENTERED;
    device->triggersHeld = 0;
    device->triggersPressed = 0;
    SdlOpenJoystickRumble(slot, joystick);
    if (g_bSdlJoystickDebug) {
        const char *name = SDL_JoystickName(joystick);

        printf("SDL joystick slot %d opened: %s, instance %d, %s, "
               "SDL type %d (preference %d), %d axes, %d buttons, %d hats\n",
               slot, name != 0 ? name : "unknown",
               (int)device->instanceId,
               controller != 0 ? "mapped controller" : "raw joystick",
               (int)SDL_JoystickGetType(joystick), SdlJoystickPreference(deviceIndex),
               SDL_JoystickNumAxes(joystick),
               SDL_JoystickNumButtons(joystick),
               SDL_JoystickNumHats(joystick));
        fflush(stdout);
    }
}

static int SdlFindPreferredJoystick(int deviceCount)
{
    SDL_JoystickGUID guid;
    const char *path;
    int deviceIndex;
    int candidate;
    int matches;

    if (!SdlHasPreferredJoystick())
        return -1;
    /* An attached device keeps its instance ID even if other devices leave. */
    for (deviceIndex = 0; deviceIndex < deviceCount; deviceIndex++) {
        if (SDL_JoystickGetDeviceInstanceID(deviceIndex) ==
            g_nSdlPreferredJoystickInstance)
            return deviceIndex;
    }

    candidate = -1;
    matches = 0;
    for (deviceIndex = 0; deviceIndex < deviceCount; deviceIndex++) {
        guid = SDL_JoystickGetDeviceGUID(deviceIndex);
        if (memcmp(&guid, &g_stSdlPreferredJoystickGuid, sizeof(guid)) != 0)
            continue;
        path = 0;
#if SDL_VERSION_ATLEAST(2, 24, 0)
        path = SDL_JoystickPathForIndex(deviceIndex);
#endif
        if (g_pszSdlPreferredJoystickPath != 0 && path != 0 &&
            strcmp(path, g_pszSdlPreferredJoystickPath) == 0)
            return deviceIndex;
        candidate = deviceIndex;
        matches++;
    }
    /* A GUID identifies a model, not an individual unit. Only use it alone
     * if that model was unique in the launcher and is still unambiguous. */
    return g_bSdlPreferredJoystickGuidUnique && matches == 1 ? candidate : -1;
}

static void SdlRefreshJoysticks(void)
{
    SdlJoystickDevice *device;
    int deviceCount;
    int deviceIndex;
    int preferredIndex;
    int preference;
    int slot;

    SDL_LockJoysticks();
    slot = 0;
    while (slot < 2) {
        device = &g_aSdlJoystickDevices[slot];
        if (device->joystick != 0 &&
            SDL_JoystickGetAttached(device->joystick) == SDL_FALSE)
            SdlCloseJoystick(device);
        slot++;
    }

    deviceCount = SDL_NumJoysticks();
    preferredIndex = SdlFindPreferredJoystick(deviceCount);
    if (preferredIndex >= 0) {
        g_nSdlPreferredJoystickInstance =
            SDL_JoystickGetDeviceInstanceID(preferredIndex);
        if (g_aSdlJoystickDevices[0].joystick == 0 ||
            g_aSdlJoystickDevices[0].instanceId != g_nSdlPreferredJoystickInstance) {
            /* Reclaim the primary slot even when fallback devices filled both
             * slots during a disconnection. Rebuild the secondary in preference order. */
            for (slot = 0; slot < 2; slot++)
                SdlCloseJoystick(&g_aSdlJoystickDevices[slot]);
            g_bSdlTwoAxisModifierActive = 0;
            SdlOpenJoystick(preferredIndex);
        }
    }
    /* Sticks and gamepads before throttles, wheels and pedals. */
    for (preference = 0; preference < SDL_JOYSTICK_PREFERENCES; preference++) {
        deviceIndex = 0;
        while (deviceIndex < deviceCount &&
               SdlFindFreeJoystickSlot() != -1) {
            if (SdlJoystickPreference(deviceIndex) == preference)
                SdlOpenJoystick(deviceIndex);
            deviceIndex++;
        }
    }
    SDL_UnlockJoysticks();
}

Sint16 SdlReadJoystickAxis(
    const SdlJoystickDevice *device, int axis)
{
    SDL_GameControllerAxis controllerAxis;

    if (device->joystick == 0)
        return 0;
    if (device->controller != 0) {
        switch (axis) {
        case 0:
            controllerAxis = SDL_CONTROLLER_AXIS_LEFTX;
            break;
        case 1:
            controllerAxis = SDL_CONTROLLER_AXIS_LEFTY;
            break;
        case 2:
            controllerAxis = SDL_CONTROLLER_AXIS_RIGHTX;
            break;
        case 3:
            controllerAxis = SDL_CONTROLLER_AXIS_RIGHTY;
            break;
        default:
            return 0;
        }
        return SDL_GameControllerGetAxis(device->controller,
                                         controllerAxis);
    }
    if (SDL_JoystickNumAxes(device->joystick) <= axis)
        return 0;
    return SDL_JoystickGetAxis(device->joystick, axis);
}

static int SdlReadJoystickButton(
    const SdlJoystickDevice *device, int button)
{
    SDL_GameControllerButton controllerButton;

    if (device->joystick == 0)
        return 0;
    if (device->controller != 0) {
        switch (button) {
        case 0:
            controllerButton = SDL_CONTROLLER_BUTTON_A;
            break;
        case 1:
            controllerButton = SDL_CONTROLLER_BUTTON_B;
            break;
        case 2:
            controllerButton = SDL_CONTROLLER_BUTTON_X;
            break;
        case 3:
            controllerButton = SDL_CONTROLLER_BUTTON_Y;
            break;
        default:
            return 0;
        }
        return SDL_GameControllerGetButton(device->controller,
                                           controllerButton) != 0;
    }
    if (SDL_JoystickNumButtons(device->joystick) <= button)
        return 0;
    return SDL_JoystickGetButton(device->joystick, button) != 0;
}

/* Mapped controllers report LT and RT as axes, 0 to 32767: past half travel
 * a trigger presses, below a quarter it releases. 1 when the latch changed. */
#define SDL_PORT_TRIGGER_PRESS 16384
#define SDL_PORT_TRIGGER_RELEASE 8192

static int SdlLatchTrigger(Uint8 *latch, Uint8 bit, Sint16 value)
{
    if (!(*latch & bit) && value >= SDL_PORT_TRIGGER_PRESS) {
        *latch |= bit;
        return 1;
    }
    if ((*latch & bit) && value < SDL_PORT_TRIGGER_RELEASE) {
        *latch &= (Uint8)~bit;
        return 1;
    }
    return 0;
}

/* In flight RT is a second joystick button 0 (guns, as A) and LT a second
 * button 1 (B: missile, or the original roll/throttle modifier). */
int SdlReadJoystickTrigger(SdlJoystickDevice *device, int button)
{
    Uint8 bit = button == 0 ? 2 : button == 1 ? 1 : 0;

    if (device->controller == 0 || bit == 0)
        return 0;
    SdlLatchTrigger(&device->triggersHeld, bit,
        SDL_GameControllerGetAxis(device->controller, bit == 2 ?
            SDL_CONTROLLER_AXIS_TRIGGERRIGHT : SDL_CONTROLLER_AXIS_TRIGGERLEFT));
    return (device->triggersHeld & bit) != 0;
}

BOOL SdlReadJoystick(unsigned int deviceIndex, JOYINFO *information)
{
    SdlJoystickDevice *device;
    unsigned int buttonState;
    int buttonIndex;

    if (deviceIndex >= 2)
        return FALSE;
    g_bSdlJoystickInputStarted = 1;
    SDL_JoystickUpdate();
    SdlRefreshJoysticks();
    device = &g_aSdlJoystickDevices[deviceIndex];
    if (device->joystick == 0)
        return FALSE;

    information->wXpos =
        (unsigned int)((int)SdlReadJoystickAxis(device, 0) + 32768);
    information->wYpos =
        (unsigned int)((int)SdlReadJoystickAxis(device, 1) + 32768);
    information->wZpos = 0;
    buttonState = 0;
    if (g_176_pfnCurrentInputPump == get_player_input &&
        g_eSdlJoystickMode != SDL_JOYSTICK_ORIGINAL) {
        if (SdlPadBindingsActive()) {
            if (SdlPadFiresGuns(device))
                buttonState = 1;
        } else if (SdlReadJoystickButton(device, 0) || SdlReadJoystickTrigger(device, 0))
            buttonState = 1;
    } else {
        buttonIndex = 0;
        while (buttonIndex < 2) {
            if (SdlReadJoystickButton(device, buttonIndex) ||
                (g_176_pfnCurrentInputPump == get_player_input &&
                 SdlReadJoystickTrigger(device, buttonIndex)))
                buttonState |= 1U << buttonIndex;
            buttonIndex++;
        }
    }
    if (deviceIndex != 0)
        buttonState <<= 2;
    information->wButtons = buttonState;
    return TRUE;
}

static int SdlControllerHasAxis(
    const SdlJoystickDevice *device, SDL_GameControllerAxis axis)
{
    SDL_GameControllerButtonBind binding;

    binding = SDL_GameControllerGetBindForAxis(device->controller, axis);
    return binding.bindType != SDL_CONTROLLER_BINDTYPE_NONE;
}

int SdlReadExtraJoystickAxes(Sint16 *first, Sint16 *second)
{
    SdlJoystickDevice *device;
    SdlJoystickDevice *other;
    int activeSlot;

    activeSlot = (int)g_8_nActiveInputDeviceWord;
    if (activeSlot < 0 || activeSlot >= 2)
        return 0;
    device = &g_aSdlJoystickDevices[activeSlot];
    if (device->joystick == 0)
        return 0;

    if (device->controller != 0) {
        if (SdlControllerHasAxis(
                device, SDL_CONTROLLER_AXIS_RIGHTX)) {
            *first = SdlReadJoystickAxis(device, 2);
            if (SdlControllerHasAxis(
                    device, SDL_CONTROLLER_AXIS_RIGHTY)) {
                *second = SdlReadJoystickAxis(device, 3);
                return 2;
            }
            return 1;
        }
    } else if (SDL_JoystickNumAxes(device->joystick) >= 3) {
        *first = SdlReadJoystickAxis(device, 2);
        if (SDL_JoystickNumAxes(device->joystick) >= 4) {
            *second = SdlReadJoystickAxis(device, 3);
            return 2;
        }
        return 1;
    }

    other = &g_aSdlJoystickDevices[activeSlot == 0 ? 1 : 0];
    if (other->joystick == 0)
        return 0;
    *first = SdlReadJoystickAxis(other, 0);
    *second = SdlReadJoystickAxis(other, 1);
    return 2;
}

/* The extra axes read like WC2's stick without j.cal. */
short SdlNormalizeFlightAxis(Sint16 raw)
{
    SdlJoystickAxis axis;
    int position;

    SdlDefaultJoystickAxis(&axis);
    position = SdlShapeJoystickPosition(&axis, raw + 32768,
                                        g_nSdlJoystickDeadZone);
    return (short)SdlJoystickAxisStep(&axis, position,
                                      SdlJoystickDeadZoneSteps(g_nSdlJoystickDeadZone));
}

/* The speed requested by a throttle, 0 stopped to 65535 full speed. */
void SdlApplyThrottlePosition(unsigned int position)
{
    int maximumSpeed;
    int targetSpeed;

    maximumSpeed = g_asShipMaximumVelocity[0] << 8;
    targetSpeed = (int)(((int64_t)position * maximumSpeed) / 65535);
    celerate(0, targetSpeed - g_anShipSpeed[0]);
}

/* A throttle axis gives full speed at its forward end, SDL's negative one. */
static void SdlApplyLinearThrottle(Sint16 raw)
{
    SdlApplyThrottlePosition((unsigned int)(32767 - raw));
}

/* Issue #67: steer with the held arrow keys every frame, as WC1's Kilrathi
 * Saga build and DOS WC2 do; WC2 turned only on key events. player_input calls
 * this on the frames it reads no joystick. */
void SdlSteerWithHeldKeys(void)
{
    static signed char lastSteeringKey = (signed char)0x80;
    signed char currentKey;
    signed char previousKey;
    signed char key;
    int diagonal;

    key = (signed char)PollKeyboardState();
    if (g_nCockpitControlState == 0) {
        diagonal = GetAsyncKeyState(VK_HOME) || GetAsyncKeyState(VK_PRIOR) ||
            GetAsyncKeyState(VK_END) || GetAsyncKeyState(VK_NEXT);
        if (!diagonal && !GetAsyncKeyState(VK_UP) && !GetAsyncKeyState(VK_DOWN))
            g_anFlightInput[0] = 0;
        if (!diagonal && !GetAsyncKeyState(VK_LEFT) && !GetAsyncKeyState(VK_RIGHT))
            g_anFlightInput[1] = 0;
        if (!GetAsyncKeyState(VK_INSERT) && !GetAsyncKeyState(0xbc) &&
            !GetAsyncKeyState(VK_DELETE) && !GetAsyncKeyState(0xbe))
            g_anFlightInput[2] = 0;
    }
    if (key == 0) {
        lastSteeringKey = (signed char)0x80;
        return;
    }
    currentKey = g_cCurrentKey;
    previousKey = g_cPreviousKey;
    g_cCurrentKey = key;
    g_cPreviousKey = lastSteeringKey;
    process_player_input();
    g_cCurrentKey = currentKey;
    g_cPreviousKey = previousKey;
    lastSteeringKey = key;
}

void SdlApplyJoystickFlightControls(void)
{
    InputDeviceSample *sample;
    SdlJoystickMode mode;
    Sint16 firstRaw;
    Sint16 secondRaw;
    short first;
    short second;
    int activeSlot;
    int axisCount;

    g_bSdlJoystickSpaceflightActive = 1;
    mode = g_eSdlJoystickMode;
    if (g_176_pfnCurrentInputPump != get_player_input ||
        g_eSdlJoystickMode == SDL_JOYSTICK_ORIGINAL) {
        SdlUpdateJoystickRumble();
        return;
    }
    activeSlot = (int)g_8_nActiveInputDeviceWord;
    if (activeSlot < 0 || activeSlot >= 2) {
        SdlUpdateJoystickRumble();
        return;
    }
    if (mode == SDL_JOYSTICK_CUSTOM) {
        SdlApplyPadFlightControls(&g_aSdlJoystickDevices[activeSlot]);
        SdlUpdateJoystickRumble();
        return;
    }
    sample = &g_aInputDeviceSamplesList[activeSlot];
    if (SdlReadJoystickButton(
            &g_aSdlJoystickDevices[activeSlot], 2))
        your_afterburner();
    SdlUpdateJoystickRumble();

    if (g_eSdlJoystickMode ==
            SDL_JOYSTICK_FOUR_BUTTON_TWO_AXIS) {
        if (SdlReadJoystickButton(
                &g_aSdlJoystickDevices[activeSlot], 3)) {
            g_bSdlTwoAxisModifierActive = 1;
            g_anFlightInput[1] = 0;
            g_anFlightInput[0] = 0;
            g_anFlightInput[2] = (short)sample->x;
            accelerate((short)-(sample->y / 2));
        } else if (g_bSdlTwoAxisModifierActive) {
            g_bSdlTwoAxisModifierActive = 0;
            g_anFlightInput[2] = 0;
            g_anFlightInput[1] = (short)sample->x;
            g_anFlightInput[0] = (short)-sample->y;
        }
        return;
    }

    axisCount = SdlReadExtraJoystickAxes(&firstRaw, &secondRaw);
    if (axisCount == 0)
        return;
    first = SdlNormalizeFlightAxis(firstRaw);
    second = axisCount > 1 ? SdlNormalizeFlightAxis(secondRaw) : 0;

    switch (g_eSdlJoystickAxesMode) {
    case SDL_JOYSTICK_AXES_TWIN_STICK_ROLL:
        g_anFlightInput[2] = first;
        if (axisCount > 1)
            accelerate((short)-(second / 2));
        break;
    case SDL_JOYSTICK_AXES_TWIN_STICK_YAW:
        g_anFlightInput[2] = (short)sample->x;
        g_anFlightInput[1] = first;
        if (axisCount > 1)
            accelerate((short)-(second / 2));
        break;
    case SDL_JOYSTICK_AXES_HOTAS_YAW:
        g_anFlightInput[2] = (short)sample->x;
        g_anFlightInput[1] = first;
        if (axisCount > 1)
            SdlApplyLinearThrottle(secondRaw);
        break;
    case SDL_JOYSTICK_AXES_HOTAS_ROLL:
        g_anFlightInput[2] = first;
        if (axisCount > 1)
            SdlApplyLinearThrottle(secondRaw);
        break;
    case SDL_JOYSTICK_AXES_LINEAR_THROTTLE:
        if (axisCount > 1 &&
            g_aSdlJoystickDevices[activeSlot].controller != 0)
            SdlApplyLinearThrottle(secondRaw);
        else
            SdlApplyLinearThrottle(firstRaw);
        break;
    case SDL_JOYSTICK_AXES_RUDDER_YAW:
        g_anFlightInput[2] = (short)sample->x;
        g_anFlightInput[1] = first;
        break;
    case SDL_JOYSTICK_AXES_RUDDER_ROLL:
        g_anFlightInput[2] = first;
        break;
    }
}

int SdlSpaceflightInputActive(void)
{
    return g_bSdlJoystickSpaceflightActive &&
        g_176_pfnCurrentInputPump == get_player_input &&
        g_nArcadeState == ARCADE_STATE_FLYING;
}

void SdlEndJoystickSpaceflight(void)
{
    g_bSdlJoystickSpaceflightActive = 0;
    g_bSdlTwoAxisModifierActive = 0;
    SdlEndPadFlight();
    SdlEndJoystickRumble();
}

static int SdlControllerButtonIndex(int button)
{
    int source = SdlPadSource();

    if (g_eSdlJoystickMode == SDL_JOYSTICK_CUSTOM &&
        (source == SDL_PAD_SOURCE_STEAM_DECK || source == SDL_PAD_SOURCE_STEAM_CONTROLLER) &&
        button >= SDL_CONTROLLER_BUTTON_PADDLE1 && button <= SDL_CONTROLLER_BUTTON_PADDLE4)
        return SdlPresetPaddleControl(source, button - SDL_CONTROLLER_BUTTON_PADDLE1);
    switch ((SDL_GameControllerButton)button) {
    case SDL_CONTROLLER_BUTTON_A:
        return SDL_JOYSTICK_BUTTON_A;
    case SDL_CONTROLLER_BUTTON_B:
        return SDL_JOYSTICK_BUTTON_B;
    case SDL_CONTROLLER_BUTTON_X:
        return SDL_JOYSTICK_BUTTON_X;
    case SDL_CONTROLLER_BUTTON_Y:
        return SDL_JOYSTICK_BUTTON_Y;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
        return SDL_JOYSTICK_BUTTON_LEFT_SHOULDER;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
        return SDL_JOYSTICK_BUTTON_RIGHT_SHOULDER;
    case SDL_CONTROLLER_BUTTON_BACK:
        return SDL_JOYSTICK_BUTTON_BACK;
    case SDL_CONTROLLER_BUTTON_START:
        return SDL_JOYSTICK_BUTTON_START;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:
        return SDL_JOYSTICK_BUTTON_LEFT_STICK;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
        return SDL_JOYSTICK_BUTTON_RIGHT_STICK;
    case SDL_CONTROLLER_BUTTON_DPAD_UP:
        return SDL_JOYSTICK_BUTTON_DPAD_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
        return SDL_JOYSTICK_BUTTON_DPAD_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
        return SDL_JOYSTICK_BUTTON_DPAD_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
        return SDL_JOYSTICK_BUTTON_DPAD_RIGHT;
    default:
        return -1;
    }
}

void SdlQueueScanCodePress(unsigned short scanCode)
{
    /* player_input samples one transition before consuming the remaining
       queue, so lead with the release for this impulse.  WC2 key events are
       type 4 for a press and type 5 for a release. */
    QueueInputEvent(INPUT_EVENT_KEY_UP, 0, 0, scanCode, 0, 0, 0, scanCode, 0);
    QueueInputEvent(INPUT_EVENT_KEY_DOWN, 0, 0, scanCode, 0, 0, 0, scanCode, 0);
}

/* The View (Back) button steps through F1-F5's views: front, left, right, rear
 * and chase. F1 is sent only from another view, since in the front view it
 * turns the cockpit off. */
void SdlCycleFlightView(void)
{
    unsigned short scanCode;
    int view;

    view = g_nCurrentView == 4 ? g_1_cStoredViewDisplayModeValue : g_nCurrentView;
    switch (view) {
    case 0:
        scanCode = 0x3c;
        break;
    case 2:
        scanCode = 0x3d;
        break;
    case 1:
        scanCode = 0x3e;
        break;
    case 3:
        scanCode = 0x3f;
        break;
    default:
        scanCode = 0x3b;
        break;
    }
    if (scanCode == 0x3b)
        g_bF1KeyDown = 1;
    SdlQueueScanCodePress(scanCode);
}

int SdlGetCommunicationMenuSelection(void)
{
    if (g_nCommMenuChoiceCount <= 0) {
        g_nSdlCommunicationMenuSelection = 0;
        return -1;
    }
    if (g_nCommMenuReuseMode == 0 ||
        g_nSdlCommunicationMenuSelection >=
            g_nCommMenuChoiceCount)
        g_nSdlCommunicationMenuSelection = 0;
    return g_nSdlCommunicationMenuSelection;
}

static int SdlHandleCommunicationDpad(int button)
{
    int selection;

    if (get_mode(VDU_RIGHT) != VDU_MODE_COMMUNICATIONS)
        return 0;
    selection = SdlGetCommunicationMenuSelection();
    switch ((SdlJoystickButton)button) {
    case SDL_JOYSTICK_BUTTON_DPAD_UP:
        if (selection != -1) {
            if (selection == 0)
                selection = g_nCommMenuChoiceCount;
            g_nSdlCommunicationMenuSelection = selection - 1;
            InvalidateVduMode(VDU_RIGHT);
        }
        return 1;
    case SDL_JOYSTICK_BUTTON_DPAD_DOWN:
        if (selection != -1) {
            selection++;
            if (selection >= g_nCommMenuChoiceCount)
                selection = 0;
            g_nSdlCommunicationMenuSelection = selection;
            InvalidateVduMode(VDU_RIGHT);
        }
        return 1;
    case SDL_JOYSTICK_BUTTON_DPAD_LEFT:
        SdlQueueScanCodePress(0x01);
        return 1;
    case SDL_JOYSTICK_BUTTON_DPAD_RIGHT:
        if (selection != -1)
            SdlQueueScanCodePress(
                (unsigned short)(selection + 2));
        return 1;
    default:
        return 0;
    }
}

static unsigned short SdlFlightScanCodeForButton(int button)
{
    switch ((SdlJoystickButton)button) {
    case SDL_JOYSTICK_BUTTON_B:
        return 0x1c;
    case SDL_JOYSTICK_BUTTON_Y:
        if (g_eSdlJoystickMode ==
                SDL_JOYSTICK_FOUR_BUTTON_FOUR_AXIS)
            return 0x14;
        break;
    case SDL_JOYSTICK_BUTTON_LEFT_SHOULDER:
        return 0x22;
    case SDL_JOYSTICK_BUTTON_RIGHT_SHOULDER:
        return 0x11;
    case SDL_JOYSTICK_BUTTON_LEFT_TRIGGER:
    case SDL_JOYSTICK_BUTTON_LEFT_STICK:
        return 0x31;
    case SDL_JOYSTICK_BUTTON_RIGHT_TRIGGER:
    case SDL_JOYSTICK_BUTTON_RIGHT_STICK:
        return 0x1e;
    case SDL_JOYSTICK_BUTTON_DPAD_UP:
        return 0x2b;
    case SDL_JOYSTICK_BUTTON_DPAD_DOWN:
        return 0x0e;
    case SDL_JOYSTICK_BUTTON_DPAD_LEFT:
        return 0x2e;
    case SDL_JOYSTICK_BUTTON_DPAD_RIGHT:
        return 0x26;
    default:
        break;
    }
    return 0;
}

static int SdlControllerMapsRawButton(
    const SdlJoystickDevice *device, int rawButton)
{
    SDL_GameControllerButtonBind binding;
    int controllerButton;

    controllerButton = 0;
    while (controllerButton < SDL_CONTROLLER_BUTTON_MAX) {
        binding = SDL_GameControllerGetBindForButton(
            device->controller,
            (SDL_GameControllerButton)controllerButton);
        if (binding.bindType == SDL_CONTROLLER_BINDTYPE_BUTTON &&
            binding.value.button == rawButton)
            return 1;
        controllerButton++;
    }
    return 0;
}

void SdlHandleJoystickButtonEvent(SDL_JoystickID instanceId,
                                      int button, int pressed,
                                      int controllerEvent)
{
    SdlJoystickDevice *device;
    unsigned short eventType;
    unsigned short scanCode;
    int spaceflightActive;
    int custom;
    int slot;

    slot = SdlFindJoystick(instanceId);
    if (slot == -1 || slot != (int)g_8_nActiveInputDeviceWord)
        return;
    device = &g_aSdlJoystickDevices[slot];
    if (controllerEvent) {
        if (device->controller == 0)
            return;
        button = SdlControllerButtonIndex(button);
    } else if (device->controller != 0 &&
               SdlControllerMapsRawButton(device, button)) {
        return;
    }

    spaceflightActive = SdlSpaceflightInputActive();
    custom = spaceflightActive && g_eSdlJoystickMode == SDL_JOYSTICK_CUSTOM;
    if (custom && !SdlPadDeviceControl(device,
            device->controller != 0 ? 0 : SDL_PAD_STICK_BUTTON))
        return;
    /* There another joystick's buttons are its own, by number, and
       SdlHandleJoystickHatEvent binds its hats. */
    if (custom && device->controller == 0 && !controllerEvent &&
        !(button == SDL_JOYSTICK_BUTTON_BACK && SdlAutopilotSequenceRunning())) {
        if (pressed && button < SDL_PAD_STICK_BUTTONS)
            SdlPressPadControl(SDL_PAD_STICK_BUTTON + button);
        return;
    }
    eventType = pressed ? INPUT_EVENT_KEY_DOWN : INPUT_EVENT_KEY_UP;
    if (button == SDL_JOYSTICK_BUTTON_BACK) {
        /* View is Escape outside flight and during the autopilot fly-by. */
        if (spaceflightActive && !SdlAutopilotSequenceRunning()) {
            if (pressed && custom)
                SdlPressPadControl(button);
            else if (pressed)
                SdlCycleFlightView();
            return;
        }
        if (pressed)
            g_bSceneEscapeRequested = 1;
        QueueInputEvent(eventType, 0, 0, 0x1b, 0, 0, 0, 0x01, 0);
        return;
    }
    if (button == SDL_JOYSTICK_BUTTON_START) {
        if (pressed && custom)
            SdlPressPadControl(button);
        else if ((spaceflightActive || g_bPauseInputActive != 0) && pressed)
            SdlQueueScanCodePress(0x19);
        return;
    }
    if (!pressed)
        return;
    if (button == SDL_JOYSTICK_BUTTON_Y &&
        !spaceflightActive && g_bInputEventQueueEnabled != 0) {
        QueueInputEvent(INPUT_EVENT_KEY_UP, 0, 0, 'Y', 0, 0, 0, 0x15, 'y');
        QueueInputEvent(INPUT_EVENT_KEY_DOWN, 0, 0, 'Y', 0, 0, 0, 0x15, 'y');
        return;
    }
    if (!spaceflightActive ||
        g_eSdlJoystickMode == SDL_JOYSTICK_ORIGINAL)
        return;

    if (SdlHandleCommunicationDpad(button))
        return;
    if (custom) {
        SdlPressPadControl(button);
        return;
    }
    scanCode = SdlFlightScanCodeForButton(button);
    if (scanCode == 0)
        return;
    if (g_bSdlJoystickDebug) {
        printf("SDL joystick action button %d -> scan 0x%02x\n",
               button, (unsigned int)scanCode);
        fflush(stdout);
    }
    SdlQueueScanCodePress(scanCode);
}

/* Mapped controllers' trigger axes: in flight RT presses A and LT presses
 * B, as SdlReadJoystick also polls them. Elsewhere A and B events do
 * nothing. */
void SdlHandleJoystickTriggerEvent(SDL_JoystickID instanceId, Uint8 axis,
                                   Sint16 value)
{
    SdlJoystickDevice *device;
    Uint8 bit;
    int slot;

    bit = axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT ? 2 :
        axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? 1 : 0;
    slot = SdlFindJoystick(instanceId);
    if (bit == 0 || slot == -1)
        return;
    device = &g_aSdlJoystickDevices[slot];
    if (device->controller == 0 ||
        !SdlLatchTrigger(&device->triggersPressed, bit, value))
        return;
    /* The Custom mode's triggers are buttons of their own in flight, or
       axes that SdlApplyPadFlightControls reads. */
    if (g_eSdlJoystickMode == SDL_JOYSTICK_CUSTOM && SdlSpaceflightInputActive()) {
        if ((device->triggersPressed & bit) != 0 && slot == g_8_nActiveInputDeviceWord)
            SdlPressPadControl(bit == 2 ? SDL_PAD_RIGHT_TRIGGER : SDL_PAD_LEFT_TRIGGER);
        return;
    }
    SdlHandleJoystickButtonEvent(instanceId,
        bit == 2 ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_B,
        (device->triggersPressed & bit) != 0, 1);
}

void SdlHandleJoystickHatEvent(SDL_JoystickID instanceId,
                                  Uint8 hat, Uint8 value)
{
    static const Uint8 directions[4] = {
        SDL_HAT_UP, SDL_HAT_DOWN, SDL_HAT_LEFT, SDL_HAT_RIGHT
    };
    SdlJoystickDevice *device;
    Uint8 *state;
    Uint8 pressed;
    int direction;
    int slot;

    slot = SdlFindJoystick(instanceId);
    if (slot == -1 || slot != g_8_nActiveInputDeviceWord ||
        hat >= SDL_PAD_STICK_HATS)
        return;
    device = &g_aSdlJoystickDevices[slot];
    if (device->controller != 0)
        return;

    state = hat == 0 ? &device->hatState : &device->secondHatState;
    pressed = (value & ~*state);
    *state = value;
    /* The Custom mode's flight binds both hats' directions; the first hat
       still chooses in the communications display. */
    if (g_eSdlJoystickMode == SDL_JOYSTICK_CUSTOM && SdlSpaceflightInputActive()) {
        if (!SdlPadDeviceControl(device, SDL_PAD_STICK_HAT))
            return;
        for (direction = 0; direction < 4; direction++) {
            if ((pressed & directions[direction]) == 0 ||
                (hat == 0 && SdlHandleCommunicationDpad(SDL_JOYSTICK_BUTTON_DPAD_UP + direction)))
                continue;
            SdlPressPadControl(SDL_PAD_STICK_HAT + hat * 4 + direction);
        }
        return;
    }
    if (hat != 0)
        return;
    if ((pressed & SDL_HAT_UP) != 0)
        SdlHandleJoystickButtonEvent(
            instanceId, SDL_JOYSTICK_BUTTON_DPAD_UP, 1, 0);
    else if ((pressed & SDL_HAT_DOWN) != 0)
        SdlHandleJoystickButtonEvent(
            instanceId, SDL_JOYSTICK_BUTTON_DPAD_DOWN, 1, 0);
    else if ((pressed & SDL_HAT_LEFT) != 0)
        SdlHandleJoystickButtonEvent(
            instanceId, SDL_JOYSTICK_BUTTON_DPAD_LEFT, 1, 0);
    else if ((pressed & SDL_HAT_RIGHT) != 0)
        SdlHandleJoystickButtonEvent(
            instanceId, SDL_JOYSTICK_BUTTON_DPAD_RIGHT, 1, 0);
}

BOOL SdlReadJoystickAxisRange(unsigned int deviceIndex,
                                 unsigned int *xMinimum,
                                 unsigned int *xMaximum,
                                 unsigned int *yMinimum,
                                 unsigned int *yMaximum)
{
    if (deviceIndex >= 2)
        return FALSE;
    SdlRefreshJoysticks();
    if (g_aSdlJoystickDevices[deviceIndex].joystick == 0)
        return FALSE;
    *xMinimum = 0;
    *xMaximum = 0xffff;
    *yMinimum = 0;
    *yMaximum = 0xffff;
    return TRUE;
}

void SdlHandleJoystickDeviceEvent(Uint32 type, Sint32 which)
{
    int slot;

    if (type == SDL_JOYDEVICEREMOVED) {
        slot = SdlFindJoystick((SDL_JoystickID)which);
        if (slot != -1)
            SdlCloseJoystick(&g_aSdlJoystickDevices[slot]);
    }
    SdlRefreshJoysticks();
    if (type == SDL_JOYDEVICEADDED &&
        g_bSdlJoystickInputStarted &&
        g_8_nActiveInputDeviceWord == -1)
        LoadJoystickCalibrationFile(9, 9, SdlGetJoystickDeadZoneSteps(),
                                    SdlGetJoystickDeadZoneSteps());
}

void SdlShutdownJoysticks(void)
{
    int slot;

    slot = 0;
    while (slot < 2) {
        SdlCloseJoystick(&g_aSdlJoystickDevices[slot]);
        slot++;
    }
    g_bSdlJoystickInputStarted = 0;
    g_bSdlJoystickSpaceflightActive = 0;
    g_bSdlTwoAxisModifierActive = 0;
    g_nSdlCommunicationMenuSelection = 0;
    SDL_free(g_pszSdlPreferredJoystickPath);
    g_pszSdlPreferredJoystickPath = 0;
    g_nSdlPreferredJoystickInstance = -1;
    g_bSdlPreferredJoystickGuidUnique = 0;
}

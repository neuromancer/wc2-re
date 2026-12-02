/* What joystick.c shares with the files split from it: the Custom mode's
 * controls (pad_controls.c), rumble (rumble.c) and text entry (pad_text.c). */
#ifndef SDL_PORT_JOYSTICK_INTERNAL_H
#define SDL_PORT_JOYSTICK_INTERNAL_H

#include <SDL.h>

typedef struct SdlJoystickDevice {
    SDL_GameController *controller;
    SDL_Joystick *joystick;
    SDL_JoystickID instanceId;
    Uint8 hatState;
    /* A raw joystick's second hat, which only the Custom mode reads. */
    Uint8 secondHatState;
    /* Mapped controllers' analog triggers, as pressed buttons: bit 0 LT,
       bit 1 RT. Polling and events latch them separately. */
    Uint8 triggersHeld;
    Uint8 triggersPressed;
} SdlJoystickDevice;

/* A button by number: a mapped controller's, or a joystick's raw button. */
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

typedef enum SdlJoystickMode {
    SDL_JOYSTICK_ORIGINAL,
    SDL_JOYSTICK_FOUR_BUTTON_TWO_AXIS,
    SDL_JOYSTICK_FOUR_BUTTON_FOUR_AXIS,
    SDL_JOYSTICK_CUSTOM
} SdlJoystickMode;

typedef enum SdlJoystickAxesMode {
    SDL_JOYSTICK_AXES_TWIN_STICK_ROLL,
    SDL_JOYSTICK_AXES_TWIN_STICK_YAW,
    SDL_JOYSTICK_AXES_HOTAS_YAW,
    SDL_JOYSTICK_AXES_HOTAS_ROLL,
    SDL_JOYSTICK_AXES_LINEAR_THROTTLE,
    SDL_JOYSTICK_AXES_RUDDER_YAW,
    SDL_JOYSTICK_AXES_RUDDER_ROLL
} SdlJoystickAxesMode;

/* joystick.c */
/* The device in slot 0 or 1. */
SdlJoystickDevice *SdlJoystickInSlot(int slot);
SdlJoystickMode SdlJoystickModeSetting(void);
SdlJoystickAxesMode SdlJoystickAxesSetting(void);
/* A preset mode's source (Automatic in the other modes), the source chosen
 * for the Custom mode, and the one that applies. */
int SdlPadPreset(void);
int SdlPadChosenSource(void);
int SdlPadSource(void);
int SdlJoystickDebugging(void);
/* The flight controls apply until spaceflight ends. */
int SdlJoystickInFlight(void);
Sint16 SdlReadJoystickAxis(const SdlJoystickDevice *device, int axis);
int SdlReadJoystickTrigger(SdlJoystickDevice *device, int button);
int SdlReadExtraJoystickAxes(Sint16 *first, Sint16 *second);
short SdlNormalizeFlightAxis(Sint16 raw);
void SdlApplyThrottlePosition(unsigned int position);
void SdlQueueScanCodePress(unsigned short scanCode);
void SdlCycleFlightView(void);

/* pad_controls.c */
int SdlPadBindingsActive(void);
int SdlPadDeviceControl(const SdlJoystickDevice *device, int control);
int SdlPadFiresGuns(SdlJoystickDevice *device);
void SdlApplyPadFlightControls(SdlJoystickDevice *device);
/* The left stick's steps, which the Custom mode takes over from the game. */
void SdlSetPadStick(int x, int y);
void SdlPressPadControl(int control);
void SdlEndPadFlight(void);

/* rumble.c */
void SdlOpenJoystickRumble(int slot, SDL_Joystick *joystick);
void SdlCloseJoystickRumble(int slot);
void SdlUpdateJoystickRumble(void);
void SdlEndJoystickRumble(void);

#endif /* SDL_PORT_JOYSTICK_INTERNAL_H */

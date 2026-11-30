/* Joysticks and game controllers: reading, calibration, the Custom mode's
 * bindings and rumble (joystick.c). */
#ifndef SDL_PORT_JOYSTICK_H
#define SDL_PORT_JOYSTICK_H

#include <SDL.h>
#include "platform/win32.h"

struct InputDeviceSample;

#ifdef __cplusplus
extern "C" {
#endif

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
void SdlSetPreferredJoystick(SDL_JoystickID instanceId,
                             const char *guid, const char *path,
                             int guidUnique);
int SdlHasPreferredJoystick(void);
/* The joystick dead zone, a percentage of travel (joystick_calibration.h). */
int SdlSetJoystickDeadZone(int percent);
short SdlGetJoystickDeadZoneSteps(void);
int SdlAcceptJoystickCalibration(short device,
                                 unsigned short minimumX, unsigned short minimumY,
                                 unsigned short maximumX, unsigned short maximumY,
                                 unsigned short centreX, unsigned short centreY);
void SdlRestoreJoystickCalibration(unsigned short minimumX, unsigned short minimumY,
                                   unsigned short maximumX, unsigned short maximumY,
                                   short horizontalRange, short verticalRange);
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
void SdlEndJoystickSpaceflight(void);
/* WC2 is flying and reading its flight controls (not a menu or the map). */
int SdlSpaceflightInputActive(void);
void SdlHandleJoystickButtonEvent(SDL_JoystickID instanceId,
                                  int button, int pressed,
                                  int controllerEvent);
/* A mapped controller's trigger axis: in flight RT presses A and LT B. */
void SdlHandleJoystickTriggerEvent(SDL_JoystickID instanceId, Uint8 axis,
                                   Sint16 value);
void SdlHandleJoystickHatEvent(SDL_JoystickID instanceId,
                               Uint8 hat, Uint8 value);
void SdlHandleJoystickDeviceEvent(Uint32 type, Sint32 which);
void SdlShutdownJoysticks(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_JOYSTICK_H */

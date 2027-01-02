/* Smooth mouse steering, a launcher option (mouse_steering.c). */
#ifndef SDL_PORT_MOUSE_STEERING_H
#define SDL_PORT_MOUSE_STEERING_H

#ifdef __cplusplus
extern "C" {
#endif

void SdlSetSmoothMouseSteering(int enabled);
/* Forgets the pointer's turn, when steering centres it. */
void SdlResetSmoothMouseSteering(void);
/* With the option on, replaces the levels player_input read for a pointer at
 * (x, y).  rolling says they steer roll and throttle, not yaw and pitch. */
void SdlSmoothMouseLevels(short x, short y, int rolling, short *yaw, short *pitch);
/* With the option on, once a frame: the turn for the pointer's yaw and pitch. */
void SdlSmoothMouseRotation(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_MOUSE_STEERING_H */

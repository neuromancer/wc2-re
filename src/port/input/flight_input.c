/* The keyboard and mouse in flight: keys that act while held (issue #6) and
 * mouse steering's centre (issue #72). */
#include "game.h"

/* The afterburner, guns and throttle keys act while held (issue #6): the game
 * acts on one key a frame, and the system repeats only the last key pressed.
 * The throttle first waits a quarter of a second, so that a tap moves it one
 * step. */
#define SDL_HELD_KEY_DELAY 250

/* When each game key last went down. */
static Uint32 g_adwSdlGameKeyPressTicks[0x80];

void SdlNoteGameKeyPress(int scanCode)
{
    g_adwSdlGameKeyPressTicks[scanCode] = SdlGetTicks();
}

/* The game's clock (SdlGetTicks), which the flight fuzzer simulates. */
static int SdlGameKeyHeldLong(int scanCode)
{
    return g_77_abKeyboardEventStates[scanCode] != 0 &&
           SdlGetTicks() - g_adwSdlGameKeyPressTicks[scanCode] >= SDL_HELD_KEY_DELAY;
}

void SdlSustainHeldFlightKeys(int controlHeld)
{
    signed char key = g_cCurrentKey;

    if (key != 0x0f && key != 0x37 &&
        (g_77_abKeyboardEventStates[0x0f] != 0 ||
         g_77_abKeyboardEventStates[0x37] != 0) &&
        g_asObjectType[0] != 0x33)
        your_afterburner();
    if (key != 0x39 && g_77_abKeyboardEventStates[0x39] != 0) {
        if (g_nCurrentView == 4)
            FireTargetCameraGuns();
        else
            fire_players_lasers();
    }
    if (controlHeld != 0)
        return;
    if (key != 0x0d && key != 0x4e &&
        (SdlGameKeyHeldLong(0x0d) || SdlGameKeyHeldLong(0x4e)))
        accelerate(1);
    if (key != 0x0c && key != 0x4a &&
        (SdlGameKeyHeldLong(0x0c) || SdlGameKeyHeldLong(0x4a)))
        accelerate(-1);
}

/* Mouse steering centres on the reticle (issue #72), not on the middle of the
 * view's rectangle, which F1's full-screen view moves. */
void SdlCentreFlightMouse(void)
{
    SetPersonnelMousePosition(g_15_nStoredScreenViewCentreX, g_37_nViewCenterY);
    SdlResetSmoothMouseSteering();
}

/* The pointer's offset from that centre, which player_input steers by. */
void SdlFlightMouseOffset(short x, short y, short *dx, short *dy)
{
    *dx = (short)(x - g_15_nStoredScreenViewCentreX);
    *dy = (short)(y - g_37_nViewCenterY);
}

#include "game.h"

#include "graphics/video_internal.h"

static int SdlTranslateVirtualKey(SDL_Keycode key)
{
    if (key >= SDLK_a && key <= SDLK_z)
        return key - SDLK_a + 'A';
    if (key >= SDLK_F1 && key <= SDLK_F12)
        return key - SDLK_F1 + VK_F1;
    switch (key) {
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
        return 0x0d;
    case SDLK_ESCAPE:
        return 0x1b;
    case SDLK_BACKSPACE:
        return 0x08;
    case SDLK_TAB:
        return 0x09;
    case SDLK_LSHIFT:
    case SDLK_RSHIFT:
        return VK_SHIFT;
    case SDLK_LCTRL:
    case SDLK_RCTRL:
        return VK_CONTROL;
    case SDLK_LALT:
    case SDLK_RALT:
        return 0x12;
    case SDLK_PAGEUP:
        return VK_PRIOR;
    case SDLK_PAGEDOWN:
        return VK_NEXT;
    case SDLK_END:
        return VK_END;
    case SDLK_HOME:
        return VK_HOME;
    case SDLK_LEFT:
        return VK_LEFT;
    case SDLK_UP:
        return VK_UP;
    case SDLK_RIGHT:
        return VK_RIGHT;
    case SDLK_DOWN:
        return VK_DOWN;
    case SDLK_INSERT:
        return VK_INSERT;
    case SDLK_DELETE:
        return VK_DELETE;
    case SDLK_COMMA:
        return 0xbc;
    case SDLK_PERIOD:
        return 0xbe;
    default:
        return key >= 0 && key <= 0xffff ? (int)key : 0;
    }
}

int SdlTranslateScanCode(SDL_Scancode scanCode)
{
    switch (scanCode) {
    case SDL_SCANCODE_ESCAPE:
        return 0x01;
    case SDL_SCANCODE_1:
        return 0x02;
    case SDL_SCANCODE_2:
        return 0x03;
    case SDL_SCANCODE_3:
        return 0x04;
    case SDL_SCANCODE_4:
        return 0x05;
    case SDL_SCANCODE_5:
        return 0x06;
    case SDL_SCANCODE_6:
        return 0x07;
    case SDL_SCANCODE_7:
        return 0x08;
    case SDL_SCANCODE_8:
        return 0x09;
    case SDL_SCANCODE_9:
        return 0x0a;
    case SDL_SCANCODE_0:
        return 0x0b;
    case SDL_SCANCODE_MINUS:
        return 0x0c;
    case SDL_SCANCODE_EQUALS:
        return 0x0d;
    case SDL_SCANCODE_BACKSPACE:
        return 0x0e;
    case SDL_SCANCODE_TAB:
        return 0x0f;
    case SDL_SCANCODE_Q:
        return 0x10;
    case SDL_SCANCODE_W:
        return 0x11;
    case SDL_SCANCODE_E:
        return 0x12;
    case SDL_SCANCODE_R:
        return 0x13;
    case SDL_SCANCODE_T:
        return 0x14;
    case SDL_SCANCODE_Y:
        return 0x15;
    case SDL_SCANCODE_U:
        return 0x16;
    case SDL_SCANCODE_I:
        return 0x17;
    case SDL_SCANCODE_O:
        return 0x18;
    case SDL_SCANCODE_P:
        return 0x19;
    case SDL_SCANCODE_LEFTBRACKET:
        return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET:
        return 0x1b;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
        return 0x1c;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL:
        return 0x1d;
    case SDL_SCANCODE_A:
        return 0x1e;
    case SDL_SCANCODE_S:
        return 0x1f;
    case SDL_SCANCODE_D:
        return 0x20;
    case SDL_SCANCODE_F:
        return 0x21;
    case SDL_SCANCODE_G:
        return 0x22;
    case SDL_SCANCODE_H:
        return 0x23;
    case SDL_SCANCODE_J:
        return 0x24;
    case SDL_SCANCODE_K:
        return 0x25;
    case SDL_SCANCODE_L:
        return 0x26;
    case SDL_SCANCODE_SEMICOLON:
        return 0x27;
    case SDL_SCANCODE_APOSTROPHE:
        return 0x28;
    case SDL_SCANCODE_GRAVE:
        return 0x29;
    case SDL_SCANCODE_LSHIFT:
        return 0x2a;
    case SDL_SCANCODE_BACKSLASH:
        return 0x2b;
    case SDL_SCANCODE_Z:
        return 0x2c;
    case SDL_SCANCODE_X:
        return 0x2d;
    case SDL_SCANCODE_C:
        return 0x2e;
    case SDL_SCANCODE_V:
        return 0x2f;
    case SDL_SCANCODE_B:
        return 0x30;
    case SDL_SCANCODE_N:
        return 0x31;
    case SDL_SCANCODE_M:
        return 0x32;
    case SDL_SCANCODE_COMMA:
        return 0x33;
    case SDL_SCANCODE_PERIOD:
        return 0x34;
    case SDL_SCANCODE_SLASH:
        return 0x35;
    case SDL_SCANCODE_RSHIFT:
        return 0x36;
    case SDL_SCANCODE_KP_MULTIPLY:
        return 0x37;
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT:
        return 0x38;
    case SDL_SCANCODE_SPACE:
        return 0x39;
    case SDL_SCANCODE_CAPSLOCK:
        return 0x3a;
    case SDL_SCANCODE_F1:
        return 0x3b;
    case SDL_SCANCODE_F2:
        return 0x3c;
    case SDL_SCANCODE_F3:
        return 0x3d;
    case SDL_SCANCODE_F4:
        return 0x3e;
    case SDL_SCANCODE_F5:
        return 0x3f;
    case SDL_SCANCODE_F6:
        return 0x40;
    case SDL_SCANCODE_F7:
        return 0x41;
    case SDL_SCANCODE_F8:
        return 0x42;
    case SDL_SCANCODE_F9:
        return 0x43;
    case SDL_SCANCODE_F10:
        return 0x44;
    case SDL_SCANCODE_NUMLOCKCLEAR:
        return 0x45;
    case SDL_SCANCODE_SCROLLLOCK:
        return 0x46;
    case SDL_SCANCODE_HOME:
    case SDL_SCANCODE_KP_7:
        return 0x47;
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_KP_8:
        return 0x48;
    case SDL_SCANCODE_PAGEUP:
    case SDL_SCANCODE_KP_9:
        return 0x49;
    case SDL_SCANCODE_KP_MINUS:
        return 0x4a;
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_KP_4:
        return 0x4b;
    case SDL_SCANCODE_KP_5:
        return 0x4c;
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_KP_6:
        return 0x4d;
    case SDL_SCANCODE_KP_PLUS:
        return 0x4e;
    case SDL_SCANCODE_END:
    case SDL_SCANCODE_KP_1:
        return 0x4f;
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_KP_2:
        return 0x50;
    case SDL_SCANCODE_PAGEDOWN:
    case SDL_SCANCODE_KP_3:
        return 0x51;
    case SDL_SCANCODE_INSERT:
    case SDL_SCANCODE_KP_0:
        return 0x52;
    case SDL_SCANCODE_DELETE:
    case SDL_SCANCODE_KP_PERIOD:
        return 0x53;
    case SDL_SCANCODE_NONUSBACKSLASH:
        return 0x56;
    case SDL_SCANCODE_F11:
        return 0x57;
    case SDL_SCANCODE_F12:
        return 0x58;
    default:
        return 0;
    }
}

void SdlTraceInputEvent(const char *what, int type, int scanCode,
                           int virtualKey, int x, int y);

static void SdlQueueMouseMotion(unsigned short x, unsigned short y,
                                   int primaryButton,
                                   int secondaryButton)
{
    InputEvent *queued;

    /* WC2's motion event is type 3 -- that is what MainWindowProc queues for
     * WM_MOUSEMOVE, and what QueueInputEvent watches for when it updates the
     * cursor position the game draws and reads.  Queueing WC1's type 13 left
     * the pointer pinned wherever the last click had put it. */
    queued = g_pInputEventTail;
    if (queued != 0 && queued->type == INPUT_EVENT_MOUSE_MOVE) {
        queued->x = (short)x;
        queued->y = (short)y;
        queued->primaryButton = (short)primaryButton;
        queued->secondaryButton = (short)secondaryButton;
        /* Same bits QueueInputEvent sets: primary is bit 0, secondary is
         * bit 1.  WC1 put them one place higher, and player_input reads
         * modifiers & 2 as "secondary held" to mean afterburner and roll --
         * so with WC1's numbering, dragging with the left button engaged the
         * afterburner instead of pitching and yawing. */
        queued->modifiers &= ~(unsigned int)(
            INPUT_MOD_PRIMARY_BUTTON | INPUT_MOD_SECONDARY_BUTTON);
        if (primaryButton != 0)
            queued->modifiers |= INPUT_MOD_PRIMARY_BUTTON;
        if (secondaryButton != 0)
            queued->modifiers |= INPUT_MOD_SECONDARY_BUTTON;
        return;
    }
    QueueInputEvent(INPUT_EVENT_MOUSE_MOVE, x, y, 0,
                    primaryButton, secondaryButton, 0, 0, 0);
    SdlTraceInputEvent("move", INPUT_EVENT_MOUSE_MOVE, 0, 0, x, y);
}

/* Mouse flight is positional: hard turns park the pointer at a window edge,
 * so flight needs confinement while menus and unfocused windows do not. */
static int g_bSdlMouseGrabRequested;
static int g_bSdlWindowFocused = 1;
static int g_nSdlMouseGrabSuspendDepth;

static void SdlApplyMouseGrab(void)
{
    SDL_Window *window;

    window = (SDL_Window *)g_10_hMainWindow;
    if (window == 0)
        return;
    SDL_SetWindowMouseGrab(
        window,
        g_bSdlMouseGrabRequested && g_bSdlWindowFocused &&
                g_nSdlMouseGrabSuspendDepth == 0
            ? SDL_TRUE
            : SDL_FALSE);
}

void SdlSetMouseGrab(int enabled)
{
    g_bSdlMouseGrabRequested = enabled;
    SdlApplyMouseGrab();
}

void SdlSuspendMouseGrab(void)
{
    g_nSdlMouseGrabSuspendDepth++;
    SdlApplyMouseGrab();
}

void SdlResumeMouseGrab(void)
{
    if (g_nSdlMouseGrabSuspendDepth > 0)
        g_nSdlMouseGrabSuspendDepth--;
    SdlApplyMouseGrab();
}

/* Issue #72: mouse steering centres on the reticle, the view's centre.
 * Retail centred it on the middle of the view's rectangle: in the cockpit
 * that is the reticle, but the cockpitless view (F1) fills the screen and
 * keeps the cockpit's reticle, so flying straight took the pointer 31 pixels
 * below it, and switching views moved that point under the pointer. */
void SdlCentreFlightMouse(void)
{
    SetPersonnelMousePosition(g_15_nStoredScreenViewCentreX, g_37_nViewCenterY);
}

/* The pointer's offset from that centre, which player_input steers by. */
void SdlFlightMouseOffset(short x, short y, short *dx, short *dy)
{
    *dx = (short)(x - g_15_nStoredScreenViewCentreX);
    *dy = (short)(y - g_37_nViewCenterY);
}

static int SdlHandleWindowEvent(const SDL_WindowEvent *event)
{
    SDL_Window *window;

    if (event->event == SDL_WINDOWEVENT_CLOSE) {
        ShutdownGameWindow();
        return 1;
    }
    if (event->event == SDL_WINDOWEVENT_FOCUS_LOST ||
        event->event == SDL_WINDOWEVENT_FOCUS_GAINED) {
        g_bSdlWindowFocused =
            event->event == SDL_WINDOWEVENT_FOCUS_GAINED;
        SdlApplyMouseGrab();
        return 0;
    }
    if (event->event != SDL_WINDOWEVENT_SIZE_CHANGED &&
        event->event != SDL_WINDOWEVENT_DISPLAY_CHANGED)
        return 0;
    window = SDL_GetWindowFromID(event->windowID);
    if (window != 0 && SDL_GetWindowMouseGrab(window)) {
        SDL_SetWindowMouseGrab(window, SDL_FALSE);
        SDL_SetWindowMouseGrab(window, SDL_TRUE);
    }
    return 0;
}

static SDL_Window *SdlGetFullscreenWindow(Uint32 windowId)
{
    SDL_Window *window;

    window = SDL_GetWindowFromID(windowId);
    if (window == 0)
        window = SDL_GetKeyboardFocus();
    if (window == 0)
        window = (SDL_Window *)g_2_hFrameHwnd;
    if (window == 0)
        window = (SDL_Window *)g_10_hMainWindow;
    return window;
}

static int SdlIsFullscreenShortcut(const SDL_KeyboardEvent *event)
{
    int enterPressed;
    int modifierPressed;
    int changed;

    changed = SdlKeymapFullscreenShortcut(event->keysym.scancode,
                                          event->keysym.mod | SDL_GetModState());
    if (changed >= 0)
        return changed;
    enterPressed = event->keysym.sym == SDLK_RETURN ||
        event->keysym.sym == SDLK_KP_ENTER ||
        event->keysym.scancode == SDL_SCANCODE_RETURN ||
        event->keysym.scancode == SDL_SCANCODE_KP_ENTER;
#ifdef __APPLE__
    modifierPressed = (event->keysym.mod & KMOD_GUI) != 0 ||
        (SDL_GetModState() & KMOD_GUI) != 0;
#else
    modifierPressed = (event->keysym.mod & KMOD_ALT) != 0 ||
        (SDL_GetModState() & KMOD_ALT) != 0 ||
        g_77_abKeyboardEventStates[0x38] != 0;
#endif
    return enterPressed && modifierPressed;
}

static void SdlToggleFullscreen(Uint32 windowId)
{
    SDL_Window *window;
    SDL_bool mouseGrabbed;
    Uint32 fullscreenFlags;
    Uint32 windowFlags;

    window = SdlGetFullscreenWindow(windowId);
    if (window == 0)
        return;
    windowFlags = SDL_GetWindowFlags(window);
    fullscreenFlags = (windowFlags & SDL_WINDOW_FULLSCREEN) != 0
        ? 0
        : SDL_WINDOW_FULLSCREEN_DESKTOP;
    mouseGrabbed = SDL_GetWindowMouseGrab(window);
    if (mouseGrabbed)
        SDL_SetWindowMouseGrab(window, SDL_FALSE);
    if (SDL_SetWindowFullscreen(window, fullscreenFlags) != 0) {
        fprintf(stderr, "Unable to toggle fullscreen: %s\n",
                SDL_GetError());
    }
    if (mouseGrabbed)
        SDL_SetWindowMouseGrab(window, SDL_TRUE);
}

/* WM_CHAR's contribution: the typed character, shift applied.  The game only
 * reads it for text entry, and the virtual key covers everything else.
 *
 * Real WM_CHAR also fires for Backspace, Tab, Enter and Escape, with their
 * usual C0 control codes (0x08, 0x09, 0x0d, 0x1b) -- TranslateMessage()
 * does not restrict itself to printable output. GetNextInputEvent's type-4
 * handling (eventmgr.c) surfaces this value, not the virtual key, as the
 * event's final value, so zeroing those four here made WaitForAnyInputPress
 * see 0 -- "no key yet" -- for them, and its caller would loop past the
 * keypress waiting for a different one that never came. See issue #21
 * (Enter never submits a pilot-name text field). */
static int SdlKeyCharacter(Uint16 modifiers, int virtualKey)
{
    int shifted;

    if (virtualKey == 0x08 || virtualKey == 0x09 ||
        virtualKey == 0x0d || virtualKey == 0x1b)
        return virtualKey;
    if (virtualKey < ' ' || virtualKey > '~')
        return 0;
    shifted = (modifiers & (KMOD_SHIFT | KMOD_CAPS)) != 0;
    if (virtualKey >= 'A' && virtualKey <= 'Z')
        return shifted ? virtualKey : virtualKey - 'A' + 'a';
    return virtualKey;
}

/* Set  INPUT_TRACE=1 to have every queued input event printed to stderr:
 * type, scan code, virtual key and modifiers, in the form player_input reads
 * them.  Off unless asked for, and port-only. */
void SdlTraceInputEvent(const char *what, int type, int scanCode,
                           int virtualKey, int x, int y)
{
    if (!SdlTraceEnabled())
        return;
    fprintf(stderr,
            "[input] %-6s type=%d scan=0x%02x vk=0x%02x pos=%d,%d "
            "curkey=0x%02x\n",
            what, type, scanCode, virtualKey, x, y,
            (unsigned char)g_cCurrentKey);
    fflush(stderr);
}

/* SDL drains every queued event before flight controls inspect these flags.
 * Latch each fresh press until that inspection so a quick keydown/keyup pair
 * cannot erase the command.  Auto-repeat is ignored by the caller. */
static void SdlLatchAltRadioHotkey(int virtualKey)
{
    switch (virtualKey) {
    case 'B':
        g_4_bMenuBHotkey = 1;
        break;
    case 'F':
        g_2_bAltFHotkeyFlag = 1;
        break;
    case 'A':
        g_bMenuAHotkey = 1;
        break;
    case 'H':
        g_2_bAltHHotkey = 1;
        break;
    case 'D':
        g_6_bAltDChordState = 1;
        break;
    case 'T':
        g_6_bMenuTHotkeySwitch = 1;
        break;
    default:
        return;
    }
    /* The matching keyup may already have been drained; rearm the gate now. */
    g_27_nLastAltCommandScanNumberWord = 0;
}

static int SdlIsAltRadioHotkey(int virtualKey)
{
    return virtualKey == 'A' || virtualKey == 'B' || virtualKey == 'D' ||
        virtualKey == 'F' || virtualKey == 'H' || virtualKey == 'T';
}

/* In flight, the original reads an Alt chord as a system key
 * (MainWindowProc's WM_SYSKEYDOWN): a wingman command's chord latches the
 * command and is not queued as a key press, so Alt+A does not also engage
 * the autopilot. Its release is dropped with it. */
static Uint8 g_abSdlRadioChordKeys[SDL_NUM_SCANCODES];

/* When each game key last went down, for SdlSustainHeldFlightKeys. */
static Uint32 g_adwSdlGameKeyPressTicks[0x80];

/* Queues one key for the game: an SDL key event, or a key that a rebound
 * key, mouse button or wheel step stands for. */
static void SdlQueueGameKey(SDL_Scancode key, SDL_Keycode symbol,
                            Uint16 modifiers, int pressed, int repeat)
{
    int scanCode;
    int virtualKey;

    scanCode = SdlTranslateScanCode(key);
    if (repeat != 0 && SdlAutopilotSequenceRunning() &&
        (scanCode == 0x01 || scanCode == 0x19))
        return;
    virtualKey = SdlTranslateVirtualKey(symbol);
    if ((modifiers & KMOD_ALT) != 0 ||
        key == SDL_SCANCODE_LALT ||
        key == SDL_SCANCODE_RALT)
        g_69_dwSysKeyValue = pressed ? (unsigned int)virtualKey : 0;
    if (key > SDL_SCANCODE_UNKNOWN && key < SDL_NUM_SCANCODES) {
        if (!pressed && g_abSdlRadioChordKeys[key] != 0) {
            g_abSdlRadioChordKeys[key] = 0;
            return;
        }
        if (pressed && (modifiers & KMOD_ALT) != 0 &&
            SdlIsAltRadioHotkey(virtualKey) &&
            g_1_bSpaceFlightActive != 0 &&
            g_nArcadeState == 0 &&
            g_nCannedSceneMode == 0 &&
            g_bJumpSequenceActive == 0 &&
            g_176_pfnCurrentInputPump == get_player_input) {
            if (repeat == 0)
                SdlLatchAltRadioHotkey(virtualKey);
            g_abSdlRadioChordKeys[key] = 1;
            return;
        }
    }
    if (key == SDL_SCANCODE_F1)
        g_bF1KeyDown = pressed && repeat == 0;
    if (pressed && scanCode == 1)
        g_bSceneEscapeRequested = 1;
    if (scanCode != 0) {
        /* WC2 queues one event per key, the way MainWindowProc does: type 4
         * for a press and 5 for a release, the virtual key in value -- which
         * is what WaitForAnyInputPress hands back and ReadTextInput reads as
         * a character -- with the scan code and the character alongside it.
         * WC1's numbering put presses on type 3, which is WC2's mouse move,
         * so a keypress read as a pointer twitch and Enter never arrived. */
        /* TakeInputPressCount consumes and clears pending presses. A key
         * release must not cancel an unconsumed key or mouse press. */
        if (pressed && repeat == 0)
            g_nInputPressCount++;
        QueueInputEvent(pressed ? INPUT_EVENT_KEY_DOWN : INPUT_EVENT_KEY_UP,
                        (unsigned short)g_6_stHostMouseTextBlock.x,
                        (unsigned short)g_6_stHostMouseTextBlock.y,
                        (unsigned short)virtualKey, 0, 0, 0,
                        (unsigned int)scanCode,
                        (unsigned int)SdlKeyCharacter(modifiers, virtualKey));
        if (pressed && repeat == 0 && scanCode > 0 && scanCode < 0x80)
            g_adwSdlGameKeyPressTicks[scanCode] = SdlGetTicks();
        SetInputKeyState(scanCode, (unsigned char)pressed);
        SdlTraceInputEvent(pressed ? "keydn" : "keyup",
                              pressed ? INPUT_EVENT_KEY_DOWN : INPUT_EVENT_KEY_UP,
                              scanCode, virtualKey,
                              g_6_stHostMouseTextBlock.x,
                              g_6_stHostMouseTextBlock.y);
    }
    if (!pressed) {
        g_dwDebugOverlayKey = (DWORD)virtualKey;
        g_dwDebugOverlayKeyLatch = (DWORD)virtualKey;
    }
}

/* The key a translated game key stands for: a letter as on the US layout,
 * which the wingman commands read, and other keys as SDL names them. */
static SDL_Keycode SdlGameKeySymbol(SDL_Scancode key)
{
    if (key >= SDL_SCANCODE_A && key <= SDL_SCANCODE_Z)
        return (SDL_Keycode)(SDLK_a + (key - SDL_SCANCODE_A));
    return SDL_GetKeyFromScancode(key);
}

/* A custom controller binding uses the same flight action as a key or
 * mouse binding, including WC2's Alt radio commands and the F1 latch. */
void SdlQueuePadKeyPress(SDL_Scancode key, Uint16 modifiers)
{
    SdlQueueGameKey(key, SdlGameKeySymbol(key), modifiers, 0, 0);
    SdlQueueGameKey(key, SdlGameKeySymbol(key), modifiers, 1, 0);
}

/* Mouse buttons bound to an action press its key, repeating like a held
 * key; each records the key it pressed so the release matches it. */
#define SDL_MOUSE_KEY_DELAY 250
#define SDL_MOUSE_KEY_REPEAT 33

static SDL_Scancode g_aSdlMouseKeys[8];
static Uint16 g_awSdlMouseKeyModifiers[8];
static Uint32 g_adwSdlMouseKeyRepeat[8];

static void SdlPressMouseKey(Uint8 button, SDL_Scancode key, Uint16 modifiers,
                             int pressed)
{
    if (button >= sizeof(g_aSdlMouseKeys) / sizeof(g_aSdlMouseKeys[0]))
        return;
    if (pressed) {
        if (key == SDL_SCANCODE_UNKNOWN)
            return;
        g_aSdlMouseKeys[button] = key;
        g_awSdlMouseKeyModifiers[button] = modifiers;
        g_adwSdlMouseKeyRepeat[button] = SDL_GetTicks() + SDL_MOUSE_KEY_DELAY;
        SdlQueueGameKey(key, SdlGameKeySymbol(key), modifiers, 1, 0);
    } else if (g_aSdlMouseKeys[button] != SDL_SCANCODE_UNKNOWN) {
        key = g_aSdlMouseKeys[button];
        g_aSdlMouseKeys[button] = SDL_SCANCODE_UNKNOWN;
        SdlQueueGameKey(key, SdlGameKeySymbol(key), g_awSdlMouseKeyModifiers[button], 0, 0);
    }
}

static void SdlRepeatMouseKeys(void)
{
    Uint32 now = SDL_GetTicks();
    size_t button;

    for (button = 0; button < sizeof(g_aSdlMouseKeys) / sizeof(g_aSdlMouseKeys[0]); button++) {
        SDL_Scancode key = g_aSdlMouseKeys[button];

        if (key == SDL_SCANCODE_UNKNOWN || (Sint32)(now - g_adwSdlMouseKeyRepeat[button]) < 0)
            continue;
        g_adwSdlMouseKeyRepeat[button] = now + SDL_MOUSE_KEY_REPEAT;
        SdlQueueGameKey(key, SdlGameKeySymbol(key), g_awSdlMouseKeyModifiers[button], 1, 1);
    }
}

/* The controls a player holds in flight: the afterburner (Tab, keypad *), the
 * guns (Space) and the throttle (+ and -, on the keypad too). The game acts on
 * one key a frame, the one its latest key event named, and drops it on the
 * next frame without mouse motion, while the system repeats only the key
 * pressed last. A held key therefore acted on its press, then waited out the
 * system's repeat delay, and once another key went down it stopped for good:
 * steering with the arrow keys silenced the guns and put out the afterburner
 * until their key was pressed again (issue #6). HandleSpaceFlightControls
 * calls this before it acts on the frame's key, and each of these controls
 * whose key is held acts too, unless that key is the frame's own. The
 * throttle first waits a quarter of a second, as the port's mouse and
 * controller buttons do before repeating a key, so that a tap still moves it
 * one step; Ctrl with + or -, the frame skip, steps only on key events. */
#define SDL_HELD_KEY_DELAY 250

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

static void (*g_pfnSdlFlightFpsSaver)(int halves);

/* RunSpaceFlight waits for its frame timer, g_nSpaceFramePeriod 60ths of a
 * second (SetMultimediaTimerCallback; AdjustSpaceFramePeriod's readout,
 * written for DOS, prints it plus one), as well as for the frame rate cap.
 * Retail ships 4, 15 steps a second at most whatever the cap; the port's 3
 * allows the cap's 20, which visibly smooths flight. Above 20 FPS that timer
 * would still hold flight at 20 steps a second, so there it runs at its
 * shortest and the cap alone sets the pace. Set here rather than in
 * globals.c so that file stays a faithful mirror of the image's data. */
static void SdlFollowFlightFrameRate(void)
{
    g_nSpaceFramePeriod = g_fSpaceFlightFrameRate > 20.0f ? 1 : 3;
}

void SdlSetFlightFrameRate(int halves)
{
    g_fSpaceFlightFrameRate = halves / 2.0f;
    SdlFollowFlightFrameRate();
}

void SdlSetFlightFpsSaver(void (*saver)(int halves))
{
    g_pfnSdlFlightFpsSaver = saver;
}

static int SdlHandleKeyboardEvent(const SDL_KeyboardEvent *event)
{
    int pressed;
    SDL_Scancode key;
    SDL_Keycode symbol;
    Uint16 modifiers;

    pressed = event->type == SDL_KEYDOWN;
    if (pressed && event->repeat == 0 && event->keysym.sym == SDLK_q &&
        (event->keysym.mod & KMOD_GUI) != 0) {
        ShutdownGameWindow();
        return 1;
    }
    if (SdlIsFullscreenShortcut(event)) {
        if (pressed && event->repeat == 0)
            SdlToggleFullscreen(event->windowID);
        return 0;
    }
    /* In flight, [ and ] (the two keys right of P, by position, whatever the
       layout prints on them) lower and raise spaceflight's frame rate cap by
       half a frame a second, within 8 to 32, as the Kilrathi Saga's Alt+N
       and Alt+M do, and the game's speed follows it. Holding them repeats,
       and the game never sees the key, unless the player bound an action to
       it. The window procedure takes Alt+N and Alt+M on any screen, but away
       from flight the HUD message they leave runs cockpit code for a flight
       that has ended the next time, so these work in flight. On release the
       launcher keeps the rate, as its Speed choice. */
    if ((event->keysym.scancode == SDL_SCANCODE_LEFTBRACKET ||
         event->keysym.scancode == SDL_SCANCODE_RIGHTBRACKET) &&
        (event->keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI | KMOD_MODE)) == 0 &&
        SdlSpaceflightInputActive() &&
        !SdlKeymapBindsKey(event->keysym.scancode, event->keysym.mod)) {
        if (pressed) {
            ReportSpaceFlightMaxFps(event->keysym.scancode == SDL_SCANCODE_LEFTBRACKET
                                        ? -0.5f : 0.5f);
            SdlFollowFlightFrameRate();
        } else if (g_pfnSdlFlightFpsSaver != 0) {
            g_pfnSdlFlightFpsSaver((int)(g_fSpaceFlightFrameRate * 2.0f + 0.5f));
        }
        return 0;
    }
    /* In flight, rebound keys stand in for the keys the game reads. */
    modifiers = event->keysym.mod;
    key = SdlKeymapTranslateKey(event->keysym.scancode, &modifiers, pressed);
    if (key == SDL_SCANCODE_UNKNOWN)
        return 0;
    symbol = key == event->keysym.scancode ? event->keysym.sym : SdlGameKeySymbol(key);
    SdlQueueGameKey(key, symbol, modifiers, pressed, event->repeat);
    return 0;
}

static void SdlHandleMouseWheelEvent(const SDL_MouseWheelEvent *event)
{
    int scanCode;
    int wheelY;

    wheelY = event->y;
    if (event->direction == SDL_MOUSEWHEEL_FLIPPED)
        wheelY = -wheelY;
    if (wheelY == 0)
        return;
    scanCode = wheelY > 0 ? 0x0d : 0x0c;
    if (SdlKeymapMouseActive()) {
        /* In flight, the wheel presses the key of the action bound to it; a
         * wingman command goes through the Alt latch. */
        Uint16 modifiers = 0;
        SDL_Scancode key = SdlKeymapWheelKey(wheelY, &modifiers);

        if (key == SDL_SCANCODE_UNKNOWN)
            return;
        if ((modifiers & KMOD_ALT) != 0) {
            SdlQueueGameKey(key, SdlGameKeySymbol(key), modifiers, 1, 0);
            SdlQueueGameKey(key, SdlGameKeySymbol(key), modifiers, 0, 0);
            return;
        }
        scanCode = SdlTranslateScanCode(key);
        if (scanCode == 0)
            return;
    }
    /* player_input samples one transition before consuming the remaining
       queue, so lead with the release for this impulse.  WC2's key events are
       4 for a press and 5 for a release. */
    QueueInputEvent(INPUT_EVENT_KEY_UP, 0, 0, (unsigned short)scanCode, 0, 0, 0,
                    (unsigned int)scanCode, 0);
    QueueInputEvent(INPUT_EVENT_KEY_DOWN, 0, 0, (unsigned short)scanCode, 0, 0, 0,
                    (unsigned int)scanCode, 0);
}

static void SdlHandleMouseEvent(const SDL_Event *event)
{
    SDL_Window *window;
    Uint32 buttons;
    int mouseX;
    int mouseY;
    int primaryButton;
    int secondaryButton;

    window = SDL_GetWindowFromID(event->type == SDL_MOUSEMOTION
                                     ? event->motion.windowID
                                     : event->button.windowID);
    if (event->type == SDL_MOUSEMOTION) {
        mouseX = event->motion.x;
        mouseY = event->motion.y;
        buttons = event->motion.state;
    } else {
        mouseX = event->button.x;
        mouseY = event->button.y;
        buttons = SDL_GetMouseState(0, 0);
        if (event->type == SDL_MOUSEBUTTONDOWN)
            buttons |= SDL_BUTTON(event->button.button);
        else
            buttons &= ~(Uint32)SDL_BUTTON(event->button.button);
    }
    SdlMapWindowToLogical(window, mouseX, mouseY, &mouseX, &mouseY);
    if (mouseX < 0)
        mouseX = 0;
    else if (mouseX > 319)
        mouseX = 319;
    if (mouseY < 0)
        mouseY = 0;
    else if (mouseY > 199)
        mouseY = 199;
    primaryButton = (buttons & SDL_BUTTON_LMASK) != 0;
    secondaryButton = (buttons & SDL_BUTTON_RMASK) != 0;
    if (SdlKeymapMouseActive()) {
        /* In flight, the bound buttons stand in for the game's two buttons,
           and other bound buttons press their action's key. */
        SdlKeymapGameButtons(buttons, &primaryButton, &secondaryButton);
        if (event->type != SDL_MOUSEMOTION &&
            !SdlKeymapIsGameButton(event->button.button)) {
            Uint16 modifiers = 0;
            SDL_Scancode key = SdlKeymapMouseKey(event->button.button, &modifiers);

            SdlPressMouseKey(event->button.button, key, modifiers,
                             event->type == SDL_MOUSEBUTTONDOWN);
            g_6_stHostMouseTextBlock.x = mouseX;
            g_6_stHostMouseTextBlock.y = mouseY;
            g_6_stHostMouseTextBlock.primaryButton = primaryButton;
            g_6_stHostMouseTextBlock.secondaryButton = secondaryButton;
            return;
        }
    } else if (event->type == SDL_MOUSEBUTTONUP) {
        /* Release a key that a button pressed during flight. */
        SdlPressMouseKey(event->button.button, SDL_SCANCODE_UNKNOWN, 0, 0);
    }

    if (event->type == SDL_MOUSEMOTION) {
        if (g_2_bIgnoreNextCursorMoveFlag != 0) {
            g_2_bIgnoreNextCursorMoveFlag = 0;
            return;
        }
        SdlQueueMouseMotion((unsigned short)mouseX,
                               (unsigned short)mouseY,
                               primaryButton, secondaryButton);
    } else {
        /* Keep presses available when ServiceInputDevices flushes the queue.
         * Releasing after TakeInputPressCount cleared it must not create a
         * negative count, which the cutscene would treat as another press. */
        if (event->type == SDL_MOUSEBUTTONDOWN)
            g_nInputPressCount++;
        /* WC2 queues 1 for a button press and 2 for a release -- the
         * opposite way round from WC1. */
        QueueInputEvent(event->type == SDL_MOUSEBUTTONDOWN
                            ? INPUT_EVENT_BUTTON_DOWN : INPUT_EVENT_BUTTON_UP,
                        (unsigned short)mouseX, (unsigned short)mouseY,
                        0, primaryButton, secondaryButton, 0, 0, 0);
        SdlTraceInputEvent(
            event->type == SDL_MOUSEBUTTONDOWN ? "btndn" : "btnup",
            event->type == SDL_MOUSEBUTTONDOWN
                ? INPUT_EVENT_BUTTON_DOWN : INPUT_EVENT_BUTTON_UP,
            0, primaryButton | secondaryButton * 2, mouseX, mouseY);
    }
    g_6_stHostMouseTextBlock.x = mouseX;
    g_6_stHostMouseTextBlock.y = mouseY;
    g_6_stHostMouseTextBlock.primaryButton = primaryButton;
    g_6_stHostMouseTextBlock.secondaryButton = secondaryButton;
}

void SdlStartEventPump(void)
{
    g_16_bMainWindowRunning = 1;
}

/* Whether the autopilot's fly-by or travel is running, whose loops read the
 * keys through SdlServiceAutopilotInput. auto_pilot_sequence sets
 * g_bAutopilotSequenceActive before auto_pilot_valid and leaves it set when
 * that refuses, until an autopilot runs to the end; both loops run with
 * g_nTrainSimActive at 4, as the game itself tests, and nothing else sets
 * that. */
int SdlAutopilotSequenceRunning(void)
{
    return g_bAutopilotSequenceActive != 0 && g_nTrainSimActive == 4;
}

/* Returns nonzero when allowSkip is set and the player pressed Esc, which
 * then asks to end the fly-by instead of pausing. */
int SdlServiceAutopilotInput(int allowSkip)
{
    InputEvent *event;
    int pauseRequested;
    int skipRequested;

    /* Autopilot bypasses HandleSpaceFlightControls in both its cinematic
     * and travel loops. Open the pause dialog only after the message pump
     * releases its reentrancy guard, so the dialog can poll input too. */
    PumpWindowMessages(0);
    pauseRequested = 0;
    skipRequested = 0;
    for (event = g_pInputEventHead; event != 0; event = event->next) {
        if (event->type != INPUT_EVENT_KEY_DOWN)
            continue;
        if (event->field_14 == 0x01 && allowSkip)
            skipRequested = 1;
        else if (event->field_14 == 0x01 || event->field_14 == 0x19)
            pauseRequested = 1;
    }
    /* Flight commands entered during autopilot must not replay on arrival.
     * Inspect the whole queue first: consuming a mouse move through
     * GetNextInputEvent would discard any pause key behind it. */
    FlushInputEvents();
    g_bSceneEscapeRequested = 0;
    if (pauseRequested) {
        g_bPauseInputActive = 1;
        ShowGamePausedBanner(1);
        g_bPauseInputActive = 0;
        FlushInputEvents();
        g_bSceneEscapeRequested = 0;
    }
    return skipRequested;
}

void SdlPumpEvents(void)
{
    SDL_Event event;

    SdlServiceOriginFxMusic();
    SdlRepeatMouseKeys();
    while (SDL_PollEvent(&event)) {
        SdlLogJoystickEvent(&event);
        switch (event.type) {
        case SDL_QUIT:
            ShutdownGameWindow();
            return;
        case SDL_WINDOWEVENT:
            if (SdlHandleWindowEvent(&event.window))
                return;
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP:
            if (SdlHandleKeyboardEvent(&event.key))
                return;
            break;
        case SDL_MOUSEWHEEL:
            SdlHandleMouseWheelEvent(&event.wheel);
            break;
        case SDL_KEYMAPCHANGED:
            SdlKeymapInvalidate();
            break;
        case SDL_MOUSEMOTION:
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            SdlHandleMouseEvent(&event);
            break;
        case SDL_JOYDEVICEADDED:
        case SDL_JOYDEVICEREMOVED:
            SdlHandleJoystickDeviceEvent(event.type,
                                             event.jdevice.which);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP:
            SdlHandleJoystickButtonEvent(event.cbutton.which,
                                             event.cbutton.button,
                                             event.type ==
                                                 SDL_CONTROLLERBUTTONDOWN,
                                             1);
            break;
        case SDL_CONTROLLERAXISMOTION:
            SdlHandleJoystickTriggerEvent(event.caxis.which, event.caxis.axis,
                                          event.caxis.value);
            break;
        case SDL_JOYBUTTONDOWN:
        case SDL_JOYBUTTONUP:
            SdlHandleJoystickButtonEvent(event.jbutton.which,
                                             event.jbutton.button,
                                             event.type ==
                                                 SDL_JOYBUTTONDOWN,
                                             0);
            break;
        case SDL_JOYHATMOTION:
            SdlHandleJoystickHatEvent(event.jhat.which,
                                         event.jhat.hat,
                                         event.jhat.value);
            break;
        default:
            break;
        }
    }
}

/* Gamepad text entry: in the game's text fields (ReadTextInput), the stick or
 * D-pad picks each character and the buttons keep, delete, accept or cancel,
 * as consoles do. The field gets the keys one at a time, as if typed. */
#include "game.h"

#include "joystick_internal.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* A held direction repeats after this delay, then at this period. */
#define SDL_PAD_TEXT_DELAY 350
#define SDL_PAD_TEXT_REPEAT 90
/* The stick counts as pushed past half its travel, until under a quarter. */
#define SDL_PAD_TEXT_PUSH 16384
#define SDL_PAD_TEXT_RELEASE 8192
/* Upper and lower case, digits, ':' and '\'. */
#define SDL_PAD_TEXT_CHARACTERS (26 + 26 + 10 + 2)

typedef enum SdlPadTextAction {
    SDL_PAD_TEXT_NEXT,
    SDL_PAD_TEXT_PREVIOUS,
    SDL_PAD_TEXT_DELETE,
    /* Right: keep the character, or type a space. */
    SDL_PAD_TEXT_KEEP,
    /* A: keep the character, or accept the text. */
    SDL_PAD_TEXT_CONFIRM,
    SDL_PAD_TEXT_NEXT_GROUP,
    SDL_PAD_TEXT_PREVIOUS_GROUP,
    SDL_PAD_TEXT_CASE,
    SDL_PAD_TEXT_ACCEPT,
    SDL_PAD_TEXT_CANCEL
} SdlPadTextAction;

typedef enum SdlPadTextDirection {
    SDL_PAD_TEXT_UP,
    SDL_PAD_TEXT_DOWN,
    SDL_PAD_TEXT_LEFT,
    SDL_PAD_TEXT_RIGHT,
    SDL_PAD_TEXT_DIRECTIONS
} SdlPadTextDirection;

static const SdlPadTextAction g_aeSdlPadTextDirectionActions[] = {
    SDL_PAD_TEXT_NEXT, SDL_PAD_TEXT_PREVIOUS, SDL_PAD_TEXT_DELETE,
    SDL_PAD_TEXT_KEEP
};

static const char *g_pszSdlPadText;
static int g_nSdlPadTextMaximum;
static int g_nSdlPadTextMode;
static int g_bSdlPadTextPaths;
/* The character being chosen, the text's last, and the text's length while
 * it is; 0 when none is. */
static char g_cSdlPadTextChosen;
static size_t g_nSdlPadTextChosenLength;
/* Actions wait until the field has taken every key; keys go one a pump. */
static SdlPadTextAction g_aeSdlPadTextActions[8];
static int g_nSdlPadTextActions;
static unsigned char g_abSdlPadTextKeys[2];
static int g_nSdlPadTextKeys;
/* Per direction: 0 released, 1 held, 2 held since the field opened, which
 * counts only once released. The field's first pump reads which. */
static int g_anSdlPadTextHeld[SDL_PAD_TEXT_DIRECTIONS];
static Uint32 g_adwSdlPadTextRepeat[SDL_PAD_TEXT_DIRECTIONS];
static int g_bSdlPadTextOpening;

static SdlJoystickDevice *SdlPadTextDevice(void)
{
    SdlJoystickDevice *device;

    if (g_8_nActiveInputDeviceWord < 0 || g_8_nActiveInputDeviceWord > 1)
        return 0;
    device = SdlJoystickInSlot(g_8_nActiveInputDeviceWord);
    return device->joystick != 0 ? device : 0;
}

void SdlBeginPadTextEntry(const char *text, int maximumLength, int mode,
                          int pathSeparators)
{
    g_pszSdlPadText = text;
    g_nSdlPadTextMaximum = maximumLength;
    g_nSdlPadTextMode = mode;
    g_bSdlPadTextPaths = pathSeparators != 0 && mode != 2;
    g_cSdlPadTextChosen = 0;
    g_nSdlPadTextActions = 0;
    g_nSdlPadTextKeys = 0;
    g_bSdlPadTextOpening = 1;
}

void SdlEndPadTextEntry(void)
{
    g_pszSdlPadText = 0;
    g_nSdlPadTextActions = 0;
    g_nSdlPadTextKeys = 0;
}

int SdlPadTextEntryActive(void)
{
    return g_pszSdlPadText != 0 && SdlPadTextDevice() != 0;
}

static void SdlAddPadTextAction(SdlPadTextAction action)
{
    if (g_nSdlPadTextActions < (int)SDL_arraysize(g_aeSdlPadTextActions))
        g_aeSdlPadTextActions[g_nSdlPadTextActions++] = action;
}

/* The directions are read as held, in SdlUpdatePadTextEntry. */
void SdlPressPadTextEntry(int button)
{
    switch (button) {
    case SDL_JOYSTICK_BUTTON_A:
        SdlAddPadTextAction(SDL_PAD_TEXT_CONFIRM);
        break;
    case SDL_JOYSTICK_BUTTON_B:
        SdlAddPadTextAction(SDL_PAD_TEXT_DELETE);
        break;
    case SDL_JOYSTICK_BUTTON_Y:
        SdlAddPadTextAction(SDL_PAD_TEXT_CASE);
        break;
    case SDL_JOYSTICK_BUTTON_LEFT_SHOULDER:
        SdlAddPadTextAction(SDL_PAD_TEXT_PREVIOUS_GROUP);
        break;
    case SDL_JOYSTICK_BUTTON_RIGHT_SHOULDER:
        SdlAddPadTextAction(SDL_PAD_TEXT_NEXT_GROUP);
        break;
    case SDL_JOYSTICK_BUTTON_START:
        SdlAddPadTextAction(SDL_PAD_TEXT_ACCEPT);
        break;
    case SDL_JOYSTICK_BUTTON_BACK:
        SdlAddPadTextAction(SDL_PAD_TEXT_CANCEL);
        break;
    default:
        break;
    }
}

/* The characters the field takes, in the order Up walks them, and where
 * each group starts: upper case, lower case, digits, then ':' and '\'.
 * ReadTextInput turns lower case into upper in mode 1 and takes only digits
 * in mode 2. */
static int SdlPadTextCharacters(char *characters, int *groups, int *groupCount)
{
    int count = 0;
    char character;

    *groupCount = 0;
    if (g_nSdlPadTextMode != 2) {
        groups[(*groupCount)++] = count;
        for (character = 'A'; character <= 'Z'; character++)
            characters[count++] = character;
        if (g_nSdlPadTextMode == 0) {
            groups[(*groupCount)++] = count;
            for (character = 'a'; character <= 'z'; character++)
                characters[count++] = character;
        }
    }
    groups[(*groupCount)++] = count;
    for (character = '0'; character <= '9'; character++)
        characters[count++] = character;
    if (g_bSdlPadTextPaths) {
        groups[(*groupCount)++] = count;
        characters[count++] = ':';
        characters[count++] = '\\';
    }
    characters[count] = 0;
    return count;
}

/* A word starts in upper case, and goes on in lower case. */
static char SdlPadTextStart(size_t length)
{
    if (g_nSdlPadTextMode == 2)
        return '0';
    if (g_nSdlPadTextMode == 1 || length == 0 ||
        g_pszSdlPadText[length - 1] == ' ')
        return 'A';
    return 'a';
}

static void SdlAddPadTextKey(unsigned char key)
{
    if (g_nSdlPadTextKeys < (int)SDL_arraysize(g_abSdlPadTextKeys))
        g_abSdlPadTextKeys[g_nSdlPadTextKeys++] = key;
}

/* A new character at the end, if the field has room. */
static void SdlChoosePadTextCharacter(char character, size_t length)
{
    if (length >= (size_t)g_nSdlPadTextMaximum)
        return;
    SdlAddPadTextKey((unsigned char)character);
    g_cSdlPadTextChosen = character;
    g_nSdlPadTextChosenLength = length + 1;
}

static void SdlReplacePadTextCharacter(char character, size_t length)
{
    SdlAddPadTextKey(8);
    SdlAddPadTextKey((unsigned char)character);
    g_cSdlPadTextChosen = character;
    g_nSdlPadTextChosenLength = length;
}

static void SdlPerformPadTextAction(SdlPadTextAction action)
{
    char characters[SDL_PAD_TEXT_CHARACTERS + 1];
    int groups[4];
    int groupCount;
    int count;
    int index;
    int group;
    size_t length;
    char chosen;

    count = SdlPadTextCharacters(characters, groups, &groupCount);
    length = strlen(g_pszSdlPadText);
    /* Keys typed on the keyboard meanwhile end the choice. */
    if (g_cSdlPadTextChosen != 0 &&
        (length != g_nSdlPadTextChosenLength ||
         g_pszSdlPadText[length - 1] != g_cSdlPadTextChosen))
        g_cSdlPadTextChosen = 0;
    chosen = g_cSdlPadTextChosen;
    switch (action) {
    case SDL_PAD_TEXT_NEXT:
    case SDL_PAD_TEXT_PREVIOUS:
        if (chosen == 0) {
            SdlChoosePadTextCharacter(SdlPadTextStart(length), length);
            break;
        }
        index = (int)(strchr(characters, chosen) - characters);
        index = (index + (action == SDL_PAD_TEXT_NEXT ? 1 : count - 1)) %
            count;
        SdlReplacePadTextCharacter(characters[index], length);
        break;
    case SDL_PAD_TEXT_NEXT_GROUP:
    case SDL_PAD_TEXT_PREVIOUS_GROUP:
        index = (int)(strchr(characters,
                             chosen != 0 ? chosen : SdlPadTextStart(length)) -
                      characters);
        for (group = groupCount - 1; group > 0 && groups[group] > index;
             group--)
            ;
        group = (group + (action == SDL_PAD_TEXT_NEXT_GROUP ?
                              1 : groupCount - 1)) % groupCount;
        if (chosen != 0)
            SdlReplacePadTextCharacter(characters[groups[group]], length);
        else
            SdlChoosePadTextCharacter(characters[groups[group]], length);
        break;
    case SDL_PAD_TEXT_CASE:
        if (chosen != 0 && g_nSdlPadTextMode == 0 &&
            isalpha((unsigned char)chosen))
            SdlReplacePadTextCharacter(
                (char)(islower((unsigned char)chosen) ?
                           toupper((unsigned char)chosen) :
                           tolower((unsigned char)chosen)),
                length);
        break;
    case SDL_PAD_TEXT_DELETE:
        if (length > 0)
            SdlAddPadTextKey(8);
        g_cSdlPadTextChosen = 0;
        break;
    case SDL_PAD_TEXT_KEEP:
        if (chosen != 0)
            g_cSdlPadTextChosen = 0;
        else if (length > 0 && length < (size_t)g_nSdlPadTextMaximum &&
                 g_nSdlPadTextMode != 2)
            SdlAddPadTextKey(' ');
        break;
    case SDL_PAD_TEXT_CONFIRM:
        if (chosen != 0)
            g_cSdlPadTextChosen = 0;
        else
            SdlAddPadTextKey(13);
        break;
    case SDL_PAD_TEXT_ACCEPT:
        SdlAddPadTextKey(13);
        break;
    case SDL_PAD_TEXT_CANCEL:
        SdlAddPadTextKey(27);
        break;
    }
}

/* The field takes one key-down, then frees the queue behind it
 * (WaitForAnyInputPress): it gets the next once it has taken the last. */
static int SdlPadTextKeyWaiting(void)
{
    InputEvent *event;

    for (event = g_pInputEventHead; event != 0; event = event->next) {
        if (event->type == INPUT_EVENT_KEY_DOWN)
            return 1;
    }
    return 0;
}

/* A key as MainWindowProc queues a typed one: its character is what the
 * field reads. */
static void SdlTypePadTextKey(void)
{
    unsigned char key = g_abSdlPadTextKeys[0];
    unsigned short scanCode;

    g_nSdlPadTextKeys--;
    memmove(g_abSdlPadTextKeys, g_abSdlPadTextKeys + 1,
            (size_t)g_nSdlPadTextKeys);
    scanCode = key == 8 ? 0x0e : key == 13 ? 0x1c : key == 27 ? 0x01 : 0;
    /* As the keyboard's Escape does. */
    if (key == 27)
        g_bSceneEscapeRequested = 1;
    QueueInputEvent(INPUT_EVENT_KEY_DOWN, 0, 0, toupper(key), 0, 0, 0,
                    scanCode, key);
}

/* Up, down, left and right as held: the D-pad, a joystick's first hat, or
 * the left stick along its longer push. */
static void SdlReadPadTextDirections(const SdlJoystickDevice *device,
                                     int *held)
{
    int x = SdlReadJoystickAxis(device, 0);
    int y = SdlReadJoystickAxis(device, 1);
    int vertical = abs(y) >= abs(x);
    int direction;

    for (direction = 0; direction < SDL_PAD_TEXT_DIRECTIONS; direction++) {
        int along = direction < SDL_PAD_TEXT_LEFT ? y : x;
        int toward = direction == SDL_PAD_TEXT_UP ||
                     direction == SDL_PAD_TEXT_LEFT ? -along : along;

        held[direction] =
            (direction < SDL_PAD_TEXT_LEFT) == vertical &&
            toward >= (g_anSdlPadTextHeld[direction] != 0 ?
                       SDL_PAD_TEXT_RELEASE : SDL_PAD_TEXT_PUSH);
    }
    if (device->controller != 0) {
        held[SDL_PAD_TEXT_UP] |= SDL_GameControllerGetButton(
            device->controller, SDL_CONTROLLER_BUTTON_DPAD_UP);
        held[SDL_PAD_TEXT_DOWN] |= SDL_GameControllerGetButton(
            device->controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        held[SDL_PAD_TEXT_LEFT] |= SDL_GameControllerGetButton(
            device->controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        held[SDL_PAD_TEXT_RIGHT] |= SDL_GameControllerGetButton(
            device->controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    } else {
        const Uint8 hat = SdlJoystickHatState(device);
        held[SDL_PAD_TEXT_UP] |= (hat & SDL_HAT_UP) != 0;
        held[SDL_PAD_TEXT_DOWN] |= (hat & SDL_HAT_DOWN) != 0;
        held[SDL_PAD_TEXT_LEFT] |= (hat & SDL_HAT_LEFT) != 0;
        held[SDL_PAD_TEXT_RIGHT] |= (hat & SDL_HAT_RIGHT) != 0;
    }
}

void SdlUpdatePadTextEntry(void)
{
    SdlJoystickDevice *device;
    int held[SDL_PAD_TEXT_DIRECTIONS];
    Uint32 now;
    int direction;

    if (g_pszSdlPadText == 0 || (device = SdlPadTextDevice()) == 0)
        return;
    now = SDL_GetTicks();
    if (g_bSdlPadTextOpening) {
        memset(g_anSdlPadTextHeld, 0, sizeof(g_anSdlPadTextHeld));
        g_bSdlPadTextOpening = 0;
        SdlReadPadTextDirections(device, held);
        for (direction = 0; direction < SDL_PAD_TEXT_DIRECTIONS; direction++)
            g_anSdlPadTextHeld[direction] = held[direction] ? 2 : 0;
        return;
    }
    SdlReadPadTextDirections(device, held);
    for (direction = 0; direction < SDL_PAD_TEXT_DIRECTIONS; direction++) {
        if (!held[direction]) {
            g_anSdlPadTextHeld[direction] = 0;
        } else if (g_anSdlPadTextHeld[direction] == 0) {
            g_anSdlPadTextHeld[direction] = 1;
            g_adwSdlPadTextRepeat[direction] = now + SDL_PAD_TEXT_DELAY;
            SdlAddPadTextAction(g_aeSdlPadTextDirectionActions[direction]);
        } else if (g_anSdlPadTextHeld[direction] == 1 &&
                   direction != SDL_PAD_TEXT_RIGHT &&
                   g_nSdlPadTextActions == 0 && g_nSdlPadTextKeys == 0 &&
                   (Sint32)(now - g_adwSdlPadTextRepeat[direction]) >= 0) {
            g_adwSdlPadTextRepeat[direction] = now + SDL_PAD_TEXT_REPEAT;
            SdlAddPadTextAction(g_aeSdlPadTextDirectionActions[direction]);
        }
    }
    if (SdlPadTextKeyWaiting())
        return;
    if (g_nSdlPadTextKeys == 0 && g_nSdlPadTextActions != 0) {
        SdlPadTextAction action = g_aeSdlPadTextActions[0];

        g_nSdlPadTextActions--;
        memmove(g_aeSdlPadTextActions, g_aeSdlPadTextActions + 1,
                (size_t)g_nSdlPadTextActions * sizeof(g_aeSdlPadTextActions[0]));
        SdlPerformPadTextAction(action);
    }
    if (g_nSdlPadTextKeys != 0)
        SdlTypePadTextKey();
}

/* Gamepad text entry in the game's text fields (pad_text.c). */
#ifndef SDL_PORT_PAD_TEXT_H
#define SDL_PORT_PAD_TEXT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ReadTextInput opens and closes a field: its live text, its length limit,
 * its mode (1 upper case, 2 digits) and whether it takes ':' and '\'. */
void SdlBeginPadTextEntry(const char *text, int maximumLength, int mode,
                          int pathSeparators);
void SdlEndPadTextEntry(void);
/* Whether a field is open with a pad in use; the pad then types into it. */
int SdlPadTextEntryActive(void);
/* A pressed button, by its SdlJoystickButton number. */
void SdlPressPadTextEntry(int button);
/* Each pump: the held directions, and the next key for the field. */
void SdlUpdatePadTextEntry(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_PAD_TEXT_H */

/* Translations, and the German DOS release's text (translation.c). */
#ifndef SDL_PORT_TRANSLATION_H
#define SDL_PORT_TRANSLATION_H

struct PacketSectionHandle;

#ifdef __cplusplus
extern "C" {
#endif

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

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_TRANSLATION_H */

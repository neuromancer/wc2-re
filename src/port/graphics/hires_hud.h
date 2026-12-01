/* The enhanced renderer's hi-res HUD text (hires_hud.c). */
#ifndef SDL_PORT_HIRES_HUD_H
#define SDL_PORT_HIRES_HUD_H

struct Viewport;

#ifdef __cplusplus
extern "C" {
#endif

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

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_HIRES_HUD_H */

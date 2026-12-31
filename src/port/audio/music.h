/* Music and sound effects: the device choice and the DOS scores' playback
 * (music.c). */
#ifndef SDL_PORT_MUSIC_H
#define SDL_PORT_MUSIC_H

struct FixedVector;

#ifdef __cplusplus
extern "C" {
#endif

/* The music the player chose: the installation's own (Kilrathi Saga
 * streams, or DOS AdLib), or the DOS scores on an AdLib or an MT-32. */
enum {
    SDL_PORT_MUSIC_INSTALLED = 0,
    SDL_PORT_MUSIC_ADLIB = 1,
    SDL_PORT_MUSIC_MT32 = 2
};
void SdlSetMusicDevice(int device);
int SdlGetMusicDevice(void);
/* The sound effects the player chose, apart from the music: the
 * installation's own (Kilrathi Saga's digital effects, or DOS AdLib), or
 * the DOS effects on an AdLib or an MT-32. */
enum {
    SDL_PORT_SOUND_INSTALLED = 0,
    SDL_PORT_SOUND_ADLIB = 1,
    SDL_PORT_SOUND_MT32 = 2
};
void SdlSetSoundDevice(int device);
int SdlInitializeOriginFxAudio(int usingDosData);
/* Whether OriginFX plays TRACK: every track for DOS data or when the player
 * chose the DOS scores, else only an expansion's own songs, which the
 * Kilrathi Saga has no streams for (#80). */
int SdlOriginFxPlaysTrack(int track);
/* Whether OriginFX plays the current track. */
int SdlUsingOriginFxMusic(void);
int SdlUsingOriginFxSoundEffects(void);
int SdlHandlesGameSoundEffects(void);
/* WC2's DOS music commands (module 003 MusicCommand, 062 PlaySongNow and
 * QueueNextSong) for MUSIC.A00 tracks. */
int SdlOriginFxMusicCommand(int track, int command);
void SdlPlayOriginFxMusicNow(int track);
void SdlLeaveOriginFxMusicAtLoop(void);
void SdlStopOriginFxMusic(void);
void SdlMixOriginFxAudio(short *samples, unsigned int frameCount);
int SdlOriginalTitleMusicReady(void);
int SdlStartOriginalTitleMusic(void);
int SdlSoundEffectPan(const struct FixedVector *direction);
int SdlPlayGameSoundEffect(int soundNumber, int sourceObject,
                           int looping);
void SdlServiceOriginFxMusic(void);
/* A cutscene's opcode 0x91 effect with the DOS effects chosen: the
 * installation's wave, else the DOS effect, which opcode 0x93 ends. 0 when
 * the installation's effects are chosen. */
int SdlPlayCutsceneSoundEffect(int soundNumber, int effect);
void SdlStopCutsceneSoundEffects(int effect);
void SdlStopDosSoundEffects(void);
void SdlShutdownOriginFxAudio(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_MUSIC_H */

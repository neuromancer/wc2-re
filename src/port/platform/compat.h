/* The C runtime names the original game calls, as the port provides them
 * (compat.c). */
#ifndef SDL_PORT_COMPAT_H
#define SDL_PORT_COMPAT_H

#include "platform/win32.h"
/* Before open is renamed below: glibc's fortified <fcntl.h> defines open
 * inline, and read after the renaming that inline took SdlOpen's place, so
 * the game's opens reached the host with their DOS flags. */
#include <fcntl.h>

#ifdef __cplusplus
extern "C" {
#endif

int SdlChangeDirectory(const char *path);
const char *SdlDescribeWorkingDirectory(void);
int SdlUnlink(const char *path);
int SdlResolvePath(const char *path, char *resolved,
                      unsigned long resolvedSize);
int SdlOpen(const char *path, int flags, ...);

#ifdef _WIN32
FILE *SdlFopen(const char *path, const char *mode);
#endif

#ifndef _WIN32
long SdlFileLength(int file);
char *SdlItoa(int value, char *text, int radix);
char *SdlLtoa(long value, char *text, int radix);
char *SdlUltoa(unsigned long value, char *text, int radix);
char *SdlStrupr(char *text);

/* MSVC's directory walk.  WC2 uses it to enumerate saved games and pilot
 * files; the shim wraps opendir/readdir and fills in the fields the game
 * actually reads. */
struct _finddata_t {
    unsigned int attrib;
    long time_create;
    long time_access;
    long time_write;
    long size;
    char name[260];
};

long SdlFindFirst(const char *pattern, struct _finddata_t *found);
int SdlFindNext(long handle, struct _finddata_t *found);
int SdlFindClose(long handle);

#else
intptr_t SdlFindFirst(const char *pattern, struct _finddata_t *found);
int SdlFindNext(intptr_t handle, struct _finddata_t *found);
int SdlFindClose(intptr_t handle);
#ifndef SDL_NATIVE_CRT_SEARCH
#undef _findfirst
#undef _findnext
#undef _findclose
#define _findfirst SdlFindFirst
#define _findnext SdlFindNext
#define _findclose SdlFindClose
#endif
#endif

/* Console input.  There is no console under SDL on any host: MinGW does have
 * getch, but it would block a windowed game on console input that never
 * arrives.  The acknowledgement key wait goes to the event pump instead. */
int SdlGetChar(void);

/*  INPUT_TRACE=1 turns these on; they are silent otherwise.  Used to trace
 * input and firing through the port without disturbing the reference build. */
int SdlTraceEnabled(void);
void SdlTracef(const char *format, ...);

/* printf without MSVC's far-pointer modifiers ("%Fs", "%Fp"), which a modern C
 * library reads as conversions. */
int SdlPrintf(const char *format, ...);
int SdlFprintf(FILE *stream, const char *format, ...);
int SdlSnprintf(char *buffer, size_t size, const char *format, ...);
int SdlVsnprintf(char *buffer, size_t size, const char *format,
                    va_list arguments);

#ifdef __cplusplus
}
#endif

#define _open SdlOpen
#define _unlink SdlUnlink
#define _chdir SdlChangeDirectory
/* Several units call the DOS-era names (the original link resolved them
 * through OLDNAMES.LIB); they share the implementations above. */
#define open SdlOpen
#define unlink SdlUnlink

#ifdef _WIN32
#define fopen SdlFopen
/* The Windows CRT exports the underscore spelling of this DOS-era name. */
#define ultoa _ultoa
#else
#define _close close
#define _read read
#define _write write
#define _lseek lseek
#define _filelength SdlFileLength
#define _cprintf printf
#define _itoa SdlItoa
#define itoa SdlItoa
#define _ltoa SdlLtoa
#define _ultoa SdlUltoa
#define _strupr SdlStrupr
#define filelength SdlFileLength
#define ltoa SdlLtoa
#define ultoa SdlUltoa
#define strupr SdlStrupr
#define _findfirst SdlFindFirst
#define _findnext SdlFindNext
#define _findclose SdlFindClose
#endif

#define getch SdlGetChar

#endif /* SDL_PORT_COMPAT_H */

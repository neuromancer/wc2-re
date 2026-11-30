/* The Win32 types, constants and functions the original game uses, as the
 * port provides them. */
#ifndef SDL_PORT_WIN32_H
#define SDL_PORT_WIN32_H

#include <SDL.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef _WIN32
#include <conio.h>
#include <direct.h>
#include <io.h>
#else
#include <sys/types.h>
#include <unistd.h>
#endif

/* Keep the widths of Win32 scalar types even on LP64 hosts. */
typedef uint8_t BYTE;
typedef uint8_t BOOLEAN;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint32_t UINT;
typedef uint32_t COLORREF;
typedef int BOOL;
typedef int HRESULT;

typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;

typedef void *HANDLE;
typedef void *HINSTANCE;
typedef void *HWND;
typedef void *HDC;
typedef void *HCURSOR;
typedef void *HHOOK;
typedef void *HKEY;
typedef void *LPVOID;
typedef void *LPDIRECTSOUND;
typedef void *LPDIRECTSOUNDBUFFER;

typedef char *LPSTR;
typedef const char *LPCSTR;
typedef BYTE *LPBYTE;
typedef void (*LPTIMECALLBACK)(UINT, UINT, DWORD, DWORD, DWORD);
typedef DWORD (*LPTHREAD_START_ROUTINE)(LPVOID);

typedef struct GUID {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} GUID;
typedef GUID *LPGUID;

typedef union LARGE_INTEGER {
    struct {
        DWORD LowPart;
        LONG HighPart;
    };
    int64_t QuadPart;
} LARGE_INTEGER;

typedef struct JOYINFO {
    DWORD wXpos;
    DWORD wYpos;
    DWORD wZpos;
    DWORD wButtons;
} JOYINFO;

typedef struct CRITICAL_SECTION {
    SDL_mutex *mutex;
} CRITICAL_SECTION;

/* DirectDraw objects become SDL-owned port objects in the native build. */
typedef struct SdlDirectDraw2 *LPDIRECTDRAW2;
typedef struct SdlDirectDrawSurface *LPDIRECTDRAWSURFACE;
typedef struct SdlDirectDrawPalette *LPDIRECTDRAWPALETTE;

/* The port stands in for a slice of the Win32 API with SDL.  A native Windows
 * host already has kernel32, user32, gdi32, advapi32 and winmm exporting those
 * same names, and its idea of a HANDLE, an HWND or a CRITICAL_SECTION is not
 * the port's, so defining our own would either collide at link time or bind
 * the game to a real entry point that does not understand these structures.
 * Give the port's versions their own names on every host and let the game's
 * Win32 spellings reach them through these macros; the shims below are
 * declared after the renaming, so they carry the prefixed names too. */
#define CloseHandle SdlCloseHandle
#define CreateEventA SdlCreateEventA
#define CreateFileA SdlCreateFileA
#define CreateThread SdlCreateThread
#define DeviceIoControl SdlDeviceIoControl
#define GetCurrentDirectoryA SdlGetCurrentDirectoryA
#define GetCurrentThread SdlGetCurrentThread
#define GetDriveTypeA SdlGetDriveTypeA
#define GetVolumeInformationA SdlGetVolumeInformationA
#define MessageBoxA SdlMessageBoxA
#define QueryPerformanceCounter SdlQueryPerformanceCounter
#define ResetEvent SdlResetEvent
#define SetCurrentDirectoryA SdlSetCurrentDirectoryA
#define SetEvent SdlSetEvent
#define SetThreadPriority SdlSetThreadPriority
#define TextOutA SdlTextOutA
#define WaitForSingleObject SdlWaitForSingleObject
#define timeKillEvent SdlTimeKillEvent
#define timeSetEvent SdlTimeSetEvent
#define DeleteCriticalSection SdlDeleteCriticalSection
#define EnterCriticalSection SdlEnterCriticalSection
#define InitializeCriticalSection SdlInitializeCriticalSection
#define LeaveCriticalSection SdlLeaveCriticalSection
#define RegCloseKey SdlRegCloseKey
#define RegOpenKeyExA SdlRegOpenKeyExA
#define RegQueryValueExA SdlRegQueryValueExA
#define RegSetValueExA SdlRegSetValueExA

#ifdef __cplusplus
extern "C" {
#endif

/* input.c */
HANDLE CreateFileA(const char *path, DWORD desiredAccess, DWORD shareMode,
                   LPVOID security, DWORD creationDisposition,
                   DWORD flags, HANDLE templateFile);
BOOL DeviceIoControl(HANDLE device, DWORD controlCode, LPVOID input,
                     DWORD inputBytes, LPVOID output, DWORD outputBytes,
                     DWORD *returnedBytes, LPVOID overlapped);
DWORD GetCurrentDirectoryA(DWORD size, char *path);
UINT GetDriveTypeA(const char *root);
BOOL GetVolumeInformationA(const char *root, char *volume,
                           DWORD volumeSize, DWORD *serial,
                           DWORD *maximumComponentLength, DWORD *flags,
                           char *filesystem, DWORD filesystemSize);
int MessageBoxA(HWND window, const char *text, const char *title,
                UINT type);
BOOL QueryPerformanceCounter(LARGE_INTEGER *counter);
BOOL SetCurrentDirectoryA(const char *path);
BOOL TextOutA(HDC dc, int x, int y, const char *text, int length);
void DeleteCriticalSection(CRITICAL_SECTION *criticalSection);
void EnterCriticalSection(CRITICAL_SECTION *criticalSection);
void InitializeCriticalSection(CRITICAL_SECTION *criticalSection);
void LeaveCriticalSection(CRITICAL_SECTION *criticalSection);
DWORD SdlGetTicks(void);
int SdlGetAsyncKeyState(int virtualKey);
void SdlOutputDebugString(const char *text);
int SdlSetCursorPosition(int x, int y);
void SdlSleep(DWORD milliseconds);

/* thread.c */
BOOL CloseHandle(HANDLE handle);
HANDLE CreateEventA(LPVOID security, BOOL manualReset, BOOL initialState,
                    const char *name);
HANDLE CreateThread(LPVOID attributes, size_t stackSize,
                    LPTHREAD_START_ROUTINE startRoutine, LPVOID parameter,
                    DWORD creationFlags, DWORD *threadId);
BOOL ResetEvent(HANDLE event);
BOOL SetEvent(HANDLE event);
BOOL SetThreadPriority(HANDLE thread, int priority);
DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds);
HANDLE GetCurrentThread(void);

/* timer.c */
UINT timeKillEvent(UINT timerId);
UINT timeSetEvent(UINT delay, UINT resolution, LPTIMECALLBACK callback,
                  DWORD user, UINT eventType);

/* registry.c */
DWORD RegCloseKey(HKEY key);
DWORD RegOpenKeyExA(HKEY root, const char *subkey, DWORD options,
                    DWORD access, HKEY *result);
DWORD RegQueryValueExA(HKEY key, const char *name, DWORD *reserved,
                       DWORD *type, BYTE *data, DWORD *size);
DWORD RegSetValueExA(HKEY key, const char *name, DWORD reserved,
                     DWORD type, const BYTE *data, DWORD size);

#ifdef __cplusplus
}
#endif

#define GetTickCount SdlGetTicks
#define GetAsyncKeyState SdlGetAsyncKeyState
#define OutputDebugString SdlOutputDebugString
#define OutputDebugStringA SdlOutputDebugString
#define SetCursorPos SdlSetCursorPosition
#define Sleep SdlSleep
#define timeGetTime SdlGetTicks

#define VK_CLEAR 0x0c
#define VK_ESCAPE 0x1b
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_F1 0x70
#define VK_F12 0x7b
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_INSERT 0x2d
#define VK_DELETE 0x2e
/* WC2 reads five more virtual keys than WC1 did: the numeric-keypad
 * speed controls and the two acknowledgement keys. */
#define VK_RETURN 0x0d
#define VK_SPACE 0x20
#define VK_NUMLOCK 0x90
#define VK_ADD 0x6b
#define VK_SUBTRACT 0x6d

#define CREATE_ALWAYS 2
#define DRIVE_CDROM 5
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_SUCCESS 0
#define FILE_FLAG_DELETE_ON_CLOSE 0x04000000
#define HKEY_LOCAL_MACHINE ((HKEY)(uintptr_t)1)
#define IDCANCEL 2
#define IDOK 1
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define INFINITE 0xffffffffU
#define KEY_ALL_ACCESS 0x000f003f
#define MB_ICONERROR 0x00000010
#define MB_ICONEXCLAMATION 0x00000030
#define MB_ICONHAND MB_ICONERROR
#define MB_OKCANCEL 0x00000001
#define OPAQUE 2
#define REG_DWORD 4
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define TRANSPARENT 1
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258

#ifndef __cdecl
#define __cdecl
#endif

#ifndef __stdcall
#define __stdcall
#endif

#ifndef __fastcall
#define __fastcall
#endif

#ifndef WINAPI
#define WINAPI
#endif

#ifndef CALLBACK
#define CALLBACK
#endif

#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE 1
#endif

#endif /* SDL_PORT_WIN32_H */

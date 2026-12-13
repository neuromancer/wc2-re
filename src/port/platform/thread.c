/* The Win32 threads and events the ix code uses (ix_mixer_thread_proc,
 * ix_streamer_thread_proc and their wake events), on SDL threads, mutexes and
 * conditions. In the browser (Emscripten, one thread) the threads are
 * fibers, which run while the game sleeps or waits and hand back when they
 * do. */
#include "sdl_port.h"
#include "sdl2-re/sync.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/fiber.h>
#include <stdlib.h>
#endif

enum SdlHandleType {
    SDL_HANDLE_EVENT,
    SDL_HANDLE_THREAD
};

typedef struct SdlHandle {
    enum SdlHandleType type;
    SdlSyncEvent *event;
    SDL_Thread *thread;
    LPTHREAD_START_ROUTINE startRoutine;
    LPVOID parameter;
    DWORD result;
    BOOL joined;
#ifdef __EMSCRIPTEN__
    BOOL manualReset;
    BOOL signaled;
    emscripten_fiber_t fiber;
    void *stack;
    void *asyncifyStack;
    struct SdlHandle *waitingOn; /* The event the fiber waits for. */
    Uint32 wakeAt;               /* When its wait or sleep times out. */
    BOOL timed;
    BOOL done;
    struct SdlHandle *nextFiber;
#endif
} SdlHandle;

#ifdef __EMSCRIPTEN__
#define SDL_FIBER_STACK (256 * 1024)
#define SDL_FIBER_ASYNCIFY_STACK (64 * 1024)

static emscripten_fiber_t g_stSdlMainFiber;
static _Alignas(16) char g_abSdlMainAsyncifyStack[1024 * 1024];
static SdlHandle *g_pSdlFibers;
static SdlHandle *g_pSdlCurrentFiber;

static void SdlFiberEntry(void *parameter)
{
    SdlHandle *fiber;

    fiber = (SdlHandle *)parameter;
    fiber->result = fiber->startRoutine(fiber->parameter);
    fiber->done = TRUE;
    g_pSdlCurrentFiber = 0;
    emscripten_fiber_swap(&fiber->fiber, &g_stSdlMainFiber);
}

static BOOL SdlFiberReady(const SdlHandle *fiber, Uint32 now)
{
    if (fiber->done)
        return FALSE;
    if (fiber->waitingOn != 0 && fiber->waitingOn->signaled)
        return TRUE;
    return !fiber->timed ? fiber->waitingOn == 0 : (Sint32)(now - fiber->wakeAt) >= 0;
}

/* The game's thread runs the fibers whose wait is over. */
static void SdlRunFibers(void)
{
    SdlHandle *fiber;

    if (g_pSdlCurrentFiber != 0)
        return;
    for (fiber = g_pSdlFibers; fiber != 0; fiber = fiber->nextFiber) {
        if (!SdlFiberReady(fiber, SDL_GetTicks()))
            continue;
        g_pSdlCurrentFiber = fiber;
        emscripten_fiber_swap(&g_stSdlMainFiber, &fiber->fiber);
        g_pSdlCurrentFiber = 0;
    }
}

/* A fiber waits for EVENT (or nothing) until its timeout: back to the
 * game's thread. */
static void SdlFiberYield(SdlHandle *event, DWORD milliseconds)
{
    SdlHandle *fiber;

    fiber = g_pSdlCurrentFiber;
    fiber->waitingOn = event;
    fiber->timed = milliseconds != INFINITE;
    fiber->wakeAt = SDL_GetTicks() + milliseconds;
    g_pSdlCurrentFiber = 0;
    emscripten_fiber_swap(&fiber->fiber, &g_stSdlMainFiber);
    fiber->waitingOn = 0;
    fiber->timed = FALSE;
}

/* The browser called in while the game waits (a timer, the sound): no
 * waiting there. */
EM_JS(int, SdlBrowserCalledIn, (), { return Asyncify.currData ? 1 : 0; });

/* A loop in the game that watches the clock lets the browser and the
 * fibers run every 10 ms. */
void SdlThreadsPoll(void)
{
    static Uint32 last;

    if ((Uint32)(SDL_GetTicks() - last) < 10 || SdlBrowserCalledIn())
        return;
    SdlThreadsSleep(0);
    last = SDL_GetTicks();
}

/* The game's thread sleeps: the fibers run, and the browser between them. */
void SdlThreadsSleep(DWORD milliseconds)
{
    Uint32 until;

    if (g_pSdlCurrentFiber != 0) {
        SdlFiberYield(0, milliseconds);
        return;
    }
    until = SDL_GetTicks() + milliseconds;
    do {
        SdlRunFibers();
        emscripten_sleep(milliseconds == 0 ? 0 : 1);
    } while ((Sint32)(SDL_GetTicks() - until) < 0);
}
#endif

static int SdlThreadEntry(void *parameter)
{
    SdlHandle *handle;

    handle = (SdlHandle *)parameter;
    handle->result = handle->startRoutine(handle->parameter);
    return (int)handle->result;
}

HANDLE CreateEventA(LPVOID security, BOOL manualReset, BOOL initialState,
                    const char *name)
{
    SdlHandle *handle;

    (void)security;
    (void)name;
    handle = (SdlHandle *)SDL_calloc(1, sizeof(*handle));
    if (handle == 0)
        return 0;
    handle->type = SDL_HANDLE_EVENT;
#ifdef __EMSCRIPTEN__
    /* (Fibers need no synchronization: SDL without threads has none.) */
    handle->manualReset = manualReset;
    handle->signaled = initialState;
    return handle;
#endif
    handle->event = SdlCreateSyncEvent(manualReset, initialState);
    if (handle->event == NULL) {
        CloseHandle(handle);
        return 0;
    }
    return handle;
}

HANDLE CreateThread(LPVOID attributes, size_t stackSize,
                    LPTHREAD_START_ROUTINE startRoutine, LPVOID parameter,
                    DWORD creationFlags, DWORD *threadId)
{
    SdlHandle *handle;

    (void)attributes;
    (void)stackSize;
    (void)creationFlags;
    handle = (SdlHandle *)SDL_calloc(1, sizeof(*handle));
    if (handle == 0)
        return 0;
    handle->type = SDL_HANDLE_THREAD;
    handle->startRoutine = startRoutine;
    handle->parameter = parameter;
#ifdef __EMSCRIPTEN__
    (void)SdlThreadEntry;
    if (g_pSdlFibers == 0)
        emscripten_fiber_init_from_current_context(&g_stSdlMainFiber, g_abSdlMainAsyncifyStack,
                                                   sizeof(g_abSdlMainAsyncifyStack));
    /* The stacks are as aligned as the C stack. */
    handle->stack = aligned_alloc(16, SDL_FIBER_STACK);
    handle->asyncifyStack = aligned_alloc(16, SDL_FIBER_ASYNCIFY_STACK);
    if (handle->stack == 0 || handle->asyncifyStack == 0) {
        free(handle->stack);
        free(handle->asyncifyStack);
        SDL_free(handle);
        return 0;
    }
    emscripten_fiber_init(&handle->fiber, SdlFiberEntry, handle, handle->stack, SDL_FIBER_STACK,
                          handle->asyncifyStack, SDL_FIBER_ASYNCIFY_STACK);
    handle->nextFiber = g_pSdlFibers;
    g_pSdlFibers = handle;
    if (threadId != 0)
        *threadId = (DWORD)(size_t)handle;
    return handle;
#endif
    handle->thread = SDL_CreateThread(SdlThreadEntry, "game-thread", handle);
    if (handle->thread == 0) {
        SDL_free(handle);
        return 0;
    }
    if (threadId != 0)
        *threadId = (DWORD)SDL_GetThreadID(handle->thread);
    return handle;
}

BOOL SetEvent(HANDLE eventHandle)
{
    SdlHandle *event;

    if (eventHandle == 0 || eventHandle == INVALID_HANDLE_VALUE)
        return FALSE;
    event = (SdlHandle *)eventHandle;
    if (event->type != SDL_HANDLE_EVENT)
        return FALSE;
#ifdef __EMSCRIPTEN__
    event->signaled = TRUE;
    return TRUE;
#endif
    SdlSignalSyncEvent(event->event);
    return TRUE;
}

BOOL ResetEvent(HANDLE eventHandle)
{
    SdlHandle *event;

    if (eventHandle == 0 || eventHandle == INVALID_HANDLE_VALUE)
        return FALSE;
    event = (SdlHandle *)eventHandle;
    if (event->type != SDL_HANDLE_EVENT)
        return FALSE;
#ifdef __EMSCRIPTEN__
    event->signaled = FALSE;
    return TRUE;
#endif
    SdlResetSyncEvent(event->event);
    return TRUE;
}

DWORD WaitForSingleObject(HANDLE objectHandle, DWORD milliseconds)
{
    SdlHandle *object;
    int result;

    if (objectHandle == 0 || objectHandle == INVALID_HANDLE_VALUE)
        return WAIT_TIMEOUT;
    object = (SdlHandle *)objectHandle;
#ifdef __EMSCRIPTEN__
    (void)result;
    if (object->type == SDL_HANDLE_THREAD) {
        while (!object->done)
            SdlThreadsSleep(1);
        return WAIT_OBJECT_0;
    }
    if (g_pSdlCurrentFiber != 0) {
        /* A fiber hands back on every wait, or it would never stop. */
        SdlFiberYield(object, milliseconds);
    } else {
        Uint32 until;

        until = SDL_GetTicks() + milliseconds;
        while (!object->signaled &&
               (milliseconds == INFINITE || (Sint32)(SDL_GetTicks() - until) < 0))
            SdlThreadsSleep(1);
    }
    if (!object->signaled)
        return WAIT_TIMEOUT;
    if (!object->manualReset)
        object->signaled = FALSE;
    return WAIT_OBJECT_0;
#endif
    if (object->type == SDL_HANDLE_THREAD) {
        if (!object->joined) {
            SDL_WaitThread(object->thread, 0);
            object->joined = TRUE;
            object->thread = 0;
        }
        return WAIT_OBJECT_0;
    }
    result = SdlWaitSyncEvent(object->event, milliseconds);
    return result == 0 ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}

BOOL CloseHandle(HANDLE objectHandle)
{
    SdlHandle *object;

    if (objectHandle == 0 || objectHandle == INVALID_HANDLE_VALUE)
        return FALSE;
    object = (SdlHandle *)objectHandle;
#ifdef __EMSCRIPTEN__
    /* A fiber stays on the list: the game closes its handle once it ends. */
    if (object->type == SDL_HANDLE_THREAD)
        return TRUE;
#endif
    if (object->type == SDL_HANDLE_THREAD && !object->joined) {
        SDL_WaitThread(object->thread, 0);
        object->joined = TRUE;
        object->thread = 0;
    }
    SdlDestroySyncEvent(object->event);
    SDL_free(object);
    return TRUE;
}

HANDLE GetCurrentThread(void)
{
    return 0;
}

BOOL SetThreadPriority(HANDLE thread, int priority)
{
    (void)thread;
    (void)priority;
    return SDL_SetThreadPriority(SDL_THREAD_PRIORITY_HIGH) == 0;
}

/*
 *  Overlap-safe huge memory copy.
 *
 *  Retail object 0x419A40-0x419C0F (link order; see docs/ORDER.md).
 */
#include "game.h"

/* Function start: 0x419A40 */
void CopyHugeMemoryOverlapSafe(void *destination, void *source, int count)
{
#ifdef SDL_PORT
    /* The original's segment-sized chunks round-trip the pointers through 32
     * bits, which loses a 64-bit pointer (issue #37); in a flat address space
     * this is a memmove. */
    if (count != 0)
        memmove(destination, source, (size_t)count);
#else
    if (count == 0)
        return;
    if (DosFarPtrToNear(source) < DosFarPtrToNear(destination)) {
        destination = DosNearPtrToFar(DosFarPtrToNear(destination) + count);
        source = DosNearPtrToFar(DosFarPtrToNear(source) + count);
        for (;;) {
            if ((count -= 0xffff) > -1) {
                source = DosNearPtrToFar(DosFarPtrToNear(source) - 0xffff);
                destination = DosNearPtrToFar(
                    DosFarPtrToNear(destination) - 0xffff);
                DosMemmove(destination, source, 0xffff);
            } else
                break;
        }
        count += 0xffff;
        source = DosNearPtrToFar(DosFarPtrToNear(source) - count);
        destination = DosNearPtrToFar(DosFarPtrToNear(destination) - count);
        DosMemmove(destination, source, (unsigned int)count);
    } else {
        for (;;) {
            if ((count -= 0xffff) > -1) {
                DosMemmove(destination, source, 0xffff);
                source = DosNearPtrToFar(DosFarPtrToNear(source) + 0xffff);
                destination = DosNearPtrToFar(
                    DosFarPtrToNear(destination) + 0xffff);
            } else
                break;
        }
        count += 0xffff;
        DosMemmove(destination, source, (unsigned int)count);
    }
#endif
}

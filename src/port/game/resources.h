/* Game data: installations, packets and decompression (resources.c). */
#ifndef SDL_PORT_RESOURCES_H
#define SDL_PORT_RESOURCES_H

#include <stddef.h>

struct DiskFileRecord;
struct ObjectTypeData;
struct PacketSectionHandle;

#ifdef __cplusplus
extern "C" {
#endif

int SdlUsingDosData(void);
int SdlDecompressOriginLzw(const unsigned char *source,
                           size_t sourceSize,
                           unsigned char *destination,
                           size_t destinationSize,
                           size_t *writtenSize);
int SdlExtractOriginPacketSection(const unsigned char *archive,
                                  size_t archiveSize,
                                  unsigned int sectionIndex,
                                  unsigned char **section,
                                  size_t *sectionSize);
int SdlOriginalTitleSequenceAvailable(void);
void SdlCompleteDosInstallTable(struct DiskFileRecord *records);
/* The object-type records on disk are laid out the way the original's
 * ObjectTypeData is: 0xF3 bytes with four-byte pointer slots. Anywhere a
 * pointer is wider than that, a packet cannot be read straight into one. */
void SdlLoadObjectTypeRecord(char *fileName, short section,
                             struct ObjectTypeData *record);
/* PacketLoad, for a DOS data's LZW section. */
void *SdlLoadLzwPacketSection(struct PacketSectionHandle *handle,
                              void *destination, short flags);
/* LocateStreamsDirOnDisc: the STREAMS folder, in path. */
char *SdlLocateStreamsDirectory(char *path, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_RESOURCES_H */

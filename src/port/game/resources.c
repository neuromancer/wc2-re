/* SDL2-only support for the Origin packet containers used by DOS data. */
#include "game.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define ORIGIN_LZW_CLEAR_CODE 0x100
#define ORIGIN_LZW_STOP_CODE 0x101
#define ORIGIN_LZW_FIRST_CODE 0x102
#define ORIGIN_LZW_MAX_CODE_COUNT 0x1000
#define ORIGIN_PACKET_OFFSET_MASK 0x00ffffffU
#define ORIGIN_PACKET_MAX_SECTION_SIZE (16U * 1024U * 1024U)
#define SDL_TITLE_PATH_SIZE 4096

typedef struct SdlOriginLzwEntry {
    uint16_t prefix;
    unsigned char value;
} SdlOriginLzwEntry;

typedef struct SdlOriginLzwBitReader {
    const unsigned char *bytes;
    size_t byteCount;
    size_t bitPosition;
} SdlOriginLzwBitReader;

static int g_nSdlDosData = -1;

static uint32_t SdlReadLittleEndian32(const unsigned char *bytes)
{
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8) |
        ((uint32_t)bytes[2] << 16) |
        ((uint32_t)bytes[3] << 24);
}

static int SdlReadOriginLzwCode(SdlOriginLzwBitReader *reader,
                                   unsigned int width,
                                   uint16_t *code)
{
    size_t bytePosition;
    unsigned int sourceShift;
    unsigned int bitsRead;
    unsigned int bitsAvailable;
    unsigned int bitsNeeded;
    unsigned int bitsTaken;
    unsigned int mask;
    unsigned int value;

    value = 0;
    bitsRead = 0;
    while (bitsRead < width) {
        bytePosition = reader->bitPosition >> 3;
        if (bytePosition >= reader->byteCount)
            return 0;
        sourceShift = (unsigned int)(reader->bitPosition & 7);
        bitsAvailable = 8 - sourceShift;
        bitsNeeded = width - bitsRead;
        bitsTaken = bitsAvailable < bitsNeeded
            ? bitsAvailable : bitsNeeded;
        mask = (1U << bitsTaken) - 1;
        value |= ((reader->bytes[bytePosition] >> sourceShift) & mask)
            << bitsRead;
        reader->bitPosition += bitsTaken;
        bitsRead += bitsTaken;
    }
    *code = (uint16_t)value;
    return 1;
}

static int SdlWriteOriginLzwCode(
    const SdlOriginLzwEntry *dictionary, uint16_t code,
    unsigned char *destination, size_t destinationSize,
    size_t *destinationPosition, unsigned char *firstValue)
{
    unsigned char reverse[ORIGIN_LZW_MAX_CODE_COUNT];
    size_t reverseSize;

    reverseSize = 0;
    while (code >= ORIGIN_LZW_FIRST_CODE) {
        if (code >= ORIGIN_LZW_MAX_CODE_COUNT ||
            reverseSize >= sizeof(reverse))
            return 0;
        reverse[reverseSize++] = dictionary[code].value;
        code = dictionary[code].prefix;
    }
    if (code > 0xff || *destinationPosition >= destinationSize)
        return 0;
    *firstValue = (unsigned char)code;
    destination[(*destinationPosition)++] = *firstValue;
    while (reverseSize != 0) {
        if (*destinationPosition >= destinationSize)
            return 0;
        destination[(*destinationPosition)++] = reverse[--reverseSize];
    }
    return 1;
}

int SdlDecompressOriginLzw(const unsigned char *source,
                              size_t sourceSize,
                              unsigned char *destination,
                              size_t destinationSize,
                              size_t *writtenSize)
{
    SdlOriginLzwEntry dictionary[ORIGIN_LZW_MAX_CODE_COUNT];
    SdlOriginLzwBitReader reader;
    size_t destinationPosition;
    unsigned int codeWidth;
    unsigned int codeWidthThreshold;
    unsigned int dictionarySize;
    uint16_t code;
    uint16_t decodedCode;
    uint16_t previousCode;
    unsigned char firstValue;
    int specialCode;

    if (source == 0 || destination == 0 || writtenSize == 0)
        return 0;
    reader.bytes = source;
    reader.byteCount = sourceSize;
    reader.bitPosition = 0;
    destinationPosition = 0;
    *writtenSize = 0;

    codeWidth = 9;
    if (!SdlReadOriginLzwCode(&reader, codeWidth, &code))
        return 0;
    if (code == ORIGIN_LZW_STOP_CODE)
        return destinationSize == 0;
    if (code != ORIGIN_LZW_CLEAR_CODE)
        return 0;

    for (;;) {
        codeWidth = 9;
        codeWidthThreshold = 1U << codeWidth;
        dictionarySize = ORIGIN_LZW_FIRST_CODE;
        previousCode = ORIGIN_LZW_CLEAR_CODE;

        for (;;) {
            if (!SdlReadOriginLzwCode(&reader, codeWidth, &code))
                return 0;
            if (code == ORIGIN_LZW_STOP_CODE) {
                *writtenSize = destinationPosition;
                return destinationPosition == destinationSize;
            }
            if (code == ORIGIN_LZW_CLEAR_CODE)
                break;
            if (code > dictionarySize)
                return 0;

            specialCode = code == dictionarySize;
            decodedCode = specialCode ? previousCode : code;
            if (decodedCode == ORIGIN_LZW_CLEAR_CODE ||
                !SdlWriteOriginLzwCode(
                    dictionary, decodedCode, destination,
                    destinationSize, &destinationPosition,
                    &firstValue))
                return 0;

            if (previousCode != ORIGIN_LZW_CLEAR_CODE) {
                if (dictionarySize >= ORIGIN_LZW_MAX_CODE_COUNT)
                    return 0;
                dictionary[dictionarySize].prefix = previousCode;
                dictionary[dictionarySize].value = firstValue;
                dictionarySize++;
                if (specialCode) {
                    if (destinationPosition >= destinationSize)
                        return 0;
                    destination[destinationPosition++] = firstValue;
                }
                if (dictionarySize == codeWidthThreshold &&
                    codeWidth < 12) {
                    codeWidth++;
                    codeWidthThreshold <<= 1;
                }
            }
            previousCode = code;
        }
    }
}

int SdlExtractOriginPacketSection(const unsigned char *archive,
                                     size_t archiveSize,
                                     unsigned int sectionIndex,
                                     unsigned char **section,
                                     size_t *sectionSize)
{
    unsigned char *output;
    size_t writtenSize;
    uint32_t declaredFileSize;
    uint32_t directorySize;
    uint32_t entry;
    uint32_t nextEntry;
    uint32_t outputSize;
    uint32_t sectionCount;
    uint32_t sectionOffset;
    uint32_t sectionEnd;
    unsigned int compression;

    if (section == 0 || sectionSize == 0)
        return 0;
    *section = 0;
    *sectionSize = 0;
    if (archive == 0 || archiveSize < 8)
        return 0;

    declaredFileSize = SdlReadLittleEndian32(archive);
    entry = SdlReadLittleEndian32(archive + 4);
    directorySize = entry & ORIGIN_PACKET_OFFSET_MASK;
    if (declaredFileSize > archiveSize || directorySize < 8 ||
        directorySize > declaredFileSize || (directorySize & 3U) != 0)
        return 0;
    sectionCount = (directorySize >> 2) - 1;
    if (sectionIndex >= sectionCount)
        return 0;

    entry = SdlReadLittleEndian32(
        archive + ((size_t)sectionIndex + 1U) * 4U);
    compression = entry >> 24;
    sectionOffset = entry & ORIGIN_PACKET_OFFSET_MASK;
    if (sectionIndex + 1 == sectionCount) {
        sectionEnd = declaredFileSize;
    } else {
        nextEntry = SdlReadLittleEndian32(
            archive + ((size_t)sectionIndex + 2U) * 4U);
        sectionEnd = nextEntry & ORIGIN_PACKET_OFFSET_MASK;
    }
    if (sectionOffset < directorySize || sectionEnd <= sectionOffset ||
        sectionEnd > declaredFileSize)
        return 0;

    /* PacketLoad treats compression 1 and a DOS install's 0x20 as LZW, and
     * every other value as raw.  Kilrathi Saga MUSIC.MID uses 0xe0 for its
     * uncompressed MIDI sections. */
    if (compression != 1 && compression != 0x20) {
        outputSize = sectionEnd - sectionOffset;
        if (outputSize > ORIGIN_PACKET_MAX_SECTION_SIZE)
            return 0;
        output = (unsigned char *)malloc(outputSize != 0 ? outputSize : 1);
        if (output == 0)
            return 0;
        memcpy(output, archive + sectionOffset, outputSize);
        *section = output;
        *sectionSize = outputSize;
        return 1;
    }
    if (sectionEnd - sectionOffset < 4)
        return 0;

    outputSize = SdlReadLittleEndian32(archive + sectionOffset);
    if (outputSize == 0 || outputSize > ORIGIN_PACKET_MAX_SECTION_SIZE)
        return 0;
    output = (unsigned char *)malloc(outputSize);
    if (output == 0)
        return 0;
    if (!SdlDecompressOriginLzw(
            archive + sectionOffset + 4,
            sectionEnd - sectionOffset - 4,
            output, outputSize, &writtenSize)) {
        free(output);
        return 0;
    }
    *section = output;
    *sectionSize = writtenSize;
    return 1;
}

static int SdlOriginPacketHasSectionRange(
    const char *const *candidates, unsigned int candidateCount,
    unsigned int firstSection, unsigned int requiredSectionCount)
{
    unsigned char *archive;
    char resolved[SDL_TITLE_PATH_SIZE];
    size_t archiveSize;
    uint32_t declaredFileSize;
    uint32_t directorySize;
    uint32_t entry;
    uint32_t nextEntry;
    uint32_t packetSectionCount;
    uint32_t sectionEnd;
    uint32_t sectionOffset;
    unsigned int candidate;
    unsigned int section;
    int available;

    candidate = 0;
    while (candidate < candidateCount) {
        archive = 0;
        if (SdlResolvePath(
                candidates[candidate], resolved, sizeof(resolved))) {
            archive = (unsigned char *)SDL_LoadFile(
                resolved, &archiveSize);
        }
        candidate++;
        if (archive == 0)
            continue;

        available = 0;
        if (archiveSize >= 8) {
            declaredFileSize = SdlReadLittleEndian32(archive);
            entry = SdlReadLittleEndian32(archive + 4);
            directorySize = entry & ORIGIN_PACKET_OFFSET_MASK;
            if (declaredFileSize <= archiveSize && directorySize >= 8 &&
                directorySize <= declaredFileSize &&
                (directorySize & 3U) == 0) {
                packetSectionCount = (directorySize >> 2) - 1;
                if (firstSection <= packetSectionCount &&
                    requiredSectionCount <=
                        packetSectionCount - firstSection) {
                    available = 1;
                    section = firstSection;
                    while (section <
                           firstSection + requiredSectionCount) {
                        entry = SdlReadLittleEndian32(
                            archive + ((size_t)section + 1U) * 4U);
                        sectionOffset =
                            entry & ORIGIN_PACKET_OFFSET_MASK;
                        if (section + 1 == packetSectionCount) {
                            sectionEnd = declaredFileSize;
                        } else {
                            nextEntry = SdlReadLittleEndian32(
                                archive +
                                ((size_t)section + 2U) * 4U);
                            sectionEnd =
                                nextEntry & ORIGIN_PACKET_OFFSET_MASK;
                        }
                        if (sectionOffset < directorySize ||
                            sectionEnd <= sectionOffset ||
                            sectionEnd > declaredFileSize) {
                            available = 0;
                            break;
                        }
                        section++;
                    }
                }
            }
        }
        SDL_free(archive);
        if (available != 0)
            return 1;
    }
    return 0;
}

int SdlOriginalTitleSequenceAvailable(void)
{
    const char *titleCandidates[2] = {
        "GAMEDAT/TITLE.VGA", "TITLE.VGA"
    };
    const char *fieldCandidates[2] = {
        "GAMEDAT/FIELD.V00", "FIELD.V00"
    };
    const char *rolandMusicCandidates[2] = {
        "GAMEDAT/MUSIC.R00", "MUSIC.R00"
    };
    const char *timbreCandidates[2] = {
        "GAMEDAT/WING2.TIM", "WING2.TIM"
    };

    if (g_bSdlCutsceneOnly != 0) {
        SdlRunSelectedCampaignCutscene();
        SdlFinishCutsceneOnly();
        return 0;
    }
    return SdlOriginPacketHasSectionRange(
               titleCandidates, 2, 0, 13) &&
        SdlOriginPacketHasSectionRange(
               fieldCandidates, 2, 1, 1) &&
        SdlOriginPacketHasSectionRange(
               rolandMusicCandidates, 2, 19, 1) &&
        SdlOriginPacketHasSectionRange(
               timbreCandidates, 2, 1, 1);
}

/* A DOS install's packets flag their sections 0xc1, which the Kilrathi Saga's
 * conversion rewrote to 0xe0; COCKPIT.VGA, which every install has, tells them
 * apart. */
int SdlUsingDosData(void)
{
    unsigned char header[8];
    int file;
    int bytesRead;

    if (g_nSdlDosData >= 0)
        return g_nSdlDosData;
    file = _open("GAMEDAT/COCKPIT.VGA", 0x8000);
    if (file == -1)
        file = _open("COCKPIT.VGA", 0x8000);
    if (file == -1)
        return 0;
    g_nSdlDosData = 0;
    bytesRead = (int)_read(file, header, sizeof(header));
    _close(file);
    if (bytesRead == (int)sizeof(header) && header[7] == 0xc1)
        g_nSdlDosData = 1;
    return g_nSdlDosData;
}

void SdlCompleteDosInstallTable(DiskFileRecord *records)
{
    const DiskFileRecord expansionRecords[4] = {
        { "MODULE.002", 1, 7, 73 },
        { "BRIEFING.002", 1, 2, 74 },
        { "CAMP.002", 1, 2, 75 },
        { "TITLE1.VGA", 1, 2, 76 }
    };

    memset(&records[72], 0, sizeof(DiskFileRecord) * 5);
    memcpy(&records[72], expansionRecords, sizeof(expansionRecords));
}

/*
 *  An object-type record on disk is 0xF3 bytes with four-byte pointer slots:
 *  read it in that shape and copy the pointer-free runs across. Every caller
 *  sets the pointers afterwards.
 */
#define OBJECT_DATA_RECORD_BYTES 0xf3
#define OBJECT_DATA_HEAD_BYTES   0x2e  /* displayName..cruiseVelocity */
#define OBJECT_DATA_TAIL_OFFSET  0x32  /* acceleration */
#define OBJECT_DATA_TAIL_BYTES   0xb9  /* acceleration..armorRight */

void SdlLoadObjectTypeRecord(char *fileName, short section,
                                struct ObjectTypeData *record)
{
    unsigned char packed[OBJECT_DATA_RECORD_BYTES];

    memset(packed, 0, sizeof(packed));
    if (LoadPacketIntoBuffer(fileName, section, packed, 0) == 0)
        return;
    memcpy(record, packed, OBJECT_DATA_HEAD_BYTES);
    memcpy(&record->acceleration,
           packed + OBJECT_DATA_TAIL_OFFSET,
           OBJECT_DATA_TAIL_BYTES);
}

/* PacketLoad, for a DOS data's LZW section: a four-byte length, then the
 * stream. The original reported compressed data as an error. Returns the data,
 * or 0 with g_nPacketError set. */
void *SdlLoadLzwPacketSection(PacketSectionHandle *handle, void *destination,
                              short flags)
{
    unsigned char sizeBytes[4];
    unsigned char *data;
    unsigned char *compressedData;
    unsigned int compressedSize;
    unsigned int outputSize;
    size_t writtenSize;
    int allocatedPacket;

    if (handle->dataSize < 4 ||
        ReadDataFileAtOffset((unsigned short)handle->file,
                             (int)handle->dataOffset, 4,
                             sizeBytes) == 0) {
        g_nPacketError = 6;
        return 0;
    }
    outputSize = (unsigned int)sizeBytes[0] |
        ((unsigned int)sizeBytes[1] << 8) |
        ((unsigned int)sizeBytes[2] << 16) |
        ((unsigned int)sizeBytes[3] << 24);
    compressedSize = handle->dataSize - 4;
    compressedData = (unsigned char *)malloc(
        compressedSize != 0 ? compressedSize : 1);
    if (compressedData == 0) {
        g_nPacketError = 1;
        return 0;
    }
    handle->position = 4;
    if (ReadPacketSectionData(handle, compressedData,
                              compressedSize) == 0) {
        free(compressedData);
        return 0;
    }

    allocatedPacket = destination == 0;
    data = destination;
    /* Tagged as PacketLoad tags every packet it allocates: the shape code
     * stops with "not jefftep" on an untagged one (#77). */
    if (data == 0)
        data = AllocateTaggedMemory(outputSize, (short)(flags | 0x40));
    g_26_pLibraryCurrentLastPacketAllocation = data;
    if (data == 0) {
        g_nPacketError = 4;
    } else if (!SdlDecompressOriginLzw(
                   compressedData, compressedSize, data,
                   outputSize, &writtenSize)) {
        if (allocatedPacket != 0)
            ReleasePacketHandle(data);
        data = 0;
        g_26_pLibraryCurrentLastPacketAllocation = 0;
        g_nPacketError = 6;
    }
    free(compressedData);
    return data;
}

/* LocateStreamsDirOnDisc: STREAMS beside GAMEDAT, or in the working folder. */
char *SdlLocateStreamsDirectory(char *path, size_t size)
{
    char current[4096];
    const char *directory;
    int length;

    if (GetCurrentDirectoryA(sizeof(current), current) == 0)
        return 0;
    /* Only the final path component identifies GAMEDAT. Its spelling may
     * use any case, and an ancestor may also contain the word "gamedat". */
    directory = current + strlen(current);
    while (directory > current && directory[-1] != '/' &&
           directory[-1] != '\\')
        directory--;
    length = snprintf(path, size, "%s%s", current,
                      SDL_strcasecmp(directory, "gamedat") == 0
                          ? "/../streams/" : "/streams/");
    if (length < 0 || (size_t)length >= size)
        return 0;
    if (!SetCurrentDirectoryA(path))
        return 0;
    if (!SetCurrentDirectoryA(current))
        return 0;
    return path;
}

unsigned char *SdlLoadFontCopy(short section, size_t *size)
{
    static const char *const candidates[2] = {"FONTS.FNT", "GAMEDAT/FONTS.FNT"};
    unsigned char *font;
    short savedError;
    long length;
    size_t index;

    font = 0;
    *size = 0;
    savedError = g_nPacketError;
    for (index = 0; index < SDL_arraysize(candidates) && font == 0; index++) {
        length = GetNamedPacketSize(candidates[index], section);
        if (length < 772 || length > 65535)
            continue;
        font = malloc((size_t)length);
        if (font == 0)
            continue;
        if (LoadNamedPacket(candidates[index], section, font, 0, 0, 0) != 0) {
            *size = (size_t)length;
        } else {
            free(font);
            font = 0;
        }
    }
    g_nPacketError = savedError;
    return font;
}

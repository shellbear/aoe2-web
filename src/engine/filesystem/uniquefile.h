// uniquefile.h: a file and its CRC, which tell one version of a file from
// another (the network code compares them before a game).
//
// Original path: not known; engine/filesystem/uniquefile.h is provisional
// (the Definitive Edition's is Engine/FileSystem/UniqueFilePath.cpp). The
// class name is from RTTI (ReflectClass<UniqueFile>); the member names
// FilePath and Crc are the ones the reflection registers
// (engine/filesystem/uniquefile.cpp); the methods' names are ours.

#pragma once

#include "engine/filesystem/filepath.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class UniqueFile {
public:
    // 0x4a26c0 inlines it.
    UniqueFile() : m_crc(0) {}
    // A file and its CRC, as the network code takes one from the disk
    // (0x657b85 expands it: the path copied, then the CRC).
    UniqueFile(const FilePath &path, unsigned int crc) : m_filePath(path), m_crc(crc) {}

    // The accessors the reflection holds; their copies kept out of line are
    // folded with other code of the same bytes (the getters with 0x436a60
    // and 0x4a1a00, the setters at 0x4a2d70 and 0x4a2280).
    void setFilePath(const FilePath &value) { m_filePath = value; }
    FilePath &getFilePath() { return m_filePath; }
    const FilePath &getFilePath() const { return m_filePath; }
    void setCrc(const unsigned int &value) { m_crc = value; }
    unsigned int &getCrc() { return m_crc; }
    const unsigned int &getCrc() const { return m_crc; }

    // The same file: the same CRC, storage point and name (the callers
    // expand it, the CRC compared first).
    bool operator==(const UniqueFile &other) const
    {
        return m_crc == other.m_crc && m_filePath.m_storagePoint == other.m_filePath.m_storagePoint
               && m_filePath.m_fileName == other.m_filePath.m_fileName;
    }

    // The file and its CRC as a text for messages, each line indented to a
    // depth: the path's description, then "Crc: <number>". 0x4a2770.
    String getDescription(int depth) const;
    // Computes the CRC of the file into m_crc; a failure to read the file
    // is returned and m_crc is left as it was. 0x4a2900.
    Result updateCrc();

    FilePath m_filePath;    // +0x0, "FilePath"
    unsigned int m_crc;     // +0x10, "Crc"
};

// Registers the class with the reflection (0x4a2b20).
void registerUniqueFile();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(UniqueFile, m_filePath) == 0x0, "");
static_assert(offsetof(UniqueFile, m_crc) == 0x10, "");
static_assert(sizeof(UniqueFile) == 0x14, "");
#endif

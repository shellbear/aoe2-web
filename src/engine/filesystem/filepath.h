// filepath.h: a path to a file: the place it is kept in and its name there.
//
// Original path: not known; engine/filesystem/filepath.h is provisional. The
// class name is from RTTI (ReflectClass<FilePath>); the member names
// StoragePoint and FileName are the ones the reflection registers
// (engine/filesystem/filepath.cpp). Only what the registration uses is
// declared: the rest of the class is not reconstructed yet.

#pragma once

#include "engine/filesystem/storagepoint.h"
#include "engine/strings/strings.h"

struct TFileDetails;

class FilePath {
public:
    // The default constructor sets the storage point to NONE (0x43a7f0
    // inlines it).
    FilePath() : m_storagePoint(StoragePoint::NONE) {}
    // A path in a storage point; TFileSystem::makeTempFilePath (0x82a7a0)
    // builds its result in place, moving the name in.
    FilePath(StoragePoint storagePoint, String fileName)
        : m_storagePoint(storagePoint), m_fileName(static_cast<String &&>(fileName))
    {
    }

    // The file's name for the operating system: the storage point's path
    // and the name, or the file of a mod that replaces it, through
    // TFileSystem::ResolvePath. The name is the Definitive Edition's
    // (PathSpec::Resolve, from the text of a checked call).
    String Resolve() const;             // 0x43a500
    // The CRC of the file, through TFileSystem::getFileCrc32 (0x43a790).
    Result getCrc32(unsigned int *crc) const;
    // Deletes the file (TFileSystem::DeleteFile; the file screens' delete).
    Result deleteFile() const;          // 0x43a880
    // Whether the file is there (through TFileSystem::FileExists, with the
    // resolved name).
    bool exists() const;                // 0x43aac0
    // The name of the file without its folder and extension
    // (engine/filesystem/pathutils.h's GetBaseName).
    String getBaseName() const;         // 0x43ab30
    // The path as a text for messages: "Storage Point: <number> '<name>'".
    // The name is ours, chosen to sort between getBaseName and getExtension.
    String getDescription() const;      // 0x43ac80
    // The extension of the file's name, with its '.', or an empty text
    // (engine/filesystem/pathutils.h's GetExtension).
    String getExtension() const;        // 0x43ad30
    // What the file system finds out of the file (TFileSystem::getFileInfo).
    // The name is ours, chosen to sort behind getExtension.
    Result getInfo(TFileDetails *details) const;    // 0x43ad90
    // The folder of the file's name, with its '\' (engine/filesystem/
    // pathutils.h's GetFolder). The name is ours, chosen to sort between
    // getInfo and makeUnique.
    String getParentFolder() const;     // 0x43adf0
    // The name changed, when a file of it is there already, to the first
    // "<folder><name> (<n>)<extension>" from n = 1 that is free (MoveFiles,
    // for a file to move, and the multiplayer save). The name is ours.
    void makeUnique();                  // 0x43aeb0
    // Gives the name an extension, or replaces the one it has
    // (engine/filesystem/pathutils.h's SetExtension).
    void setExtension(const char *extension);   // 0x43b6c0
    // The path of a name in this folder, "<folder>\<name>", in the same
    // storage point. Inline; 0x555bd0 is the copy the compiler kept out of
    // line (game/campaign/newdlccampaign.cpp; the name fits the order of the
    // decorated names there).
    FilePath append(const String &name) const { return FilePath(m_storagePoint, m_fileName + "\\" + name); }

    // The accessors the reflection holds; their copies kept out of line are
    // folded with other code of the same bytes: the getters with 0x436a60
    // and 0x428c70, the setters at 0x43b6f0 and 0x43b6e0.
    void setStoragePoint(const StoragePoint &value) { m_storagePoint = value; }
    StoragePoint &getStoragePoint() { return m_storagePoint; }
    const StoragePoint &getStoragePoint() const { return m_storagePoint; }
    void setFileName(const String &value) { m_fileName = value; }
    String &getFileName() { return m_fileName; }
    const String &getFileName() const { return m_fileName; }

    StoragePoint m_storagePoint;    // +0x0, "StoragePoint"
    String m_fileName;              // +0x4, "FileName"
};

// Registers the class with the reflection (0x43b470).
void registerFilePath();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(FilePath, m_storagePoint) == 0x0, "");
static_assert(offsetof(FilePath, m_fileName) == 0x4, "");
static_assert(sizeof(FilePath) == 0x10, "");
#endif

// resourcename.h: the name of a resource of the game's data: its number, or
// the file it is read from.
//
// Original path: not known; engine/resource/resourcename.h is provisional
// (the Definitive Edition has Engine/Resource/ResourceName.cpp). The class
// name is from RTTI (ReflectClass<ResourceName>); the member names
// ResourceId and FilePath are the ones the reflection registers
// (engine/resource/resourcename.cpp). Only what the registration uses is
// declared: the rest of the class is not reconstructed yet.

#pragma once

#include <string.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class TFile;

class ResourceName {
public:
    // 0x4647a0 inlines it.
    ResourceName() : m_resourceId(0), m_resourceType(0) {}
    // A resource by its number and its file, and the kind of resource as
    // four letters ('wav '). GameSoundEffectsManager's lambda (0x62b370) and
    // 0x6c246d build one in place, in the argument they pass.
    ResourceName(unsigned int resourceId, const FilePath &filePath, unsigned int type)
        : m_resourceId(resourceId), m_filePath(filePath), m_resourceType(type)
    {
    }
    // A resource by its file alone (no number, no kind): the compiler kept a
    // copy out of line in TMessagePanel's file (0x663a90).
    explicit ResourceName(const FilePath &filePath) : m_resourceId(0), m_filePath(filePath), m_resourceType(0) {}

    // The accessors the reflection holds (folded with other code of the same
    // bytes: the getters with 0x436a60 and 0x428c70, the setters with
    // 0x43b6f0 and at 0x465660).
    void setResourceId(const unsigned int &value) { m_resourceId = value; }
    unsigned int &getResourceId() { return m_resourceId; }
    const unsigned int &getResourceId() const { return m_resourceId; }
    void setFilePath(const FilePath &value) { m_filePath = value; }
    FilePath &getFilePath() { return m_filePath; }
    const FilePath &getFilePath() const { return m_filePath; }

    // The resource as a text for messages: "File: <the path's description>,
    // ResourceId: <number> ResType: <the type's name>". The name is ours
    // (the Definitive Edition's is not known), chosen to sort in front of
    // openFile.
    String getDescription() const;                      // 0x464a10
    // Opens its file for reading (the Definitive Edition's openFile; the
    // placeholder name is kept).
    Result openFile(ref_ptr<TFile> *file) const;    // 0x464ee0
    // The whole of its file (the Definitive Edition's loadData).
    Result loadData(std::vector<unsigned char> *bytes) const;   // 0x464b40
    // The same with a 0 behind it, unless the first byte is one (sic: the
    // Definitive Edition has the same test).
    Result loadText(std::vector<unsigned char> *bytes) const;   // 0x464d50

    unsigned int m_resourceId;  // +0x0, "ResourceId"
    FilePath m_filePath;        // +0x4, "FilePath"
    int m_resourceType;               // +0x14, not registered
};

// The order of two resource names: those without a number after those with
// one; two with a number by their storage point, then by their file name
// (strcmp). The numbers themselves are not compared. Inline: the trees of
// sounds inline it at most of their uses and call the copy the compiler kept
// out of line, 0x44dc50 (in the file of CursorSet, the first to need it), at
// the others. The trees' descents (engine/core/intrusivetree.h) expand it
// inside their loops and call it outside them: their orders' InLoop types
// use the forced copy below.
__forceinline int compareResourceNamesExpanded(const ResourceName &name, const ResourceName &other)
{
    if (name.m_resourceId != 0) {
        if (other.m_resourceId != 0) {
            if (name.m_filePath.m_storagePoint != other.m_filePath.m_storagePoint)
                return static_cast<int>(name.m_filePath.m_storagePoint) -
                       static_cast<int>(other.m_filePath.m_storagePoint);
            return strcmp(name.m_filePath.m_fileName.cString(), other.m_filePath.m_fileName.cString());
        }
        return -1;
    }
    if (other.m_resourceId != 0)
        return 1;
    return 0;
}

// Called everywhere else, never expanded: the executable's eight calls of
// 0x44dc50 are the trees' comparisons outside their loops.
__declspec(noinline) inline int compareResourceNames(const ResourceName &name, const ResourceName &other)
{
    return compareResourceNamesExpanded(name, other);
}

// Registers the class with the reflection (0x465410).
void registerResourceName();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ResourceName, m_resourceId) == 0x0, "");
static_assert(offsetof(ResourceName, m_filePath) == 0x4, "");
static_assert(sizeof(ResourceName) == 0x18, "");
#endif

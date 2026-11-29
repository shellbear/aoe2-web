// resourcemanager.h: the resources of the game's data. A package is a
// directory of the storage point DRS (resources\_common\drs\<name>\: sounds,
// graphics, terrain, interface, gamedata_x1, gamedata_x2), whose files are
// the resources, named "<number>.<type>" (50500.bina, 50754.slp, 5001.wav)
// or by a name of their own. The manager keeps the open packages in the order
// they are searched and finds a resource by its type and number or by its
// file's name; a handle holds a resource, whose bytes are read from the file
// when its first user comes and dropped when its last one goes. Files a mod
// has in a package's directory are in the package too, before the game's
// own.
//
// In this build the old archives of the game (the .drs files, whose name the
// storage point keeps) are gone: each one is a directory of loose files, and
// a package is read by listing that directory. Nothing here reads an archive.
//
// Original path: engine/resource/resourcemanager.cpp: the Definitive
// Edition's path for the same code (Engine/Resource/ResourceManager.cpp,
// which its checked calls pass), in this tree's lower case; the header's name
// is assumed. Resource, ResourceFile, RawMemoryResource and ResourcePackage
// are named by RTTI. gResourceManager and LoadResource are the Definitive
// Edition's names, from the text of a checked call
// ("gResourceManager.LoadResource(&resourceHandle, RESTYPE_BINARY,
// resourceId)"), as is the parameter name resourceHandle. The classes of the
// manager and of the handle have no name in either build; ResourceManager
// and ResourceHandle are ours, as are the names of the members, chosen to
// sort as the compiler emitted the functions (resourcemanager.cpp).
//
// A type is four characters held in a number, the first in its highest byte:
// 'bina' (0x62696e61) for binary data, 'slp ' (0x736c7020) for a shape, 'wav '
// for a sound. TypeToString gives the characters up to the first space, the
// extension of the resource's file.

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class ResourcePackage;

// Something loaded that a handle holds: counted by its users, with its bytes
// and their number. The deleting destructor (0x457320) is folded with
// std::_Facet_base's, the same bytes.
class Resource {
public:
    virtual ~Resource() {}
    // One more user; the first one of a ResourceFile reads its bytes.
    virtual void Acquire() = 0;                         // slot 1
    // One user less; the last one of a ResourceFile drops its bytes.
    virtual void Release() = 0;                         // slot 2
    // The bytes, null when there are none, and their number.
    virtual void *GetData() = 0;                        // slot 3
    virtual unsigned int GetDataSize() = 0;             // slot 4
};

// Bytes in memory that are a resource: what a file named by its path is read
// into (ResourceManager::LoadFile), or the room a shape is made in
// (TShape::CreateResource). Its slots 1, 3 and 4 are inline; the
// copies the compiler kept lie among TShape's functions (0x457380, 0x457f00,
// 0x457f60), in the first file that made one, as does its deleting
// destructor (0x4572f0).
class RawMemoryResource : public Resource {
public:
    // A copy of the bytes. The count of users is not set: /sdl has cleared
    // the object. Inline (ResourceManager::LoadFile inlines it).
    RawMemoryResource(const std::vector<char> &data) : m_data(data) {}
    // `size` bytes of 0 (TShape::CreateResource inlines it).
    RawMemoryResource(unsigned int size) { m_data.resize(size); }
    ~RawMemoryResource() override;                      // 0x462270
    void Acquire() override { m_users++; }
    void Release() override;                            // 0x463c70
    void *GetData() override { return m_data.size() > 0 ? &m_data[0] : NULL; }
    unsigned int GetDataSize() override { return m_data.size(); }

    int m_users;                // +0x4
    std::vector<char> m_data;   // +0x8
};

// A file of a package. Its bytes are read while somebody uses it.
class ResourceFile : public Resource {
public:
    // `mod` is the index of the mod the file is from, -1 for the game's own.
    // The flag is false at both constructions and nothing reads it.
    ResourceFile(ResourcePackage *package, const String &name, int mod, bool unk);  // 0x462120
    ~ResourceFile() override;                           // 0x4622d0; 0x4623d0 deleting
    void Acquire() override;                            // 0x462400
    void Release() override;                            // 0x463c80
    void *GetData() override;                           // 0x462d30
    unsigned int GetDataSize() override;                // 0x462d50

    // Drops the bytes and keeps the buffer (what the last user's Release
    // does).
    void FreeData();                                    // 0x462d20
    // The package's path, "\" and the name; "*Package Unloaded*\\" stands for
    // the package's path once the package is gone. The result is const: its
    // users copy it where they assign it.
    const String GetPath() const;                       // 0x462d60

    std::vector<char> m_data;       // +0x4, the bytes while it has users
    int m_users;                    // +0x10
    ResourcePackage *m_package;     // +0x14, null once the package is destroyed
    String m_name;                  // +0x18, the name in the package ("50500.bina")
    int m_mod;                      // +0x24, the mod the file is from, -1 for the game's own
    bool unk_0x28;                  // +0x28
};

// A directory of resource files: the files found in it, in the game's own
// data and in each enabled mod, sorted by name without regard to case.
class ResourcePackage {
public:
    // The one construction passes the package's name for both.
    ResourcePackage(const String &name, const String &path);   // 0x4621d0
    // Tells every file that its package is gone.
    ~ResourcePackage();                                         // 0x462340

    // Whether to add a file of this name: always, unless `mode` is 1 and the
    // package has one already. The mod's index is not read.
    bool CanAddFile(const String &name, int mod, int mode);     // 0x4625e0
    // The file of a name, or null: found by a binary search without regard
    // to case, then compared with the name in lower case.
    std::shared_ptr<ResourceFile> *FindFile(const String &name); // 0x4628e0
    // Appends the paths of the files "<path>*.<extension>" (the extension
    // may start with a '.'), each with the package's path in front.
    void FindFiles(const String &extension, std::vector<String> &files); // 0x4629f0

    // A copy of the path. Inline; a const copy where it is assigned (the
    // assignment copies it).
    String GetPath() const { return m_path; }

    String m_name;                                          // +0x0, the name the manager finds it by
    String m_path;                                          // +0xc, its directory in the storage point DRS
    std::vector<std::shared_ptr<ResourceFile> > m_files;    // +0x18, sorted by name
};

// What a caller holds a resource through: the resource is in use from the
// moment it is put in until the handle lets go of it.
class ResourceHandle {
public:
    ~ResourceHandle()
    {
        if (m_resource)
            m_resource->Release();
    }

    // Lets go of the resource held and holds `resource`. 0x458ae0 is the copy
    // the compiler kept out of line, among TShape's functions.
    void Set(const std::shared_ptr<Resource> &resource)
    {
        if (m_resource)
            m_resource->Release();
        m_resource = resource;
        if (nullptr != resource)
            resource->Acquire();
    }

    std::shared_ptr<Resource> m_resource;   // +0x0
};

// The open packages, in the order they are searched. It has no constructor
// or destructor of its own: the static initialiser of gResourceManager
// (0x410930) only registers the destructor of its vector (0x9a32b0).
class ResourceManager {
public:
    // Takes the package of this name off the list.
    void ClosePackage(const char *name);                                    // 0x462610
    // The file of a name, and the file "<id>.<type>", in the first package
    // that has it, or null.
    std::shared_ptr<ResourceFile> *FindFile(const String &name);            // 0x462780
    std::shared_ptr<ResourceFile> *FindFile(unsigned int type, unsigned int resourceId); // 0x4627d0
    // ResourcePackage::FindFiles for every package.
    void FindFilesInPackages(const String &extension, std::vector<String> &files); // 0x462cd0
    // The path of a resource in the storage point DRS ("No such resource
    // for id: %id" when there is none), and the path of a file within the
    // packages, by name and by type and number.
    Result GetPath(unsigned int type, unsigned int resourceId, FilePath *path); // 0x462e60
    bool GetPath(const String &name, String *path);                         // 0x463000
    bool GetPath(unsigned int type, unsigned int resourceId, String *path); // 0x463090
    // Where the file of a name is on disk: the directory of the storage
    // point DRS, or of the mod the file is from, and the file's path.
    bool GetPathOnDisk(const String &name, String *path);                   // 0x463120
    // Reads a file into a RawMemoryResource and puts it into the handle.
    Result LoadFile(ResourceHandle *resourceHandle, const String &path, StoragePoint storagePoint); // 0x463200
    // Puts the file "<id>.<type>" into the handle ("No such resource: %d"
    // when there is none).
    Result LoadResource(ResourceHandle *resourceHandle, unsigned int type, unsigned int resourceId); // 0x4635b0
    // Makes the package of a directory and lists its files: those of each
    // enabled mod first (once the mods are ready), then the game's own. With
    // `mode` 1 the package goes to the end of the list and a name is listed
    // once; otherwise it goes to the front and a name is listed as often as
    // it is found. Returns true, which no caller reads.
    bool OpenPackage(const char *name, int mode);                           // 0x4636f0
    // A type as text: its characters from the highest byte down, up to the
    // first space.
    String TypeToString(unsigned int type);                                 // 0x463c90

    std::vector<std::shared_ptr<ResourcePackage> > m_packages;              // +0x0
};

// The manager (0xada190).
extern ResourceManager gResourceManager;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(Resource) == 0x4, "");
static_assert(offsetof(RawMemoryResource, m_users) == 0x4, "");
static_assert(offsetof(RawMemoryResource, m_data) == 0x8, "");
static_assert(sizeof(RawMemoryResource) == 0x14, "");
static_assert(offsetof(ResourceFile, m_data) == 0x4, "");
static_assert(offsetof(ResourceFile, m_users) == 0x10, "");
static_assert(offsetof(ResourceFile, m_package) == 0x14, "");
static_assert(offsetof(ResourceFile, m_name) == 0x18, "");
static_assert(offsetof(ResourceFile, m_mod) == 0x24, "");
static_assert(offsetof(ResourceFile, unk_0x28) == 0x28, "");
static_assert(sizeof(ResourceFile) == 0x2c, "");
static_assert(offsetof(ResourcePackage, m_path) == 0xc, "");
static_assert(offsetof(ResourcePackage, m_files) == 0x18, "");
static_assert(sizeof(ResourcePackage) == 0x24, "");
static_assert(sizeof(ResourceHandle) == 0x8, "");
static_assert(sizeof(ResourceManager) == 0xc, "");
#endif

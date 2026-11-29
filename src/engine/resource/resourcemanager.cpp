// resourcemanager.cpp: the packages of resource files, their files and the
// manager that finds them (resourcemanager.h).
//
// Original path: engine/resource/resourcemanager.cpp (resourcemanager.h says
// why). The unit runs from 0x4613a0 to 0x464000: behind the functions of the
// palettes (0x461290, which makes one from a table of colours) and in front
// of engine/resource/resourcename.cpp, whose first function (0x464000) is an
// instance of the reflection's templates. Its functions lie in the order of
// their decorated names: the instances of templates first, then the
// constructors, the destructors, ResourceFile's deleting destructor, and the
// methods by their names: Acquire, CanAddFile, ClosePackage, FindFile (the
// manager's two, then the package's), FindFiles, FindFilesInPackages, FreeData,
// GetData, GetDataSize, GetPath (the file's, then the manager's three),
// GetPathOnDisk, LoadFile, LoadResource, OpenPackage, Release
// (RawMemoryResource's, then ResourceFile's) and TypeToString; then the
// members of the standard library whose names start with '_' and lower case.
// Its static is the manager, the 139th static initialiser (0x410930), at
// 0xada190; the initialiser only registers the destructor of its vector
// (0x9a32b0).
//
// Not written here, as they come from templates or from the compiler:
//   0x4613a0 to 0x461c60   std::sort's helpers for the files of a package
//                          (_Insertion_sort_unchecked, _Med3_unchecked,
//                          _Partition_by_median_guess_unchecked,
//                          _Pop_heap_hole_by_index, _Sort_unchecked) with the
//                          comparison of OpenPackage's lambda
//   0x461bb0               std::shared_ptr<ResourceFile>'s _Setp, which takes
//                          the new file
//   0x461ec0               std::make_shared<ResourcePackage>
//   0x461ff0               the swap of two std::shared_ptr (the sort's)
//   0x462020               std::vector<char>'s copy constructor
//   0x4623d0               ResourceFile's deleting destructor
//   0x463d40               std::_Ref_count_obj<ResourcePackage>::_Destroy
//                          (a jump to the destructor)
//   0x463d50, 0x463da0,    std::vector<char>'s _Tidy, _Emplace_reallocate and
//   0x463ed0               resize, which the destructor and the file's read
//                          need
// The manager's vector functions it calls are folded with those of the
// other vectors of std::shared_ptr (0x446dd0, 0x446fe0, 0x430330, 0x430dd0).
// ResourceHandle::Set, inline in the header, is not inlined here either: the
// executable calls it (0x458ae0) as this compiler does.
//
// LoadFile (tools/compare.py: same 0.88) is the executable's in its calls,
// tests and stores; the executable tests the failure through a bool it
// makes (setne, test) and lays the path's temporary out in its frame in
// another order (layout only; `!= nullptr` tried).

#include "engine/resource/resourcemanager.h"

#include <string.h>

#include <algorithm>
#include <memory>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/filesystem.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

// Defined here.

// 0x410930 (static initialiser 138)
ResourceManager gResourceManager;

// 0x462120
ResourceFile::ResourceFile(ResourcePackage *package, const String &name, int mod, bool unk)
    : m_users(0), m_package(package), m_name(name), m_mod(mod), unk_0x28(unk)
{
}

// 0x4621d0
ResourcePackage::ResourcePackage(const String &name, const String &path) : m_name(name), m_path(path)
{
}

// 0x462270
RawMemoryResource::~RawMemoryResource()
{
}

// 0x4622d0, 0x4623d0 (deleting)
ResourceFile::~ResourceFile()
{
}

// 0x462340
ResourcePackage::~ResourcePackage()
{
    for (unsigned int i = 0; i < m_files.size(); i++)
        m_files[i]->m_package = NULL;
}

// 0x462400
// The first user reads the file, from the mod it comes from or the game's
// own directory; a failure ends the program.
void ResourceFile::Acquire()
{
    m_users++;
    if (m_users == 1) {
        String path = GetPath();
        String fileName = g_modManager->getModPath(StoragePoint::DRS, path, m_mod);
        Result result = g_fileSystem->loadFileToMemoryBuffer(m_data, FilePath(StoragePoint::NONE, fileName));
        FatalOnFailure(result);
    }
}

// 0x4625e0
bool ResourcePackage::CanAddFile(const String &name, int mod, int mode)
{
    if (FindFile(name) != NULL && mode == 1)
        return false;
    return true;
}

// 0x462610
void ResourceManager::ClosePackage(const char *name)
{
    for (unsigned int i = 0; i < m_packages.size(); i++) {
        if (m_packages[i]->m_name == name) {
            m_packages.erase(m_packages.begin() + i);
            return;
        }
    }
}

// 0x462780
std::shared_ptr<ResourceFile> *ResourceManager::FindFile(const String &name)
{
    for (unsigned int i = 0; i < m_packages.size(); i++) {
        std::shared_ptr<ResourceFile> *file = m_packages[i]->FindFile(name);
        if (file != NULL)
            return file;
    }
    return NULL;
}

// 0x4627d0
// The type's text is made twice; the first is not used.
std::shared_ptr<ResourceFile> *ResourceManager::FindFile(unsigned int type, unsigned int resourceId)
{
    String typeName = TypeToString(type);
    String name("%d.%s", resourceId, TypeToString(type));
    return FindFile(name);
}

// 0x4628e0
std::shared_ptr<ResourceFile> *ResourcePackage::FindFile(const String &name)
{
    std::vector<std::shared_ptr<ResourceFile> >::iterator found =
        std::lower_bound(m_files.begin(), m_files.end(), name,
                         [](const std::shared_ptr<ResourceFile> &file, const String &name) {
                             return _stricmp(file->m_name.cString(), name.cString()) < 0;
                         });
    if (found == m_files.end() || _stricmp((*found)->m_name.cString(), name.LowerCase().cString()) != 0)
        return NULL;
    return &*found;
}

// 0x4629f0
void ResourcePackage::FindFiles(const String &extension, std::vector<String> &files)
{
    String bareExtension;
    if (extension[0] == '.')
        bareExtension = extension.SubString(1, extension.Length() - 1);
    else
        bareExtension = extension;
    String pattern("%s*.%s", GetPath().cString(), bareExtension.cString());
    std::vector<TFileInfo> found;
    g_fileSystem->FindAllMatchingFiles(pattern.cString(), &found, (FindFlags)0x41);
    for (unsigned int i = 0; i < found.size(); i++) {
        String path = GetPath();
        path += found[i].name;
        files.push_back(path);
    }
}

// 0x462cd0
void ResourceManager::FindFilesInPackages(const String &extension, std::vector<String> &files)
{
    for (unsigned int i = 0; i < m_packages.size(); i++)
        m_packages[i]->FindFiles(extension, files);
}

// 0x462d20
void ResourceFile::FreeData()
{
    m_data.clear();
}

// 0x462d30
void *ResourceFile::GetData()
{
    return m_data.size() > 0 ? &m_data[0] : NULL;
}

// 0x462d50
unsigned int ResourceFile::GetDataSize()
{
    return m_data.size();
}

// 0x462d60
const String ResourceFile::GetPath() const
{
    String path;
    if (m_package != NULL)
        path = static_cast<const String &>(m_package->GetPath());
    else
        path = "*Package Unloaded*\\";
    path += "\\";
    path += m_name;
    return path;
}

// 0x462e60
Result ResourceManager::GetPath(unsigned int type, unsigned int resourceId, FilePath *path)
{
    String fileName;
    if (!GetPath(type, resourceId, &fileName))
        return Result(0, "", 0, "No such resource for id: %id", resourceId);
    *path = FilePath(StoragePoint::DRS, fileName);
    return Result();
}

// 0x463000
bool ResourceManager::GetPath(const String &name, String *path)
{
    std::shared_ptr<ResourceFile> *file = FindFile(name);
    if (file != NULL) {
        *path = (*file)->GetPath();
        return true;
    }
    return false;
}

// 0x463090
bool ResourceManager::GetPath(unsigned int type, unsigned int resourceId, String *path)
{
    std::shared_ptr<ResourceFile> *file = FindFile(type, resourceId);
    if (file != NULL) {
        *path = (*file)->GetPath();
        return true;
    }
    return false;
}

// 0x463120
bool ResourceManager::GetPathOnDisk(const String &name, String *path)
{
    std::shared_ptr<ResourceFile> *file = FindFile(name);
    if (file != NULL) {
        path->Clear(false);
        if ((*file)->m_mod == -1)
            *path = g_fileSystem->GetStoragePointPath(StoragePoint::DRS);
        else
            *path += g_modManager->getMod((*file)->m_mod)->getDirectory(StoragePoint::DRS);
        *path += (*file)->GetPath();
        return true;
    }
    return false;
}

// 0x463200
Result ResourceManager::LoadFile(ResourceHandle *resourceHandle, const String &path, StoragePoint storagePoint)
{
    std::vector<char> data;
    {
        Result result = g_fileSystem->loadFileToMemoryBuffer(data, FilePath(storagePoint, path));
        if (result.failure)
            return result;
        result.inspected = true;
    }
    std::shared_ptr<RawMemoryResource> resource(new RawMemoryResource(data));
    resourceHandle->Set(resource);
    return Result();
}

// 0x4635b0
Result ResourceManager::LoadResource(ResourceHandle *resourceHandle, unsigned int type, unsigned int resourceId)
{
    std::shared_ptr<ResourceFile> *file = FindFile(type, resourceId);
    if (file != NULL) {
        resourceHandle->Set(*file);
        return Result();
    }
    return Result(0, "", 0, "No such resource: %d", resourceId);
}

// 0x4636f0
// The comparison of the sort's lambda is inlined in std::sort's helpers
// (0x461670 is _Med3_unchecked).
bool ResourceManager::OpenPackage(const char *name, int mode)
{
    String pattern("%s\\*", name);
    std::shared_ptr<ResourcePackage> package = std::make_shared<ResourcePackage>(name, name);
    if (mode == 1)
        m_packages.push_back(package);
    else
        m_packages.insert(m_packages.begin(), package);

    std::vector<TFileInfo> found;
    if (g_modManager->m_modsReady) {
        unsigned int modCount = g_modManager->m_mods.size();
        for (unsigned int mod = 0; mod < modCount; mod++) {
            ModPackage *modInfo = g_modManager->getMod(mod);
            if (modInfo == NULL || !modInfo->m_isEnabled)
                continue;
            String modPattern("%s%s\\*", modInfo->getDirectory(StoragePoint::DRS), name);
            g_fileSystem->FindAllMatchingFiles(modPattern.cString(), StoragePoint::NONE, &found, (FindFlags)0x41);
            for (unsigned int i = 0; i < found.size(); i++) {
                String fileName(found[i].name);
                if (package->CanAddFile(fileName, mod, mode))
                    package->m_files.push_back(
                        std::shared_ptr<ResourceFile>(new ResourceFile(package.get(), fileName, mod, false)));
            }
        }
    }

    g_fileSystem->FindAllMatchingFiles(pattern.cString(), StoragePoint::DRS, &found, (FindFlags)0x41);
    for (unsigned int i = 0; i < found.size(); i++) {
        String fileName(found[i].name);
        if (package->CanAddFile(fileName, 0, mode))
            package->m_files.push_back(std::shared_ptr<ResourceFile>(new ResourceFile(package.get(), fileName, -1, false)));
    }
    std::sort(package->m_files.begin(), package->m_files.end(),
              [](const std::shared_ptr<ResourceFile> &file, const std::shared_ptr<ResourceFile> &other) {
                  return _stricmp(file->m_name.cString(), other->m_name.cString()) < 0;
              });
    return true;
}

// 0x463c70
void RawMemoryResource::Release()
{
    m_users--;
}

// 0x463c80
void ResourceFile::Release()
{
    m_users--;
    if (m_users == 0)
        FreeData();
}

// 0x463c90
String ResourceManager::TypeToString(unsigned int type)
{
    char text[5];
    const char *character = reinterpret_cast<const char *>(&type) + 3;
    unsigned int length = 0;
    do {
        if (*character == ' ')
            break;
        text[length] = *character;
        character--;
        length++;
    } while (length < 4);
    text[length] = 0;
    return String(text);
}

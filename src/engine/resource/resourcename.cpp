// resourcename.cpp: ResourceName (resourcename.h). Partly reconstructed:
// only the registration with the reflection, which Engine::createTypes calls
// tenth, the instances of the reflection's templates it makes, the opening
// of a resource's file and its description.
//
// Original path: not known (provisional). The unit runs from 0x464000 to
// about 0x4658b0, where the instances of
// engine/serialize/serializers/stdserializer.h begin. Written besides: the
// members' readers from JSON (which every later ClassMember<C, unsigned int>
// and ClassMember<C, FilePath> shares) and the registry's read<FilePath>.
// Written also: getDescription (0x464a10), the text of a resource for
// messages. The members' read from a stream, write,
// describe and describeValue (0x464850 to 0x464990, 0x465190, 0x4652a0,
// 0x465680 to 0x465820) are named at the end, the registry's instances
// for FilePath (0x4642a0 to 0x4646a0) at the start. 0x464740 is
// std::vector's _Change_array, the library's. Not reconstructed yet: the
// helpers between 0x464b40 and 0x464ee0 other than loadData and loadText
// (0x464b40, 0x464d50, written). The writer of an unsigned int to JSON,
// 0x4658b0, is basicserializer.h's, written here.

#include "engine/resource/resourcename.h"

#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "engine/resource/resourcemanager.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        const Result checked = (expression); \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x464000
template
void ReflectClass<ResourceName>::addMember<unsigned int>(String name, void (ResourceName::*set)(const unsigned int &),
    unsigned int &(ResourceName::*get)(), const unsigned int &(ResourceName::*getConst)() const);

// 0x464150
template
void ReflectClass<ResourceName>::addMember<FilePath>(String name, void (ResourceName::*set)(const FilePath &),
    FilePath &(ResourceName::*get)(), const FilePath &(ResourceName::*getConst)() const);

// 0x4642a0
template
String ReflectRegistry::describe<FilePath>(const FilePath &value);

// 0x464370
template
String ReflectRegistry::dump<FilePath>(const FilePath &value);

// 0x464440
template
Result ReflectRegistry::read<FilePath>(const OmJson &json, FilePath &value);

// 0x464520
template
Result ReflectRegistry::read<FilePath>(Stream *pS, FilePath &value);

// 0x4645c0
template
Result ReflectRegistry::write<FilePath>(OmJson &json, const FilePath &value);

// 0x4646a0
template
Result ReflectRegistry::write<FilePath>(Stream *pS, const FilePath &value);

// 0x4647a0
template
void *ReflectClass<ResourceName>::create();

// 0x464a10
// "File: <the path described>, ResourceId: <number> ResType: <kind>".
String ResourceName::getDescription() const
{
    return String("File: %s, ResourceId: %d ResType: %s", m_filePath.getDescription().cString(), m_resourceId,
                  gResourceManager.TypeToString(m_resourceType).cString());
}

// 0x464b20 (for every ClassMember<C, unsigned int>)
template
const std::type_info &ClassMember<ResourceName, unsigned int>::getTypeInfo() const;

// 0x464b30
template
const std::type_info &ReflectClass<ResourceName>::getTypeInfo() const;

// 0x464ee0
// The resource's own file when it is there; else the file of the resource
// packages that holds it, among the DRS files.
Result ResourceName::openFile(ref_ptr<TFile> *file) const
{
    if (g_fileSystem->OpenFile(file, m_filePath, 0x1004))
        return Result("", 0);
    String path;
    if (!gResourceManager.GetPath(m_resourceType, m_resourceId, &path))
        return Result(0, "", 0, "Resource not found: %s", getDescription().cString());
    RESULT_CHECK(g_fileSystem->CreateFile(file, path.cString(), StoragePoint::DRS, 0x1004));
    return Result("", 0);
}

// 0x464b40
// 0.828: frame slots only; the executable puts the file's pointer and the
// two checks' Results in other slots (two attempts); the calls,
// tests and stores are in order. The file's counted
// pointer is a one-element array (lever ag), initialised
// `= {NULL}` (lever ba): 0.913.
Result ResourceName::loadData(std::vector<unsigned char> *bytes) const
{
    ref_ptr<TFile> file[1] = {NULL};
    RESULT_CHECK(openFile(file));
    bytes->resize(static_cast<unsigned int>(file[0].pointer->m_size));
    RESULT_CHECK(file[0].pointer->Read(reinterpret_cast<char *>(&bytes->at(0)), bytes->size()));
    return Result("", 0);
}

// 0x464d50
Result ResourceName::loadText(std::vector<unsigned char> *bytes) const
{
    RESULT_CHECK(loadData(bytes));
    if (bytes->empty() || bytes->front() != 0)
        bytes->push_back(0);
    return Result("", 0);
}

// 0x465120 (for every ClassMember<C, unsigned int>)
template
Result ClassMember<ResourceName, unsigned int>::read(const OmJson &json, void *pObject) const;

// 0x465210 (for every ClassMember<C, FilePath>)
template
Result ClassMember<ResourceName, FilePath>::read(const OmJson &json, void *pObject) const;

// 0x465330: Serializer<unsigned int>::read
// (engine/serialize/serializers/basicserializer.h), kept out of line here.

// 0x465330
// Serializer<unsigned int>::read (inline in basicserializer.h): the copy kept
// out of line here.
KEPT_OUT_OF_LINE(Serializer<unsigned int>::read);

// 0x465410
void registerResourceName()
{
    g_reflectRegistry->add(new ReflectClass<ResourceName>("ResourceName"));
    reflectMember("ResourceName", "ResourceId", &ResourceName::setResourceId, &ResourceName::getResourceId,
                  &ResourceName::getResourceId);
    reflectMember("ResourceName", "FilePath", &ResourceName::setFilePath, &ResourceName::getFilePath,
                  &ResourceName::getFilePath);
}

// The instances of the reflection's templates whose slots were written
// later (ClassMember's writes to JSON and texts, the other slots of the
// same members), in address order.

// 0x464850 (slots 6 and 7)
template
String ClassMember<ResourceName, unsigned int>::describe(void *pObject) const;

// 0x464910
template
String ClassMember<ResourceName, FilePath>::describe(void *pObject) const;

// 0x464990
template
String ClassMember<ResourceName, FilePath>::describeValue(void *pObject) const;

// 0x465190
template
Result ClassMember<ResourceName, unsigned int>::read(Stream *pS, void *pObject) const;

// 0x4652a0
template
Result ClassMember<ResourceName, FilePath>::read(Stream *pS, void *pObject) const;

// 0x465660
// ResourceName::setFilePath (inline in resourcename.h), kept out of line
// for the reflection's member pointer.
KEPT_OUT_OF_LINE(ResourceName::setFilePath);

// 0x465680
template
Result ClassMember<ResourceName, unsigned int>::write(OmJson &json, void *pObject) const;

// 0x4656f0
template
Result ClassMember<ResourceName, unsigned int>::write(Stream *pS, void *pObject) const;

// 0x465790
template
Result ClassMember<ResourceName, FilePath>::write(OmJson &json, void *pObject) const;

// 0x465820
template
Result ClassMember<ResourceName, FilePath>::write(Stream *pS, void *pObject) const;

// 0x4658b0 (Serializer<unsigned int>::write, basicserializer.h's: the first
// of stdserializer.h's helpers behind this file, the original's line 79 of
// that header)
// 0.742: the same calls in the same order; the executable makes the place's
// String and the place in other frame slots and copies the place into the
// argument of makeInteger (0x58e4d0) where this build passes it in place
// (two attempts; JSON writing, not reached by the game's run).
Result Serializer<unsigned int>::write(OmJson &json, int value)
{
    json.makeInteger(value, OmJsonLocation("stdserializer.h", 79));
    return Result("", 0);
}

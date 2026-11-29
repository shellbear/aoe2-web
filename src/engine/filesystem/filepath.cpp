// filepath.cpp: FilePath (filepath.h). Partly reconstructed: the
// registration with the reflection, which Engine::createTypes calls second,
// Resolve, which the start-up reaches, and exists and setExtension, which
// the intro movie's program mode reaches
// (game/programmode/movieprogrammode.cpp).
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it lies between the date and time functions (from 0x4375a0) and
// AppendToFilePathFileServer (0x43bc10), and holds FilePath's own functions
// (0x438060 on, 0x43b6c0), which are not reconstructed yet but Resolve,
// exists, getDescription, setExtension, getParentFolder and
// makeUnique. Their names fit the order: exists (0x43aac0)
// lies behind ClassMemberBase::describeValue (0x43aa60), and setExtension
// (0x43b6c0) behind registerFilePath and in front of the setters
// setFileName and setStoragePoint (0x43b6e0, 0x43b6f0). Its
// name, the Definitive Edition's (PathSpec::Resolve), fits the order of the
// decorated names: it follows the tree's Remove (0x43a3e0) and precedes the
// inline functions of the JSON classes (0x43a5f0 on).
//
// It is the first file that registers a class, so it holds the instances of
// the reflection's templates that every later file shares, the linker having
// kept the first copy of each (named below where they are written), and the
// inline functions of the JSON classes (OmJsonBase and the rest,
// engine/json) that the reflection's readers use.
//
// Not written here (each identified from its callers and code):
//   The compiler's deleting destructors of ClassMember<C, M> (0x4395e0) and
//   ReflectClass<T> (0x439650), template instances (those of ClassMemberBase,
//   OmJsonBase, OmJsonString and ReflectClassBase are claimed
//   below), and the destructors of ClassMemberBase (0x439410), OmJsonBase (0x439500)
//   and ReflectClassBase (0x439570) kept out of line for unwinding.
//   Inline functions of other headers kept out of line here: ref_ptr<T>'s
//   destructor at 0x4394b0 (engine/core/refcounted.h), FilePath's own
//   destructor at 0x439460 (its text at +0x4; claimed below), ClassMemberBase's
//   describeValue at 0x43aa60 (engine/reflect/reflect.h, claimed below with
//   KEPT_OUT_OF_LINE), Serializer<String>'s
//   read and write at 0x43b390 and 0x43b910 (stringserializer.h, named
//   below), and the text of a value's place, "%s(%d):%d", at 0x43ab90:
//   OmJson::locationText (json.h), which the registry's read and write from
//   JSON call for their failure (claimed below).
//   FilePath's setters (0x43b6e0 setFileName, 0x43b6f0 setStoragePoint):
//   inline in filepath.h (olddlccampaign.cpp calls setFileName in place),
//   kept out of line for the reflection's member pointers.

#include "engine/filesystem/filepath.h"

#include "engine/filesystem.h"
#include "engine/filesystem/fileserver.h"
#include "engine/filesystem/pathutils.h"
#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// 0x4396e0 (deleting)
// The inline destructor (reflect.h), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ClassMemberBase::~ClassMemberBase);

// 0x439750 (deleting)
// The inline destructor (json.h), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(OmJsonBase::~OmJsonBase);

// 0x4397d0 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(OmJsonString::~OmJsonString);

// 0x439860 (deleting)
// The inline destructor (reflect.h), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ReflectClassBase::~ReflectClassBase);

// 0x43a500
// The result of the resolution is not looked at.
String FilePath::Resolve() const
{
    String path;
    Result result = g_fileSystem->ResolvePath(m_storagePoint, m_fileName.cString(), &path, true);
    return path;
}

// 0x43a790
Result FilePath::getCrc32(unsigned int *crc) const
{
    return g_fileSystem->getFileCrc32(*this, crc);
}

// 0x43a880
Result FilePath::deleteFile() const
{
    return g_fileSystem->DeleteFile(*this);
}

// 0x43aa60
// ClassMemberBase::describeValue (slot 7, inline in reflect.h): the copy kept
// for the virtual tables.
KEPT_OUT_OF_LINE(ClassMemberBase::describeValue);

// 0x43aac0
bool FilePath::exists() const
{
    return g_fileSystem->FileExists(Resolve().cString(), StoragePoint::NONE);
}

// 0x43ab30
String FilePath::getBaseName() const
{
    return GetBaseName(m_fileName);
}

// 0x43ab90
// The text of a JSON value's place (engine/json/json.h), kept out of line.
KEPT_OUT_OF_LINE(OmJson::locationText);

// 0x43ac80
// "Storage Point: <number> '<name>'", for the logs and the failures.
String FilePath::getDescription() const
{
    return String("Storage Point: %d '%s'", (unsigned int)m_storagePoint, m_fileName.cString());
}

// 0x43ad30
String FilePath::getExtension() const
{
    return GetExtension(m_fileName);
}

// 0x43ad90
Result FilePath::getInfo(TFileDetails *details) const
{
    return g_fileSystem->getFileInfo(*this, details);
}

// 0x43adf0
String FilePath::getParentFolder() const
{
    return GetFolder(m_fileName.cString());
}

// 0x43aeb0
void FilePath::makeUnique()
{
    if (exists()) {
        String folder = getParentFolder();
        String name = getBaseName();
        String extension = getExtension();
        for (unsigned int number = 1;; number++) {
            FilePath candidate(m_storagePoint, String("%s%s (%d)%s", folder.cString(), name.cString(), number,
                                                      extension.cString()));
            if (!candidate.exists()) {
                *this = candidate;
                break;
            }
        }
    }
}

// 0x43b390
// Serializer<String>::read (inline in stringserializer.h): the copy kept out
// of line here.
KEPT_OUT_OF_LINE(Serializer<String>::read);

// 0x43b470
void registerFilePath()
{
    g_reflectRegistry->add(new ReflectClass<FilePath>("FilePath"));
    reflectMember("FilePath", "StoragePoint", &FilePath::setStoragePoint, &FilePath::getStoragePoint,
                  &FilePath::getStoragePoint);
    reflectMember("FilePath", "FileName", &FilePath::setFileName, &FilePath::getFileName, &FilePath::getFileName);
}

// 0x43b6c0
void FilePath::setExtension(const char *extension)
{
    SetExtension(m_fileName, extension);
}

// The instances of the reflection's templates this file is the first to use
// (the calls make them; these lines name them at their addresses).

// 0x438cb0 (also for int)
template
int compareValues<unsigned int>(const unsigned int &value, const unsigned int &other);

// 0x438cc0
template
void ReflectClass<FilePath>::addMember<String>(String name, void (FilePath::*set)(const String &),
    String &(FilePath::*get)(), const String &(FilePath::*getConst)() const);

// 0x438e10
template
void ReflectClass<FilePath>::addMember<StoragePoint>(String name, void (FilePath::*set)(const StoragePoint &),
    StoragePoint &(FilePath::*get)(), const StoragePoint &(FilePath::*getConst)() const);

// 0x438f60
template
String ReflectRegistry::describe<StoragePoint>(const StoragePoint &value);

// 0x439030
template
String ReflectRegistry::dump<StoragePoint>(const StoragePoint &value);

// 0x439100
template
Result ReflectRegistry::read<StoragePoint>(const OmJson &json, StoragePoint &value);

// 0x4391e0
template
Result ReflectRegistry::read<StoragePoint>(Stream *pS, StoragePoint &value);

// 0x439280
template
Result ReflectRegistry::write<StoragePoint>(OmJson &json, const StoragePoint &value);

// 0x439360
template
Result ReflectRegistry::write<StoragePoint>(Stream *pS, const StoragePoint &value);

// 0x439400 (a jump to RemoveAll)
template
IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::~IntrusiveTree();

// 0x439980 (a class's members by name; reflect.cpp's const Find jumps to it)
template
ClassMemberBase *IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::Find<String>(const String &key);

// 0x439ab0
template
ReflectTypeBase *IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_nameLink, ReflectNameHashOrder, false>::Find<unsigned int>(const unsigned int &key);

// 0x439ba0
template
ReflectTypeBase *IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_typeLink, ReflectTypeInfoOrder, false>::Find<std::type_info>(const std::type_info &key);

// FromLink and ToLink: compare.py's check of the calls reads names without
// their template arguments, so with these two pairs named here it flags the
// calls of the tree of types (link at +0x14, its pair at 0x426d50 and
// 0x427930, in commandline.cpp's range) in Find, Insert and InsertHelp as
// calls the binary does not make; the bytes are the same (exact).

// 0x439cd0 (for every tree whose link is at +0x10)
template
ClassMemberBase *IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::FromLink(IntrusiveTreeLink *link);

// 0x439ce0 (for every tree whose link is at +0x24)
template
ReflectTypeBase *IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_nameLink, ReflectNameHashOrder, false>::FromLink(IntrusiveTreeLink *link);

// 0x439d60
template
ClassMemberBase *IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::GetFirst();

// 0x439db0
template
ClassMemberBase *IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::GetNext(ClassMemberBase *element);

// 0x439e30
template
void IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::Insert(ClassMemberBase *element);

// 0x439f20
template
void IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_nameLink, ReflectNameHashOrder, false>::Insert(ReflectTypeBase *element);

// 0x43a010
template
void IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_typeLink, ReflectTypeInfoOrder, false>::Insert(ReflectTypeBase *element);

// 0x43a100
template
void IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::InsertHelp(IntrusiveTreeLink *z);

// 0x43a1f0
template
void IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_nameLink, ReflectNameHashOrder, false>::InsertHelp(IntrusiveTreeLink *z);

// 0x43a2d0
// The order of the two calls of getTypeInfo() and of the two FromLink differs
// from the binary's (same 0.90); the code is otherwise the same.
template
void IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_typeLink, ReflectTypeInfoOrder, false>::InsertHelp(IntrusiveTreeLink *z);

// 0x43a3e0
template
void IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::Remove(ClassMemberBase *element);

// 0x43a4b0
template
void IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::RemoveAll();

// 0x43a770 (for every tree whose link is at +0x10)
template
IntrusiveTreeLink *IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::ToLink(ClassMemberBase *element);

// 0x43a780 (for every tree whose link is at +0x24)
template
IntrusiveTreeLink *IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_nameLink, ReflectNameHashOrder, false>::ToLink(ReflectTypeBase *element);

// 0x43a7f0
template
void *ReflectClass<FilePath>::create();

// 0x43a8e0 (slots 6 and 7, for the String members of every class)
template
String ClassMember<FilePath, String>::describe(void *pObject) const;

// 0x43a960
template
String ClassMember<FilePath, StoragePoint>::describe(void *pObject) const;

// 0x43a9e0
template
String ClassMember<FilePath, StoragePoint>::describeValue(void *pObject) const;

// 0x43ae80
template
const std::type_info &ClassMember<FilePath, String>::getTypeInfo() const;

// 0x43ae90 (also ReflectEnum<StoragePoint>'s)
template
const std::type_info &ClassMember<FilePath, StoragePoint>::getTypeInfo() const;

// 0x43aea0
template
const std::type_info &ReflectClass<FilePath>::getTypeInfo() const;

// 0x43b180 (for the String members of every class)
template
Result ClassMember<FilePath, String>::read(const OmJson &json, void *pObject) const;

// 0x43b1f0 (for the String members of every class)
template
Result ClassMember<FilePath, String>::read(Stream *pS, void *pObject) const;

// 0x43b270
template
Result ClassMember<FilePath, StoragePoint>::read(const OmJson &json, void *pObject) const;

// 0x43b300
template
Result ClassMember<FilePath, StoragePoint>::read(Stream *pS, void *pObject) const;

// 0x43b6e0
// FilePath::setFileName (inline in filepath.h), kept out of line for the
// reflection's member pointer.
KEPT_OUT_OF_LINE(FilePath::setFileName);

// 0x43b6f0
// FilePath::setStoragePoint, likewise.
KEPT_OUT_OF_LINE(FilePath::setStoragePoint);

// 0x43b700 (for the String members of every class)
template
Result ClassMember<FilePath, String>::write(OmJson &json, void *pObject) const;

// 0x43b770 (for the String members of every class)
template
Result ClassMember<FilePath, String>::write(Stream *pS, void *pObject) const;

// 0x43b7f0
template
Result ClassMember<FilePath, StoragePoint>::write(OmJson &json, void *pObject) const;

// 0x43b880
template
Result ClassMember<FilePath, StoragePoint>::write(Stream *pS, void *pObject) const;

// 0x43b390: Serializer<String>::read
// (engine/serialize/serializers/stringserializer.h), kept out of line here.

// 0x43b910: Serializer<String>::write
// (engine/serialize/serializers/stringserializer.h), kept out of line here.

// The inline functions of the JSON classes (engine/json/json.h) this file is
// the first to need. They are inline in the original; defined here, where the
// executable has them, out of line (they are only called through the
// classes' virtual tables).

// 0x439460
// FilePath's destructor (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(FilePath::~FilePath);

// 0x4394b0
// ref_ptr<TFile>'s destructor (engine/core/refcounted.h), the instance kept
// out of line here.
template
ref_ptr<TFile>::~ref_ptr();

// 0x4398e0
String OmJsonString::toString(int indent) const
{
    return String("\"%s\"", m_value.cString());
}

// 0x439cf0 (slot 7)
ref_ptr<OmJsonBase> OmJsonBase::getElement(unsigned int index) const
{
    return ref_ptr<OmJsonBase>();
}

// 0x439df0 (slot 19)
const String &OmJsonBase::getString() const
{
    return s_emptyString;
}

// 0x439e10 (slot 2)
OmJsonBase::Type OmJsonString::getType() const
{
    return TYPE_STRING;
}

// 0x43a5f0
String OmJsonString::toJson() const
{
    String json = String("\"") + replaceAll(m_value, g_jsonEscapes) + String("\"");
    return json;
}

// 0x43a710 (OmJsonBase's slot 5; the linker's one body for the three)
String OmJsonBase::toJsonIndented(int indent) const
{
    return toJson();
}

// 0x43a710 (OmJsonReal's slot 3)
String OmJsonReal::toString(int indent) const
{
    return toJson();
}

// 0x43a710 (OmJsonBoolean's slot 3)
String OmJsonBoolean::toString(int indent) const
{
    return toJson();
}

// 0x43b910
// Serializer<String>::write, likewise. Same 0.75: the executable makes the
// place before the `new` and expands OmJsonString's constructor here, where
// this build calls its copy (0x43d930); the place in a named local first
// gives 0.69.
KEPT_OUT_OF_LINE(Serializer<String>::write);

// 0x43bb80
AppendToFilePathFileServer::AppendToFilePathFileServer(FilePath folder) : m_folder(folder)
{
}

// 0x43bc10
Result AppendToFilePathFileServer::resolve(const String &name, FilePath *path)
{
    *path = m_folder.append(name);
    return Result();
}

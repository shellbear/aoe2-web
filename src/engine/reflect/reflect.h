// reflect.h: the engine's reflection. A registry of the types the game reads
// and writes as data (its settings, the layouts of its screens, the packets
// of its network code): for each type its name and how to read, write and
// describe an object of it; for a class its members, each by name with the
// functions that set and get it; for an enumeration its values by name.
//
// Original path: engine/reflect/reflect.h, with engine/reflect/reflect.cpp
// (the source paths the executable passes for its checks). RTTI names the
// classes ReflectTypeBase, ReflectClassBase, ReflectEnumBase,
// ReflectEnumValueBase, ClassMemberBase and the templates ReflectClass<T>,
// ReflectEnum<E>, ClassMember<C, M> and ReflectTypeCustom<T>. Nothing else is
// named by the executable: the Definitive Edition's reconstruction recovered
// read, write, mpParentClass, pS and pObject from the texts of its checks
// (Engine/Reflect/Reflect.h there), and every other name is ours. The member
// names the game registers are the original names of those members (they
// are the texts the data files use).
//
// How it works. At start-up Engine::createTypes (engine/engine.cpp) calls one
// function per part of the engine and the game, each of which adds that
// part's types to the registry: `new ReflectClass<T>(name, parent)` added to
// the registry, then for each member a ClassMember<T, M> holding three
// pointers to member functions of T (set, get, and get on a const object);
// `new ReflectEnum<E>(name)` and its values. The registry keeps each type in
// two dictionaries: by its std::type_info, which is how a member's type is
// found, and by the hash of its name.
//
// The executable's layout of the code: reflect.cpp holds the functions of the
// base classes that are not inline. Every template instance (the classes'
// virtual functions, the functions that add a member or a value) lies in the
// first file that needs it, which is the file of the part that registers the
// type. Instances of identical code were folded by the linker: one
// destructor serves every ClassMember<C, M>, one every ReflectClass<T>, one
// every ReflectEnum<E>.

#pragma once

#include <stddef.h>
#include <string.h>

#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

#include "engine/core/intrusivetree.h"
#include "engine/json/json.h"
#include "engine/result.h"
#include "engine/serialize/stream.h"
#include "engine/strings/strings.h"

class Stream;

class ReflectTypeBase;
class ReflectClassBase;

// How a value of the type T is read from JSON: Serializer<T>::read(json,
// value). Defined below the registry, for the reflected types; the other
// types have specializations of their own (the headers included at the end).
template <class T>
class Serializer;

// The difference of two values: the order of the dictionaries that are
// ordered by a number. Called, not inlined (a function template outside a
// class, not declared inline); its instance at 0x438cb0 serves int and
// unsigned int alike.
template <typename T>
int compareValues(const T &value, const T &other);

template <typename T>
int compareValues(const T &value, const T &other)
{
    return value - other;
}

// What the registry knows of one type. 0x34 bytes.
//
// Visual C++ puts the overloads of a virtual function next to each other in
// the reverse order of their declaration: read() from JSON comes before
// read() from a stream, and describe(void *) before describe(int). The
// Definitive Edition, built with another compiler, has the stream functions
// and describe in the order of the declaration, and no JSON. The order of the
// decorated names agrees: the files that hold the instances have them in the
// order getTypeInfo, read, (the registration function), write.
//
// The functions are const: those of reflect.cpp walk a class's members with
// the intrusive tree's const accessors (first, next and a const Find, whose
// instances lie in reflect.cpp).
class ReflectTypeBase {
public:
    enum Kind {
        KIND_ENUM = 0,
        KIND_CLASS = 1,
        KIND_CUSTOM = 2,
    };

    // Inline: ReflectEnumBase's and ReflectTypeCustom's constructors build
    // it in place. The name is taken by value and moved in.
    ReflectTypeBase(String name, int kind) : m_name(std::move(name)), m_kind(kind) {}
    // 0x44aa00 is its deleting destructor, which ReflectEnumValueBase (of the
    // same size) shares. It does not store the class's virtual table: the
    // destructor is the compiler's.
    virtual ~ReflectTypeBase() = default;                                           // slot 0

    // The std::type_info of the type described.
    virtual const std::type_info &getTypeInfo() const = 0;                          // slot 1
    // Reads an object from a stream, or from JSON.
    virtual Result read(Stream *pS, void *pObject) const = 0;                       // slot 3
    virtual Result read(const OmJson &json, void *pObject) const = 0;              // slot 2
    // Writes an object to a stream, or to JSON.
    virtual Result write(Stream *pS, void *pObject) const = 0;                      // slot 5
    virtual Result write(OmJson &json, void *pObject) const = 0;                   // slot 4
    // What the type is made of, each line behind four spaces for every
    // level of `indent`.
    virtual String describe(int indent) const = 0;                                  // slot 7
    // An object of the type as text, its members with their types.
    virtual String describe(void *pObject) const = 0;                               // slot 6
    // An object of the type as text, its members' values only.
    virtual String describeValue(void *pObject) const = 0;                          // slot 8
    // A new object of the type; null for an abstract class.
    virtual void *create() = 0;                                                     // slot 9

    String m_name;                  // +0x4
    int m_kind;                     // +0x10, a Kind
    IntrusiveTreeLink m_typeLink;   // +0x14, in the registry's types
    IntrusiveTreeLink m_nameLink;   // +0x24, in the registry's names
};

// The order of the registry's types: that of their std::type_info.
struct ReflectTypeInfoOrder {
    int operator()(const ReflectTypeBase &type, const ReflectTypeBase &other) const
    {
        return (*this)(type, other.getTypeInfo());
    }
    int operator()(const ReflectTypeBase &type, const std::type_info &key) const
    {
        const std::type_info &info = type.getTypeInfo();
        if (info == key)
            return 0;
        return info.before(key) ? -1 : 1;
    }
};

// The order of the registry's names: that of the hashes of the names
// (String::Hash), so that a name is found by its hash.
struct ReflectNameHashOrder {
    int operator()(const ReflectTypeBase &type, const ReflectTypeBase &other) const
    {
        return compareValues(type.m_name.Hash(), other.m_name.Hash());
    }
    int operator()(const ReflectTypeBase &type, const unsigned int &hash) const
    {
        return compareValues(type.m_name.Hash(), hash);
    }
};

// ---------------------------------------------------------------------------
// Enumerations
// ---------------------------------------------------------------------------

// One value of an enumeration: its name and its number. 0x34 bytes.
class ReflectEnumValueBase {
public:
    // Inline in ReflectEnum<E>::addValue: the name is copied, not moved.
    ReflectEnumValueBase(String name, int value) : m_name(name), m_value(value) {}
    // 0x44aa00, shared with ReflectTypeBase.
    virtual ~ReflectEnumValueBase() = default;                                      // slot 0

    int value() const { return m_value; }

    String m_name;                  // +0x4
    int m_value;                    // +0x10
    IntrusiveTreeLink m_nameLink;   // +0x14, in the enumeration's names
    IntrusiveTreeLink m_valueLink;  // +0x24, in the enumeration's values
};

// The two orders of an enumeration's values: by name (strcmp) and by number.
struct ReflectEnumNameOrder {
    int operator()(const ReflectEnumValueBase &value, const ReflectEnumValueBase &other) const
    {
        return strcmp(value.m_name.cString(), other.m_name.cString());
    }
    int operator()(const ReflectEnumValueBase &value, const char *const &name) const
    {
        return strcmp(value.m_name.cString(), name);
    }
    int operator()(const ReflectEnumValueBase &value, const String &name) const
    {
        return strcmp(value.m_name.cString(), name.cString());
    }
};
struct ReflectEnumValueOrder {
    int operator()(const ReflectEnumValueBase &value, const ReflectEnumValueBase &other) const
    {
        return compareValues(value.value(), other.value());
    }
    int operator()(const ReflectEnumValueBase &value, const int &number) const
    {
        return compareValues(value.value(), number);
    }
};

// An enumeration. 0x74 bytes.
class ReflectEnumBase : public ReflectTypeBase {
public:
    // Inline. The name is copied for ReflectTypeBase, not moved. The
    // compiler expands it in the files that make one enumeration and calls
    // its out-of-line copy (0x497c00, in engine/ui/alignment.cpp, the first
    // file that makes two) in those that make several: /Ob1 expands an
    // inline function called more than once in a file only when it is small.
    ReflectEnumBase(String name) : ReflectTypeBase(name, KIND_ENUM) {}

    String describe(int indent) const override;                                     // slot 7, 0x44b330

    IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>
        m_names;                    // +0x34, the values by name (owns them)
    IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder>
        m_values;                   // +0x54, the values by number
};

// The enumeration E. Its functions lie in the first file that registers an
// enumeration (engine/filesystem/storagepoint.cpp); the instances for the
// other enumerations of an int are the same code. Those of a one-byte
// enumeration differ (the object's value is a byte), and lie in
// the first file that registers one, game/comm/commpackets.cpp (from
// 0x58ef90).
template <typename E>
class ReflectEnum : public ReflectEnumBase {
public:
    ReflectEnum(String name) : ReflectEnumBase(std::move(name)) {}

    const std::type_info &getTypeInfo() const override { return typeid(E); } // slot 1
    Result read(Stream *pS, void *pObject) const override;                          // slot 3, 0x468af0
    Result read(const OmJson &json, void *pObject) const override;                 // slot 2, 0x4689c0
    Result write(Stream *pS, void *pObject) const override;                         // slot 5, 0x46a5c0
    // Checks its value with reflect.h's path (0x46a2f0).
    Result write(OmJson &json, void *pObject) const override;                      // slot 4, 0x46a2f0
    using ReflectEnumBase::describe;
    String describe(void *pObject) const override;                                  // slot 6, 0x468900
    String describeValue(void *pObject) const override;                             // slot 8, the same code
    void *create() override { return new E(); }                                     // slot 9, 0x4688e0

    // Adds a value, which the enumeration then owns. A template defined
    // outside the class, so called: every instance is the same code, kept
    // once (0x4687e0).
    void addValue(String name, E value);
};

// The value written as its number ("intValue"; SWrite is
// engine/serialize/streamserializer.h's). 0.82: frame slots only (the
// executable keeps the number next to the result).
// The value read back as its number ("& intValue").
template <typename E>
Result ReflectEnum<E>::read(Stream *pS, void *pObject) const
{
    int intValue = 0;
    {
        const Result checked = SRead("", 0, "& intValue", pS, &intValue);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    *static_cast<E *>(pObject) = static_cast<E>(intValue);
    return Result("", 0);
}

template <typename E>
Result ReflectEnum<E>::write(Stream *pS, void *pObject) const
{
    int intValue = static_cast<int>(*static_cast<E *>(pObject));
    {
        const Result checked = SWrite("", 0, "intValue", pS, &intValue);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

template <typename E>
void ReflectEnum<E>::addValue(String name, E value)
{
    ReflectEnumValueBase *entry = new ReflectEnumValueBase(name, static_cast<int>(value));
    m_names.Insert(entry);
    m_values.Insert(entry);
}

// The name of the value, or a text saying it has none (for both texts).
template <typename E>
String ReflectEnum<E>::describe(void *pObject) const
{
    int number = static_cast<int>(*static_cast<E *>(pObject));
    const ReflectEnumValueBase *value = m_values.Find(number);
    if (value == NULL)
        return String("Error bad enum value: %d", number);
    return value->m_name;
}

template <typename E>
String ReflectEnum<E>::describeValue(void *pObject) const
{
    return describe(pObject);
}

// The value written as its name; a number with no name fails. The string
// is made by OmJson::makeString, which StoragePoint's instance (0x46a2f0)
// expands and the one-byte enumerations' (0x595530, game/comm/
// commpackets.cpp, a file of five enumerations) calls. Same 0.91 in
// StoragePoint's: the frame slots of the location's copy differ.
template <typename E>
Result ReflectEnum<E>::write(OmJson &json, void *pObject) const
{
    int number = static_cast<int>(*static_cast<E *>(pObject));
    const ReflectEnumValueBase *value = m_values.Find(number);
    if (value == NULL) {
        const Result checked = Result(0, "", 0, "No such enum value %s:%d", m_name.cString(), number);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    json.makeString(value->m_name, OmJsonLocation(__FILE__, 219)); // the original's line of reflect.h
    return Result("", 0);
}

// A value given by its name.
template <typename E>
Result ReflectEnum<E>::read(const OmJson &json, void *pObject) const
{
    if (json->getType() != OmJsonBase::TYPE_STRING)
        return Result("", 0, "Expected string for enum value");
    const String &name = json->getString();
    const ReflectEnumValueBase *value = m_names.Find(name);
    if (value == NULL)
        return Result(0, "", 0, "No such enum value %s::%s", m_name.cString(), name.cString());
    *static_cast<E *>(pObject) = static_cast<E>(value->m_value);
    return Result("", 0);
}

// ---------------------------------------------------------------------------
// Classes
// ---------------------------------------------------------------------------

// One member of a class. 0x20 bytes.
class ClassMemberBase {
public:
    // Inline: the name is moved in.
    ClassMemberBase(String name) : m_name(std::move(name)) {}
    // 0x4396e0; ClassMember<C, M>'s (0x4395e0) stores this class's virtual
    // table again, which a destructor the compiler writes would not.
    virtual ~ClassMemberBase() {}                                                   // slot 0

    // Reads the member of an object, through the accessor.
    virtual Result read(Stream *pS, void *pObject) const = 0;                       // slot 2
    virtual Result read(const OmJson &json, void *pObject) const = 0;              // slot 1
    // Writes the member of an object, through the const accessor.
    virtual Result write(Stream *pS, void *pObject) const = 0;                      // slot 4
    virtual Result write(OmJson &json, void *pObject) const = 0;                   // slot 3
    // The std::type_info of the member's type.
    virtual const std::type_info &getTypeInfo() const = 0;                          // slot 5
    // The member's value in the object as text, for ReflectClassBase's
    // describe(void *) and describeValue.
    virtual String describe(void *pObject) const = 0;                               // slot 6
    // Inline: 0x43aa60 is the copy in the first file that registers a
    // class (engine/filesystem/filepath.cpp).
    virtual String describeValue(void *pObject) const { return describe(pObject); } // slot 7

    String m_name;                  // +0x4
    IntrusiveTreeLink m_link;       // +0x10, in the class's members
};

// The order of a class's members: strcmp of their names.
struct ClassMemberNameOrder {
    int operator()(const ClassMemberBase &member, const ClassMemberBase &other) const
    {
        return strcmp(member.m_name.cString(), other.m_name.cString());
    }
    int operator()(const ClassMemberBase &member, const char *const &name) const
    {
        return strcmp(member.m_name.cString(), name);
    }
    int operator()(const ClassMemberBase &member, const String &name) const
    {
        return strcmp(member.m_name.cString(), name.cString());
    }
};

// The member of type M of the class C: a setter, and the accessors of the
// member in an object and in a const object. 0x2c bytes. Its functions lie
// in the first file that registers a member of that pair of types, and the
// linker folded those of the same code: one read(json) serves the String
// members of every class (0x43b180, engine/filesystem/filepath.cpp). The
// writer to JSON and the two texts (slots 3, 6 and 7) hand the member to
// Serializer<M>'s write, describe and describeValue.
template <class C, class M>
class ClassMember : public ClassMemberBase {
public:
    typedef void (C::*Setter)(const M &value);
    typedef M &(C::*Getter)();
    typedef const M &(C::*ConstGetter)() const;

    // Inline in ReflectClass<T>::addMember: the name is moved on.
    ClassMember(String name, Setter set, Getter get, ConstGetter getConst)
        : ClassMemberBase(std::move(name)), m_set(set), m_get(get), m_getConst(getConst)
    {
    }

    Result read(Stream *pS, void *pObject) const override;                          // slot 2
    Result read(const OmJson &json, void *pObject) const override;                 // slot 1
    Result write(Stream *pS, void *pObject) const override;                         // slot 4
    Result write(OmJson &json, void *pObject) const override;                      // slot 3
    const std::type_info &getTypeInfo() const override { return typeid(M); } // slot 5
    String describe(void *pObject) const override;                                  // slot 6
    String describeValue(void *pObject) const override;                             // slot 7

    Setter m_set;                   // +0x20
    Getter m_get;                   // +0x24, what the readers call
    ConstGetter m_getConst;         // +0x28, what the writers and the texts call
};

// The member read from JSON into the object, in place, by the reader of M.
template <class C, class M>
Result ClassMember<C, M>::read(const OmJson &json, void *pObject) const
{
    return Serializer<M>::read(json, (static_cast<C *>(pObject)->*m_get)());
}

// A member of the JSON object a class is read from: its name, its value,
// and whether a member of the class (or of a class it derives from) took it.
// 0x14 bytes; ReflectClassBase::read gathers them in a std::vector, whose
// instances lie in engine/reflect/reflect.cpp (_Emplace_reallocate, 0x44a1b0;
// the destruction of a range, 0x44a130). The name is ours.
struct JsonAttribute {
    JsonAttribute(String name, OmJson value) : name(std::move(name)), value(std::move(value)), used(false) {}

    String name;                    // +0x0
    OmJson value;                   // +0xc
    bool used;                      // +0x10
};

// A class. 0x64 bytes.
class ReflectClassBase : public ReflectTypeBase {
public:
    // 0x44a790. The name is taken by value and moved on to ReflectTypeBase.
    ReflectClassBase(String name, ReflectClassBase *pParentClass);
    // 0x439860; ReflectClass<T>'s (0x439650) stores this class's virtual
    // table again.
    ~ReflectClassBase() {}

    Result read(Stream *pS, void *pObject) const override;                          // slot 3, 0x44c070
    Result read(const OmJson &json, void *pObject) const override;                 // slot 2, 0x44ba70
    Result write(Stream *pS, void *pObject) const override;                         // slot 5, 0x44c920
    Result write(OmJson &json, void *pObject) const override;                      // slot 4, 0x44c540
    String describe(int indent) const override;                                     // slot 7, 0x44aee0
    String describe(void *pObject) const override;                                  // slot 6, 0x44b0a0
    String describeValue(void *pObject) const override;                             // slot 8, 0x44b520
    // Whether the class is abstract (create() then gives null).
    virtual bool isAbstract() const = 0;                                            // slot 10

    // Whether `other` is among the classes this one derives from.
    bool derivesFrom(const ReflectClassBase *other) const;              // 0x44aeb0
    // Reads into the object each attribute that names a member of this
    // class (not of its parents), marking it used; the first failure ends
    // it.
    Result readMembers(std::vector<JsonAttribute> &attributes, void *pObject) const; // 0x44c2d0

    String m_unknown;               // +0x34, left empty
    ReflectClassBase *mpParentClass; // +0x40
    IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>
        m_members;                  // +0x44, the members by name (owns them)
};

// Whether a class can be made: an abstract class gives null.
template <class T, bool Abstract = std::is_abstract<T>::value>
struct ReflectFactory {
    static void *create() { return new T(); }
};
template <class T>
struct ReflectFactory<T, true> {
    static void *create() { return NULL; }
};

// The class T. Its functions lie in the file that registers it.
template <class T>
class ReflectClass : public ReflectClassBase {
public:
    ReflectClass(String name, ReflectClassBase *pParentClass = NULL)
        : ReflectClassBase(std::move(name), pParentClass)
    {
    }

    const std::type_info &getTypeInfo() const override { return typeid(T); } // slot 1
    void *create() override { return ReflectFactory<T>::create(); }                 // slot 9
    bool isAbstract() const override { return std::is_abstract<T>::value; } // slot 10

    // Gives the class a member of type M, which it then owns. A template
    // defined outside the class, so called: each file that registers
    // members has the instances for its own types, in the order of M's
    // decorated name and then T's (game/ui/iconscreenpanel.cpp shows it).
    // The instances score same 0.97: the binary numbers the exception states
    // of the new member one higher (a state is allocated and never entered in
    // front of the name's first move), from a construct not found yet.
    template <class M>
    void addMember(String name, void (T::*set)(const M &), M &(T::*get)(), const M &(T::*getConst)() const);
};

template <class T>
template <class M>
void ReflectClass<T>::addMember(String name, void (T::*set)(const M &), M &(T::*get)(),
                                const M &(T::*getConst)() const)
{
    m_members.Insert(new ClassMember<T, M>(std::move(name), set, get, getConst));
}

// A type that reads, writes and describes itself (GameOptions). 0x34 bytes.
// Not reconstructed yet: its functions lie in the file of the type.
template <class T>
class ReflectTypeCustom : public ReflectTypeBase {
public:
    ReflectTypeCustom(String name) : ReflectTypeBase(name, KIND_CUSTOM) {}

    const std::type_info &getTypeInfo() const override;                             // slot 1
    Result read(Stream *pS, void *pObject) const override;                          // slot 3
    Result read(const OmJson &json, void *pObject) const override;                 // slot 2
    Result write(Stream *pS, void *pObject) const override;                         // slot 5
    Result write(OmJson &json, void *pObject) const override;                      // slot 4
    String describe(int indent) const override;                                     // slot 7
    String describe(void *pObject) const override;                                  // slot 6
    String describeValue(void *pObject) const override;                             // slot 8
    void *create() override;                                                        // slot 9
};

// ---------------------------------------------------------------------------
// The registry
// ---------------------------------------------------------------------------

// A type found in the registry, as the type the caller knows it is. Called,
// not inlined: a function template outside a class, not declared inline.
// Every instance is the same code, folded with other functions that return
// their argument (0x426d40).
template <class T>
T *reflectCast(ReflectTypeBase *type);

template <class T>
T *reflectCast(ReflectTypeBase *type)
{
    return static_cast<T *>(type);
}

// The registry of the reflected types. 0x40 bytes. Engine::create makes the
// one there is (g_reflectRegistry) and Engine::destroy deletes it; neither
// dictionary owns the types, which are never deleted.
class ReflectRegistry {
public:
    // Adds a type.
    void add(ReflectTypeBase *type)
    {
        m_types.Insert(type);
        m_names.Insert(type);
    }
    // The type of this name, or null.
    ReflectTypeBase *find(const String &name) { return m_names.Find(name.Hash()); }
    // The type of this std::type_info, or null (the dictionary's Find,
    // 0x439ba0).
    ReflectTypeBase *find(const std::type_info &type) { return m_types.Find(type); }
    // The type whose name has this hash, or null (the dictionary's Find,
    // 0x439ab0): how a stream names the class of a counted pointer's object.
    ReflectTypeBase *findByHash(unsigned int hash) { return m_names.Find(hash); }
    // The class of this name, or null when there is none or the type of that
    // name is not a class.
    ReflectClassBase *findClass(const String &name)
    {
        ReflectTypeBase *type = find(name);
        if (type != NULL && type->m_kind == ReflectTypeBase::KIND_CLASS)
            return reflectCast<ReflectClassBase>(type);
        return NULL;
    }

    // Adds the class T, derived from the class of the name `parentName`
    // (none when it is null). Called: each file that uses it has its own
    // instance.
    template <class T>
    void addClass(String name, const char *parentName);

    // Reads a value of the type T from JSON, by the reader of the type
    // registered for T: a failure when there is none. Called: each file that
    // uses it has its own instance (IconScreenButton's at 0x5534b0, the
    // alignments' at 0x47dd70).
    template <class T>
    Result read(const OmJson &json, T &value);
    // The description of a value of the type T, by the describer of the
    // type registered for T: a text saying there is none when there is
    // none. Called: each file that uses it has its own instance (Team::Id's
    // at 0x59b3d0).
    template <class T>
    String describe(const T &value);
    // The value only, by the describeValue of the type registered for T,
    // with the same text when there is none (the name is ours, chosen to
    // sort between describe and read: the comm handler's packets have two
    // blocks of instances, describe's from 0x576490 for
    // CommPacketHandler<T>'s slot 2 and this one's from 0x577330 for its
    // slot 3; 0x439030 is StoragePoint's).
    template <class T>
    String dump(const T &value);
    // Reads a value of the type T from a stream, by the reader of the type
    // registered for T: a failure when there is none. Called: each file that
    // uses it has its own instance (the comm handler's packets', 0x578a30 to
    // 0x5794d0; UniqueFile's, 0x56bc40, is one too).
    template <class T>
    Result read(Stream *pS, T &value);
    // Writes a value of the type T to a stream, by the writer of the type
    // registered for T: a failure when there is none. Called: each file that
    // uses it has its own instance (the comm handler's packets', 0x57ae30 to
    // 0x57b8d0).
    template <class T>
    Result write(Stream *pS, const T &value);
    // Writes a value of the type T to JSON, by the writer of the type
    // registered for T: a failure when there is none (StoragePoint's
    // instance at 0x439280, engine/filesystem/filepath.cpp).
    template <class T>
    Result write(OmJson &json, const T &value);

    IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_typeLink, ReflectTypeInfoOrder>
        m_types;                    // +0x0, the types by their std::type_info
    IntrusiveTree<ReflectTypeBase, &ReflectTypeBase::m_nameLink, ReflectNameHashOrder>
        m_names;                    // +0x20, the types by the hash of their name
};

// 0.920 in every instance (0x5506d0, 0x58af80...): calls, arguments and
// stores match in order; the executable puts the name's hash (and the new
// object's pointer) above the copied name's temporary in the frame, this
// build below it. Tried: the parent by a conditional expression
// (0.807), the new object in a named local (no change). Layout only.
template <class T>
void ReflectRegistry::addClass(String name, const char *parentName)
{
    ReflectClassBase *parent = NULL;
    if (parentName != NULL)
        parent = findClass(parentName);
    add(new ReflectClass<T>(name, parent));
}

template <class T>
Result ReflectRegistry::read(const OmJson &json, T &value)
{
    ReflectTypeBase *type = find(typeid(T));
    if (type == NULL)
        return Result(0, "", 0, "No Json (read) serializer registed for type: %s\n%s", typeid(T).name(),
                      json->m_location.toString().cString());
    return type->read(json, &value);
}

template <class T>
Result ReflectRegistry::write(Stream *pS, const T &value)
{
    ReflectTypeBase *type = find(typeid(T));
    if (type == NULL)
        return Result(0, "", 0, "No Binary (write) serializer registed for type: %s", typeid(T).name());
    return type->write(pS, const_cast<T *>(&value));
}

template <class T>
Result ReflectRegistry::write(OmJson &json, const T &value)
{
    ReflectTypeBase *type = find(typeid(T));
    if (type == NULL)
        return Result(0, "", 0, "No Json (write) serializer registed for type: %s\n%s", typeid(T).name(),
                      json->m_location.toString().cString());
    return type->write(json, const_cast<T *>(&value));
}

template <class T>
String ReflectRegistry::describe(const T &value)
{
    ReflectTypeBase *type = find(typeid(T));
    if (type == NULL)
        return String("No Binary (dump) serializer registed for type: %s", typeid(T).name());
    return type->describe(const_cast<T *>(&value));
}

template <class T>
String ReflectRegistry::dump(const T &value)
{
    ReflectTypeBase *type = find(typeid(T));
    if (type == NULL)
        return String("No Binary (dump) serializer registed for type: %s", typeid(T).name());
    return type->describeValue(const_cast<T *>(&value));
}

template <class T>
Result ReflectRegistry::read(Stream *pS, T &value)
{
    ReflectTypeBase *type = find(typeid(T));
    if (type == NULL)
        return Result(0, "", 0, "No binary (read) serializer registed for type: %s", typeid(T).name());
    return type->read(pS, &value);
}

// The registry (0xad1468): Engine::create makes it before anything is
// registered.
extern ReflectRegistry *g_reflectRegistry;

// How a value of the type T is written to a stream (the binary serializer):
// a number as its bytes, from a copy, and a String by its own writer, both
// expanded where a member is written; any other type by the writer the
// registry has for it, a failure when there is none (FilePath's instance at
// 0x4646a0, StoragePoint's at 0x439360, UniqueFile's in its own
// StreamSerializer, game/comm/commfiletransfer.cpp). The stream's type is a
// parameter so that the writing of the numbers can be expanded where the
// stream is known.
// The writer the registry has for a type (the reflection's binary
// serializer), the type's StreamSerializer unless it has one of its own
// (engine/serialize/streamserializer.h). Inline: the registry's reader and
// writer of the type are called, their instances lying in the first file
// that reads or writes the type (StoragePoint's at 0x4391e0 and 0x439360,
// FilePath's writer at 0x4646a0).
template <class T>
class StreamSerializer {
public:
    static Result Read(Stream *stream, T *value) { return g_reflectRegistry->read(stream, *value); }
    static Result Write(Stream *stream, T *value) { return g_reflectRegistry->write(stream, *value); }
};

// A counted pointer to an object of a reflected class: the hash of the
// class's name (0 for none), then the object by its class's writer; read
// back as a new object of the class the hash names. The bodies are in
// engine/serialize/serializers/refptrserializer.h: include it only in a
// file that holds an instance and instantiate the class there.
template <class T>
class StreamSerializer<ref_ptr<T> > {
public:
    static Result Read(Stream *pS, ref_ptr<T> *value);
    static Result Write(Stream *pS, ref_ptr<T> *value);
};

template <class T, bool Plain = std::is_arithmetic<T>::value>
struct ReflectBinary {
    // A member of the type is read and written by the type's own
    // StreamSerializer, called straight from ClassMember (one inline return).
    typedef StreamSerializer<T> Binary;
    template <class S>
    static Result read(S *pS, T *value)
    {
        return StreamSerializer<T>::Read(pS, value);
    }
    template <class S>
    static Result write(S *pS, T *value)
    {
        return StreamSerializer<T>::Write(pS, value);
    }
};

template <class T>
struct ReflectBinary<T, true> {
    typedef ReflectBinary Binary;
    static Result Read(Stream *pS, T *value) { return pS->Read(value, sizeof(T)); }
    static Result Write(Stream *pS, T *value)
    {
        T copy = *value;
        return pS->Write(&copy, sizeof(T));
    }
    template <class S>
    static Result read(S *pS, T *value)
    {
        return pS->Read(value, sizeof(T));
    }
    template <class S>
    static Result write(S *pS, T *value)
    {
        T copy = *value;
        return pS->Write(&copy, sizeof(T));
    }
};

// A typed index is written as its number's bytes, from a copy, as a plain
// value is (ClassMember<CommPacketVote, CommPlayerIndexIncludingGaia>'s slot
// 4, 0x594950, which other members of the type fold with).
template <class Tag, class T, T Count, T Invalid>
class TypedIndex;

// It is read by its reader, which the members' readers call (0x58e620 for
// CommPlayerIndexIncludingGaia, game/comm/commpackets.cpp's span): its
// number, by the plain value's reader (0x58e5c0 for an unsigned int), then
// stored. Called: a member of a class template defined outside the class.
template <class Tag, class T, T Count, T Invalid>
class StreamSerializer<TypedIndex<Tag, T, Count, Invalid> > {
public:
    static Result Read(Stream *pS, TypedIndex<Tag, T, Count, Invalid> *value);
};

template <class Tag, class T, T Count, T Invalid>
Result StreamSerializer<TypedIndex<Tag, T, Count, Invalid> >::Read(Stream *pS,
                                                                   TypedIndex<Tag, T, Count, Invalid> *value)
{
    T number;
    {
        Result checked = ReflectBinary<T, true>::read(pS, &number);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    *value = TypedIndex<Tag, T, Count, Invalid>(number);
    return Result("", 0);
}

// And read through it by the checked read (0x5a0200 for
// CommPlayerIndexIncludingGaia, game/comm/commpregamehoststate.cpp's span,
// which WorldPlayerIndexIncludingGaia's, a GameOptionsPlayer's member, folds
// with).
template <class Tag, class T, T Count, T Invalid>
Result SRead(const char *file, int line, const char *expression, Stream *stream, TypedIndex<Tag, T, Count, Invalid> *value)
{
    Result result = PassOnReference(StreamSerializer<TypedIndex<Tag, T, Count, Invalid> >::Read(stream, value));
    return result;
}

// And written as its number's bytes, from a copy, as a plain value is
// (gameoptionsplayer.cpp's and commpregamehoststate.cpp's instances).
template <class Tag, class T, T Count, T Invalid>
Result SWrite(const char *file, int line, const char *expression, Stream *stream,
              const TypedIndex<Tag, T, Count, Invalid> *value)
{
    TypedIndex<Tag, T, Count, Invalid> copy = *value;
    return PassOn(stream->Write(&copy, sizeof(copy)));
}

template <class Tag, class T, T Count, T Invalid>
struct ReflectBinary<TypedIndex<Tag, T, Count, Invalid>, false> {
    // Read by its StreamSerializer called straight from ClassMember
    // (0x590490 exact); written from a copy.
    struct Binary : StreamSerializer<TypedIndex<Tag, T, Count, Invalid> > {
        static Result Write(Stream *pS, TypedIndex<Tag, T, Count, Invalid> *value)
        {
            TypedIndex<Tag, T, Count, Invalid> copy = *value;
            return pS->Write(&copy, sizeof(copy));
        }
    };
    template <class S>
    static Result read(S *pS, TypedIndex<Tag, T, Count, Invalid> *value)
    {
        return StreamSerializer<TypedIndex<Tag, T, Count, Invalid> >::Read(pS, value);
    }
    template <class S>
    static Result write(S *pS, TypedIndex<Tag, T, Count, Invalid> *value)
    {
        TypedIndex<Tag, T, Count, Invalid> copy = *value;
        return pS->Write(&copy, sizeof(copy));
    }
};

template <>
struct ReflectBinary<String, false> {
    typedef ReflectBinary Binary;
    static Result Read(Stream *pS, String *value) { return value->Read(pS); }
    static Result Write(Stream *pS, String *value) { return value->Write(pS); }
    template <class S>
    static Result read(S *pS, String *value)
    {
        return value->Read(pS);
    }
    template <class S>
    static Result write(S *pS, String *value)
    {
        return value->Write(pS);
    }
};

// The member read from a stream into the object, in place, through the
// accessor, by the reader of M (a plain value's read expanded: 0x465190 for
// an unsigned int, 0x480000 for a bool). Any other type's StreamSerializer
// is called from here directly, not through ReflectBinary's read: one inline
// return, as the executable has it (ui::Rect's 0x47fbc0 and
// the registry's types, TextStyle's 0x47fcc0, exact).
template <class C, class M>
Result ClassMember<C, M>::read(Stream *pS, void *pObject) const
{
    return ReflectBinary<M>::Binary::Read(pS, &(static_cast<C *>(pObject)->*m_get)());
}

// The member written to a stream, through the const accessor, by the writer
// of M.
template <class C, class M>
Result ClassMember<C, M>::write(Stream *pS, void *pObject) const
{
    return ReflectBinary<M>::Binary::Write(pS, const_cast<M *>(&(static_cast<const C *>(pObject)->*m_getConst)()));
}

// The reader of a reflected type: the registry's. Inline: the members'
// readers expand it (0x47fd50); 0x643c10 is IconScreenButton's, kept out of
// line (game/ui/campaignmenuscreen.cpp's span).
template <class T>
class Serializer {
public:
    static Result read(const OmJson &json, T &value) { return g_reflectRegistry->read(json, value); }
    // The writer to JSON and the two texts of a reflected type: the
    // registry's, by the type's write(json), describe(void *) and
    // describeValue (0x439280, 0x438f60 and 0x439030 for StoragePoint).
    static Result write(OmJson &json, const T &value) { return g_reflectRegistry->write(json, value); }
    static String describe(const T &value) { return g_reflectRegistry->describe(value); }
    static String describeValue(const T &value) { return g_reflectRegistry->dump(value); }
};

// A typed index from and to JSON: its number, by the number's reader and
// writer. The reader is called (0x591250 for CommPlayerIndexIncludingGaia,
// game/comm/commpackets.cpp's span): a member of a class template defined
// outside the class; the writer is expanded (0x5948d0). Its text is the
// number's, "%u": ClassMember's slots 6 and 7 (0x58f030) call a describer
// that takes the number by value (0x54de90, game/campaign/campaign.cpp's
// span), which this build's describers of numbers do not (they take a
// reference): 0x58f030 and 0x54de90 are not credited.
template <class Tag, class T, T Count, T Invalid>
class Serializer<TypedIndex<Tag, T, Count, Invalid> > {
public:
    static Result read(const OmJson &json, TypedIndex<Tag, T, Count, Invalid> &value);
    static Result write(OmJson &json, const TypedIndex<Tag, T, Count, Invalid> &value)
    {
        return Serializer<T>::write(json, value.raw());
    }
    static String describe(const TypedIndex<Tag, T, Count, Invalid> &value)
    {
        return Serializer<T>::describe(value.raw());
    }
    static String describeValue(const TypedIndex<Tag, T, Count, Invalid> &value) { return describe(value); }
};

template <class Tag, class T, T Count, T Invalid>
Result Serializer<TypedIndex<Tag, T, Count, Invalid> >::read(const OmJson &json,
                                                             TypedIndex<Tag, T, Count, Invalid> &value)
{
    T number;
    {
        Result checked = Serializer<T>::read(json, number);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    value = TypedIndex<Tag, T, Count, Invalid>(number);
    return Result("", 0);
}

// The member written to JSON, through the const accessor, by the writer of
// M.
template <class C, class M>
Result ClassMember<C, M>::write(OmJson &json, void *pObject) const
{
    return Serializer<M>::write(json, (static_cast<const C *>(pObject)->*m_getConst)());
}

// The member's value as text, by M's describe; and its value only, by M's
// describeValue (the same text for most types: then the linker kept one
// body for both slots, 0x43a8e0 for a String member).
template <class C, class M>
String ClassMember<C, M>::describe(void *pObject) const
{
    return Serializer<M>::describe((static_cast<const C *>(pObject)->*m_getConst)());
}

template <class C, class M>
String ClassMember<C, M>::describeValue(void *pObject) const
{
    return Serializer<M>::describeValue((static_cast<const C *>(pObject)->*m_getConst)());
}

// What each line of a registration does: the registry finds the type of the
// name `className` and gives it a member, or a value. The name of the type
// is the first argument made (a String for the call), the member's name the
// last (a String for addMember or addValue), and the registry is read after
// both. The executable expands these at every call, 33 times in one
// function: under /Ob1 the compiler expands an inline function called more
// than once in a file only when it is small, and these are not (with plain
// `inline` it calls them), so they are __forceinline here; whether the
// original was, or a macro of the same shape, is not known.
template <class C, class M>
__forceinline void reflectMember(String className, const char *name, void (C::*set)(const M &), M &(C::*get)(),
                                 const M &(C::*getConst)() const)
{
    reflectCast<ReflectClass<C> >(g_reflectRegistry->find(className))->addMember(name, set, get, getConst);
}
template <typename E>
__forceinline void reflectValue(String enumName, const char *name, E value)
{
    reflectCast<ReflectEnum<E> >(g_reflectRegistry->find(enumName))->addValue(name, value);
}

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ReflectTypeBase, m_name) == 0x4, "");
static_assert(offsetof(ReflectTypeBase, m_kind) == 0x10, "");
static_assert(offsetof(ReflectTypeBase, m_typeLink) == 0x14, "");
static_assert(offsetof(ReflectTypeBase, m_nameLink) == 0x24, "");
static_assert(sizeof(ReflectTypeBase) == 0x34, "");
static_assert(offsetof(ReflectEnumValueBase, m_name) == 0x4, "");
static_assert(offsetof(ReflectEnumValueBase, m_value) == 0x10, "");
static_assert(offsetof(ReflectEnumValueBase, m_nameLink) == 0x14, "");
static_assert(offsetof(ReflectEnumValueBase, m_valueLink) == 0x24, "");
static_assert(sizeof(ReflectEnumValueBase) == 0x34, "");
static_assert(offsetof(ReflectEnumBase, m_names) == 0x34, "");
static_assert(offsetof(ReflectEnumBase, m_values) == 0x54, "");
static_assert(sizeof(ReflectEnumBase) == 0x74, "");
static_assert(offsetof(ClassMemberBase, m_name) == 0x4, "");
static_assert(offsetof(ClassMemberBase, m_link) == 0x10, "");
static_assert(sizeof(ClassMemberBase) == 0x20, "");
static_assert(offsetof(ReflectClassBase, m_unknown) == 0x34, "");
static_assert(offsetof(ReflectClassBase, mpParentClass) == 0x40, "");
static_assert(offsetof(ReflectClassBase, m_members) == 0x44, "");
static_assert(sizeof(ReflectClassBase) == 0x64, "");
static_assert(offsetof(ReflectRegistry, m_types) == 0x0, "");
static_assert(offsetof(ReflectRegistry, m_names) == 0x20, "");
static_assert(sizeof(ReflectRegistry) == 0x40, "");
static_assert(offsetof(JsonAttribute, value) == 0xc, "");
static_assert(offsetof(JsonAttribute, used) == 0x10, "");
static_assert(sizeof(JsonAttribute) == 0x14, "");
#endif

// The readers of the types that are not reflected.
#include "engine/serialize/serializers/basicserializer.h"
#include "engine/serialize/serializers/stdserializer.h"
#include "engine/serialize/serializers/stringserializer.h"
#include "engine/localization/localizedstringserializer.h"
#include "engine/ui/uiserializer.h"

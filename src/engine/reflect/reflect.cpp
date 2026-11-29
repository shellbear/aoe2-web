// reflect.cpp: the engine's reflection (reflect.h). Partly reconstructed.
//
// Original path: engine/reflect/reflect.cpp, the path ReflectClassBase's
// writer to JSON passes for its checks (0x44c540). The unit runs from
// 0x44a130 to 0x44cb80, where RegistryOptions' constructor starts the next
// file (the random numbers' file ends at 0x44a120). The registry
// (g_reflectRegistry, 0xad1468) is this file's: it lies between the random
// numbers' global (0xad1464) and RegistryOptions' (0xad146c), though nothing
// here reads it.
//
// Written here: ReflectClassBase's constructor, derivesFrom, the describes,
// describeValue, the reads, readMembers and the writes, and ReflectEnumBase's
// describe(int). Inline functions of headers kept out of line here, the
// first file that called them without expanding them, are claimed with
// KEPT_OUT_OF_LINE: OmJson::makeObject (0x44ab30) and error
// (0x44b780, engine/json/json.h), Result::prependFailure (0x44b900,
// engine/result.h), OmJsonLocation::toString (0x44c470, engine/json/json.h).
// In the unit but not written:
//   0x44a130 to 0x44a990   instances of the standard library and of Result's
//                          header that the checks need: the destruction of a
//                          range of Result's lines (0x44a130, which serves
//                          the vector of JsonAttribute too, 0x44a890), a
//                          vector's _Emplace_reallocate (0x44a1b0, the
//                          JsonAttribute's), a move construction (0x44a3f0),
//                          a vector of shared_ptr's emplace (0x44a480),
//                          make_shared<Result::FailureDescription>
//                          (0x44a650), a vector's destructor (0x44a8e0) and
//                          its element's (0x44a990)
//   (ReflectTypeBase's deleting destructor at 0x44aa00, the compiler's, is
//                          claimed below)
//   (the intrusive tree's instances at 0x44aa60 to 0x44aaf0 are claimed
//                          below: the members' const Find, first() and
//                          next() of the members and of an enumeration's
//                          names; GetFirst and GetNext of a tree
//                          linked at +0x24)
//   0x44ac80 to 0x44ae70   instances for the JSON writer (a vector's helpers)

#include "engine/reflect/reflect.h"

#include <vector>

#include "engine/core/indent.h"
#include "engine/json/json.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

ReflectRegistry *g_reflectRegistry;

// 0x44a790
ReflectClassBase::ReflectClassBase(String name, ReflectClassBase *pParentClass)
    : ReflectTypeBase(std::move(name), KIND_CLASS), mpParentClass(pParentClass)
{
}

// 0x44aa00 (deleting)
// The compiler's destructor, expanded in the deleting one
// (ReflectEnumValueBase's is the same code).
KEPT_OUT_OF_LINE_CALLED(ReflectTypeBase::~ReflectTypeBase);

// 0x44aa60
// The members' tree's const Find (intrusivetree.h): a jump to its Find
// (0x439980).
template
const ClassMemberBase *IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::Find<String>(
    const String &key) const;

// 0x44aa70
template
const ClassMemberBase *IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::first() const;

// 0x44aa80
template
const ReflectEnumValueBase *
IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::first() const;

// 0x44aa90
// GetFirst of a tree linked at +0x24 (the linker keeps one copy for all of
// them; the enumeration's values' is one).
template
ReflectEnumValueBase *
IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder>::GetFirst();

// 0x44aad0
template
const ClassMemberBase *IntrusiveTree<ClassMemberBase, &ClassMemberBase::m_link, ClassMemberNameOrder, true>::next(
    const ClassMemberBase *element) const;

// 0x44aae0
template
const ReflectEnumValueBase *
IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::next(
    const ReflectEnumValueBase *element) const;

// 0x44aaf0
// GetNext of a tree linked at +0x24, the same way.
template
ReflectEnumValueBase *
IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder>::GetNext(
    ReflectEnumValueBase *element);

// 0x44ab30
// OmJson::makeObject (inline in engine/json/json.h): the copy kept out of line
// here.
KEPT_OUT_OF_LINE(OmJson::makeObject);

// 0x44aeb0
bool ReflectClassBase::derivesFrom(const ReflectClassBase *other) const
{
    for (const ReflectClassBase *parent = mpParentClass; parent != NULL; parent = parent->mpParentClass) {
        if (parent == other)
            return true;
    }
    return false;
}

// 0x44aee0
String ReflectClassBase::describe(int indent) const
{
    String text = Indent(indent) + m_name + " (Class)\n";
    // What the parent says is made and dropped (so in the Definitive Edition
    // too).
    if (mpParentClass != NULL)
        mpParentClass->describe(indent + 1);
    for (const ClassMemberBase *pMember = m_members.first(); pMember != NULL; pMember = m_members.next(pMember))
        text += Indent(indent + 1) + pMember->m_name + " (" + pMember->getTypeInfo().name() + ")\n";
    return text;
}

// 0x44b0a0
// The object's members with their types and values, each line behind four
// spaces; the parent's part first, under "[base]".
String ReflectClassBase::describe(void *pObject) const
{
    String text = m_name + " (Class)\n";
    if (mpParentClass != NULL)
        text += Indent(String("[base]") + mpParentClass->describe(pObject), 1);
    for (const ClassMemberBase *pMember = m_members.first(); pMember != NULL; pMember = m_members.next(pMember)) {
        text += Indent(String("%s (%s) : %s", pMember->m_name.cString(), pMember->getTypeInfo().name(),
                              pMember->describe(pObject)), 1);
        if (!text.EndsWith(String("\n")))
            text += "\n";
    }
    return text;
}

// 0x44b330
// The values by name, each with its number. Same 0.976: the executable
// keeps indent + 1 in a frame slot set before first() is called, ours in a
// register; the calls and their arguments are the same.
String ReflectEnumBase::describe(int indent) const
{
    String text = Indent(indent) + m_name + " (Enum)\n";
    int valueIndent = indent + 1;
    for (const ReflectEnumValueBase *value = m_names.first(); value != NULL; value = m_names.next(value))
        text += Indent(valueIndent) + value->m_name + " " + String("%d", value->m_value) + "\n";
    return text;
}

// 0x44b520
// As describe(void *), with the members' values only; the parent's part is
// its describe(void *), types and all (so in the executable).
String ReflectClassBase::describeValue(void *pObject) const
{
    String text = m_name + " (Class)\n";
    if (mpParentClass != NULL)
        text += Indent(String("[base]") + mpParentClass->describe(pObject), 1);
    for (const ClassMemberBase *pMember = m_members.first(); pMember != NULL; pMember = m_members.next(pMember)) {
        text += Indent(String("%s: %s", pMember->m_name.cString(), pMember->describeValue(pObject)), 1);
        if (!text.EndsWith(String("\n")))
            text += "\n";
    }
    return text;
}

// 0x44b780
// OmJson::error (inline in engine/json/json.h): the copy kept out of line
// here.
KEPT_OUT_OF_LINE(OmJson::error);

// 0x44b900
// Result::prependFailure (inline in engine/result.h): the copy kept out of
// line here.
KEPT_OUT_OF_LINE(Result::prependFailure);

// 0x44ba70
// The members of the object are gathered first; the class's parent reads
// its own, then the class its own; a member no class took is a failure.
Result ReflectClassBase::read(const OmJson &json, void *pObject) const
{
    if (json->getType() != OmJsonBase::TYPE_OBJECT)
        return Result(0, "", 0, "Expected an object. %s", json->m_location.toString().cString());
    std::vector<JsonAttribute> attributes;
    for (const std::pair<const String, ref_ptr<OmJsonBase> > &member : json->getMembers())
        attributes.push_back(JsonAttribute(member.first, member.second));
    if (mpParentClass != NULL) {
        Result result = mpParentClass->readMembers(attributes, pObject);
        if (!result)
            return result;
    }
    {
        Result result = readMembers(attributes, pObject);
        if (!result)
            return result;
    }
    for (JsonAttribute &attribute : attributes) {
        if (!attribute.used)
            return json.error(String("'%s' is not an attribute of class '%s' (or its derived classes)",
                                     attribute.name.cString(), m_name.cString()));
    }
    return Result();
}

// 0x44c070
// The parent reads its members first, then the class its own, in the order
// they were added, as write writes them; the first failure ends it.
Result ReflectClassBase::read(Stream *pS, void *pObject) const
{
    if (mpParentClass != NULL) {
        Result result = mpParentClass->read(pS, pObject);
        if (!result)
            return result;
    }
    for (const ClassMemberBase *pMember = m_members.first(); pMember != NULL; pMember = m_members.next(pMember)) {
        // TODO(decomp): as in write, a copy of the engine's null JSON value
        // is held around each member's reading, unused.
        OmJson unused;
        Result result = pMember->read(pS, pObject);
        if (!result)
            return result;
    }
    return Result();
}

// 0x44c2d0
Result ReflectClassBase::readMembers(std::vector<JsonAttribute> &attributes, void *pObject) const
{
    for (JsonAttribute &attribute : attributes) {
        const ClassMemberBase *member = m_members.Find(attribute.name);
        if (member != NULL) {
            {
                Result result = member->read(attribute.value, pObject);
                if (!result)
                    return result;
            }
            attribute.used = true;
        }
    }
    return Result();
}

// 0x44c470
// OmJsonLocation::toString again (engine/json/json.h).
KEPT_OUT_OF_LINE(OmJsonLocation::toString);

// 0x44c540
// Makes the JSON an object unless it is one; the parent writes its members
// first, then the class its own, each into a value of its own (the engine's
// null at first) set as the object's member of its name. A member's failure
// gets the class's and the member's names and the member's type put in
// front.
Result ReflectClassBase::write(OmJson &json, void *pObject) const
{
    if (json->getType() != OmJsonBase::TYPE_OBJECT)
        json.makeObject(OmJsonLocation(__FILE__, __LINE__));   // :128
    if (mpParentClass != NULL) {
        Result result = mpParentClass->write(json, pObject);
        if (!result)
            return result;
    }
    for (const ClassMemberBase *pMember = m_members.first(); pMember != NULL; pMember = m_members.next(pMember)) {
        OmJson value;
        Result result = pMember->write(value, pObject);
        if (!result) {
            String message("%s::%s (%s)", m_name.cString(), pMember->m_name.cString(), pMember->getTypeInfo().name());
            result.prependFailure(__FILE__, 147, message.cString());
            return result;
        }
        json->setMember(pMember->m_name, value.m_value);
    }
    return Result();
}

// 0x44c920
// The parent writes its members first, then the class its own, in the order
// of their names; the first failure ends it.
Result ReflectClassBase::write(Stream *pS, void *pObject) const
{
    if (mpParentClass != NULL) {
        Result result = mpParentClass->write(pS, pObject);
        if (!result)
            return result;
    }
    for (const ClassMemberBase *pMember = m_members.first(); pMember != NULL; pMember = m_members.next(pMember)) {
        // TODO(decomp): the executable holds a copy of the engine's null
        // JSON value around each member's writing, unused; a local of the
        // writer to JSON's shape, probably.
        OmJson unused;
        Result result = pMember->write(pS, pObject);
        if (!result)
            return result;
    }
    return Result();
}

// refptrserializer.h: the reader of a counted pointer from JSON, the body of
// Serializer<ref_ptr<T> >::read (declared in basicserializer.h).
//
// Original path: not known; engine/serialize/serializers/refptrserializer.h
// is provisional (the original may have kept the body with the class). The
// executable names the class itself: the writer beside it fails with
// "Serializer< ref_ptr< T > >::write not implemented" (0x55e480, in
// game/campaign/sequence.cpp's span; not reconstructed). The body is kept
// out of basicserializer.h, which every file that reflects includes, because
// engine/ui/fontmanager.cpp has its own explicit specialization for
// ref_ptr<const ui::Font> (0x472340, a font by its name: "No such font
// registered: '%s'"), which no header declares: a body visible everywhere
// would be instantiated for fonts in the other files that read one. Include
// this header only in a file that holds an instance, and instantiate it
// there explicitly.
//
// The instances, each the same 1130 bytes, lie in the files of the types
// that hold such a member: ref_ptr<SequenceItem>'s at 0x55daf0
// (game/campaign/sequence.cpp) and ref_ptr<GameOptions>'s at 0x5a2950
// (game/comm/commpregamehoststate.cpp). The function is called, not inlined:
// a member of a class template defined outside the class.

#pragma once

#include <typeinfo>
#include <utility>

#include "engine/core/refcounted.h"
#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "engine/strings/strings.h"

// An object of a class derived from T's, which the JSON names: an object
// with the name of the class as "Type" and the object's members as "Data".
// The class must be reflected, derive from T's (T's own class does not
// count: ReflectClassBase::derivesFrom looks at the parents only) and not be
// abstract; a new object of it is read from "Data" and then held by `value`,
// which a failure leaves as it is. The texts' misspellings are the
// original's.
//
// Same 0.98 in both instances: the executable calls the success's
// constructor kept out of line (0x4327c0) where this build inlines it (the
// compiler's budget for inlining in one function, as in
// PlayerProfiles::save); everything else is the same code.
template <class T>
Result Serializer<ref_ptr<T> >::read(const OmJson &json, ref_ptr<T> &value)
{
    ReflectTypeBase *type = g_reflectRegistry->find(typeid(T));
    if (type == NULL)
        return Result(0, "", 0, "Type %s is not known to reflect system", typeid(T).name());
    ReflectClassBase *baseClass = dynamic_cast<ReflectClassBase *>(type);
    if (baseClass == NULL)
        return Result(0, "", 0, "Type is not a class! %s", typeid(T).name());
    if (json->getType() != OmJsonBase::TYPE_OBJECT)
        return Result(0, "", 0, "Expected object");

    OmJson typeMember = json.getMember("Type");
    if (typeMember->getType() != OmJsonBase::TYPE_STRING)
        return Result(0, "", 0, "Expected a string for reference type");
    String typeName = typeMember->getString();
    ReflectTypeBase *derivedType = g_reflectRegistry->find(typeName);
    if (derivedType == NULL)
        return Result(0, "", 0, "%s is not know to the reflect system", typeName.cString());
    ReflectClassBase *derivedClass = dynamic_cast<ReflectClassBase *>(derivedType);
    if (derivedClass == NULL)
        return Result(0, "", 0, "Type %s is not a class!", typeName.cString());
    if (!derivedClass->derivesFrom(baseClass))
        return Result(0, "", 0, "Class %s does not derrive from class %s", derivedType->m_name.cString(),
                      type->m_name.cString());
    if (derivedClass->isAbstract())
        return Result(0, "", 0, "Attempt to instantiate abstract class: %s", derivedClass->m_name.cString());

    OmJson data = json.getMember("Data");
    if (data->getType() == OmJsonBase::TYPE_NULL)
        return Result(0, "", 0, "Expected 'Data' attributed for derived class");
    ref_ptr<T> object(static_cast<T *>(derivedClass->create()));
    {
        // A failure is returned as it is; a success counts as inspected
        // (the shape of the RESULT_CHECK of other files: its own block).
        Result result = derivedClass->read(data, object.pointer);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    // The move assignment: `value` takes the new object and `object` lets go
    // of the old one at the end.
    value = std::move(object);
    return Result("", 0);
}

// The binary forms (StreamSerializer<ref_ptr<T> >, declared in
// engine/reflect/reflect.h). The instances, the same in both files, lie
// beside the JSON reader's: ref_ptr<SequenceItem>'s at 0x55cae0 (read) and
// 0x55d080 (write), ref_ptr<GameOptions>'s at 0x5a17f0 and 0x5a1bf0. The
// class written is T's, whatever the object's own class: its name's hash,
// then the object by T's writer.

// The hash of the class's name ("& typeHash"): 0 lets go of the object;
// otherwise a new object of the class of that name, held by `value`, is
// read by that class's reader.
template <class T>
Result StreamSerializer<ref_ptr<T> >::Read(Stream *pS, ref_ptr<T> *value)
{
    unsigned int typeHash;
    {
        const Result checked = SRead("", 0, "& typeHash", pS, &typeHash);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    if (typeHash == 0) {
        *value = static_cast<T *>(NULL);
        return Result("", 0);
    }
    ReflectTypeBase *pType = g_reflectRegistry->findByHash(typeHash);
    if (pType == NULL)
        return Result(0, "", 0, "Type %s is not known to reflect system", typeid(T).name());
    T *object = static_cast<T *>(pType->create());
    *value = object;
    {
        const Result checked = pType->read(pS, object);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

// No object is written as a 0 ("0"); an object as its class's name's hash
// and the object.
template <class T>
Result StreamSerializer<ref_ptr<T> >::Write(Stream *pS, ref_ptr<T> *value)
{
    if (value->pointer == NULL) {
        unsigned int none = 0;
        {
            const Result checked = SWrite("", 0, "0", pS, &none);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        return Result("", 0);
    }
    ReflectTypeBase *pType = g_reflectRegistry->find(typeid(T));
    if (pType == NULL)
        return Result(0, "", 0, "Type %s is not known to reflect system", typeid(T).name());
    unsigned int hash = pType->m_name.Hash();
    {
        const Result checked = SWrite("", 0, "pType->getName( ).GetHash( )", pS, &hash);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    {
        const Result checked = pType->write(pS, value->pointer);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

// "nullptr", or "ref_ptr:" and the object's own text by the describer of T
// (Serializer<T>::describe: the registry's for a reflected class, as
// ref_ptr<SequenceItem>'s 0x55d5f0 calls 0x55ca10; GameOptions describes
// itself). Its instances lie beside the readers: ref_ptr<SequenceItem>'s at
// 0x55d5f0, ref_ptr<GameOptions>'s at 0x5a2130. The text is named and
// returned (a move from it, not built in place).
template <class T>
String Serializer<ref_ptr<T> >::describe(const ref_ptr<T> &value)
{
    if (value.pointer == NULL)
        return String("nullptr");
    String text = "ref_ptr:" + Serializer<T>::describe(*value.pointer);
    return text;
}

// stringserializer.h: the reader and writer of the engine's String from and
// to JSON, and its texts.
//
// Original path: engine/serialize/serializers/stringserializer.h, the path
// String's writer to JSON passes for the place of the value it makes
// (0x43b910). The reader, the writer and the texts. Its functions are
// inline; the compiler kept copies out of line in the first file that called
// them without expanding them (engine/filesystem/filepath.cpp), where the
// order of the decorated names puts them among `?read@...` and `?write@...`:
// the static functions of Serializer<String> (engine/reflect/reflect.h).

#pragma once

#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

template <>
class Serializer<String> {
public:
    // 0x43b390
    static Result read(const OmJson &json, String &value)
    {
        if (json->getType() != OmJsonBase::TYPE_STRING)
            return Result("", 0, "Expected string");
        value = json->getString();
        return Result("", 0);
    }
    // The text as a string (line 42 of the original's header). 0x43b910,
    // kept out of line: the counted pointer to the new value is made and
    // then moved into the JSON value.
    static Result write(OmJson &json, const String &value)
    {
        json.m_value = ref_ptr<OmJsonBase>(new OmJsonString(value, OmJsonLocation(__FILE__, 42))); // the original's line
        return Result("", 0);
    }
    // The text itself, for both (0x43a8e0 expands it): given back as it is,
    // the member's text a copy of it.
    static const String &describe(const String &value) { return value; }
    static const String &describeValue(const String &value) { return value; }
};

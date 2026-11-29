// basicserializer.h: the readers of the plain types from JSON (int,
// unsigned int, bool),
// and the reader of a member of a JSON object.
//
// Original path: not known; engine/serialize/serializers/basicserializer.h
// is provisional, after the headers of the same directory whose paths
// survive (stdserializer.h, stringserializer.h). The names are ours. A
// reader is the static read of a specialization of Serializer<T>
// (engine/reflect/reflect.h, which includes this header at its end): the
// order of the decorated names puts the readers of unsigned int (0x465330,
// engine/resource/resourcename.cpp's span) and bool (0x480330,
// engine/ui/labelpanel.cpp's span) where `?read@?$Serializer@...` sorts.
// Their functions are inline; the compiler kept copies out of line in the
// first files that called them without expanding them.

#pragma once

#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

// The readers of int and unsigned int are the same code, both taking the
// value as an int (OmJsonBase's slot 17): one copy serves both (0x465330,
// the unsigned one's, as ResourceName's ResourceId is the first member read).
template <>
class Serializer<unsigned int> {
public:
    // 0x465330
    static Result read(const OmJson &json, unsigned int &value)
    {
        if (json->getType() != OmJsonBase::TYPE_INTEGER)
            return Result(0, "", 0, "Expected integer");
        value = json->getInt();
        return Result("", 0);
    }
    // The number as an integer, taken as an int (so sign-extended). The
    // executable has this writer in engine/serialize/serializers/
    // stdserializer.h (its line 79), out of line (0x4658b0); int's is the
    // same code. Most members' writers call it (ResourceName's, 0x465680);
    // CommPacket's (0x5afd90) expands it and calls OmJson::makeInteger.
    // Defined out of line in engine/resource/resourcename.cpp, where its copy
    // lies: as an inline body here, every file that compiles it (reflect.cpp
    // through its members' instances) keeps OmJsonLocation's constructor out
    // of line and loses its own expansion (ReflectClassBase::write, 0x44c540,
    // falls from 0.998 to 0.702).
    static Result write(OmJson &json, int value);
    static String describe(const unsigned int &value) { return String("%u", value); }
    static String describeValue(const unsigned int &value) { return String("%u", value); }
};

template <>
class Serializer<int> {
public:
    // 0x465330 (folded with unsigned int's)
    static Result read(const OmJson &json, int &value)
    {
        if (json->getType() != OmJsonBase::TYPE_INTEGER)
            return Result(0, "", 0, "Expected integer");
        value = json->getInt();
        return Result(); // Result() kept: Result("", 0) here drops the AI actions' saves
    }
    static Result write(OmJson &json, int value) { return Serializer<unsigned int>::write(json, value); }
    // The number as "%d", and its bits as "%u" (an unsigned int). Both take
    // the number by value: the members' texts push the value they get
    // (0x54d9a0 calls the copy of the first kept out of line, 0x54da70, in
    // game/campaign/campaign.cpp's span; 0x641f80 expands it; 0x54dd20 calls
    // 0x54de90 for the second, the same code as the typed indices' text).
    static String describe(int value) { return String("%d", value); }
    static String describeValue(int value) { return String("%u", static_cast<unsigned int>(value)); }
};

template <>
class Serializer<long> {
public:
    // 0x465330 (folded with unsigned int's)
    static Result read(const OmJson &json, long &value)
    {
        if (json->getType() != OmJsonBase::TYPE_INTEGER)
            return Result(0, "", 0, "Expected integer");
        value = json->getInt();
        return Result("", 0);
    }
    // The number as an integer (stdserializer.h's line 430; CommPacketChecksum's
    // member expands it, 0x594c30), and as text, "%i" (0x58f360, both texts).
    static Result write(OmJson &json, const long &value)
    {
        json.makeInteger(value, OmJsonLocation(__FILE__, 430)); // stdserializer.h's line
        return Result("", 0);
    }
    static String describe(const long &value) { return String("%i", value); }
    static String describeValue(const long &value) { return String("%i", value); }
};

// The other plain types that members have (the network's packets): an
// integer taken as an int, written as an integer (the lines of
// stdserializer.h are the original's), and their texts. The executable keeps
// copies out of line in game/comm/commpackets.cpp's span where its members
// call them: unsigned char's and char's reader 0x591090, unsigned short's reader
// 0x591170, writer 0x595970 and text 0x58f880; unsigned char's writer and
// text are expanded there (0x5951b0, 0x58f600).
template <>
class Serializer<unsigned char> {
public:
    static Result read(const OmJson &json, unsigned char &value)
    {
        if (json->getType() != OmJsonBase::TYPE_INTEGER)
            return Result(0, "", 0, "Expected integer");
        value = json->getInt();
        return Result("", 0);
    }
    static Result write(OmJson &json, unsigned char value)
    {
        json.makeInteger(value, OmJsonLocation(__FILE__, 343)); // stdserializer.h's line
        return Result("", 0);
    }
    static String describe(const unsigned char &value) { return String("%hhi", value); }
    static String describeValue(const unsigned char &value) { return String("%hhi", value); }
};

template <>
class Serializer<char> {
public:
    // 0x591090 (folded with unsigned char's)
    static Result read(const OmJson &json, char &value)
    {
        if (json->getType() != OmJsonBase::TYPE_INTEGER)
            return Result(0, "", 0, "Expected integer");
        value = json->getInt();
        return Result("", 0);
    }
    // 0x595860, the copy kept out of line for the vector of them (0x595d10).
    static Result write(OmJson &json, char value)
    {
        json.makeInteger(value, OmJsonLocation(__FILE__, 254)); // stdserializer.h's line
        return Result("", 0);
    }
    static String describe(const char &value) { return String("%i", value); }
    static String describeValue(const char &value) { return String("%i", value); }
};

template <>
class Serializer<unsigned short> {
public:
    static Result read(const OmJson &json, unsigned short &value)
    {
        if (json->getType() != OmJsonBase::TYPE_INTEGER)
            return Result(0, "", 0, "Expected integer");
        value = json->getInt();
        return Result("", 0);
    }
    static Result write(OmJson &json, unsigned short value)
    {
        json.makeInteger(value, OmJsonLocation(__FILE__, 386)); // stdserializer.h's line
        return Result("", 0);
    }
    static String describe(const unsigned short &value) { return String("%hu", value); }
    static String describeValue(const unsigned short &value) { return String("%hu", value); }
};

// A real number; an integer is not taken. The copy kept out of line is in
// game/campaign/slideshow.cpp's span (a slide's pause after its sound).
template <>
class Serializer<double> {
public:
    // 0x562200
    static Result read(const OmJson &json, double &value)
    {
        if (json->getType() != OmJsonBase::TYPE_REAL)
            return json.error(String("Expected a 'real' value"));
        value = json->getDouble();
        return Result("", 0);
    }
    // The number as a real, through a float: what is written keeps a
    // float's precision only (the executable converts it to single and
    // back, cvtpd2ps and cvtps2pd; TODO(decomp): kept as found). The
    // executable has this writer in stdserializer.h (its line 166), out of
    // line (0x563a90, game/campaign/slideshow.cpp's span).
    static Result write(OmJson &json, double value)
    {
        json.m_value = new OmJsonReal(static_cast<float>(value), OmJsonLocation(__FILE__, 166)); // stdserializer.h's line
        return Result("", 0);
    }
    // The text of a real is printed with "%lld", as the executable does
    // (0x561840, both texts).
    static String describe(const double &value) { return String("%lld", value); }
    static String describeValue(const double &value) { return String("%lld", value); }
};

template <>
class Serializer<unsigned long long> {
public:
    // An integer, taken as a 64-bit number (0x59e9e0, the copy kept out of
    // line where WorkshopSubscribeStatus's member reads it).
    static Result read(const OmJson &json, unsigned long long &value)
    {
        if (json->getType() != OmJsonBase::TYPE_INTEGER)
            return Result(0, "", 0, "Expected integer");
        value = json->getInt64();
        return Result("", 0);
    }
    // The number as a new JSON integer (stdserializer.h's line 210;
    // WorkshopSubscribeStatus's member expands it, 0x59fbf0).
    static Result write(OmJson &json, const unsigned long long &value)
    {
        json.m_value = new OmJsonInteger(value, OmJsonLocation(__FILE__, 210)); // stdserializer.h's line
        return Result("", 0);
    }
    // In hexadecimal, for both (0x59d7a0, the member's two texts folded).
    static String describe(const unsigned long long &value) { return String("%llX", value); }
    static String describeValue(const unsigned long long &value) { return String("%llX", value); }
};

// The reader of a counted pointer: an object of a class derived from T's,
// named in the JSON. Its body is in refptrserializer.h, which only the files
// that hold an instance include (and instantiate it explicitly):
// ref_ptr<SequenceItem>'s 0x55daf0 (game/campaign/sequence.cpp) and
// ref_ptr<GameOptions>'s 0x5a2950 (game/comm/commpregamehoststate.cpp,
// called by the member reader 0x5a2670). ref_ptr<const ui::Font>'s is an
// explicit specialization of its own (0x472340, engine/ui/fontmanager.cpp),
// which a body here would clash with.
template <class T>
class Serializer<ref_ptr<T> > {
public:
    static Result read(const OmJson &json, ref_ptr<T> &value);
    // Not written by the original: a failure (0x5a36e0 expands it).
    static Result write(OmJson &json, const ref_ptr<T> &value)
    {
        return Result(0, "", 0, "Serializer< ref_ptr< T > >::write not implemented");
    }
    // "nullptr", or "ref_ptr:" and the object's own text (0x5a2130 for
    // GameOptions): its body is in refptrserializer.h too.
    static String describe(const ref_ptr<T> &value);
    static String describeValue(const ref_ptr<T> &value) { return describe(value); }
};

// A font's text is not written: a fixed text, for both (0x47f0d0, the
// members' two texts folded, expands it). An explicit specialization of the
// member, as the font's reader is (engine/ui/fontmanager.cpp).
namespace ui {
class Font;
}
template <>
inline String Serializer<ref_ptr<const ui::Font> >::describe(const ref_ptr<const ui::Font> &value)
{
    return String("Unimplemented dump");
}
// Nor is it written to JSON: a failure with the font's own text (0x4724a0,
// engine/ui/fontmanager.cpp; the members' writers call it).
template <>
Result Serializer<ref_ptr<const ui::Font> >::write(OmJson &json, const ref_ptr<const ui::Font> &value);

// Nor is a font read from or written to a stream: both fail (the members'
// readers and writers expand them, 0x47fa50 and 0x480b50, shared with
// ui::Color's and LocalizedString's).
class Stream;
template <>
inline Result StreamSerializer<ref_ptr<const ui::Font> >::Read(Stream *pS, ref_ptr<const ui::Font> *value)
{
    return Result(0, "", 0, "Not implemented binary read");
}
template <>
inline Result StreamSerializer<ref_ptr<const ui::Font> >::Write(Stream *pS, ref_ptr<const ui::Font> *value)
{
    return Result(0, "", 0, "Not implemented binary write");
}

template <>
class Serializer<bool> {
public:
    // 0x480330
    static Result read(const OmJson &json, bool &value)
    {
        if (json->getType() != OmJsonBase::TYPE_BOOLEAN)
            return json.error(String("Expected a boolean value"));
        value = json->getBool();
        return Result("", 0);
    }
    // The value as a new JSON boolean. The executable has this writer in
    // stdserializer.h (its line 123), out of line (0x4811c0, behind
    // engine/ui/labelpanel.cpp's span), the value passed by value.
    static Result write(OmJson &json, bool value)
    {
        json.m_value = new OmJsonBoolean(value, OmJsonLocation(__FILE__, 123)); // stdserializer.h's line
        return Result("", 0);
    }
    // "true" or "false"; the value only as a number (0x47f4d0, 0x47f820;
    // 0x58fb40 is another copy of the first, in game/comm/commpackets.cpp's
    // span).
    static String describe(const bool &value) { return String("%s", value ? "true" : "false"); }
    static String describeValue(const bool &value) { return String("%d", value); }
};

// Reads the member of a name of a JSON object into `value`, by the reader of
// T. A member the object does not have leaves `value` as it is when
// `optional` is set, and fails otherwise. A function template outside a
// class, so called (0x47cc50, int's, the first function of
// engine/ui/labelpanel.cpp's span: its name sorts among the `??$` names in
// front of ReflectClass<LabelStyle>::addMember's instances).
template <class T>
Result ReadJsonMember(const OmJson &json, const char *name, T &value, bool optional);

template <class T>
Result ReadJsonMember(const OmJson &json, const char *name, T &value, bool optional)
{
    OmJson member = json.getMember(String(name));
    if (member->getType() != OmJsonBase::TYPE_NULL)
        return Serializer<T>::read(member, value);
    if (optional)
        return Result(); // Result() kept: Result("", 0) here drops the AI actions' saves
    return Result(0, "", 0, "No such object attribute: '%s'", name);
}

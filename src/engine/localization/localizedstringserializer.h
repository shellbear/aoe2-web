// localizedstringserializer.h: the reader of a LocalizedString from JSON:
// a key (a string), a number (an integer) or no text (null), which must name
// a text of the game's string tables.
//
// Original path: not known; engine/localization/localizedstringserializer.h
// is provisional, after engine/ui/uicolorserializer.cpp, the file of another
// type's reader and writer whose path survives. A specialization of
// Serializer<T> (engine/reflect/reflect.h); its functions are in
// localizedstringserializer.cpp.

#pragma once

#include "engine/json/json.h"
#include "engine/reflect/pending.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"

template <>
class Serializer<LocalizedString> {
public:
    static Result read(const OmJson &json, LocalizedString &value);    // 0x449710
    // The number as an integer, the key as a string, no text as the
    // engine's null.
    static Result write(OmJson &json, const LocalizedString &value);   // 0x449920
    // The text, for both (the members' two texts are one function).
    // TODO(decomp): the executable expands LocalizedString::GetText here
    // (0x47f170; 0x561b50 is a copy kept out of line, which 0x561780 calls);
    // this build's GetText is not inline (game/comm/commhandler/
    // commplayer.cpp), so it is called.
    static String describe(const LocalizedString &value) { return String(value.GetText()); }
    static String describeValue(const LocalizedString &value) { return describe(value); }
};

// A LocalizedString is not read from or written to a stream: both fail
// (inline; the members' readers and writers expand them, 0x47fa50 and
// 0x480b50).
class Stream;
template <>
class StreamSerializer<LocalizedString> {
public:
    static Result Read(Stream *stream, LocalizedString *value) { return Result(0, "", 0, "Not implemented binary read"); }
    static Result Write(Stream *stream, LocalizedString *value) { return Result(0, "", 0, "Not implemented binary write"); }
};

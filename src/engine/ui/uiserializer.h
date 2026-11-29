// uiserializer.h: the readers of the interface's rectangles and positions
// from JSON, member by member ("x", "y", "width", "height"; each may be
// left out).
//
// Original path: not known; engine/ui/uiserializer.h is provisional, after
// engine/ui/uicolorserializer.cpp, the file of ui::Color's reader and writer
// whose path survives. Specializations of Serializer<T>
// (engine/reflect/reflect.h). Their functions are inline; the compiler kept
// copies out of line in the first files that called them without expanding
// them: ui::Rect's in engine/ui/labelpanel.cpp's span (0x480080), ui::
// Position's in game/ui/iconscreenpanel.cpp's (0x6d46e0).

#pragma once

#include "engine/json/json.h"
#include "engine/reflect/pending.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/serializers/basicserializer.h"

template <>
class Serializer<ui::Rect> {
public:
    // 0x480080
    static Result read(const OmJson &json, ui::Rect &value)
    {
        int x = value.x;
        int y = value.y;
        int width = value.width;
        int height = value.height;
        {
            Result result = ReadJsonMember(json, "x", x, true);
            if (!result)
                return result;
        }
        {
            Result result = ReadJsonMember(json, "y", y, true);
            if (!result)
                return result;
        }
        {
            Result result = ReadJsonMember(json, "width", width, true);
            if (!result)
                return result;
        }
        {
            Result result = ReadJsonMember(json, "height", height, true);
            if (!result)
                return result;
        }
        value.x = x;
        value.y = y;
        value.width = width;
        value.height = height;
        return Result("", 0);
    }
    // Not written by the original: a failure (0x480c50 expands it).
    static Result write(OmJson &json, const ui::Rect &value)
    {
        return Result("", 0, "ui::Rect::write not implemented");
    }
    // The two texts (0x47f250, 0x47f5a0; 0x561c10 and 0x561e60 are copies
    // kept out of line in game/campaign/slideshow.cpp's span).
    static String describe(const ui::Rect &value)
    {
        return String("X: %d, Y: %d, Width: %d, Height: %d", value.x, value.y, value.width, value.height);
    }
    static String describeValue(const ui::Rect &value)
    {
        return String("x=%d, y=%d, w=%d, h=%d", value.x, value.y, value.width, value.height);
    }
};

template <>
class Serializer<ui::Position> {
public:
    // 0x6d46e0
    static Result read(const OmJson &json, ui::Position &value)
    {
        int x = value.x;
        int y = value.y;
        {
            Result result = ReadJsonMember(json, "x", x, true);
            if (!result)
                return result;
        }
        {
            Result result = ReadJsonMember(json, "y", y, true);
            if (!result)
                return result;
        }
        value.x = x;
        value.y = y;
        return Result("", 0);
    }
    // Not written by the original: a failure (0x6d5ec0 expands it).
    static Result write(OmJson &json, const ui::Position &value)
    {
        return Result("", 0, "ui::Position::write not implemented");
    }
    // The two texts (0x6d4160 and 0x6d42c0 expand them).
    static String describe(const ui::Position &value) { return String("x: %d, y:%d", value.x, value.y); }
    static String describeValue(const ui::Position &value) { return String("x=%d, y=%d", value.x, value.y); }
};

// A position read from and written to a stream: x, then y, as ints. Its
// functions lie in game/ui/iconscreenpanel.cpp's span (0x6d39d0, 0x6d3bc0),
// written there.
class Stream;
template <>
class StreamSerializer<ui::Position> {
public:
    static Result Read(Stream *stream, ui::Position *value);
    static Result Write(Stream *stream, ui::Position *value);
};

// A rectangle read from and written to a stream: x, y, the width and the
// height, as ints. Its functions lie in engine/ui/labelpanel.cpp's span
// (0x47e900, 0x47ebb0), written there; the members' readers and writers
// (0x47fbc0, 0x480ce0, every class's) call them.
template <>
class StreamSerializer<ui::Rect> {
public:
    static Result Read(Stream *stream, ui::Rect *value);
    static Result Write(Stream *stream, ui::Rect *value);
};

// ui::Color's reader, in engine/ui/uicolorserializer.cpp.
template <>
class Serializer<ui::Color> {
public:
    static Result read(const OmJson &json, ui::Color &value);   // 0x49dc90
    static Result write(OmJson &json, const ui::Color &value);  // 0x49df90
    // "R:0x%x G:0x%x B:0x%x", for both (the members' two texts are one
    // function, 0x4a18a0, which calls 0x49dba0).
    static String describe(const ui::Color &value);             // 0x49dba0
    static String describeValue(const ui::Color &value) { return describe(value); }
};

// A colour is not read from or written to a stream: both fail (inline; the
// members' readers and writers expand them, 0x47fa50 and 0x480b50, shared
// with LocalizedString's).
template <>
class StreamSerializer<ui::Color> {
public:
    static Result Read(Stream *stream, ui::Color *value) { return Result(0, "", 0, "Not implemented binary read"); }
    static Result Write(Stream *stream, ui::Color *value) { return Result(0, "", 0, "Not implemented binary write"); }
};

// A colour in a stream, by its serializer: both fail. Explicit
// specializations of engine/serialize/streamserializer.h's templates, which
// the readers and writers of arrays of colours call (BevelledBorder's,
// 0x499560); the executable's copies are folded with the enumerations'
// (0x4986d0, 0x4987b0). Defined in engine/ui/uicolorserializer.cpp.
template <class T>
typename std::enable_if<!std::is_class<T>::value, Result>::type
SRead(const char *file, int line, const char *expression, Stream *stream, T *value);
template <class T>
typename std::enable_if<std::is_class<T>::value, Result>::type
SRead(const char *file, int line, const char *expression, Stream *stream, T *value);
template <class T>
typename std::enable_if<!std::is_class<T>::value, Result>::type
SWrite(const char *file, int line, const char *expression, Stream *stream, const T *value);
template <class T>
typename std::enable_if<std::is_class<T>::value, Result>::type
SWrite(const char *file, int line, const char *expression, Stream *stream, const T *value);
template <>
Result SRead<ui::Color>(const char *file, int line, const char *expression, Stream *stream, ui::Color *value);
template <>
Result SWrite<ui::Color>(const char *file, int line, const char *expression, Stream *stream, const ui::Color *value);

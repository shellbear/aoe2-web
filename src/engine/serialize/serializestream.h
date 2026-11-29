// serializestream.h: a Stream that reads or writes through another one and
// counts the bytes (SerializeStream, by RTTI), and the exchange of a value
// through it: read when the stream reads, written when it writes. The data
// file's parts that are read and saved by the same code go through it (the
// map's, map.cpp).
//
// Original path: not known; engine/serialize/serializestream.h is
// provisional. SerializeStream is the class's RTTI name (vtable 0x9ae7fc;
// Stream 0x9ae7e4 and RefCounted 0x9ae7d4 under it). Exchange is the
// Definitive Edition's name; its Serializer<T>::Do is StreamExchange<T>::Do
// here, as Serializer<T> is the reflection's reader of JSON
// (engine/reflect/reflect.h); ptr_to_int is the text of the original's calls
// ("ptr_to_int( map )"). Its three slots lie in engine/strings/strings.cpp's
// span, the first file that needs its virtual table.

#pragma once

#include "Decomp/Placeholders.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"

// 0x14 bytes. The constructor and the destructor are inline: the map's
// constructor builds one on its stack around the data file's stream.
class SerializeStream : public Stream {
public:
    SerializeStream(Stream *stream, int mode) : m_count(0), m_stream(stream), m_mode(mode) {}

    Result Write(const void *data, unsigned int size) override;    // slot 2, 0x435f70
    Result Read(void *data, unsigned int size) override;           // slot 3, 0x433f60
    Result Skip(unsigned int size) override;                       // slot 4, 0x435520

    unsigned int m_count;   // +0x8, the bytes read or written
    Stream *m_stream;       // +0xc
    int m_mode;             // +0x10, 0 to read, 1 to write
};

// A plain value's bytes read in its place, or written from a copy: the
// writer takes the value by value (inline). The executable's flags for the
// returned results in the exchange's frame are these inline readers' and
// writers' results returned through it (int's 0x56d2c0, bool's
// 0x60b8e0 and unsigned long long's 0x60bd00 exact).
template <class T>
struct StreamValue {
    static Result Read(SerializeStream *pS, T *value) { return pS->Read(value, sizeof(T)); }
    static Result Write(SerializeStream *pS, T value) { return pS->Write(&value, sizeof(T)); }
};
// The same written from its place, no copy: a float (0x60b9a0, 0.72 to
// exact) and the file transfer's acknowledgement (0x56d520).
template <class T>
struct StreamValueInPlace {
    static Result Read(SerializeStream *pS, T *value) { return pS->Read(value, sizeof(T)); }
    static Result Write(SerializeStream *pS, const T &value) { return pS->Write(&value, sizeof(T)); }
};
template <>
struct StreamValue<float> : StreamValueInPlace<float> {};
// A class read and written by its own members (inline: the civilization
// choice's exchange, 0x61de30, keeps their results' flags).
template <class T>
struct StreamMembers {
    static Result Read(SerializeStream *pS, T *value) { return value->Read(pS); }
    static Result Write(SerializeStream *pS, T *value) { return value->Write(pS); }
};

// A value's bytes, read from the stream or written to it (StreamValue), an
// array from its place (0x776270, the map's tile sizes; StreamValueInPlace,
// whose results give the executable's flag bits 2 and 4: map.cpp's
// four array instances exact). Out of line: the exchanges call it.
template <class T>
struct StreamExchange {
    static Result Do(SerializeStream *pS, T *value);
};

template <class T>
Result StreamExchange<T>::Do(SerializeStream *pS, T *value)
{
    if (pS->m_mode == 0)
        return StreamValue<T>::Read(pS, value);
    return StreamValue<T>::Write(pS, *value);
}

template <class T, unsigned int N>
struct StreamExchange<T[N]> {
    static Result Do(SerializeStream *pS, T (*value)[N])
    {
        if (pS->m_mode == 0)
            return StreamValueInPlace<T[N]>::Read(pS, value);
        return StreamValueInPlace<T[N]>::Write(pS, *value);
    }
};

// One value of a named place (the place and the text would name it in a
// failure of another build): its result handed on as the caller's. Each type
// has its instance in the first file that exchanges it (int's at 0x56b600,
// in the comm's file transfer's span).
template <class T>
Result Exchange(const char *file, int line, const char *expression, SerializeStream *pS, T *value)
{
    return PassOnReference(StreamExchange<T>::Do(pS, value));
}

// `count` values one after another, each exchanged as one (a terrain's
// borders: short's instance is 0x7752f0); the first failure ends it.
template <class T>
Result Exchange(const char *file, int line, const char *expression, SerializeStream *pS, T *values,
                unsigned int count)
{
    for (unsigned int i = 0; i < count; i++) {
        Result result = Exchange(file, line, expression, pS, &values[i]);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    return Result("", 0);
}

// A value kept in one type and exchanged in another (the map's count of
// terrains, an int, as a short): read with its conversion or written so, by
// the stream's direction. Each direction is a template of its own (short's
// for an int: 0x727820 reading, 0x6037d0 writing). Read: the stored type's
// bytes, a failure returned as it is (copied), then converted.
template <class Stored, class T>
Result ReadWithTypeConversion(const char *file, int line, const char *expression, SerializeStream *pS, T *value)
{
    Stored stored;
    {
        const Result result = SRead(file, line, expression, pS, &stored);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    *value = stored;
    return Result("", 0);
}
template <class Stored, class T>
Result ExchangeWithTypeConversion(const char *file, int line, const char *expression, SerializeStream *pS,
                                  T *value)
{
    if (pS->m_mode == 0)
        return ReadWithTypeConversion<Stored>(file, line, expression, pS, value);
    // Written through the stream's SWriteWithTypeConversion (streamserializer.h):
    // the executable's exchanges call its instances, the same ones the saves
    // call (int's 0x543f50, a short's 0x6037d0 also from 0x898dc0, a bool's
    // as a byte 0x60af40; callscan: a writer of the exchange's own
    // would be a second copy of that template).
    return SWriteWithTypeConversion<Stored>(file, line, expression, pS, value);
}

// A pointer exchanged as the number it holds: the place of the pointer as an
// int's. Out of line (0x426d40, the linker's one copy of the functions that
// return their argument).
template <class T>
int *ptr_to_int(T **pointer)
{
    return reinterpret_cast<int *>(pointer);
}

// A marker between the parts of a stream: a known number, written as it is,
// or read and checked ("Bad Marker" when it is another; int's read at
// 0x604b50, the exchange at 0x60a830). ExchangeMarker is the Definitive
// Edition's name; ReadMarker is ours.
template <class T>
Result ReadMarker(const char *file, int line, const char *expression, SerializeStream *pS, T expected)
{
    T markerValue;
    Result read = SRead(file, line, expression, pS, &markerValue);
    if (read.failure)
        return read;
    read.inspected = true;
    if (markerValue != expected)
        return Result(file, line, "Bad Marker");
    return Result("", 0);
}

template <class T>
Result ExchangeMarker(const char *file, int line, const char *expression, SerializeStream *pS, T value)
{
    if (pS->m_mode == 0)
        return ReadMarker(file, line, expression, pS, value);
    return SWrite(file, line, expression, pS, &value);
}

// A String: its own reader and writer (String::Read 0x4340d0, String::Write
// 0x4360e0; the exchange's instance at 0x60bc50).
template <>
struct StreamExchange<String> {
    static Result Do(SerializeStream *pS, String *value)
    {
        if (pS->m_mode == 0)
            return value->Read(pS);
        return value->Write(pS);
    }
};

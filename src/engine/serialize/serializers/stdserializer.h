// stdserializer.h: the readers of the standard library's containers from
// JSON: a std::vector, element by element, by the reader of its elements;
// their texts (describe, describeValue) and, declared, their writers.
//
// Original path: engine/serialize/serializers/stdserializer.h, the path the
// writers of these containers pass for their checks and for the place of
// the values they make (0x4811c0, 0x6eb8a0 and others). Partly
// reconstructed: a vector's reader, writer and texts, a std::array's. A partial specialization of
// Serializer<T> (engine/reflect/reflect.h); each file that reads a vector
// has its instance (std::vector<ui::Position>'s at 0x6eaf60, in
// game/ui/mainmenuscreen.cpp's span, std::vector<IconScreenButton>'s at
// 0x6438c0, in game/ui/campaignmenuscreen.cpp's), which the order of the
// decorated names puts among `?read@...`.

#pragma once

#include <stddef.h>

#include <array>
#include <vector>

#include "engine/core/indent.h"
#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"

template <class T>
class Serializer<std::vector<T> > {
public:
    // The elements of an array, each a value-initialised T read in turn and
    // put at the end; the first failure ends it, the elements read so far
    // kept.
    static Result read(const OmJson &json, std::vector<T> &values)
    {
        values.clear();
        if (json->getType() != OmJsonBase::TYPE_ARRAY)
            return Result(0, "", 0, "Expected array");
        unsigned int count = json->getCount();
        for (unsigned int i = 0; i < count; i++) {
            OmJson element = json.getElement(i);
            T value = T();
            Result result = Serializer<T>::read(element, value);
            if (!result)
                return result;
            values.push_back(value);
        }
        return Result("", 0);
    }
    // The elements as a new JSON array, each written by the writer of T
    // into a null value of its own and added; the first failure ends it.
    // Called: a member of a class template defined outside the class
    // (0x563c40 for SlideShowSlide's, 0x595d10 for std::vector<char>'s).
    static Result write(OmJson &json, const std::vector<T> &values);
    // The count, then the first hundred elements each by its describe, the
    // rest counted, the whole indented one step. Called: a member of a
    // class template defined outside the class (0x561910 for
    // SlideShowSlide's).
    static String describe(const std::vector<T> &values);
    // The count only, indented one step (0x561cf0 expands it).
    static String describeValue(const std::vector<T> &values)
    {
        String text("\n%d items (snipping data)\n", values.size());
        return Indent(text, 1);
    }
};

template <class T>
Result Serializer<std::vector<T> >::write(OmJson &json, const std::vector<T> &values)
{
    json.makeArray(OmJsonLocation(__FILE__, 607)); // the original's line
    for (const T &value : values) {
        OmJson element;
        {
            Result checked = Serializer<T>::write(element, value);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        json->addElement(ref_ptr<OmJsonBase>(element.m_value));
    }
    return Result("", 0);
}

template <class T>
String Serializer<std::vector<T> >::describe(const std::vector<T> &values)
{
    String text("\n%d items.\n", values.size());
    unsigned int shown = values.size();
    if (shown > 100)
        shown = 100;
    for (unsigned int i = 0; i < shown; i++)
        text += String("[%d] : %s\n", i, Serializer<T>::describe(values[i]).cString());
    if (shown < values.size())
        text += String("%d more ...", values.size() - shown);
    return Indent(text, 1);
}

// A std::array (std::array<ui::Color, 6>'s member reader is 0x499d30). The
// reader and the writer to JSON are members of a class template defined
// outside the class, so called: std::array<CommPacketPreGameClientState,
// 9>'s are 0x5a2750 and 0x5a37e0 (game/comm/commpregamehoststate.cpp's
// span), which call the element's reader and writer kept out of line
// (0x5a2dc0, 0x5a3b50).
template <class T, size_t N>
class Serializer<std::array<T, N> > {
public:
    // At most N elements, each read in turn by the reader of T; the first
    // failure ends it.
    static Result read(const OmJson &json, std::array<T, N> &values);
    // A new array of the N elements, each written by the writer of T into a
    // null value of its own and added; the first failure ends it.
    static Result write(OmJson &json, const std::array<T, N> &values);
    // Each element behind its index, a line each (0x5a1f40 expands it).
    static String describe(const std::array<T, N> &values)
    {
        String text;
        for (unsigned int i = 0; i < N; i++)
            text += String("%d", i) + Serializer<T>::describe(values[i]) + "\n";
        return text;
    }
    // The count only (0x5a2250 expands it).
    static String describeValue(const std::array<T, N> &values)
    {
        String text("\n%d items (snipping data)\n", static_cast<unsigned int>(N));
        return text;
    }
};

// TODO(decomp): each element is read from the JSON array itself, not from
// its element i (the executable hands the reader of T the array it was
// given): an array with any element fails as the element's reader rejects
// an array. Kept as found.
template <class T, size_t N>
Result Serializer<std::array<T, N> >::read(const OmJson &json, std::array<T, N> &values)
{
    if (json->getType() != OmJsonBase::TYPE_ARRAY)
        return Result(0, "", 0, "Expected array");
    unsigned int count = json->getCount();
    if (count > N)
        return Result(0, "", 0, "Expected a maximum of %d elements (got %d)", N, count);
    for (unsigned int i = 0; i < count; i++) {
        Result checked = Serializer<T>::read(json, values.at(i));
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

template <class T, size_t N>
Result Serializer<std::array<T, N> >::write(OmJson &json, const std::array<T, N> &values)
{
    json.makeArray(OmJsonLocation(__FILE__, 496)); // the original's line
    for (unsigned int i = 0; i < N; i++) {
        OmJson element;
        {
            Result checked = Serializer<T>::write(element, values[i]);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        json->addElement(ref_ptr<OmJsonBase>(element.m_value));
    }
    return Result("", 0);
}

// A std::array in a stream: each element in turn, read ("& ((*pA)[ i ])")
// and written ("a[ i ]") as an array's (engine/serialize/streamserializer.h,
// StreamSerializer<T[N]>, whose texts these are; include that header where
// an instance is made). std::array<bool, 9>'s are 0x58e790 and 0x58e920,
// ChatDestinationMap's (game/comm/commpackets.cpp's span).
template <class T, size_t N>
class StreamSerializer<std::array<T, N> > {
public:
    static Result Read(Stream *stream, std::array<T, N> *values)
    {
        for (unsigned int i = 0; i < N; i++) {
            Result checked = SRead("", 0, "& ((*pA)[ i ])", stream, &(*values)[i]);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        return Result("", 0);
    }
    static Result Write(Stream *stream, std::array<T, N> *values)
    {
        for (unsigned int i = 0; i < N; i++) {
            Result checked = SWrite("", 0, "a[ i ]", stream, &(*values)[i]);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        return Result("", 0);
    }
};

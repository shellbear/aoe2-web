// streamserializer.h: the checked reading of values from a Stream. SRead
// reads one value and hands the result on as the caller's; the place and the
// text of the call ("& numElements") would name the read in a failure of
// another build, not of this one. A plain value is its bytes; a counted
// pointer and a std::vector are read by their readers (StreamSerializer): a
// vector is its count and its elements in turn.
//
// Original path: not known; engine/serialize/streamserializer.h is
// provisional. SRead is the Definitive Edition's name (SRead<TimeSystem::
// TimeMs>, "&old_time"); StreamSerializer, its Read and PassOn are ours.
// Read is capitalised to fall where the instances lie: `?Read@?$
// StreamSerializer@...` sorts among a file's capitalised names, in front of
// std::vector's members (`?_...`), as 0x54bc40 and 0x54be10 do in
// game/campaign/campaign.cpp's span. The functions are templates: each file
// that reads a type has its instances, and the linker kept the first.

#pragma once

#include <type_traits>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

// A result handed on as the caller's: counted as inspected, and copied. What
// it was in the original is not known (the checked reads expand it). The
// plain values' reads and writes and the members' Read and Write take this
// one; the readers and writers of classes (StreamSerializer, the
// exchanges) take PassOnReference below.
inline Result PassOn(const Result &result)
{
    result.inspected = true;
    return result;
}

// The same handed on as it is, the caller copying it: where the executable
// copies the call's temporary into the caller's result (its conditional
// destruction flag shows the temporary). Which of the two each reader and
// writer had is measured, not known (the class readers', the
// exchanges' and the vectors' and arrays' writers 0.91-0.95 to about 1.0;
// the plain values' reads drop with it, 0.965 to 0.948).
inline const Result &PassOnReference(const Result &result)
{
    result.inspected = true;
    return result;
}

template <class T>
class StreamSerializer;

// The checked read and write of a value: a plain value (a number, an
// enumeration, an array) is its bytes; a class goes by its reader and writer
// (StreamSerializer, engine/reflect/reflect.h: the registry's, unless the
// class has its own), as the executable's instances do (IconScreenButton's
// at 0x63bc70 and 0x63bd50, through the registry's reader and writer;
// ui::Position's through its own, 0x6dfd40). Two templates, one for each:
// a helper between would add a copy of the result.

// Declared in engine/strings/strings.h: a plain value, its bytes as they are.
// The instances lie in the first files that use them: char, short and int in
// engine/strings/strings.cpp's span (from 0x431f90; unsigned int's is int's
// code, 0x432150).
template <class T>
typename std::enable_if<!std::is_class<T>::value, Result>::type
SRead(const char *file, int line, const char *expression, Stream *stream, T *value)
{
    Result result = PassOn(stream->Read(value, sizeof(T)));
    return result;
}

template <class T>
typename std::enable_if<std::is_class<T>::value, Result>::type
SRead(const char *file, int line, const char *expression, Stream *stream, T *value)
{
    Result result = PassOnReference(StreamSerializer<T>::Read(stream, value));
    return result;
}

// Declared in engine/strings/strings.h: a plain value written from a copy
// (the instances copy it to their frame first, as 0x4323d0 does for an int).
template <class T>
typename std::enable_if<!std::is_class<T>::value, Result>::type
SWrite(const char *file, int line, const char *expression, Stream *stream, const T *value)
{
    T copy = *value;
    return PassOn(stream->Write(&copy, sizeof(T)));
}

template <class T>
typename std::enable_if<std::is_class<T>::value, Result>::type
SWrite(const char *file, int line, const char *expression, Stream *stream, const T *value)
{
    return PassOnReference(StreamSerializer<T>::Write(stream, const_cast<T *>(value)));
}

// A value written in another type, its stored type's bytes (the score's
// mode, an int written as a byte: 0x6160b0).
template <class Stored, class T>
Result SWriteWithTypeConversion(const char *file, int line, const char *expression, Stream *stream, const T *value)
{
    Stored stored = static_cast<Stored>(*value);
    return SWrite(file, line, expression, stream, &stored);
}

// A value read in another type, its stored type's bytes, then converted
// (the master players' types, a byte read into an int: 0x613d00). The read's
// result in a block of its own: it is destroyed before the value is stored
// and the success made (exact).
template <class Stored, class T>
Result ReadWithTypeConversion(const char *file, int line, const char *expression, Stream *stream, T *value)
{
    Stored stored;
    {
        Result result = SRead(file, line, expression, stream, &stored);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    *value = stored;
    return Result("", 0);
}

// An array, one element at a time; the first failure ends it.
template <class T>
Result WriteArray(const char *file, int line, const char *expression, Stream *stream, const T *pElements,
                  unsigned int count)
{
    for (unsigned int i = 0; i < count; i++) {
        Result checked = SWrite("", 0, "*( pElements + i )", stream, pElements + i);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

// And read back, at most 10 MB ("( pElements + i )"; char's instance at
// 0x431de0, in engine/strings/strings.cpp's span).
template <class T>
Result ReadArray(const char *file, int line, const char *expression, Stream *stream, T *pElements,
                 unsigned int count)
{
    if (count > 0xa00000)
        return Result("", 0, "Attempt to read more than 10 megs in a single array read");
    for (unsigned int i = 0; i < count; i++) {
        Result checked = SRead("", 0, "( pElements + i )", stream, pElements + i);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

// The readers of the values that are not plain, each a specialization with a
// static Read(Stream *, T *): the vector's below, a counted pointer's where
// its type is kept (ref_ptr<DlcPackage>'s, by the package's number, in
// game/campaign/campaign.cpp).

// A counted pointer and a vector, through their readers (ref_ptr<DlcPackage>'s
// instance at 0x549010, in game/campaign/campaign.cpp's span).
template <class T>
Result SRead(const char *file, int line, const char *expression, Stream *stream, ref_ptr<T> *value)
{
    Result result = PassOnReference(StreamSerializer<ref_ptr<T> >::Read(stream, value));
    return result;
}

// A String written by its own writer (String::Write), the result handed on
// as the caller's. Defined in game/settings/gameoptionsplayer.cpp (the
// executable's copy, 0x5e5ff0, lies in an earlier file not reconstructed).
Result SWrite(const char *file, int line, const char *expression, Stream *stream, String *value);
// And read by its own reader (String::Read; the executable's copy, 0x5e5e70,
// likewise).
Result SRead(const char *file, int line, const char *expression, Stream *stream, String *value);

// A counted pointer written by its writer (ref_ptr<const Civilization>'s
// instance at 0x606e80, in game/settings/civilizationchoice.cpp's span).
template <class T>
Result SWrite(const char *file, int line, const char *expression, Stream *stream, ref_ptr<T> *value)
{
    Result result = PassOnReference(StreamSerializer<ref_ptr<T> >::Write(stream, value));
    return result;
}

template <class T>
Result SRead(const char *file, int line, const char *expression, Stream *stream, std::vector<T> *values)
{
    Result result = PassOnReference(StreamSerializer<std::vector<T> >::Read(stream, values));
    return result;
}

// A vector: its count ("& numElements"), at most 100 MB of elements, then
// each element ("& item"), a value-initialised T read and put at the end.
// The vector is emptied once the count is read; the first failure ends it,
// the elements read so far kept.
template <class T>
class StreamSerializer<std::vector<T> > {
public:
    static Result Read(Stream *stream, std::vector<T> *values)
    {
        unsigned int numElements = 0;
        {
            Result checked = SRead("", 0, "& numElements", stream, &numElements);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        if (numElements * sizeof(T) > 100 * 1024 * 1024)
            return Result("", 0, "Too many vector elements!");
        values->clear();
        values->reserve(numElements);
        for (unsigned int i = 0; i < numElements; i++) {
            T item = T();
            {
                Result checked = SRead("", 0, "& item", stream, &item);
                if (checked.failure)
                    return checked;
                checked.inspected = true;
            }
            values->push_back(static_cast<T &&>(item));
        }
        return Result("", 0);
    }
    // Its count ("numElements"), then each element ("a[ i ]"); the first
    // failure ends it (ref_ptr<DlcPackage>'s instance at 0x54c660).
    static Result Write(Stream *stream, std::vector<T> *values)
    {
        unsigned int numElements = values->size();
        {
            Result checked = SWrite("", 0, "numElements", stream, &numElements);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        for (unsigned int i = 0; i < numElements; i++) {
            Result checked = SWrite("", 0, "a[ i ]", stream, &(*values)[i]);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        return Result("", 0);
    }
};

// An array: each element ("a[ i ]") in turn; the first failure ends it
// (int[9]'s instance at 0x74cdf0, the world players' unitDiplomacy).
template <class T, unsigned int N>
class StreamSerializer<T[N]> {
public:
    static Result Write(Stream *stream, T (*values)[N])
    {
        for (unsigned int i = 0; i < N; i++) {
            Result checked = SWrite("", 0, "a[ i ]", stream, &(*values)[i]);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        return Result("", 0);
    }
    // And read back, each element ("& ((*pA)[ i ])") through SRead (int[16]'s
    // instance at 0x565820, in game/campaign/tribescenario.cpp's span). The
    // SRead of an array that calls it is declared in the file that uses it.
    static Result Read(Stream *stream, T (*values)[N])
    {
        for (unsigned int i = 0; i < N; i++) {
            Result checked = SRead("", 0, "& ((*pA)[ i ])", stream, &(*values)[i]);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        return Result("", 0);
    }
};

// An array through its writer (int[9]'s instance at 0x74a080).
template <class T, unsigned int N>
Result SWrite(const char *file, int line, const char *expression, Stream *stream, T (*values)[N])
{
    Result result = PassOnReference(StreamSerializer<T[N]>::Write(stream, values));
    return result;
}

// A vector through its writer (ref_ptr<DlcPackage>'s instance at 0x549330).
template <class T>
Result SWrite(const char *file, int line, const char *expression, Stream *stream, std::vector<T> *values)
{
    Result result = PassOnReference(StreamSerializer<std::vector<T> >::Write(stream, values));
    return result;
}

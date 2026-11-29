// settingsexchange.h: the exchanges of the settings' values that are not
// plain (engine/serialize/serializestream.h's Exchange), by the stream's
// direction: the content a game may use, a data set, a difficulty (by its
// number), the eight players of the options, a file and a GUID. Their
// instances lie in game/settings/gameoptions.cpp's span (0x60ba50 to
// 0x60bc50); their readers and writers are not reconstructed yet but the
// difficulty's writing.
//
// Original path: not known; the file is ours (provisional).

#pragma once

#include "engine/core/guid.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/serializestream.h"
#include "game/dlc/gamedataset.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"

// The options' exchanges of the values that are not plain, by the stream's
// direction: each type's exchange instance lies here (0x60ba50 to 0x60bc50)
// and calls its reader or writer, which are not reconstructed yet but the
// Difficulty's writing (its number) and the String's (serializestream.h).
// Content options through their own writer (0x5ec8b0,
// game/settings/dlcoptionsexchange.cpp).
template <>
class StreamSerializer<DlcOptions> {
public:
    static Result Read(Stream *stream, DlcOptions *value);
    static Result Write(Stream *stream, const DlcOptions *value);
};
template <>
class StreamSerializer<ref_ptr<const DlcOptions> > {
public:
    static Result Read(Stream *stream, ref_ptr<const DlcOptions> *value);     // 0x5ec380
    static Result Write(Stream *stream, ref_ptr<const DlcOptions> *value);    // 0x5ec750
};
template <>
class StreamSerializer<ref_ptr<const GameDataSet> > {
public:
    static Result Read(Stream *stream, ref_ptr<const GameDataSet> *value);    // 0x5d1070
    static Result Write(Stream *stream, ref_ptr<const GameDataSet> *value);   // 0x54c4f0
};
// A profile's data sets are counted pointers to changeable ones; the
// executable's instance is the same code (0x60a620).
template <>
class StreamSerializer<ref_ptr<GameDataSet> > {
public:
    static Result Read(Stream *stream, ref_ptr<GameDataSet> *value)
    {
        return StreamSerializer<ref_ptr<const GameDataSet> >::Read(
            stream, reinterpret_cast<ref_ptr<const GameDataSet> *>(value));
    }
    static Result Write(Stream *stream, ref_ptr<GameDataSet> *value)
    {
        return StreamSerializer<ref_ptr<const GameDataSet> >::Write(
            stream, reinterpret_cast<ref_ptr<const GameDataSet> *>(value));
    }
};
template <>
class StreamSerializer<std::array<GameOptionsPlayer, 8>> {
public:
    static Result Read(Stream *stream, std::array<GameOptionsPlayer, 8> *value);         // 0x60c040
    static Result Write(Stream *stream, std::array<GameOptionsPlayer, 8> *value);        // 0x60c390
};
// A file by the reader and writer the reflection has for its type (inline:
// the exchange's instance, 0x56d460, keeps their results' flags; the
// registry's instances are 0x56bc40 and 0x56bce0).
template <>
class StreamSerializer<UniqueFile> {
public:
    static Result Read(Stream *stream, UniqueFile *value) { return g_reflectRegistry->read(stream, *value); }
    static Result Write(Stream *stream, UniqueFile *value) { return g_reflectRegistry->write(stream, *value); }
};
template <>
class StreamSerializer<Guid> {
public:
    static Result Read(Stream *stream, Guid *value);                           // 0x56ea00
    static Result Write(Stream *stream, Guid *value);                          // 0x56f5e0
};
// The difficulty is read back by its number (0x60c1d0).
Result ReadDifficulty(SerializeStream *pS, ref_ptr<const Difficulty> *value);

template <class T>
struct StreamExchangeBySerializer {
    static Result Do(SerializeStream *pS, T *value)
    {
        if (pS->m_mode == 0)
            return StreamSerializer<T>::Read(pS, value);
        return StreamSerializer<T>::Write(pS, value);
    }
};
template <>
struct StreamExchange<ref_ptr<const DlcOptions> > : StreamExchangeBySerializer<ref_ptr<const DlcOptions> > {};
template <>
struct StreamExchange<ref_ptr<const GameDataSet> > : StreamExchangeBySerializer<ref_ptr<const GameDataSet> > {};
template <>
struct StreamExchange<ref_ptr<GameDataSet> > : StreamExchangeBySerializer<ref_ptr<GameDataSet> > {};
template <>
struct StreamExchange<std::array<GameOptionsPlayer, 8>> : StreamExchangeBySerializer<std::array<GameOptionsPlayer, 8>> {};
template <>
struct StreamExchange<UniqueFile> : StreamExchangeBySerializer<UniqueFile> {};
template <>
struct StreamExchange<Guid> : StreamExchangeBySerializer<Guid> {};
// 0x60bac0 (game/settings/gameoptions.cpp): the difficulty's number,
// written as an int.
template <>
struct StreamExchange<ref_ptr<const Difficulty> > {
    static Result Do(SerializeStream *pS, ref_ptr<const Difficulty> *value);
};


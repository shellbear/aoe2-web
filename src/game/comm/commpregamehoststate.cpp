// commpregamehoststate.cpp: the state the host reports before a game
// (commpregamehoststate.h). Partly reconstructed: the class's functions
// (the copies, the comparisons, the reads and writes through streams, the
// players' counts and readiness, the files a player needs), the
// registration with the reflection, which game/comm/commhandler/
// commhandler.cpp calls, and the instances of the reflection's and the
// serializers' templates it makes: ReflectClass<CommPreGameHostState>::
// create, the members' getTypeInfo, their reads (from JSON and from a
// stream) and their writes to a stream, the checked reads and writes of a
// player's index (0x5a0200, 0x5a0460), the registry's reader and writer of
// a player's state from and to JSON with their callers kept out of line
// (0x5a0f00, 0x5a0fe0, 0x5a2dc0, 0x5a3b50), the reader and the text of the
// ref_ptr<GameOptions> member (0x5a2950, 0x5a2130,
// engine/serialize/serializers/refptrserializer.h) and the reader and
// writer of the players' states from and to JSON (0x5a2750, 0x5a37e0,
// engine/serialize/serializers/stdserializer.h). The name clear is ours: it
// sorts in front of ReflectClass<...>::create (0x5a1eb0).
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it holds from 0x5a0200 the checked reads and writes, from 0x5a0870 the
// instances, the class's functions, the registration (0x5a30e0) and the
// instances of engine/serialize/serializers/stdserializer.h behind it
// (0x5a37e0). Serializer<FileTransferStatus>::write kept out of line
// (0x5a01a0), in front, is game/comm/commpregameclientstate.cpp's: its
// vector's writer (0x59fe20) calls it.
//
// The members' describe and describeValue (ClassMember's slots 6 and
// 7: 0x5a1f40, 0x5a20d0, 0x5a2250) and writes to JSON (slot 3:
// 0x5a3600, 0x5a36e0, whose ref_ptr writer fails with "Serializer< ref_ptr< T >
// >::write not implemented") are named at the end. The options' own text
// (0x60d420) is not reconstructed yet.

#include "game/comm/commpregamehoststate.h"

#include <vector>

#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/memoryreadstream.h"
#include "engine/serialize/memorywritestream.h"
#include "engine/serialize/streamserializer.h"
#include "engine/serialize/serializers/refptrserializer.h"
#include "game/settings/gameoptions.h"
#include "keptoutofline.h"

// Whether a value is one of a list of values. Inline: the test of the
// players' states expands it; the list is a temporary array the loop runs
// through. (The same helper as game/comm/commhandler/commhandler.cpp's.)
template <class T, size_t N>
inline bool isOneOf(const T &value, const T (&values)[N])
{
    for (const T &candidate : values) {
        if (value == candidate)
            return true;
    }
    return false;
}

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// The players' states written one after the other ("a[ i ]"; 0x5a1a60).
template <>
class StreamSerializer<std::array<CommPacketPreGameClientState, 9> > {
public:
    static Result Read(Stream *stream, std::array<CommPacketPreGameClientState, 9> *pA);
    static Result Write(Stream *stream, std::array<CommPacketPreGameClientState, 9> *values);
};

// 0x5a0200 (also WorldPlayerIndexIncludingGaia's, the same code)
template
Result SRead(const char *file, int line, const char *expression, Stream *stream, CommPlayerIndexIncludingGaia *value);

// 0x5a02c0
Result SRead(const char *file, int line, const char *expression, Stream *stream,
             std::array<CommPacketPreGameClientState, 9> *values)
{
    Result result = PassOnReference(StreamSerializer<std::array<CommPacketPreGameClientState, 9> >::Read(stream, values));
    return result;
}

// 0x5a0380
Result SRead(const char *file, int line, const char *expression, Stream *stream, UniqueFile *value)
{
    Result result = PassOnReference(StreamSerializer<UniqueFile>::Read(stream, value));
    return result;
}

// 0x5a0460 (also WorldPlayerIndexIncludingGaia's, the same code)
template
Result SWrite(const char *file, int line, const char *expression, Stream *stream,
              const CommPlayerIndexIncludingGaia *value);

// 0x5a0560
Result SWrite(const char *file, int line, const char *expression, Stream *stream,
              std::array<CommPacketPreGameClientState, 9> *values)
{
    Result result = PassOnReference(StreamSerializer<std::array<CommPacketPreGameClientState, 9> >::Write(stream, values));
    return result;
}

// 0x573ee0 (an instance whose code lies in the comm handler's span; written
// here, where the players' states are read)
Result SRead(const char *file, int line, const char *expression, Stream *stream, CommPacketPreGameClientState *value)
{
    Result result = PassOnReference(StreamSerializer<CommPacketPreGameClientState>::Read(stream, value));
    return result;
}

// 0x5a0610
Result SWrite(const char *file, int line, const char *expression, Stream *stream, CommPacketPreGameClientState *value)
{
    return PassOnReference(StreamSerializer<CommPacketPreGameClientState>::Write(stream, value));
}

// 0x5a06e0
Result SWrite(const char *file, int line, const char *expression, Stream *stream, GameOptions *value)
{
    return PassOn(value->write(stream));
}

// 0x5a07a0
Result SWrite(const char *file, int line, const char *expression, Stream *stream, UniqueFile *value)
{
    Result result = PassOnReference(StreamSerializer<UniqueFile>::Write(stream, value));
    return result;
}

// 0x5a0870
template
void ReflectClass<CommPreGameHostState>::addMember<unsigned int>(String name,
    void (CommPreGameHostState::*set)(const unsigned int &), unsigned int &(CommPreGameHostState::*get)(),
    const unsigned int &(CommPreGameHostState::*getConst)() const);

// 0x5a09c0
template
void ReflectClass<CommPreGameHostState>::addMember<CommPlayerIndexIncludingGaia>(String name,
    void (CommPreGameHostState::*set)(const CommPlayerIndexIncludingGaia &),
    CommPlayerIndexIncludingGaia &(CommPreGameHostState::*get)(),
    const CommPlayerIndexIncludingGaia &(CommPreGameHostState::*getConst)() const);

// 0x5a0b10
template
void ReflectClass<CommPreGameHostState>::addMember<std::array<CommPacketPreGameClientState, 9> >(String name,
    void (CommPreGameHostState::*set)(const std::array<CommPacketPreGameClientState, 9> &),
    std::array<CommPacketPreGameClientState, 9> &(CommPreGameHostState::*get)(),
    const std::array<CommPacketPreGameClientState, 9> &(CommPreGameHostState::*getConst)() const);

// 0x5a0c60
template
void ReflectClass<CommPreGameHostState>::addMember<ref_ptr<GameOptions> >(String name,
    void (CommPreGameHostState::*set)(const ref_ptr<GameOptions> &),
    ref_ptr<GameOptions> &(CommPreGameHostState::*get)(),
    const ref_ptr<GameOptions> &(CommPreGameHostState::*getConst)() const);

// 0x5a0db0
template
void ReflectClass<CommPreGameHostState>::addMember<UniqueFile>(String name,
    void (CommPreGameHostState::*set)(const UniqueFile &), UniqueFile &(CommPreGameHostState::*get)(),
    const UniqueFile &(CommPreGameHostState::*getConst)() const);

// 0x5a0f00
template
Result ReflectRegistry::read<CommPacketPreGameClientState>(const OmJson &json, CommPacketPreGameClientState &value);

// 0x5a0fe0
template
Result ReflectRegistry::write<CommPacketPreGameClientState>(OmJson &json, const CommPacketPreGameClientState &value);

// 0x5a10c0
CommPreGameHostState::CommPreGameHostState(const CommPreGameHostState &other) = default;

// 0x5a1190
CommPreGameHostState::CommPreGameHostState()
{
    clear(0);
}

// 0x5a1250
// The results let go through PassOnReference, as the executable sets their
// flag through the reference (exact so; 0.913 bound to a reference).
CommPreGameHostState &CommPreGameHostState::operator=(const CommPreGameHostState &other)
{
    if (this != &other) {
        MemoryWriteStream written;
        PassOnReference(other.write(&written));
        MemoryReadStream reader(written.m_buffer.data(), written.m_buffer.size());
        PassOnReference(read(&reader, false));
    }
    return *this;
}

// 0x5a1410
// As operator= (exact so; 0.909 with named results).
bool CommPreGameHostState::operator==(const CommPreGameHostState &other) const
{
    MemoryWriteStream mine;
    PassOnReference(write(&mine));
    MemoryWriteStream theirs;
    PassOnReference(other.write(&theirs));
    return mine.m_buffer == theirs.m_buffer;
}

// 0x5a1640
bool CommPreGameHostState::operator!=(const CommPreGameHostState &other) const
{
    return !(*this == other);
}

// 0x5a17f0
template
Result StreamSerializer<ref_ptr<GameOptions> >::Read(Stream *, ref_ptr<GameOptions> *);

// 0x5a1660
Result StreamSerializer<std::array<CommPacketPreGameClientState, 9> >::Read(
    Stream *stream, std::array<CommPacketPreGameClientState, 9> *pA)
{
    for (unsigned int i = 0; i < 9; i++)
        RESULT_CHECK(SRead("", 0, "& ((*pA)[ i ])", stream, &(*pA)[i]));
    return Result();
}

// 0x5a1a60
Result StreamSerializer<std::array<CommPacketPreGameClientState, 9> >::Write(
    Stream *stream, std::array<CommPacketPreGameClientState, 9> *values)
{
    for (unsigned int i = 0; i < 9; i++)
        RESULT_CHECK(SWrite("", 0, "a[ i ]", stream, &(*values)[i]));
    return Result();
}

// 0x5a1bf0
template
Result StreamSerializer<ref_ptr<GameOptions> >::Write(Stream *, ref_ptr<GameOptions> *);

// 0x5a1e20
bool CommPreGameHostState::isEveryoneReady() const
{
    for (unsigned int number = 1; number < 9; number++) {
        if (!isPlayerReady(CommPlayerIndexIncludingGaia(number)))
            return false;
    }
    return true;
}

// 0x5a1eb0
template
void *ReflectClass<CommPreGameHostState>::create();

// 0x5a1e50
void CommPreGameHostState::clear(int unused)
{
    m_hostPlayerNumber = g_nullCommPlayerIndexIncludingGaia;
    for (int i = 0; i < 9; i++)
        m_preGameClientStates[i].clear();
    m_restoreGameUniqueFile.m_filePath.m_storagePoint = StoragePoint::NONE;
    m_restoreGameUniqueFile.m_filePath.m_fileName.Clear(false);
    m_restoreGameUniqueFile.m_crc = 0;
    m_gameOptions = NULL;
}

// 0x5a2130
template
String Serializer<ref_ptr<GameOptions> >::describe(const ref_ptr<GameOptions> &value);

// 0x5a2320
int CommPreGameHostState::getJoinedPlayerCount() const
{
    int count = 0;
    for (int i = 0; i < 8; i++) {
        int humanity = m_gameOptions.pointer->mPlayerInfo[i].mHumanity;
        if ((isOneOf(humanity, {2, 4, 6}) && m_preGameClientStates[i + 1].m_isInLobby) || humanity == 4)
            count++;
    }
    return count;
}

// 0x5a2390
int CommPreGameHostState::getPlayerCount() const
{
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if (isOneOf(m_gameOptions.pointer->mPlayerInfo[i].mHumanity, {2, 0, 4, 6}))
            count++;
    }
    return count;
}

// 0x5a23f0
std::vector<UniqueFile *> CommPreGameHostState::getRequiredFiles()
{
    std::vector<UniqueFile *> files;
    files = m_gameOptions.pointer->getRequiredFiles();
    if (m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0)
        files.push_back(&m_restoreGameUniqueFile);
    return files;
}

// 0x5a2500
template
const std::type_info &ClassMember<CommPreGameHostState, std::array<CommPacketPreGameClientState, 9> >::getTypeInfo() const;

// 0x5a2510
template
const std::type_info &ClassMember<CommPreGameHostState, ref_ptr<GameOptions> >::getTypeInfo() const;

// 0x5a2520
bool CommPreGameHostState::isPlayerReady(CommPlayerIndexIncludingGaia number) const
{
    if (isOneOf(m_gameOptions.pointer->mPlayerInfo[number.m_value - 1].mHumanity, {2, 3, 6})) {
        const CommPacketPreGameClientState &state = m_preGameClientStates[number.m_value];
        if (!state.m_isReady && state.m_isInLobby)
            return false;
    }
    return true;
}

// 0x5a2590
template
Result ClassMember<CommPreGameHostState, std::array<CommPacketPreGameClientState, 9> >::read(const OmJson &json,
                                                                                         void *pObject) const;

// 0x5a2600
template
Result ClassMember<CommPreGameHostState, std::array<CommPacketPreGameClientState, 9> >::read(Stream *pS,
                                                                                         void *pObject) const;

// 0x5a2670
template
Result ClassMember<CommPreGameHostState, ref_ptr<GameOptions> >::read(const OmJson &json, void *pObject) const;

// 0x5a26e0
template
Result ClassMember<CommPreGameHostState, ref_ptr<GameOptions> >::read(Stream *pS, void *pObject) const;

// 0x5a2750
template
Result Serializer<std::array<CommPacketPreGameClientState, 9> >::read(const OmJson &json,
    std::array<CommPacketPreGameClientState, 9> &values);

// 0x5a2950
// Same 0.98: the success's constructor (refptrserializer.h).
template
Result Serializer<ref_ptr<GameOptions> >::read(const OmJson &, ref_ptr<GameOptions> &);

// 0x5a2dc0 (the reflection's reader, kept out of line)
template
Result Serializer<CommPacketPreGameClientState>::read(const OmJson &json, CommPacketPreGameClientState &value);

// 0x5a2e20
Result CommPreGameHostState::read(Stream *pS, bool validate)
{
    RESULT_CHECK(SRead("", 0, "& mRandomSeed", pS, &m_randomSeed));
    RESULT_CHECK(SRead("", 0, "& mHostPlayerNumber", pS, &m_hostPlayerNumber));
    RESULT_CHECK(SRead("", 0, "& mRestoreGameUniqueFile", pS, &m_restoreGameUniqueFile));
    RESULT_CHECK(SRead("", 0, "& mPreGameClientStates", pS, &m_preGameClientStates));
    RESULT_CHECK(GameOptions::readNew(&m_gameOptions, pS, validate));
    return Result("", 0);
}

// 0x5a30e0
void registerCommPreGameHostState()
{
    g_reflectRegistry->add(new ReflectClass<CommPreGameHostState>("CommPreGameHostState"));
    reflectMember("CommPreGameHostState", "RandomSeed", &CommPreGameHostState::setRandomSeed,
                  &CommPreGameHostState::getRandomSeed, &CommPreGameHostState::getRandomSeed);
    reflectMember("CommPreGameHostState", "GameOptions", &CommPreGameHostState::setGameOptions,
                  &CommPreGameHostState::getGameOptions, &CommPreGameHostState::getGameOptions);
    reflectMember("CommPreGameHostState", "HostPlayerNumber", &CommPreGameHostState::setHostPlayerNumber,
                  &CommPreGameHostState::getHostPlayerNumber, &CommPreGameHostState::getHostPlayerNumber);
    reflectMember("CommPreGameHostState", "PreGameClientStates", &CommPreGameHostState::setPreGameClientStates,
                  &CommPreGameHostState::getPreGameClientStates, &CommPreGameHostState::getPreGameClientStates);
    reflectMember("CommPreGameHostState", "RestoreGameUniqueFile", &CommPreGameHostState::setRestoreGameUniqueFile,
                  &CommPreGameHostState::getRestoreGameUniqueFile, &CommPreGameHostState::getRestoreGameUniqueFile);
}

// The class body's setters, kept out of line here for the registration,
// which takes their addresses (0x5a3510, setGameOptions, is listed as a
// counted pointer's assignment in decomp/replaced.tsv).

// 0x5a3540
KEPT_OUT_OF_LINE(CommPreGameHostState::setPreGameClientStates);

// 0x5a35d0
KEPT_OUT_OF_LINE(CommPreGameHostState::setRestoreGameUniqueFile);

// 0x5a3670
template
Result ClassMember<CommPreGameHostState, std::array<CommPacketPreGameClientState, 9> >::write(Stream *pS,
                                                                                          void *pObject) const;

// 0x5a3770
template
Result ClassMember<CommPreGameHostState, ref_ptr<GameOptions> >::write(Stream *pS, void *pObject) const;

// 0x5a37e0
template
Result Serializer<std::array<CommPacketPreGameClientState, 9> >::write(OmJson &json,
    const std::array<CommPacketPreGameClientState, 9> &values);

// 0x5a3b50 (the reflection's writer, kept out of line)
template
Result Serializer<CommPacketPreGameClientState>::write(OmJson &json, const CommPacketPreGameClientState &value);

// 0x5a3bb0
Result CommPreGameHostState::write(Stream *pS) const
{
    CommPreGameHostState *self = const_cast<CommPreGameHostState *>(this);
    RESULT_CHECK(SWrite("", 0, "mRandomSeed", pS, &m_randomSeed));
    RESULT_CHECK(SWrite("", 0, "mHostPlayerNumber", pS, &m_hostPlayerNumber));
    RESULT_CHECK(SWrite("", 0, "mRestoreGameUniqueFile", pS, &self->m_restoreGameUniqueFile));
    RESULT_CHECK(SWrite("", 0, "mPreGameClientStates", pS, &self->m_preGameClientStates));
    RESULT_CHECK(SWrite("", 0, "*mrefGameOptions", pS, m_gameOptions.pointer));
    return Result("", 0);
}

// The instances of the reflection's templates whose slots were written
// later (ClassMember's writes to JSON and texts, the other slots of the
// same members), in address order.

// 0x5a1f40
template
String ClassMember<CommPreGameHostState, std::array<CommPacketPreGameClientState, 9> >::describe(void *pObject) const;

// 0x5a20d0 (slots 6 and 7)
template
String ClassMember<CommPreGameHostState, ref_ptr<GameOptions> >::describe(void *pObject) const;

// 0x5a2250
template
String ClassMember<CommPreGameHostState, std::array<CommPacketPreGameClientState, 9> >::describeValue(void *pObject) const;

// 0x5a3600
template
Result ClassMember<CommPreGameHostState, std::array<CommPacketPreGameClientState, 9> >::write(OmJson &json, void *pObject) const;

// 0x5a36e0
template
Result ClassMember<CommPreGameHostState, ref_ptr<GameOptions> >::write(OmJson &json, void *pObject) const;

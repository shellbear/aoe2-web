// commpackets.cpp: the packets of the network code (commpackets.h). Partly
// reconstructed: their registrations with the reflection, which
// game/comm/commhandler/commhandler.cpp calls, and the instances of the
// reflection's and the serializers' templates they make.
//
// Original path: not known (provisional). The unit runs from about 0x588ac0
// (behind game/comm/commhandler/commhandler.cpp) to beyond 0x595d10: the
// instances (ReflectClass<T>::addMember from 0x588ac0, then
// ReflectRegistry::addClass, the registry's describe, dump, read and write
// of the reflected member types, a typed index's stream reader, create, the
// members' describe and describeValue, getTypeInfo, read), the registrations
// in the order of their names (0x5917e0 to 0x593d10: CommPacketChat to
// CommPacketVote), then the members' write and the instances of
// engine/serialize/serializers/stdserializer.h and reflect.h they use. The
// file makes five enumerations, so the compiler calls ReflectEnumBase's
// inline constructor (its copy at 0x497c00) instead of expanding it; their
// ReflectEnum<E> functions, of one-byte enumerations, are this file's.
//
// ChatDestinationMap's readers and writers are a std::array<bool, 9>'s
// ("Expected a maximum of %d elements", "& ((*pA)[ i ])", "a[ i ]"): its
// Serializer and StreamSerializer below hand its array on.
// Not reconstructed yet: the typed index's text (0x58f030, see
// engine/reflect/reflect.h).
// The copies of inline functions the compiler kept out of line here are
// named where the functions are (OmJson::makeArray 0x58e3c0 and
// makeInteger 0x58e4d0 in engine/json/json.h; the plain types' readers,
// writers and texts 0x58f880, 0x58fb40, 0x591090, 0x591170,
// 0x595860, 0x595970 in engine/serialize/serializers/basicserializer.h).

#include "game/comm/commpackets.h"

#include <array>

#include "engine/reflect/reflect.h"
#include "engine/serialize/streamserializer.h"

// A chat's destinations are read, written and described as their
// std::array<bool, 9>: the members' slots call the array's readers and
// writers (0x5913c0, 0x595a80, 0x58e790, 0x58e920) and expand its texts.
template <>
class Serializer<ChatDestinationMap> {
public:
    static Result read(const OmJson &json, ChatDestinationMap &value)
    {
        return Serializer<std::array<bool, 9> >::read(json, value.m_players);
    }
    static Result write(OmJson &json, const ChatDestinationMap &value)
    {
        return Serializer<std::array<bool, 9> >::write(json, value.m_players);
    }
    static String describe(const ChatDestinationMap &value)
    {
        return Serializer<std::array<bool, 9> >::describe(value.m_players);
    }
    static String describeValue(const ChatDestinationMap &value)
    {
        return Serializer<std::array<bool, 9> >::describeValue(value.m_players);
    }
};

template <>
class StreamSerializer<ChatDestinationMap> {
public:
    static Result Read(Stream *stream, ChatDestinationMap *value)
    {
        return StreamSerializer<std::array<bool, 9> >::Read(stream, &value->m_players);
    }
    static Result Write(Stream *stream, ChatDestinationMap *value)
    {
        return StreamSerializer<std::array<bool, 9> >::Write(stream, &value->m_players);
    }
};

// 0x588ac0
template
void ReflectClass<CommPacketSyncTurn>::addMember<unsigned char>(String name,
    void (CommPacketSyncTurn::*set)(const unsigned char &), unsigned char &(CommPacketSyncTurn::*get)(),
    const unsigned char &(CommPacketSyncTurn::*getConst)() const);

// 0x588c10
template
void ReflectClass<CommPacketChatGroup>::addMember<unsigned short>(String name,
    void (CommPacketChatGroup::*set)(const unsigned short &), unsigned short &(CommPacketChatGroup::*get)(),
    const unsigned short &(CommPacketChatGroup::*getConst)() const);

// 0x588d60
template
void ReflectClass<CommPacketSpeedChange>::addMember<unsigned short>(String name,
    void (CommPacketSpeedChange::*set)(const unsigned short &), unsigned short &(CommPacketSpeedChange::*get)(),
    const unsigned short &(CommPacketSpeedChange::*getConst)() const);

// 0x588eb0
template
void ReflectClass<CommPacketPreGameNotify>::addMember<unsigned int>(String name,
    void (CommPacketPreGameNotify::*set)(const unsigned int &), unsigned int &(CommPacketPreGameNotify::*get)(),
    const unsigned int &(CommPacketPreGameNotify::*getConst)() const);

// 0x589000
template
void ReflectClass<CommPacketChecksum>::addMember<unsigned int>(String name,
    void (CommPacketChecksum::*set)(const unsigned int &), unsigned int &(CommPacketChecksum::*get)(),
    const unsigned int &(CommPacketChecksum::*getConst)() const);

// 0x589150
template
void ReflectClass<CommPacketDropPlayer>::addMember<unsigned int>(String name,
    void (CommPacketDropPlayer::*set)(const unsigned int &), unsigned int &(CommPacketDropPlayer::*get)(),
    const unsigned int &(CommPacketDropPlayer::*getConst)() const);

// 0x5892a0
template
void ReflectClass<CommPacketPing>::addMember<unsigned int>(String name,
    void (CommPacketPing::*set)(const unsigned int &), unsigned int &(CommPacketPing::*get)(),
    const unsigned int &(CommPacketPing::*getConst)() const);

// 0x5893f0
template
void ReflectClass<CommPacketPlayerCommand>::addMember<unsigned int>(String name,
    void (CommPacketPlayerCommand::*set)(const unsigned int &), unsigned int &(CommPacketPlayerCommand::*get)(),
    const unsigned int &(CommPacketPlayerCommand::*getConst)() const);

// 0x589540
template
void ReflectClass<CommPacketPong>::addMember<unsigned int>(String name,
    void (CommPacketPong::*set)(const unsigned int &), unsigned int &(CommPacketPong::*get)(),
    const unsigned int &(CommPacketPong::*getConst)() const);

// 0x589690
template
void ReflectClass<CommPacketResign>::addMember<unsigned int>(String name,
    void (CommPacketResign::*set)(const unsigned int &), unsigned int &(CommPacketResign::*get)(),
    const unsigned int &(CommPacketResign::*getConst)() const);

// 0x5897e0
template
void ReflectClass<CommPacketSpeedChange>::addMember<unsigned int>(String name,
    void (CommPacketSpeedChange::*set)(const unsigned int &), unsigned int &(CommPacketSpeedChange::*get)(),
    const unsigned int &(CommPacketSpeedChange::*getConst)() const);

// 0x589930
template
void ReflectClass<CommPacketSyncCmdCount>::addMember<unsigned int>(String name,
    void (CommPacketSyncCmdCount::*set)(const unsigned int &), unsigned int &(CommPacketSyncCmdCount::*get)(),
    const unsigned int &(CommPacketSyncCmdCount::*getConst)() const);

// 0x589a80
template
void ReflectClass<CommPacketSyncTurn>::addMember<unsigned int>(String name,
    void (CommPacketSyncTurn::*set)(const unsigned int &), unsigned int &(CommPacketSyncTurn::*get)(),
    const unsigned int &(CommPacketSyncTurn::*getConst)() const);

// 0x589bd0
template
void ReflectClass<CommPacketChecksum>::addMember<long>(String name, void (CommPacketChecksum::*set)(const long &),
    long &(CommPacketChecksum::*get)(), const long &(CommPacketChecksum::*getConst)() const);

// 0x589d20
template
void ReflectClass<CommPacketChat>::addMember<CommPlayerIndexIncludingGaia>(String name,
    void (CommPacketChat::*set)(const CommPlayerIndexIncludingGaia &),
    CommPlayerIndexIncludingGaia &(CommPacketChat::*get)(),
    const CommPlayerIndexIncludingGaia &(CommPacketChat::*getConst)() const);

// 0x589e70
template
void ReflectClass<CommPacketChatGroup>::addMember<CommPlayerIndexIncludingGaia>(String name,
    void (CommPacketChatGroup::*set)(const CommPlayerIndexIncludingGaia &),
    CommPlayerIndexIncludingGaia &(CommPacketChatGroup::*get)(),
    const CommPlayerIndexIncludingGaia &(CommPacketChatGroup::*getConst)() const);

// 0x589fc0
template
void ReflectClass<CommPacketDropPlayer>::addMember<CommPlayerIndexIncludingGaia>(String name,
    void (CommPacketDropPlayer::*set)(const CommPlayerIndexIncludingGaia &),
    CommPlayerIndexIncludingGaia &(CommPacketDropPlayer::*get)(),
    const CommPlayerIndexIncludingGaia &(CommPacketDropPlayer::*getConst)() const);

// 0x58a110
template
void ReflectClass<CommPacketVote>::addMember<CommPlayerIndexIncludingGaia>(String name,
    void (CommPacketVote::*set)(const CommPlayerIndexIncludingGaia &),
    CommPlayerIndexIncludingGaia &(CommPacketVote::*get)(),
    const CommPlayerIndexIncludingGaia &(CommPacketVote::*getConst)() const);

// 0x58a260
template
void ReflectClass<CommPacketPlayerCommand>::addMember<std::vector<char> >(String name,
    void (CommPacketPlayerCommand::*set)(const std::vector<char> &),
    std::vector<char> &(CommPacketPlayerCommand::*get)(),
    const std::vector<char> &(CommPacketPlayerCommand::*getConst)() const);

// 0x58a3b0
template
void ReflectClass<CommPacketChat>::addMember<ChatDestinationMap>(String name,
    void (CommPacketChat::*set)(const ChatDestinationMap &), ChatDestinationMap &(CommPacketChat::*get)(),
    const ChatDestinationMap &(CommPacketChat::*getConst)() const);

// 0x58a500
template
void ReflectClass<CommPacketPreGameHostState>::addMember<CommPreGameHostState>(String name,
    void (CommPacketPreGameHostState::*set)(const CommPreGameHostState &),
    CommPreGameHostState &(CommPacketPreGameHostState::*get)(),
    const CommPreGameHostState &(CommPacketPreGameHostState::*getConst)() const);

// 0x58a650
template
void ReflectClass<CommPacketChat>::addMember<String>(String name, void (CommPacketChat::*set)(const String &),
    String &(CommPacketChat::*get)(), const String &(CommPacketChat::*getConst)() const);

// 0x58a7a0
template
void ReflectClass<CommPacketPreGameKickLocalPlayer>::addMember<CommPlayerDroppedReason>(String name,
    void (CommPacketPreGameKickLocalPlayer::*set)(const CommPlayerDroppedReason &),
    CommPlayerDroppedReason &(CommPacketPreGameKickLocalPlayer::*get)(),
    const CommPlayerDroppedReason &(CommPacketPreGameKickLocalPlayer::*getConst)() const);

// 0x58a8f0
template
void ReflectClass<CommPacketVote>::addMember<CommPacketVote::Status>(String name,
    void (CommPacketVote::*set)(const CommPacketVote::Status &), CommPacketVote::Status &(CommPacketVote::*get)(),
    const CommPacketVote::Status &(CommPacketVote::*getConst)() const);

// 0x58aa40
template
void ReflectClass<CommPacketNotifySaving>::addMember<CommPacketNotifySaving::Type>(String name,
    void (CommPacketNotifySaving::*set)(const CommPacketNotifySaving::Type &),
    CommPacketNotifySaving::Type &(CommPacketNotifySaving::*get)(),
    const CommPacketNotifySaving::Type &(CommPacketNotifySaving::*getConst)() const);

// 0x58ab90
template
void ReflectClass<CommPacketPreGameNotify>::addMember<CommPacketPreGameNotify::Type>(String name,
    void (CommPacketPreGameNotify::*set)(const CommPacketPreGameNotify::Type &),
    CommPacketPreGameNotify::Type &(CommPacketPreGameNotify::*get)(),
    const CommPacketPreGameNotify::Type &(CommPacketPreGameNotify::*getConst)() const);

// 0x58ace0
template
void ReflectClass<CommPacketVote>::addMember<CommPacketVote::Type>(String name,
    void (CommPacketVote::*set)(const CommPacketVote::Type &), CommPacketVote::Type &(CommPacketVote::*get)(),
    const CommPacketVote::Type &(CommPacketVote::*getConst)() const);

// 0x58ae30
template
void ReflectClass<CommPacketChat>::addMember<bool>(String name, void (CommPacketChat::*set)(const bool &),
    bool &(CommPacketChat::*get)(), const bool &(CommPacketChat::*getConst)() const);

// 0x58af80
template
void ReflectRegistry::addClass<CommPacketPreGameNotify>(String name, const char *parentName);

// 0x58b0f0
template
void ReflectRegistry::addClass<CommPacketChat>(String name, const char *parentName);

// 0x58b260
template
void ReflectRegistry::addClass<CommPacketChatGroup>(String name, const char *parentName);

// 0x58b3d0
template
void ReflectRegistry::addClass<CommPacketChecksum>(String name, const char *parentName);

// 0x58b540
template
void ReflectRegistry::addClass<CommPacketDropPlayer>(String name, const char *parentName);

// 0x58b6b0
template
void ReflectRegistry::addClass<CommPacketNotifySaving>(String name, const char *parentName);

// 0x58b820
template
void ReflectRegistry::addClass<CommPacketPing>(String name, const char *parentName);

// 0x58b990
template
void ReflectRegistry::addClass<CommPacketPlayerCommand>(String name, const char *parentName);

// 0x58bb00
template
void ReflectRegistry::addClass<CommPacketPong>(String name, const char *parentName);

// 0x58bc70
template
void ReflectRegistry::addClass<CommPacketPreGameHostState>(String name, const char *parentName);

// 0x58bde0
template
void ReflectRegistry::addClass<CommPacketPreGameKickLocalPlayer>(String name, const char *parentName);

// 0x58bf50
template
void ReflectRegistry::addClass<CommPacketResign>(String name, const char *parentName);

// 0x58c0c0
template
void ReflectRegistry::addClass<CommPacketSpeedChange>(String name, const char *parentName);

// 0x58c230
template
void ReflectRegistry::addClass<CommPacketSyncCmdCount>(String name, const char *parentName);

// 0x58c3a0
template
void ReflectRegistry::addClass<CommPacketSyncTurn>(String name, const char *parentName);

// 0x58c510
template
void ReflectRegistry::addClass<CommPacketVote>(String name, const char *parentName);

// 0x58c680
template
String ReflectRegistry::describe<CommPreGameHostState>(const CommPreGameHostState &value);

// 0x58c750
template
String ReflectRegistry::describe<CommPlayerDroppedReason>(const CommPlayerDroppedReason &value);

// 0x58c820
template
String ReflectRegistry::describe<CommPacketVote::Status>(const CommPacketVote::Status &value);

// 0x58c8f0
template
String ReflectRegistry::describe<CommPacketNotifySaving::Type>(const CommPacketNotifySaving::Type &value);

// 0x58c9c0
template
String ReflectRegistry::describe<CommPacketPreGameNotify::Type>(const CommPacketPreGameNotify::Type &value);

// 0x58ca90
template
String ReflectRegistry::describe<CommPacketVote::Type>(const CommPacketVote::Type &value);

// 0x58cb60
template
String ReflectRegistry::dump<CommPreGameHostState>(const CommPreGameHostState &value);

// 0x58cc30
template
String ReflectRegistry::dump<CommPlayerDroppedReason>(const CommPlayerDroppedReason &value);

// 0x58cd00
template
String ReflectRegistry::dump<CommPacketVote::Status>(const CommPacketVote::Status &value);

// 0x58cdd0
template
String ReflectRegistry::dump<CommPacketNotifySaving::Type>(const CommPacketNotifySaving::Type &value);

// 0x58cea0
template
String ReflectRegistry::dump<CommPacketPreGameNotify::Type>(const CommPacketPreGameNotify::Type &value);

// 0x58cf70
template
String ReflectRegistry::dump<CommPacketVote::Type>(const CommPacketVote::Type &value);

// 0x58d040
template
Result ReflectRegistry::read<CommPreGameHostState>(const OmJson &json, CommPreGameHostState &value);

// 0x58d140
template
Result ReflectRegistry::read<CommPreGameHostState>(Stream *pS, CommPreGameHostState &value);

// 0x58d1e0
template
Result ReflectRegistry::read<CommPlayerDroppedReason>(const OmJson &json, CommPlayerDroppedReason &value);

// 0x58d2e0
template
Result ReflectRegistry::read<CommPlayerDroppedReason>(Stream *pS, CommPlayerDroppedReason &value);

// 0x58d380
template
Result ReflectRegistry::read<CommPacketVote::Status>(const OmJson &json, CommPacketVote::Status &value);

// 0x58d480
template
Result ReflectRegistry::read<CommPacketVote::Status>(Stream *pS, CommPacketVote::Status &value);

// 0x58d520
template
Result ReflectRegistry::read<CommPacketNotifySaving::Type>(const OmJson &json, CommPacketNotifySaving::Type &value);

// 0x58d620
template
Result ReflectRegistry::read<CommPacketNotifySaving::Type>(Stream *pS, CommPacketNotifySaving::Type &value);

// 0x58d6c0
template
Result ReflectRegistry::read<CommPacketPreGameNotify::Type>(const OmJson &json, CommPacketPreGameNotify::Type &value);

// 0x58d7c0
template
Result ReflectRegistry::read<CommPacketPreGameNotify::Type>(Stream *pS, CommPacketPreGameNotify::Type &value);

// 0x58d860
template
Result ReflectRegistry::read<CommPacketVote::Type>(const OmJson &json, CommPacketVote::Type &value);

// 0x58d960
template
Result ReflectRegistry::read<CommPacketVote::Type>(Stream *pS, CommPacketVote::Type &value);

// 0x58da00
template
Result ReflectRegistry::write<CommPreGameHostState>(OmJson &json, const CommPreGameHostState &value);

// 0x58db00
template
Result ReflectRegistry::write<CommPreGameHostState>(Stream *pS, const CommPreGameHostState &value);

// 0x58dba0
template
Result ReflectRegistry::write<CommPlayerDroppedReason>(OmJson &json, const CommPlayerDroppedReason &value);

// 0x58dca0
template
Result ReflectRegistry::write<CommPlayerDroppedReason>(Stream *pS, const CommPlayerDroppedReason &value);

// 0x58dd40
template
Result ReflectRegistry::write<CommPacketVote::Status>(OmJson &json, const CommPacketVote::Status &value);

// 0x58de40
template
Result ReflectRegistry::write<CommPacketVote::Status>(Stream *pS, const CommPacketVote::Status &value);

// 0x58dee0
template
Result ReflectRegistry::write<CommPacketNotifySaving::Type>(OmJson &json, const CommPacketNotifySaving::Type &value);

// 0x58dfe0
template
Result ReflectRegistry::write<CommPacketNotifySaving::Type>(Stream *pS, const CommPacketNotifySaving::Type &value);

// 0x58e080
template
Result ReflectRegistry::write<CommPacketPreGameNotify::Type>(OmJson &json, const CommPacketPreGameNotify::Type &value);

// 0x58e180
template
Result ReflectRegistry::write<CommPacketPreGameNotify::Type>(Stream *pS, const CommPacketPreGameNotify::Type &value);

// 0x58e220
template
Result ReflectRegistry::write<CommPacketVote::Type>(OmJson &json, const CommPacketVote::Type &value);

// 0x58e320
template
Result ReflectRegistry::write<CommPacketVote::Type>(Stream *pS, const CommPacketVote::Type &value);

// 0x58e5c0 (an unsigned int's read from a stream, kept out of line)
template
Result ReflectBinary<unsigned int>::read<Stream>(Stream *pS, unsigned int *value);

// 0x58e620
template
Result StreamSerializer<CommPlayerIndexIncludingGaia>::Read(Stream *pS, CommPlayerIndexIncludingGaia *value);

// 0x58e790
template
Result StreamSerializer<std::array<bool, 9> >::Read(Stream *stream, std::array<bool, 9> *values);

// 0x58e920
template
Result StreamSerializer<std::array<bool, 9> >::Write(Stream *stream, std::array<bool, 9> *values);

// 0x58eab0 (also CommPacketSyncTurn's and CommPacketSpeedChange's)
template
void *ReflectClass<CommPacketPreGameNotify>::create();

// 0x58eb00
template
void *ReflectClass<CommPacketChat>::create();

// 0x58ec00
template
void *ReflectClass<CommPacketChatGroup>::create();

// 0x58ec90
template
void *ReflectClass<CommPacketChecksum>::create();

// 0x58ece0
template
void *ReflectClass<CommPacketDropPlayer>::create();

// 0x58ed50 (also those of CommPacketPreGameKickLocalPlayer, CommPacketPong, CommPacketPing and CommPacketResign)
template
void *ReflectClass<CommPacketNotifySaving>::create();

// 0x58eda0
template
void *ReflectClass<CommPacketPlayerCommand>::create();

// 0x58ee40
template
void *ReflectClass<CommPacketPreGameHostState>::create();

// 0x58eed0
template
void *ReflectClass<CommPacketSyncCmdCount>::create();

// 0x58ef20
template
void *ReflectClass<CommPacketVote>::create();

// 0x58ef90 (for each of the file's enumerations)
template
void *ReflectEnum<CommPacketNotifySaving::Type>::create();

// 0x58efb0
template
String ClassMember<CommPacketPreGameNotify, CommPacketPreGameNotify::Type>::describe(void *pObject) const;

// 0x58f0b0
template
String ClassMember<CommPacketChat, ChatDestinationMap>::describe(void *pObject) const;

// 0x58f280
template
String ClassMember<CommPacketChat, bool>::describe(void *pObject) const;

// 0x58f2f0 (slots 6 and 7, also CommPacketSpeedChange's)
template
String ClassMember<CommPacketChatGroup, unsigned short>::describe(void *pObject) const;

// 0x58f360 (slots 6 and 7)
template
String ClassMember<CommPacketChecksum, long>::describe(void *pObject) const;

// 0x58f420
template
String ClassMember<CommPacketNotifySaving, CommPacketNotifySaving::Type>::describe(void *pObject) const;

// 0x58f4a0
template
String ClassMember<CommPacketPlayerCommand, std::vector<char> >::describe(void *pObject) const;

// 0x58f500
template
String ClassMember<CommPacketPreGameHostState, CommPreGameHostState>::describe(void *pObject) const;

// 0x58f580
template
String ClassMember<CommPacketPreGameKickLocalPlayer, CommPlayerDroppedReason>::describe(void *pObject) const;

// 0x58f600 (slots 6 and 7, for every ClassMember<C, unsigned char>)
template
String ClassMember<CommPacketSyncTurn, unsigned char>::describe(void *pObject) const;

// 0x58f6c0
template
String ClassMember<CommPacketVote, CommPacketVote::Status>::describe(void *pObject) const;

// 0x58f740
template
String ClassMember<CommPacketVote, CommPacketVote::Type>::describe(void *pObject) const;

// 0x58f7c0 (slot 6 and 8, for each of the file's enumerations)
template
String ReflectEnum<CommPacketNotifySaving::Type>::describe(void *pObject) const;

// 0x58f920
template
String Serializer<std::vector<char> >::describe(const std::vector<char> &values);

// 0x58fbf0
template
String ClassMember<CommPacketPreGameNotify, CommPacketPreGameNotify::Type>::describeValue(void *pObject) const;

// 0x58fc70
template
String ClassMember<CommPacketChat, ChatDestinationMap>::describeValue(void *pObject) const;

// 0x58fd60
template
String ClassMember<CommPacketNotifySaving, CommPacketNotifySaving::Type>::describeValue(void *pObject) const;

// 0x58fde0
template
String ClassMember<CommPacketPlayerCommand, std::vector<char> >::describeValue(void *pObject) const;

// 0x58fee0
template
String ClassMember<CommPacketPreGameHostState, CommPreGameHostState>::describeValue(void *pObject) const;

// 0x58ff60
template
String ClassMember<CommPacketPreGameKickLocalPlayer, CommPlayerDroppedReason>::describeValue(void *pObject) const;

// 0x58ffe0
template
String ClassMember<CommPacketVote, CommPacketVote::Status>::describeValue(void *pObject) const;

// 0x590060
template
String ClassMember<CommPacketVote, CommPacketVote::Type>::describeValue(void *pObject) const;

// 0x590140 (also ReflectEnum<CommPacketPreGameNotify::Type>'s)
template
const std::type_info &ClassMember<CommPacketPreGameNotify, CommPacketPreGameNotify::Type>::getTypeInfo() const;

// 0x590150 (for every ClassMember<C, CommPlayerIndexIncludingGaia>)
template
const std::type_info &ClassMember<CommPacketVote, CommPlayerIndexIncludingGaia >::getTypeInfo() const;

// 0x590160
template
const std::type_info &ClassMember<CommPacketChat, ChatDestinationMap>::getTypeInfo() const;

// 0x590170 (also CommPacketSpeedChange's)
template
const std::type_info &ClassMember<CommPacketChatGroup, unsigned short>::getTypeInfo() const;

// 0x590180
template
const std::type_info &ClassMember<CommPacketChecksum, long>::getTypeInfo() const;

// 0x590190 (also ReflectEnum<CommPacketNotifySaving::Type>'s)
template
const std::type_info &ClassMember<CommPacketNotifySaving, CommPacketNotifySaving::Type>::getTypeInfo() const;

// 0x5901a0
template
const std::type_info &ClassMember<CommPacketPlayerCommand, std::vector<char> >::getTypeInfo() const;

// 0x5901b0 (also ReflectClass<CommPreGameHostState>'s)
template
const std::type_info &ClassMember<CommPacketPreGameHostState, CommPreGameHostState>::getTypeInfo() const;

// 0x5901c0 (also ReflectEnum<CommPlayerDroppedReason>'s)
template
const std::type_info &ClassMember<CommPacketPreGameKickLocalPlayer, CommPlayerDroppedReason>::getTypeInfo() const;

// 0x5901d0 (for every ClassMember<C, unsigned char>)
template
const std::type_info &ClassMember<CommPacketSyncTurn, unsigned char>::getTypeInfo() const;

// 0x5901e0 (also ReflectEnum<CommPacketVote::Status>'s)
template
const std::type_info &ClassMember<CommPacketVote, CommPacketVote::Status>::getTypeInfo() const;

// 0x5901f0 (also ReflectEnum<CommPacketVote::Type>'s)
template
const std::type_info &ClassMember<CommPacketVote, CommPacketVote::Type>::getTypeInfo() const;

// 0x590200
template
const std::type_info &ReflectClass<CommPacketPreGameNotify>::getTypeInfo() const;

// 0x590210
template
const std::type_info &ReflectClass<CommPacketChat>::getTypeInfo() const;

// 0x590220
template
const std::type_info &ReflectClass<CommPacketChatGroup>::getTypeInfo() const;

// 0x590230
template
const std::type_info &ReflectClass<CommPacketChecksum>::getTypeInfo() const;

// 0x590240
template
const std::type_info &ReflectClass<CommPacketDropPlayer>::getTypeInfo() const;

// 0x590250
template
const std::type_info &ReflectClass<CommPacketNotifySaving>::getTypeInfo() const;

// 0x590260
template
const std::type_info &ReflectClass<CommPacketPing>::getTypeInfo() const;

// 0x590270
template
const std::type_info &ReflectClass<CommPacketPlayerCommand>::getTypeInfo() const;

// 0x590280
template
const std::type_info &ReflectClass<CommPacketPong>::getTypeInfo() const;

// 0x590290
template
const std::type_info &ReflectClass<CommPacketPreGameHostState>::getTypeInfo() const;

// 0x5902a0
template
const std::type_info &ReflectClass<CommPacketPreGameKickLocalPlayer>::getTypeInfo() const;

// 0x5902b0
template
const std::type_info &ReflectClass<CommPacketResign>::getTypeInfo() const;

// 0x5902c0
template
const std::type_info &ReflectClass<CommPacketSpeedChange>::getTypeInfo() const;

// 0x5902d0
template
const std::type_info &ReflectClass<CommPacketSyncCmdCount>::getTypeInfo() const;

// 0x5902e0
template
const std::type_info &ReflectClass<CommPacketSyncTurn>::getTypeInfo() const;

// 0x5902f0
template
const std::type_info &ReflectClass<CommPacketVote>::getTypeInfo() const;

// 0x590300
template
Result ClassMember<CommPacketPreGameNotify, CommPacketPreGameNotify::Type>::read(const OmJson &json, void *pObject) const;

// 0x590390
template
Result ClassMember<CommPacketPreGameNotify, CommPacketPreGameNotify::Type>::read(Stream *pS, void *pObject) const;

// 0x590420 (for every ClassMember<C, CommPlayerIndexIncludingGaia>)
template
Result ClassMember<CommPacketVote, CommPlayerIndexIncludingGaia>::read(const OmJson &json, void *pObject) const;

// 0x590490 (for every ClassMember<C, CommPlayerIndexIncludingGaia>)
template
Result ClassMember<CommPacketVote, CommPlayerIndexIncludingGaia>::read(Stream *pS, void *pObject) const;

// 0x590500
template
Result ClassMember<CommPacketChat, ChatDestinationMap>::read(const OmJson &json, void *pObject) const;

// 0x590580
template
Result ClassMember<CommPacketChat, ChatDestinationMap>::read(Stream *pS, void *pObject) const;

// 0x590600 (also CommPacketSpeedChange's)
template
Result ClassMember<CommPacketChatGroup, unsigned short>::read(const OmJson &json, void *pObject) const;

// 0x590670 (also CommPacketSpeedChange's)
template
Result ClassMember<CommPacketChatGroup, unsigned short>::read(Stream *pS, void *pObject) const;

// 0x5906f0
template
Result ClassMember<CommPacketNotifySaving, CommPacketNotifySaving::Type>::read(const OmJson &json, void *pObject) const;

// 0x590780
template
Result ClassMember<CommPacketNotifySaving, CommPacketNotifySaving::Type>::read(Stream *pS, void *pObject) const;

// 0x590810
template
Result ClassMember<CommPacketPlayerCommand, std::vector<char> >::read(const OmJson &json, void *pObject) const;

// 0x590880
template
Result ClassMember<CommPacketPlayerCommand, std::vector<char> >::read(Stream *pS, void *pObject) const;

// 0x5908f0
template
Result ClassMember<CommPacketPreGameHostState, CommPreGameHostState>::read(const OmJson &json, void *pObject) const;

// 0x590980
template
Result ClassMember<CommPacketPreGameHostState, CommPreGameHostState>::read(Stream *pS, void *pObject) const;

// 0x590a10
template
Result ClassMember<CommPacketPreGameKickLocalPlayer, CommPlayerDroppedReason>::read(const OmJson &json, void *pObject) const;

// 0x590aa0
template
Result ClassMember<CommPacketPreGameKickLocalPlayer, CommPlayerDroppedReason>::read(Stream *pS, void *pObject) const;

// 0x590b30 (for every ClassMember<C, unsigned char>)
template
Result ClassMember<CommPacketSyncTurn, unsigned char>::read(const OmJson &json, void *pObject) const;

// 0x590ba0
template
Result ClassMember<CommPacketVote, CommPacketVote::Status>::read(const OmJson &json, void *pObject) const;

// 0x590c30
template
Result ClassMember<CommPacketVote, CommPacketVote::Status>::read(Stream *pS, void *pObject) const;

// 0x590cc0
template
Result ClassMember<CommPacketVote, CommPacketVote::Type>::read(const OmJson &json, void *pObject) const;

// 0x590d50
template
Result ClassMember<CommPacketVote, CommPacketVote::Type>::read(Stream *pS, void *pObject) const;

// 0x590de0 (for each of the file's enumerations)
template
Result ReflectEnum<CommPacketNotifySaving::Type>::read(const OmJson &json, void *pObject) const;

// 0x590f10 (for each of the file's enumerations)
template
Result ReflectEnum<CommPacketNotifySaving::Type>::read(Stream *pS, void *pObject) const;

// 0x591250
template
Result Serializer<CommPlayerIndexIncludingGaia>::read(const OmJson &json, CommPlayerIndexIncludingGaia &value);

// 0x5913c0
template
Result Serializer<std::array<bool, 9> >::read(const OmJson &json, std::array<bool, 9> &values);

// 0x5915b0
template
Result Serializer<std::vector<char> >::read(const OmJson &json, std::vector<char> &values);

// 0x5917e0
void registerCommPacketChat()
{
    g_reflectRegistry->addClass<CommPacketChat>("CommPacketChat", "CommPacket");
    reflectMember("CommPacketChat", "CommPlayerFrom", &CommPacketChat::setCommPlayerFrom,
                  &CommPacketChat::getCommPlayerFrom, &CommPacketChat::getCommPlayerFrom);
    reflectMember("CommPacketChat", "DestinationMap", &CommPacketChat::setDestinationMap,
                  &CommPacketChat::getDestinationMap, &CommPacketChat::getDestinationMap);
    reflectMember("CommPacketChat", "PregameOnly", &CommPacketChat::setPregameOnly, &CommPacketChat::getPregameOnly,
                  &CommPacketChat::getPregameOnly);
    reflectMember("CommPacketChat", "Message", &CommPacketChat::setMessage, &CommPacketChat::getMessage,
                  &CommPacketChat::getMessage);
}

// 0x591af0
void registerCommPacketChatGroup()
{
    g_reflectRegistry->addClass<CommPacketChatGroup>("CommPacketChatGroup", "CommPacket");
    reflectMember("CommPacketChatGroup", "CommPlayerFrom", &CommPacketChatGroup::setCommPlayerFrom,
                  &CommPacketChatGroup::getCommPlayerFrom, &CommPacketChatGroup::getCommPlayerFrom);
    reflectMember("CommPacketChatGroup", "ChatGroupMask", &CommPacketChatGroup::setChatGroupMask,
                  &CommPacketChatGroup::getChatGroupMask, &CommPacketChatGroup::getChatGroupMask);
    reflectMember("CommPacketChatGroup", "ChatGroupMaskMuted", &CommPacketChatGroup::setChatGroupMaskMuted,
                  &CommPacketChatGroup::getChatGroupMaskMuted, &CommPacketChatGroup::getChatGroupMaskMuted);
}

// 0x591d50
void registerCommPacketChecksum()
{
    g_reflectRegistry->addClass<CommPacketChecksum>("CommPacketChecksum", "CommPacket");
    reflectMember("CommPacketChecksum", "WorldTime", &CommPacketChecksum::setWorldTime,
                  &CommPacketChecksum::getWorldTime, &CommPacketChecksum::getWorldTime);
    reflectMember("CommPacketChecksum", "WorldTurn", &CommPacketChecksum::setWorldTurn,
                  &CommPacketChecksum::getWorldTurn, &CommPacketChecksum::getWorldTurn);
    reflectMember("CommPacketChecksum", "Random", &CommPacketChecksum::setRandom, &CommPacketChecksum::getRandom,
                  &CommPacketChecksum::getRandom);
    reflectMember("CommPacketChecksum", "Cs1", &CommPacketChecksum::setCs1, &CommPacketChecksum::getCs1,
                  &CommPacketChecksum::getCs1);
    reflectMember("CommPacketChecksum", "Cs2", &CommPacketChecksum::setCs2, &CommPacketChecksum::getCs2,
                  &CommPacketChecksum::getCs2);
    reflectMember("CommPacketChecksum", "Cs3", &CommPacketChecksum::setCs3, &CommPacketChecksum::getCs3,
                  &CommPacketChecksum::getCs3);
    reflectMember("CommPacketChecksum", "Cs4", &CommPacketChecksum::setCs4, &CommPacketChecksum::getCs4,
                  &CommPacketChecksum::getCs4);
    reflectMember("CommPacketChecksum", "Cs5", &CommPacketChecksum::setCs5, &CommPacketChecksum::getCs5,
                  &CommPacketChecksum::getCs5);
}

// 0x5922e0
void registerCommPacketDropPlayer()
{
    g_reflectRegistry->addClass<CommPacketDropPlayer>("CommPacketDropPlayer", "CommPacket");
    reflectMember("CommPacketDropPlayer", "PlayerIndexIncludingGaia",
                  &CommPacketDropPlayer::setPlayerIndexIncludingGaia,
                  &CommPacketDropPlayer::getPlayerIndexIncludingGaia,
                  &CommPacketDropPlayer::getPlayerIndexIncludingGaia);
    reflectMember("CommPacketDropPlayer", "Turn", &CommPacketDropPlayer::setTurn, &CommPacketDropPlayer::getTurn,
                  &CommPacketDropPlayer::getTurn);
}

// 0x5924a0
void registerCommPacketNotifySaving()
{
    g_reflectRegistry->add(new ReflectEnum<CommPacketNotifySaving::Type>("CommPacketNotifySaving::Type"));
    reflectValue("CommPacketNotifySaving::Type", "Begin", CommPacketNotifySaving::Begin);
    reflectValue("CommPacketNotifySaving::Type", "End", CommPacketNotifySaving::End);
    g_reflectRegistry->addClass<CommPacketNotifySaving>("CommPacketNotifySaving", "CommPacket");
    reflectMember("CommPacketNotifySaving", "Type", &CommPacketNotifySaving::setType, &CommPacketNotifySaving::getType,
                  &CommPacketNotifySaving::getType);
}

// 0x5927b0
void registerCommPacketPing()
{
    g_reflectRegistry->addClass<CommPacketPing>("CommPacketPing", "CommPacket");
    reflectMember("CommPacketPing", "InitiatedTime", &CommPacketPing::setInitiatedTime,
                  &CommPacketPing::getInitiatedTime, &CommPacketPing::getInitiatedTime);
}

// 0x5928d0
void registerCommPacketPlayerCommand()
{
    g_reflectRegistry->addClass<CommPacketPlayerCommand>("CommPacketPlayerCommand", "CommPacket");
    reflectMember("CommPacketPlayerCommand", "ExecuteOnTurn", &CommPacketPlayerCommand::setExecuteOnTurn,
                  &CommPacketPlayerCommand::getExecuteOnTurn, &CommPacketPlayerCommand::getExecuteOnTurn);
    reflectMember("CommPacketPlayerCommand", "ExecWorldTime", &CommPacketPlayerCommand::setExecWorldTime,
                  &CommPacketPlayerCommand::getExecWorldTime, &CommPacketPlayerCommand::getExecWorldTime);
    reflectMember("CommPacketPlayerCommand", "CommandData", &CommPacketPlayerCommand::setCommandData,
                  &CommPacketPlayerCommand::getCommandData, &CommPacketPlayerCommand::getCommandData);
}

// 0x592b30
void registerCommPacketPong()
{
    g_reflectRegistry->addClass<CommPacketPong>("CommPacketPong", "CommPacket");
    reflectMember("CommPacketPong", "InitiatedTime", &CommPacketPong::setInitiatedTime,
                  &CommPacketPong::getInitiatedTime, &CommPacketPong::getInitiatedTime);
}

// 0x592c50
void registerCommPacketPreGameHostState()
{
    g_reflectRegistry->addClass<CommPacketPreGameHostState>("CommPacketPreGameHostState", "CommPacket");
    reflectMember("CommPacketPreGameHostState", "PreGameHostState", &CommPacketPreGameHostState::setPreGameHostState,
                  &CommPacketPreGameHostState::getPreGameHostState, &CommPacketPreGameHostState::getPreGameHostState);
}

// 0x592d70
void registerCommPacketPreGameKickLocalPlayer()
{
    g_reflectRegistry->add(new ReflectEnum<CommPlayerDroppedReason>("CommPlayerDroppedReason"));
    reflectValue("CommPlayerDroppedReason", "Dropped", Dropped);
    reflectValue("CommPlayerDroppedReason", "Resigned", Resigned);
    reflectValue("CommPlayerDroppedReason", "VersionErr", VersionErr);
    reflectValue("CommPlayerDroppedReason", "CrcErr", CrcErr);
    g_reflectRegistry->addClass<CommPacketPreGameKickLocalPlayer>("CommPacketPreGameKickLocalPlayer", "CommPacket");
    reflectMember("CommPacketPreGameKickLocalPlayer", "Reason", &CommPacketPreGameKickLocalPlayer::setReason,
                  &CommPacketPreGameKickLocalPlayer::getReason, &CommPacketPreGameKickLocalPlayer::getReason);
}

// 0x5931b0
void registerCommPacketPreGameNotify()
{
    g_reflectRegistry->add(new ReflectEnum<CommPacketPreGameNotify::Type>("CommPacketPreGameNotify::Type"));
    reflectValue("CommPacketPreGameNotify::Type", "STARTNOTIFY", CommPacketPreGameNotify::STARTNOTIFY);
    g_reflectRegistry->addClass<CommPacketPreGameNotify>("CommPacketPreGameNotify", "CommPacket");
    reflectMember("CommPacketPreGameNotify", "Type", &CommPacketPreGameNotify::setType,
                  &CommPacketPreGameNotify::getType, &CommPacketPreGameNotify::getType);
    reflectMember("CommPacketPreGameNotify", "Data", &CommPacketPreGameNotify::setData,
                  &CommPacketPreGameNotify::getData, &CommPacketPreGameNotify::getData);
}

// 0x5934d0
void registerCommPacketResign()
{
    g_reflectRegistry->addClass<CommPacketResign>("CommPacketResign", "CommPacket");
    reflectMember("CommPacketResign", "ExecuteOnTurn", &CommPacketResign::setExecuteOnTurn,
                  &CommPacketResign::getExecuteOnTurn, &CommPacketResign::getExecuteOnTurn);
}

// 0x5935f0
void registerCommPacketSpeedChange()
{
    g_reflectRegistry->addClass<CommPacketSpeedChange>("CommPacketSpeedChange", "CommPacket");
    reflectMember("CommPacketSpeedChange", "BufferFrames", &CommPacketSpeedChange::setBufferFrames,
                  &CommPacketSpeedChange::getBufferFrames, &CommPacketSpeedChange::getBufferFrames);
    reflectMember("CommPacketSpeedChange", "FrameSizeMsec", &CommPacketSpeedChange::setFrameSizeMsec,
                  &CommPacketSpeedChange::getFrameSizeMsec, &CommPacketSpeedChange::getFrameSizeMsec);
    reflectMember("CommPacketSpeedChange", "Turn", &CommPacketSpeedChange::setTurn, &CommPacketSpeedChange::getTurn,
                  &CommPacketSpeedChange::getTurn);
}

// 0x593850
void registerCommPacketSyncCmdCount()
{
    g_reflectRegistry->addClass<CommPacketSyncCmdCount>("CommPacketSyncCmdCount", "CommPacket");
    reflectMember("CommPacketSyncCmdCount", "ExecuteOnTurn", &CommPacketSyncCmdCount::setExecuteOnTurn,
                  &CommPacketSyncCmdCount::getExecuteOnTurn, &CommPacketSyncCmdCount::getExecuteOnTurn);
    reflectMember("CommPacketSyncCmdCount", "SyncTurnCmds", &CommPacketSyncCmdCount::setSyncTurnCmds,
                  &CommPacketSyncCmdCount::getSyncTurnCmds, &CommPacketSyncCmdCount::getSyncTurnCmds);
    reflectMember("CommPacketSyncCmdCount", "MiscSyncCmdsBits", &CommPacketSyncCmdCount::setMiscSyncCmdsBits,
                  &CommPacketSyncCmdCount::getMiscSyncCmdsBits, &CommPacketSyncCmdCount::getMiscSyncCmdsBits);
}

// 0x593ab0
void registerCommPacketSyncTurn()
{
    g_reflectRegistry->addClass<CommPacketSyncTurn>("CommPacketSyncTurn", "CommPacket");
    reflectMember("CommPacketSyncTurn", "ExecuteOnTurn", &CommPacketSyncTurn::setExecuteOnTurn,
                  &CommPacketSyncTurn::getExecuteOnTurn, &CommPacketSyncTurn::getExecuteOnTurn);
    reflectMember("CommPacketSyncTurn", "HighLatencyCentiseconds", &CommPacketSyncTurn::setHighLatencyCentiseconds,
                  &CommPacketSyncTurn::getHighLatencyCentiseconds, &CommPacketSyncTurn::getHighLatencyCentiseconds);
    reflectMember("CommPacketSyncTurn", "FrameRateMsec", &CommPacketSyncTurn::setFrameRateMsec,
                  &CommPacketSyncTurn::getFrameRateMsec, &CommPacketSyncTurn::getFrameRateMsec);
}

// 0x593d10
void registerCommPacketVote()
{
    g_reflectRegistry->add(new ReflectEnum<CommPacketVote::Type>("CommPacketVote::Type"));
    reflectValue("CommPacketVote::Type", "SaveAndExit", CommPacketVote::SaveAndExit);
    reflectValue("CommPacketVote::Type", "Dropping", CommPacketVote::Dropping);
    g_reflectRegistry->add(new ReflectEnum<CommPacketVote::Status>("CommPacketVote::Status"));
    reflectValue("CommPacketVote::Status", "WAIT_VOTE", CommPacketVote::WAIT_VOTE);
    reflectValue("CommPacketVote::Status", "CONTINUE_VOTE", CommPacketVote::CONTINUE_VOTE);
    reflectValue("CommPacketVote::Status", "SAVE_AND_EXIT_VOTE", CommPacketVote::SAVE_AND_EXIT_VOTE);
    reflectValue("CommPacketVote::Status", "PROBLEM", CommPacketVote::PROBLEM);
    reflectValue("CommPacketVote::Status", "DROPPED", CommPacketVote::DROPPED);
    g_reflectRegistry->addClass<CommPacketVote>("CommPacketVote", "CommPacket");
    reflectMember("CommPacketVote", "Status", &CommPacketVote::setStatus, &CommPacketVote::getStatus,
                  &CommPacketVote::getStatus);
    reflectMember("CommPacketVote", "Type", &CommPacketVote::setType, &CommPacketVote::getType,
                  &CommPacketVote::getType);
    reflectMember("CommPacketVote", "CommPlayerIndex", &CommPacketVote::setCommPlayerIndex,
                  &CommPacketVote::getCommPlayerIndex, &CommPacketVote::getCommPlayerIndex);
}

// 0x5947b0
template
Result ClassMember<CommPacketPreGameNotify, CommPacketPreGameNotify::Type>::write(OmJson &json, void *pObject) const;

// 0x594840
template
Result ClassMember<CommPacketPreGameNotify, CommPacketPreGameNotify::Type>::write(Stream *pS, void *pObject) const;

// 0x5948d0 (for every ClassMember<C, CommPlayerIndexIncludingGaia>)
template
Result ClassMember<CommPacketVote, CommPlayerIndexIncludingGaia>::write(OmJson &json, void *pObject) const;

// 0x594950 (for every ClassMember<C, CommPlayerIndexIncludingGaia>)
template
Result ClassMember<CommPacketVote, CommPlayerIndexIncludingGaia>::write(Stream *pS, void *pObject) const;

// 0x594a20
template
Result ClassMember<CommPacketChat, ChatDestinationMap>::write(OmJson &json, void *pObject) const;

// 0x594aa0
template
Result ClassMember<CommPacketChat, ChatDestinationMap>::write(Stream *pS, void *pObject) const;

// 0x594b20 (also CommPacketSpeedChange's)
template
Result ClassMember<CommPacketChatGroup, unsigned short>::write(OmJson &json, void *pObject) const;

// 0x594b90 (also CommPacketSpeedChange's)
template
Result ClassMember<CommPacketChatGroup, unsigned short>::write(Stream *pS, void *pObject) const;

// 0x594c30
template
Result ClassMember<CommPacketChecksum, long>::write(OmJson &json, void *pObject) const;

// 0x594d70
template
Result ClassMember<CommPacketNotifySaving, CommPacketNotifySaving::Type>::write(OmJson &json, void *pObject) const;

// 0x594e00
template
Result ClassMember<CommPacketNotifySaving, CommPacketNotifySaving::Type>::write(Stream *pS, void *pObject) const;

// 0x594e90
template
Result ClassMember<CommPacketPlayerCommand, std::vector<char> >::write(OmJson &json, void *pObject) const;

// 0x594f00
template
Result ClassMember<CommPacketPlayerCommand, std::vector<char> >::write(Stream *pS, void *pObject) const;

// 0x594f70
template
Result ClassMember<CommPacketPreGameHostState, CommPreGameHostState>::write(OmJson &json, void *pObject) const;

// 0x595000
template
Result ClassMember<CommPacketPreGameHostState, CommPreGameHostState>::write(Stream *pS, void *pObject) const;

// 0x595090
template
Result ClassMember<CommPacketPreGameKickLocalPlayer, CommPlayerDroppedReason>::write(OmJson &json, void *pObject) const;

// 0x595120
template
Result ClassMember<CommPacketPreGameKickLocalPlayer, CommPlayerDroppedReason>::write(Stream *pS, void *pObject) const;

// 0x5951b0 (for every ClassMember<C, unsigned char>)
template
Result ClassMember<CommPacketSyncTurn, unsigned char>::write(OmJson &json, void *pObject) const;

// 0x5952f0
template
Result ClassMember<CommPacketVote, CommPacketVote::Status>::write(OmJson &json, void *pObject) const;

// 0x595380
template
Result ClassMember<CommPacketVote, CommPacketVote::Status>::write(Stream *pS, void *pObject) const;

// 0x595410
template
Result ClassMember<CommPacketVote, CommPacketVote::Type>::write(OmJson &json, void *pObject) const;

// 0x5954a0
template
Result ClassMember<CommPacketVote, CommPacketVote::Type>::write(Stream *pS, void *pObject) const;

// 0x595530 (for each of the file's enumerations)
template
Result ReflectEnum<CommPacketNotifySaving::Type>::write(OmJson &json, void *pObject) const;

// 0x5956f0 (for each of the file's enumerations)
template
Result ReflectEnum<CommPacketNotifySaving::Type>::write(Stream *pS, void *pObject) const;

// 0x595a80
// 0.86, as the vector's writer below and game/comm/commpregamehoststate.cpp's
// std::array writer (0x5a37e0, 0.93), from the same template: the calls,
// their arguments and the stores are the executable's in order (makeArray
// called, as there); the executable keeps one more temporary and numbers
// its exception states higher. Left, as there.
template
Result Serializer<std::array<bool, 9> >::write(OmJson &json, const std::array<bool, 9> &values);

// 0x595d10
// 0.85: the executable calls OmJson::makeArray (its copy at 0x58e3c0) where
// this build expands it, as the std::array writer of
// game/comm/commpregamehoststate.cpp (0x5a37e0) does in both; the rest is
// the same code.
template
Result Serializer<std::vector<char> >::write(OmJson &json, const std::vector<char> &values);

// commpackets.h: the packets of the network code. Partly reconstructed:
// only their members as the reflection registers them, by which they are
// read and written.
//
// Original path: not known; game/comm/commpackets.h is provisional, after
// the file that registers them (game/comm/commpackets.cpp). The class names
// are from RTTI (ReflectClass<CommPacketChat> and so on;
// CommPacketPreGameNotify is a struct); the member names and the names of the
// enumerations' values are the ones the reflection registers. Each packet
// derives from CommPacket, whose members come first. The enumerations are a
// byte each (their setters copy one). The default constructors are inline
// (the reflection's create and CommPacketHandler<T>'s slots expand them).

#pragma once

#include <vector>

#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "game/comm/commpacket.h"
#include "game/comm/commpregamehoststate.h"

// Why a player left the game (ReflectEnum<CommPlayerDroppedReason>).
enum CommPlayerDroppedReason : unsigned char {
    Dropped = 0,
    Resigned = 1,
    VersionErr = 2,
    CrcErr = 3,
};

class CommPacketChat : public CommPacket {
public:
    // A chat from a player (command 0x43), to no one yet; by default from
    // no player, a chat of the game, empty. Inline: the reflection's create
    // expands it; CommPacketHandler<T>'s slots and sendChat call the copy
    // the compiler kept out of line in game/comm/commhandler/
    // commhandler.cpp (0x57c0b0; not scored, as an inline function's).
    CommPacketChat(CommPlayerIndexIncludingGaia from = g_nullCommPlayerIndexIncludingGaia, bool pregameOnly = false,
                   String message = String())
        : CommPacket(0x43), m_commPlayerFrom(from), m_destinationMap(), m_pregameOnly(pregameOnly),
          m_message(static_cast<String &&>(message))
    {
    }

    void setCommPlayerFrom(const CommPlayerIndexIncludingGaia &value) { m_commPlayerFrom = value; }
    CommPlayerIndexIncludingGaia &getCommPlayerFrom() { return m_commPlayerFrom; }
    const CommPlayerIndexIncludingGaia &getCommPlayerFrom() const { return m_commPlayerFrom; }
    void setDestinationMap(const ChatDestinationMap &value) { m_destinationMap = value; }
    ChatDestinationMap &getDestinationMap() { return m_destinationMap; }
    const ChatDestinationMap &getDestinationMap() const { return m_destinationMap; }
    void setPregameOnly(const bool &value) { m_pregameOnly = value; }
    bool &getPregameOnly() { return m_pregameOnly; }
    const bool &getPregameOnly() const { return m_pregameOnly; }
    void setMessage(const String &value) { m_message = value; }
    String &getMessage() { return m_message; }
    const String &getMessage() const { return m_message; }

    CommPlayerIndexIncludingGaia m_commPlayerFrom; // +0x8, "CommPlayerFrom"
    ChatDestinationMap m_destinationMap;           // +0xc, "DestinationMap"
    bool m_pregameOnly;                            // +0x15, "PregameOnly"
    String m_message;                              // +0x18, "Message"
};

class CommPacketChatGroup : public CommPacket {
public:
    // Inline: the command (0x47) and the packet's number, from no player
    // (the reflection's create, CommPacketHandler<T>'s slots and 0x588090
    // expand it).
    CommPacketChatGroup() : CommPacket(0x47), m_commPlayerFrom(g_nullCommPlayerIndexIncludingGaia) {}

    void setCommPlayerFrom(const CommPlayerIndexIncludingGaia &value) { m_commPlayerFrom = value; }
    CommPlayerIndexIncludingGaia &getCommPlayerFrom() { return m_commPlayerFrom; }
    const CommPlayerIndexIncludingGaia &getCommPlayerFrom() const { return m_commPlayerFrom; }
    void setChatGroupMask(const unsigned short &value) { m_chatGroupMask = value; }
    unsigned short &getChatGroupMask() { return m_chatGroupMask; }
    const unsigned short &getChatGroupMask() const { return m_chatGroupMask; }
    void setChatGroupMaskMuted(const unsigned short &value) { m_chatGroupMaskMuted = value; }
    unsigned short &getChatGroupMaskMuted() { return m_chatGroupMaskMuted; }
    const unsigned short &getChatGroupMaskMuted() const { return m_chatGroupMaskMuted; }

    CommPlayerIndexIncludingGaia m_commPlayerFrom; // +0x8, "CommPlayerFrom"
    unsigned short m_chatGroupMask;                // +0xc, "ChatGroupMask"
    unsigned short m_chatGroupMaskMuted;           // +0xe, "ChatGroupMaskMuted"
};

class CommPacketChecksum : public CommPacket {
public:
    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketChecksum() {}
    // A turn's checksums, packet 0x4d. Inline: the comm handler's 0x5882f0
    // expands it.
    CommPacketChecksum(unsigned int worldTime, unsigned int worldTurn, unsigned int random, long cs1, long cs2, long cs3,
                       long cs4, long cs5)
        : CommPacket(0x4d), m_worldTime(worldTime), m_worldTurn(worldTurn), m_random(random), m_cs1(cs1), m_cs2(cs2),
          m_cs3(cs3), m_cs4(cs4), m_cs5(cs5)
    {
    }

    void setWorldTime(const unsigned int &value) { m_worldTime = value; }
    unsigned int &getWorldTime() { return m_worldTime; }
    const unsigned int &getWorldTime() const { return m_worldTime; }
    void setWorldTurn(const unsigned int &value) { m_worldTurn = value; }
    unsigned int &getWorldTurn() { return m_worldTurn; }
    const unsigned int &getWorldTurn() const { return m_worldTurn; }
    void setRandom(const unsigned int &value) { m_random = value; }
    unsigned int &getRandom() { return m_random; }
    const unsigned int &getRandom() const { return m_random; }
    void setCs1(const long &value) { m_cs1 = value; }
    long &getCs1() { return m_cs1; }
    const long &getCs1() const { return m_cs1; }
    void setCs2(const long &value) { m_cs2 = value; }
    long &getCs2() { return m_cs2; }
    const long &getCs2() const { return m_cs2; }
    void setCs3(const long &value) { m_cs3 = value; }
    long &getCs3() { return m_cs3; }
    const long &getCs3() const { return m_cs3; }
    void setCs4(const long &value) { m_cs4 = value; }
    long &getCs4() { return m_cs4; }
    const long &getCs4() const { return m_cs4; }
    void setCs5(const long &value) { m_cs5 = value; }
    long &getCs5() { return m_cs5; }
    const long &getCs5() const { return m_cs5; }

    unsigned int m_worldTime; // +0x8, "WorldTime"
    unsigned int m_worldTurn; // +0xc, "WorldTurn"
    unsigned int m_random;    // +0x10, "Random"
    long m_cs1;               // +0x14, "Cs1"
    long m_cs2;               // +0x18, "Cs2"
    long m_cs3;               // +0x1c, "Cs3"
    long m_cs4;               // +0x20, "Cs4"
    long m_cs5;               // +0x24, "Cs5"
};

class CommPacketDropPlayer : public CommPacket {
public:
    // Inline; the members are left as they are, but the player's index, invalid (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketDropPlayer() {}
    // A player dropped at a turn, packet 0x4b. Inline: the comm handler's
    // 0x588350 expands it.
    CommPacketDropPlayer(CommPlayerIndexIncludingGaia player, unsigned int turn)
        : CommPacket(0x4b), m_playerIndexIncludingGaia(player), m_turn(turn)
    {
    }

    void setPlayerIndexIncludingGaia(const CommPlayerIndexIncludingGaia &value) { m_playerIndexIncludingGaia = value; }
    CommPlayerIndexIncludingGaia &getPlayerIndexIncludingGaia() { return m_playerIndexIncludingGaia; }
    const CommPlayerIndexIncludingGaia &getPlayerIndexIncludingGaia() const { return m_playerIndexIncludingGaia; }
    void setTurn(const unsigned int &value) { m_turn = value; }
    unsigned int &getTurn() { return m_turn; }
    const unsigned int &getTurn() const { return m_turn; }

    CommPlayerIndexIncludingGaia m_playerIndexIncludingGaia; // +0x8, "PlayerIndexIncludingGaia"
    unsigned int m_turn;                                     // +0xc, "Turn"
};

class CommPacketNotifySaving : public CommPacket {
public:
    enum Type : unsigned char {
        Begin = 0,
        End = 1,
    };

    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketNotifySaving() {}
    // Packet 0x73 of a type. Inline: the comm handler's 0x5884c0 and
    // 0x5884f0 expand it.
    CommPacketNotifySaving(Type type) : CommPacket(0x73), m_type(type) {}

    void setType(const Type &value) { m_type = value; }
    Type &getType() { return m_type; }
    const Type &getType() const { return m_type; }

    Type m_type; // +0x8, "Type"
};

class CommPacketPing : public CommPacket {
public:
    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketPing() {}
    // A ping sent at a time, packet 0x31. Inline: the comm handler's
    // 0x5886d0 expands it.
    CommPacketPing(unsigned int initiatedTime) : CommPacket(0x31), m_initiatedTime(initiatedTime) {}

    void setInitiatedTime(const unsigned int &value) { m_initiatedTime = value; }
    unsigned int &getInitiatedTime() { return m_initiatedTime; }
    const unsigned int &getInitiatedTime() const { return m_initiatedTime; }

    unsigned int m_initiatedTime; // +0x8, "InitiatedTime"
};

class CommPacketPlayerCommand : public CommPacket {
public:
    // The compiler's default constructor: the comm handler's addCommand
    // (0x57e300) value-initializes one (zeroed first) and sets its members.

    void setExecuteOnTurn(const unsigned int &value) { m_executeOnTurn = value; }
    unsigned int &getExecuteOnTurn() { return m_executeOnTurn; }
    const unsigned int &getExecuteOnTurn() const { return m_executeOnTurn; }
    void setExecWorldTime(const unsigned int &value) { m_execWorldTime = value; }
    unsigned int &getExecWorldTime() { return m_execWorldTime; }
    const unsigned int &getExecWorldTime() const { return m_execWorldTime; }
    void setCommandData(const std::vector<char> &value) { m_commandData = value; }
    std::vector<char> &getCommandData() { return m_commandData; }
    const std::vector<char> &getCommandData() const { return m_commandData; }

    unsigned int m_executeOnTurn;    // +0x8, "ExecuteOnTurn"
    unsigned int m_execWorldTime;    // +0xc, "ExecWorldTime"
    std::vector<char> m_commandData; // +0x10, "CommandData"
};

class CommPacketPong : public CommPacket {
public:
    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketPong() {}
    // The answer to a ping, packet 0x32, carrying its time. Inline: the comm
    // handler's onPacketPing expands it.
    CommPacketPong(unsigned int initiatedTime) : CommPacket(0x32), m_initiatedTime(initiatedTime) {}

    void setInitiatedTime(const unsigned int &value) { m_initiatedTime = value; }
    unsigned int &getInitiatedTime() { return m_initiatedTime; }
    const unsigned int &getInitiatedTime() const { return m_initiatedTime; }

    unsigned int m_initiatedTime; // +0x8, "InitiatedTime"
};

class CommPacketPreGameHostState : public CommPacket {
public:
    // The compiler's: a value-initialised one is zeroed, then its state
    // made (the reflection's create and CommPacketHandler<T>'s slots).
    CommPacketPreGameHostState() = default;
    // A packet of a state, packet 0x5a. Inline: the comm handler's sending
    // of its state expands it (the state's copy is the compiler's, 0x5a10c0).
    CommPacketPreGameHostState(const CommPreGameHostState &state) : CommPacket(0x5a), m_preGameHostState(state) {}

    void setPreGameHostState(const CommPreGameHostState &value) { m_preGameHostState = value; }
    CommPreGameHostState &getPreGameHostState() { return m_preGameHostState; }
    const CommPreGameHostState &getPreGameHostState() const { return m_preGameHostState; }

    CommPreGameHostState m_preGameHostState; // +0x8, "PreGameHostState"
};

class CommPacketPreGameKickLocalPlayer : public CommPacket {
public:
    // Inline: by default nothing is set (the reflection's create,
    // 0x58ed50, and CommPacketHandler<T>'s slots); with a reason, the
    // command (0x6b), the packet's number and the reason (the comm handler's
    // kickPlayer, 0x583f50, expands it).
    CommPacketPreGameKickLocalPlayer() {}
    CommPacketPreGameKickLocalPlayer(CommPlayerDroppedReason reason) : CommPacket(0x6b), m_reason(reason) {}

    void setReason(const CommPlayerDroppedReason &value) { m_reason = value; }
    CommPlayerDroppedReason &getReason() { return m_reason; }
    const CommPlayerDroppedReason &getReason() const { return m_reason; }

    CommPlayerDroppedReason m_reason; // +0x8, "Reason"
};

struct CommPacketPreGameNotify : public CommPacket {
public:
    enum Type : unsigned char {
        STARTNOTIFY = 0,
    };

    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketPreGameNotify() {}
    // A notice of a type and its number (the setup screen's 0x65ee90).
    CommPacketPreGameNotify(Type type, unsigned int data) : CommPacket(0x35), m_type(type), m_data(data) {}

    void setType(const Type &value) { m_type = value; }
    Type &getType() { return m_type; }
    const Type &getType() const { return m_type; }
    void setData(const unsigned int &value) { m_data = value; }
    unsigned int &getData() { return m_data; }
    const unsigned int &getData() const { return m_data; }

    Type m_type;         // +0x8, "Type"
    unsigned int m_data; // +0xc, "Data"
};

class CommPacketResign : public CommPacket {
public:
    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketResign() {}
    // This player resigns at a turn, packet 0x51. Inline: the comm
    // handler's 0x588420 expands it.
    explicit CommPacketResign(unsigned int executeOnTurn) : CommPacket(0x51), m_executeOnTurn(executeOnTurn) {}

    void setExecuteOnTurn(const unsigned int &value) { m_executeOnTurn = value; }
    unsigned int &getExecuteOnTurn() { return m_executeOnTurn; }
    const unsigned int &getExecuteOnTurn() const { return m_executeOnTurn; }

    unsigned int m_executeOnTurn; // +0x8, "ExecuteOnTurn"
};

class CommPacketSpeedChange : public CommPacket {
public:
    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketSpeedChange() {}
    // A packet of the pace of the turns from a turn on, packet 0x53. Inline:
    // the comm handler's 0x57df70 expands it.
    CommPacketSpeedChange(unsigned short bufferFrames, unsigned short frameSizeMsec, unsigned int turn)
        : CommPacket(0x53), m_bufferFrames(bufferFrames), m_frameSizeMsec(frameSizeMsec), m_turn(turn)
    {
    }

    void setBufferFrames(const unsigned short &value) { m_bufferFrames = value; }
    unsigned short &getBufferFrames() { return m_bufferFrames; }
    const unsigned short &getBufferFrames() const { return m_bufferFrames; }
    void setFrameSizeMsec(const unsigned short &value) { m_frameSizeMsec = value; }
    unsigned short &getFrameSizeMsec() { return m_frameSizeMsec; }
    const unsigned short &getFrameSizeMsec() const { return m_frameSizeMsec; }
    void setTurn(const unsigned int &value) { m_turn = value; }
    unsigned int &getTurn() { return m_turn; }
    const unsigned int &getTurn() const { return m_turn; }

    unsigned short m_bufferFrames;  // +0x8, "BufferFrames"
    unsigned short m_frameSizeMsec; // +0xa, "FrameSizeMsec"
    unsigned int m_turn;            // +0xc, "Turn"
};

class CommPacketSyncCmdCount : public CommPacket {
public:
    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketSyncCmdCount() {}
    // Packet 0x4e. Inline: the comm handler's 0x588540 expands it.
    CommPacketSyncCmdCount(unsigned int executeOnTurn, unsigned int syncTurnCmds, unsigned int miscSyncCmdsBits)
        : CommPacket(0x4e), m_executeOnTurn(executeOnTurn), m_syncTurnCmds(syncTurnCmds),
          m_miscSyncCmdsBits(miscSyncCmdsBits)
    {
    }

    void setExecuteOnTurn(const unsigned int &value) { m_executeOnTurn = value; }
    unsigned int &getExecuteOnTurn() { return m_executeOnTurn; }
    const unsigned int &getExecuteOnTurn() const { return m_executeOnTurn; }
    void setSyncTurnCmds(const unsigned int &value) { m_syncTurnCmds = value; }
    unsigned int &getSyncTurnCmds() { return m_syncTurnCmds; }
    const unsigned int &getSyncTurnCmds() const { return m_syncTurnCmds; }
    void setMiscSyncCmdsBits(const unsigned int &value) { m_miscSyncCmdsBits = value; }
    unsigned int &getMiscSyncCmdsBits() { return m_miscSyncCmdsBits; }
    const unsigned int &getMiscSyncCmdsBits() const { return m_miscSyncCmdsBits; }

    unsigned int m_executeOnTurn;    // +0x8, "ExecuteOnTurn"
    unsigned int m_syncTurnCmds;     // +0xc, "SyncTurnCmds"
    unsigned int m_miscSyncCmdsBits; // +0x10, "MiscSyncCmdsBits"
};

class CommPacketSyncTurn : public CommPacket {
public:
    // Inline; the members are left as they are (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketSyncTurn() {}
    // Packet 0x44. Inline: the comm handler's 0x5885f0 expands it.
    CommPacketSyncTurn(unsigned int executeOnTurn, unsigned char highLatencyCentiseconds, unsigned char frameRateMsec)
        : CommPacket(0x44), m_executeOnTurn(executeOnTurn), m_highLatencyCentiseconds(highLatencyCentiseconds),
          m_frameRateMsec(frameRateMsec)
    {
    }

    void setExecuteOnTurn(const unsigned int &value) { m_executeOnTurn = value; }
    unsigned int &getExecuteOnTurn() { return m_executeOnTurn; }
    const unsigned int &getExecuteOnTurn() const { return m_executeOnTurn; }
    void setHighLatencyCentiseconds(const unsigned char &value) { m_highLatencyCentiseconds = value; }
    unsigned char &getHighLatencyCentiseconds() { return m_highLatencyCentiseconds; }
    const unsigned char &getHighLatencyCentiseconds() const { return m_highLatencyCentiseconds; }
    void setFrameRateMsec(const unsigned char &value) { m_frameRateMsec = value; }
    unsigned char &getFrameRateMsec() { return m_frameRateMsec; }
    const unsigned char &getFrameRateMsec() const { return m_frameRateMsec; }

    unsigned int m_executeOnTurn;            // +0x8, "ExecuteOnTurn"
    unsigned char m_highLatencyCentiseconds; // +0xc, "HighLatencyCentiseconds"
    unsigned char m_frameRateMsec;           // +0xd, "FrameRateMsec"
};

class CommPacketVote : public CommPacket {
public:
    enum Type : unsigned char {
        SaveAndExit = 0,
        Dropping = 1,
    };
    enum Status : unsigned char {
        WAIT_VOTE = 0,
        CONTINUE_VOTE = 1,
        SAVE_AND_EXIT_VOTE = 2,
        PROBLEM = 3,
        DROPPED = 4,
    };

    // Inline; the members are left as they are, but the player's index, invalid (the reflection's
    // create and CommPacketHandler<T>'s slots expand it).
    CommPacketVote() {}
    // Packet 0x56. Inline: the vote controller's 0x599540 expands it.
    CommPacketVote(Status status, Type type, CommPlayerIndexIncludingGaia player)
        : CommPacket(0x56), m_status(status), m_type(type), m_commPlayerIndex(player)
    {
    }

    void setStatus(const Status &value) { m_status = value; }
    Status &getStatus() { return m_status; }
    const Status &getStatus() const { return m_status; }
    void setType(const Type &value) { m_type = value; }
    Type &getType() { return m_type; }
    const Type &getType() const { return m_type; }
    void setCommPlayerIndex(const CommPlayerIndexIncludingGaia &value) { m_commPlayerIndex = value; }
    CommPlayerIndexIncludingGaia &getCommPlayerIndex() { return m_commPlayerIndex; }
    const CommPlayerIndexIncludingGaia &getCommPlayerIndex() const { return m_commPlayerIndex; }

    Status m_status;                                // +0x8, "Status"
    Type m_type;                                    // +0x9, "Type"
    CommPlayerIndexIncludingGaia m_commPlayerIndex; // +0xc, "CommPlayerIndex"
};

// Register the packets with the reflection, each with its enumerations
// (game/comm/commpackets.cpp; game/comm/commhandler/commhandler.cpp calls
// them).
void registerCommPacketChat();
void registerCommPacketChatGroup();
void registerCommPacketChecksum();
void registerCommPacketDropPlayer();
void registerCommPacketNotifySaving();
void registerCommPacketPing();
void registerCommPacketPlayerCommand();
void registerCommPacketPong();
void registerCommPacketPreGameHostState();
void registerCommPacketPreGameKickLocalPlayer();
void registerCommPacketPreGameNotify();
void registerCommPacketResign();
void registerCommPacketSpeedChange();
void registerCommPacketSyncCmdCount();
void registerCommPacketSyncTurn();
void registerCommPacketVote();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommPacketChat, m_commPlayerFrom) == 0x8, "");
static_assert(offsetof(CommPacketChat, m_destinationMap) == 0xc, "");
static_assert(offsetof(CommPacketChat, m_pregameOnly) == 0x15, "");
static_assert(offsetof(CommPacketChat, m_message) == 0x18, "");
static_assert(sizeof(CommPacketChat) == 0x24, "");
static_assert(offsetof(CommPacketChatGroup, m_commPlayerFrom) == 0x8, "");
static_assert(offsetof(CommPacketChatGroup, m_chatGroupMask) == 0xc, "");
static_assert(offsetof(CommPacketChatGroup, m_chatGroupMaskMuted) == 0xe, "");
static_assert(sizeof(CommPacketChatGroup) == 0x10, "");
static_assert(offsetof(CommPacketChecksum, m_worldTime) == 0x8, "");
static_assert(offsetof(CommPacketChecksum, m_worldTurn) == 0xc, "");
static_assert(offsetof(CommPacketChecksum, m_random) == 0x10, "");
static_assert(offsetof(CommPacketChecksum, m_cs1) == 0x14, "");
static_assert(offsetof(CommPacketChecksum, m_cs2) == 0x18, "");
static_assert(offsetof(CommPacketChecksum, m_cs3) == 0x1c, "");
static_assert(offsetof(CommPacketChecksum, m_cs4) == 0x20, "");
static_assert(offsetof(CommPacketChecksum, m_cs5) == 0x24, "");
static_assert(sizeof(CommPacketChecksum) == 0x28, "");
static_assert(offsetof(CommPacketDropPlayer, m_playerIndexIncludingGaia) == 0x8, "");
static_assert(offsetof(CommPacketDropPlayer, m_turn) == 0xc, "");
static_assert(sizeof(CommPacketDropPlayer) == 0x10, "");
static_assert(offsetof(CommPacketNotifySaving, m_type) == 0x8, "");
static_assert(sizeof(CommPacketNotifySaving) == 0xc, "");
static_assert(offsetof(CommPacketPing, m_initiatedTime) == 0x8, "");
static_assert(sizeof(CommPacketPing) == 0xc, "");
static_assert(offsetof(CommPacketPlayerCommand, m_executeOnTurn) == 0x8, "");
static_assert(offsetof(CommPacketPlayerCommand, m_execWorldTime) == 0xc, "");
static_assert(offsetof(CommPacketPlayerCommand, m_commandData) == 0x10, "");
static_assert(sizeof(CommPacketPlayerCommand) == 0x1c, "");
static_assert(offsetof(CommPacketPong, m_initiatedTime) == 0x8, "");
static_assert(sizeof(CommPacketPong) == 0xc, "");
static_assert(offsetof(CommPacketPreGameHostState, m_preGameHostState) == 0x8, "");
static_assert(sizeof(CommPacketPreGameHostState) == 0x270, "");
static_assert(offsetof(CommPacketPreGameKickLocalPlayer, m_reason) == 0x8, "");
static_assert(sizeof(CommPacketPreGameKickLocalPlayer) == 0xc, "");
static_assert(offsetof(CommPacketPreGameNotify, m_type) == 0x8, "");
static_assert(offsetof(CommPacketPreGameNotify, m_data) == 0xc, "");
static_assert(sizeof(CommPacketPreGameNotify) == 0x10, "");
static_assert(offsetof(CommPacketResign, m_executeOnTurn) == 0x8, "");
static_assert(sizeof(CommPacketResign) == 0xc, "");
static_assert(offsetof(CommPacketSpeedChange, m_bufferFrames) == 0x8, "");
static_assert(offsetof(CommPacketSpeedChange, m_frameSizeMsec) == 0xa, "");
static_assert(offsetof(CommPacketSpeedChange, m_turn) == 0xc, "");
static_assert(sizeof(CommPacketSpeedChange) == 0x10, "");
static_assert(offsetof(CommPacketSyncCmdCount, m_executeOnTurn) == 0x8, "");
static_assert(offsetof(CommPacketSyncCmdCount, m_syncTurnCmds) == 0xc, "");
static_assert(offsetof(CommPacketSyncCmdCount, m_miscSyncCmdsBits) == 0x10, "");
static_assert(sizeof(CommPacketSyncCmdCount) == 0x14, "");
static_assert(offsetof(CommPacketSyncTurn, m_executeOnTurn) == 0x8, "");
static_assert(offsetof(CommPacketSyncTurn, m_highLatencyCentiseconds) == 0xc, "");
static_assert(offsetof(CommPacketSyncTurn, m_frameRateMsec) == 0xd, "");
static_assert(sizeof(CommPacketSyncTurn) == 0x10, "");
static_assert(offsetof(CommPacketVote, m_status) == 0x8, "");
static_assert(offsetof(CommPacketVote, m_type) == 0x9, "");
static_assert(offsetof(CommPacketVote, m_commPlayerIndex) == 0xc, "");
static_assert(sizeof(CommPacketVote) == 0x10, "");
#endif

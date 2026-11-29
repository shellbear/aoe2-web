// commfiletransfer.h: the sending and receiving of files between the players
// of a multiplayer game (a saved game, a scenario, a random map): the files
// on their way in and out, the four messages of the transfer and the
// handlers of their packets, which the comm handler's file transfer puts in
// the provider's dictionary (commfiletransfer.cpp).
//
// How a file goes: the computer that lacks it makes a CommReceiveFile with a
// new GUID and sends a RequestFile; the other side makes a CommSendFile of
// that GUID, asks its callback, and announces the file (its size). The
// receiver answers the announcement with an Ack (FILEACK_READY_TO_START, or
// FILEACK_NOT_READY / FILEACK_ALREADY_RECEIVING), the sender sends packets of
// the file, the receiver writes them to a temporary file and acknowledges
// its position every 8 KiB; at the end it moves the temporary file into
// place, checks its CRC and answers FILEACK_DONE (or
// FILEACK_FILE_WRITE_ERROR).
//
// Original path: not known; game/comm/commfiletransfer.h is provisional. The
// class names are from RTTI but for the file transfer itself (CommHandler
// owns it at +0xcc through a std::unique_ptr), whose name is ours; the
// messages' member names are the ones their exchanges pass ("& mGuid",
// "& mFile", "& mSize", "& mFilePosition", "& mData", "& mType",
// "& mPosition"), the acknowledgements' names are the executable's
// ("FILEACK_POS" and on); the other member names are ours.

#pragma once

#include <stddef.h>

#include <string.h>

#include <typeinfo>
#include <vector>

#include "engine/core/guid.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/result.h"
#include "engine/serialize/serializestream.h"
#include "game/comm/commpackethandler.h"

class CommFileTransfer;
class CommP2PChannel;
class CommReceiveFile;
class CommSendFile;
class TFile;

// What the comm handler is told of by the file transfer (CommFileTransferCallback,
// by RTTI; CommHandler's base at +0x0). Declared without a virtual table of
// its own (`novtable`): CommHandler's constructor stores no table at +0x0 for
// it, and the executable has none.
class __declspec(novtable) CommFileTransferCallback {
public:
    // Slot 0: a file is announced to this computer: whether it takes it (a
    // file it did not ask for is answered FILEACK_NOT_READY). It answers
    // false (0x453b60, folded with the other functions that do).
    virtual bool vfunc_0(const ref_ptr<CommReceiveFile> &file) { return false; }
    // Slot 1: a file is asked of this computer: whether it sends it.
    // CommHandler's (0x584140) hands the file to its callbacks at +0xc,
    // CallbackList<bool, const ref_ptr<CommSendFile> &> (by RTTI, the
    // lambda's std::function).
    virtual bool vfunc_1(const ref_ptr<CommSendFile> &file) = 0;
};


// The kinds of acknowledgement (the executable's names, 0x5713d0): digits,
// as they travel in a byte.
enum FileAckType : char {
    FILEACK_POS = '0',                  // the bytes received so far (mPosition)
    FILEACK_ALREADY_RECEIVING = '1',
    FILEACK_FILE_WRITE_ERROR = '2',
    FILEACK_DONE = '3',
    FILEACK_READY_TO_START = '4',
    FILEACK_NOT_READY = '5',
};

// The name of a kind of acknowledgement; "" for another (0x5713d0).
const char *getFileAckTypeName(FileAckType type);

// An acknowledgement travels in its byte, read into its place and written
// from it (0x56d520).
template <>
struct StreamExchange<FileAckType> {
    static Result Do(SerializeStream *pS, FileAckType *value);
};

// A packet's bytes, by the vector's reader and writer (0x56d380).
template <>
struct StreamExchange<std::vector<char> > {
    static Result Do(SerializeStream *pS, std::vector<char> *value);
};

// The messages of the transfer (FileTransferMsg and the four kinds, by
// RTTI). The base has no table of its own (`novtable`: the messages'
// constructors store only theirs). Each kind is made to be sent, or read
// from a packet by its constructor from a stream, which reads it through
// slot 3 and puts the result in `result`.
class __declspec(novtable) FileTransferMsg {
public:
    // Slot 0: what the message does arriving from a player.
    virtual void handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel) = 0;
    // Slot 1: the message as text.
    virtual String describe() const = 0;
    // Slot 2: the same (0x570270, the four kinds share it).
    virtual String toString() const;
    // Slot 3: the members exchanged through a stream, in their order.
    virtual Result exchange(SerializeStream *pS) = 0;
    // Slot 4, the deleting destructors (0x56d0d0 to 0x56d1d0), are the
    // compiler's.
    virtual ~FileTransferMsg() {}
};

// A file announced to a player who asked for it: its GUID, the file and its
// size (FileTransferMsgAnnounce, 0x2c bytes).
class FileTransferMsgAnnounce : public FileTransferMsg {
public:
    FileTransferMsgAnnounce(const Guid &guid, const UniqueFile &file, unsigned int size);   // 0x56c5c0
    FileTransferMsgAnnounce(SerializeStream *pS, Result &result);                           // 0x56c670

    void handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel) override;  // 0x56fe50
    String describe() const override;                                                             // 0x5710b0
    Result exchange(SerializeStream *pS) override;                                          // 0x572a00

    Guid mGuid;             // +0x4
    UniqueFile mFile;       // +0x14
    unsigned int mSize;     // +0x28
};

// A piece of a file: its GUID, where it lies in the file and its bytes
// (FileTransferMsgFilePacket, 0x24 bytes).
class FileTransferMsgFilePacket : public FileTransferMsg {
public:
    FileTransferMsgFilePacket(const Guid &guid, unsigned int size, unsigned int position);  // 0x56c780
    FileTransferMsgFilePacket(SerializeStream *pS, Result &result);                         // 0x56c810

    void handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel) override;  // 0x56ffc0
    String describe() const override;                                                             // 0x571180
    Result exchange(SerializeStream *pS) override;                                          // 0x572c40

    Guid mGuid;                     // +0x4
    unsigned int mFilePosition;     // +0x14
    std::vector<char> mData;        // +0x18
};

// An acknowledgement of a file's GUID: its kind and, for FILEACK_POS, the
// bytes received (FileTransferMsgAck, 0x1c bytes).
class FileTransferMsgAck : public FileTransferMsg {
public:
    FileTransferMsgAck(FileAckType type, const Guid &guid, unsigned int position);          // 0x56c590
    FileTransferMsgAck(SerializeStream *pS, Result &result);                                // 0x56c4c0

    void handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel) override;  // 0x56fe20
    String describe() const override;                                                             // 0x570fb0
    Result exchange(SerializeStream *pS) override;                                          // 0x5727c0

    Guid mGuid;                 // +0x4
    FileAckType mType;          // +0x14
    unsigned int mPosition;     // +0x18
};

// A file asked of a player, by the GUID the asker gave its transfer
// (FileTransferMsgRequestFile, 0x28 bytes).
class FileTransferMsgRequestFile : public FileTransferMsg {
public:
    FileTransferMsgRequestFile(const UniqueFile &file, const Guid &guid);                   // 0x56c900
    FileTransferMsgRequestFile(SerializeStream *pS, Result &result);                        // 0x56c9a0

    void handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel) override;  // 0x56fff0
    String describe() const override;                                                             // 0x571270
    Result exchange(SerializeStream *pS) override;                                          // 0x572e80

    UniqueFile mFile;       // +0x4
    Guid mGuid;             // +0x18
};

// A packet that came ahead of its turn, kept until the bytes in front of it
// are written (class name not known; 0x20 bytes, the tree of a file on its
// way in owns it).
struct CommReceiveFilePacket {
    unsigned int m_position;    // +0x0, where its bytes lie in the file
    std::vector<char> m_data;   // +0x4
    IntrusiveTreeLink m_link;   // +0x10
};

// By their position (compareValues, called, on a copy of it).
struct CommReceiveFilePacketOrder {
    int operator()(const CommReceiveFilePacket &packet, const CommReceiveFilePacket &other) const
    {
        unsigned int position = packet.m_position;
        return compareValues(position, other.m_position);
    }
    int operator()(const CommReceiveFilePacket &packet, const unsigned int &position) const
    {
        unsigned int own = packet.m_position;
        return compareValues(own, position);
    }
};

// A file on its way in (CommReceiveFile, by RTTI; 0xa4 bytes, a RefCounted).
// It is written to a temporary file, which is moved into place when all of
// it has come.
class CommReceiveFile : public RefCounted {
public:
    // A file this computer asks for (0x56c050): a new GUID, then the
    // request sent.
    CommReceiveFile(CommFileTransfer *owner, ref_ptr<CommP2PChannel> channel, const UniqueFile &file);
    // A file announced without being asked for (0x56c230): the
    // announcement's GUID and file.
    CommReceiveFile(CommFileTransfer *owner, ref_ptr<CommP2PChannel> channel, const FileTransferMsgAnnounce &announce);
    // Takes it out of the transfer's tree (0x56cbe0, 0x56d070 the deleting
    // one).
    ~CommReceiveFile();

    // The transfer failed with a result (0x56fd30): state 4, the temporary
    // file deleted, FILEACK_FILE_WRITE_ERROR sent.
    void fail(const Result &failure);
    // Bytes of the file at a position written to the temporary file
    // (0x56fa00); all of them received, the file moved into place and its
    // CRC checked.
    void write(unsigned int position, const char *data, unsigned int size);
    // How far it got, 0 to 100: all of it once received (state 3) or when
    // its size is 0, the share received while it comes in (state 2), none
    // otherwise (0x571360).
    int getProgress();
    // Whether it is still on its way: state 0, 1 or 2 (0x571430).
    bool isActive();
    // A packet of the file arrived (0x572140): written when it is the next,
    // kept for later when it lies ahead (and is not kept yet), dropped when
    // it lies behind.
    void onPacket(const FileTransferMsgFilePacket &packet);
    // The bytes received acknowledged when 8 KiB more came since the last
    // acknowledgement (0x572770).
    void acknowledgePosition();
    // The announcement came (0x573060): the temporary file made, state 2,
    // FILEACK_READY_TO_START sent; a failure to make it fails the transfer.
    void start(unsigned int size);
    // 0x573480: its work of a frame (the transfer's 0x573420): while it
    // has its temporary file, failed when nothing came for two minutes, else
    // its position acknowledged.
    void update();
    // The packets kept for later that are now behind are dropped, the one
    // that is next written (0x5735b0).
    void writePending();
    // By value (the tree's order compares copies).
    Guid getGuid() const { return m_guid; }

    CommFileTransfer *m_owner;          // +0x8
    unsigned int m_received;            // +0xc, the bytes received
    unsigned int m_acknowledged;        // +0x10, the bytes acknowledged
    int m_state;                        // +0x14, 0 asked, 1 announced, 2 coming, 3 received, 4 failed
    ref_ptr<TFile> m_file;              // +0x18, the temporary file while it comes in
    FilePath m_temporaryPath;           // +0x1c
    UniqueFile m_target;                // +0x2c, the file it becomes
    unsigned int m_size;                // +0x40, the file's size
    TimeSystem::TimeMs m_lastHeard;     // +0x44, when it last heard
    ref_ptr<CommP2PChannel> m_channel;  // +0x48, the player it comes from
    Guid m_guid;                        // +0x4c
    Result m_result;                    // +0x5c, the failure, if it failed
    IntrusiveTree<CommReceiveFilePacket, &CommReceiveFilePacket::m_link, CommReceiveFilePacketOrder, true>
        m_pending;                      // +0x74, the packets that came ahead of their turn
    IntrusiveTreeLink m_link;           // +0x94, in CommFileTransfer::m_receiving
};

// A file on its way out (CommSendFile, by RTTI; 0x60 bytes, a RefCounted).
class CommSendFile : public RefCounted {
public:
    // 0x56c3b0: put in the transfer's tree.
    CommSendFile(CommFileTransfer *owner, const UniqueFile &file, ref_ptr<CommP2PChannel> channel, const Guid &guid);
    // Takes it out of the transfer's tree (0x56ccf0, 0x56d0a0 the deleting
    // one).
    ~CommSendFile();

    // 0x56fcf0: whether the other side has been silent too long: 0 while
    // less than 5 seconds passed since m_lastSent; else m_lastSent is now and one
    // more try counted, 1 to try again, 2 (and state 5, given up) past
    // three tries.
    int checkTimeout();
    // Whether it is still on its way: its state is none of 0, 4 and 5
    // (0x571470).
    bool isActive();
    // An acknowledgement arrived (0x571520).
    void onAck(const FileTransferMsgAck &ack);
    // The file announced (0x572280): state 1, nothing sent yet.
    void announce();
    // The next packet of the file sent (0x572330).
    void sendPacket();
    // The callback took it (0x5731f0): the file opened and its size taken,
    // then announced; a failure to open it is answered
    // FILEACK_FILE_WRITE_ERROR.
    void open();
    // 0x573520: its work of a frame (the transfer's 0x573420): failed
    // (state 4) when the player is no longer expected; else by its state
    // (1, 2, 3) and checkTimeout: announced again, rewound to what was
    // acknowledged, and the next packet sent while less than 16 KiB is
    // outstanding.
    void update();
    // By value (the tree's order compares copies).
    Guid getGuid() const { return m_guid; }

    ref_ptr<TFile> m_file;              // +0x8, the file while it is sent
    UniqueFile m_source;                // +0xc
    unsigned int m_size;                // +0x20, the file's size
    TimeSystem::TimeMs m_lastSent;      // +0x24, when it last sent or tried again
    unsigned int m_sent;                // +0x28, the bytes sent
    unsigned int m_acknowledged;        // +0x2c, the bytes acknowledged
    int m_state;                        // +0x30, 1 announced, 2 sending, 3 sent, 4 failed, 5 given up
    Guid m_guid;                        // +0x34
    ref_ptr<CommP2PChannel> m_channel;  // +0x44, the player it goes to
    unsigned int m_tries;               // +0x48, the tries since it last heard
    CommFileTransfer *m_owner;          // +0x4c
    IntrusiveTreeLink m_link;           // +0x50, in CommFileTransfer::m_sending
};

// Two GUIDs in the order of their bytes.
inline int compareGuids(const Guid &guid, const Guid &other)
{
    return memcmp(&guid, &other, sizeof(Guid));
}

// The orders of the two trees of files: by their GUIDs, copies compared in
// the order of their bytes (the compiler expands memcmp inline; Find
// 0x56d890 and 0x56da30, InsertHelp 0x56e4a0 and 0x56e5e0).
// The comparison of two files is __forceinline: the trees' InsertHelp
// (0x56e4a0, 0x56e5e0) expand it at both its calls, where this compiler
// expands only the first otherwise.
struct CommReceiveFileOrder {
    __forceinline int operator()(const CommReceiveFile &file, const CommReceiveFile &other) const { return compareGuids(file.getGuid(), other.getGuid()); }
    int operator()(const CommReceiveFile &file, const Guid &key) const { return compareGuids(file.getGuid(), key); }
};
struct CommSendFileOrder {
    __forceinline int operator()(const CommSendFile &file, const CommSendFile &other) const { return compareGuids(file.getGuid(), other.getGuid()); }
    int operator()(const CommSendFile &file, const Guid &key) const { return compareGuids(file.getGuid(), key); }
};

// The handler of a packet of the transfer (CommFileTransferPacketHandlerBase,
// by RTTI; 0x44 bytes): named after the type of its message, and kept in the
// transfer's own tree as well as in the provider's dictionary.
class CommFileTransferPacketHandlerBase : public CommPacketHandlerBase {
public:
    CommFileTransferPacketHandlerBase(CommFileTransfer *owner, unsigned char id, const std::type_info &type);
    // An empty body: the deleting destructors (0x56cf90; 0x56cf10 for every
    // CommFileTransferPacketHandler<T>) store the class's table first.
    virtual ~CommFileTransferPacketHandlerBase() {}

    // Slot 4, 0x571e70: the packet's number read, then slot 5 with the
    // player it came from.
    Result handleMessage(const CommReceivedMessage &message) override;
    // Slot 5: the message read from the rest of the packet and handled.
    virtual Result readAndHandleMessage(const ref_ptr<CommP2PChannel> &channel, SerializeStream *pS) = 0;

    const std::type_info *m_type;   // +0x2c, the type of its message
    CommFileTransfer *m_owner;      // +0x30
    IntrusiveTreeLink m_transferLink;   // +0x34, in CommFileTransfer::m_handlers
};

// The handler of the packets that carry a message of type T
// (CommFileTransferPacketHandler<T>, by RTTI; 0x44 bytes). The constructor
// is inline (0x56bd80 expands it).
template <class T>
class CommFileTransferPacketHandler : public CommFileTransferPacketHandlerBase {
public:
    CommFileTransferPacketHandler(CommFileTransfer *owner, unsigned char id)
        : CommFileTransferPacketHandlerBase(owner, id, typeid(T))
    {
    }

    // Slots 2 and 3: a packet's message as text, indented once (slot 3
    // calls slot 2); a packet that does not read is a fatal error.
    String describePacket(const char *data, unsigned int size) override;
    String dumpPacket(const char *data, unsigned int size) override;
    Result readAndHandleMessage(const ref_ptr<CommP2PChannel> &channel, SerializeStream *pS) override;
};

// The order of the transfer's tree of handlers: by the type of their message
// (std::type_info's == and before, inline).
struct CommFileTransferPacketHandlerOrder {
    int operator()(const CommFileTransferPacketHandlerBase &handler,
                   const CommFileTransferPacketHandlerBase &other) const
    {
        const std::type_info &type = *handler.m_type;
        const std::type_info &otherType = *other.m_type;
        if (type == otherType)
            return 0;
        return type.before(otherType) ? -1 : 1;
    }
    int operator()(const CommFileTransferPacketHandlerBase &handler, const std::type_info &otherType) const
    {
        const std::type_info &type = *handler.m_type;
        if (type == otherType)
            return 0;
        return type.before(otherType) ? -1 : 1;
    }
};

// The file transfer of the comm handler (class name not known; 0x64 bytes,
// a class /sdl zeroes before its constructor). Its destructor is the
// compiler's: CommHandler's destructor and its std::unique_ptr expand it, the
// three trees' destructors being called (0x56cac0, 0x56cb10, 0x56cb00).
class CommFileTransfer {
public:
    // Puts the four handlers of the transfer in the provider's dictionary.
    CommFileTransfer(CommPacketHandlers *handlers, CommFileTransferCallback *callback);   // 0x56bd80

    // Puts a handler in the dictionary and in the transfer's own tree (0x572250).
    void registerHandler(CommPacketHandlers *handlers, CommFileTransferPacketHandlerBase *handler);
    // Whether a file is on its way out or in (0x5714b0).
    bool isBusy();
    // A message sent to a player (0x5724c0): its handler's number, then the
    // message, in one packet. The callers send temporaries (no frame of
    // theirs is zeroed, nor has a cookie); the message's exchange, which
    // only reads it in this direction, is called through a cast.
    void send(const ref_ptr<CommP2PChannel> &channel, const FileTransferMsg &message);
    // 0x573420: the transfers' work while a multiplayer game is about to
    // start (the comm handler's 0x57f4e0): each file coming in, then each
    // going out, does its work.
    void update();

    CommFileTransferCallback *m_callback;                                                       // +0x0
    IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder> m_receiving; // +0x4
    IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder> m_sending;           // +0x24
    IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
                  CommFileTransferPacketHandlerOrder, false, true>
        m_handlers;                                                                             // +0x44
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(FileTransferMsgAnnounce, mGuid) == 0x4, "");
static_assert(offsetof(FileTransferMsgAnnounce, mFile) == 0x14, "");
static_assert(offsetof(FileTransferMsgAnnounce, mSize) == 0x28, "");
static_assert(sizeof(FileTransferMsgAnnounce) == 0x2c, "");
static_assert(offsetof(FileTransferMsgFilePacket, mFilePosition) == 0x14, "");
static_assert(offsetof(FileTransferMsgFilePacket, mData) == 0x18, "");
static_assert(sizeof(FileTransferMsgFilePacket) == 0x24, "");
static_assert(offsetof(FileTransferMsgAck, mType) == 0x14, "");
static_assert(offsetof(FileTransferMsgAck, mPosition) == 0x18, "");
static_assert(sizeof(FileTransferMsgAck) == 0x1c, "");
static_assert(offsetof(FileTransferMsgRequestFile, mGuid) == 0x18, "");
static_assert(sizeof(FileTransferMsgRequestFile) == 0x28, "");
static_assert(offsetof(CommReceiveFilePacket, m_link) == 0x10, "");
static_assert(sizeof(CommReceiveFilePacket) == 0x20, "");
static_assert(offsetof(CommReceiveFile, m_owner) == 0x8, "");
static_assert(offsetof(CommReceiveFile, m_received) == 0xc, "");
static_assert(offsetof(CommReceiveFile, m_state) == 0x14, "");
static_assert(offsetof(CommReceiveFile, m_file) == 0x18, "");
static_assert(offsetof(CommReceiveFile, m_temporaryPath) == 0x1c, "");
static_assert(offsetof(CommReceiveFile, m_target) == 0x2c, "");
static_assert(offsetof(CommReceiveFile, m_size) == 0x40, "");
static_assert(offsetof(CommReceiveFile, m_lastHeard) == 0x44, "");
static_assert(offsetof(CommReceiveFile, m_channel) == 0x48, "");
static_assert(offsetof(CommReceiveFile, m_guid) == 0x4c, "");
static_assert(offsetof(CommReceiveFile, m_result) == 0x5c, "");
static_assert(offsetof(CommReceiveFile, m_pending) == 0x74, "");
static_assert(offsetof(CommReceiveFile, m_link) == 0x94, "");
static_assert(sizeof(CommReceiveFile) == 0xa4, "");
static_assert(offsetof(CommSendFile, m_file) == 0x8, "");
static_assert(offsetof(CommSendFile, m_source) == 0xc, "");
static_assert(offsetof(CommSendFile, m_size) == 0x20, "");
static_assert(offsetof(CommSendFile, m_lastSent) == 0x24, "");
static_assert(offsetof(CommSendFile, m_sent) == 0x28, "");
static_assert(offsetof(CommSendFile, m_state) == 0x30, "");
static_assert(offsetof(CommSendFile, m_guid) == 0x34, "");
static_assert(offsetof(CommSendFile, m_channel) == 0x44, "");
static_assert(offsetof(CommSendFile, m_tries) == 0x48, "");
static_assert(offsetof(CommSendFile, m_owner) == 0x4c, "");
static_assert(offsetof(CommSendFile, m_link) == 0x50, "");
static_assert(sizeof(CommSendFile) == 0x60, "");
static_assert(offsetof(CommFileTransferPacketHandlerBase, m_type) == 0x2c, "");
static_assert(offsetof(CommFileTransferPacketHandlerBase, m_owner) == 0x30, "");
static_assert(offsetof(CommFileTransferPacketHandlerBase, m_transferLink) == 0x34, "");
static_assert(sizeof(CommFileTransferPacketHandlerBase) == 0x44, "");
static_assert(offsetof(CommFileTransfer, m_receiving) == 0x4, "");
static_assert(offsetof(CommFileTransfer, m_sending) == 0x24, "");
static_assert(offsetof(CommFileTransfer, m_handlers) == 0x44, "");
static_assert(sizeof(CommFileTransfer) == 0x64, "");
#endif

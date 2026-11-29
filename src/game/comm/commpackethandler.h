// commpackethandler.h: what handles each kind of packet of the network code.
// A handler is made for every packet the game knows, with the packet's number
// (its command) and a name, and put in the provider's dictionary of handlers
// (IComm_Provider+0x2594), where the provider looks it up by number when a
// packet arrives. CommPacketHandler<T> reads and writes a packet of type T;
// CommPacketHandlerMethod<T, C> hands it to a method of an object (the comm
// handler's, the Steam provider's).
//
// Original path: not known; game/comm/commpackethandler.h is provisional. The
// class names are from RTTI (CommPacketHandlerBase,
// CommPacketHandler<CommPacketChat>, CommPacketHandlerMethod<CommPacketChat,
// CommHandler>, CommPacketHandlerMethod<MsgP2PSendingTicket_t,
// TComm_Provider_Steam>); every member name is ours. Partly reconstructed:
// the layouts and the constructors, which the comm handler's setup reaches.
//
// The constructors are inline. CommPacketHandlerBase's is expanded in the
// file transfer's handlers (0x56bf50) and the Steam provider's registration
// (0x5b9e17); the comm handler's registrations call the copy the compiler
// kept out of line in game/comm/commhandler/commhandler.cpp (0x57c160). The
// destructors are the compiler's: none of the three classes declares one
// (their deleting destructors store only RefCounted's virtual table): 0x56d000
// (CommPacketHandlerBase, in game/comm/commfiletransfer.cpp, the first file to
// make one), 0x57d350 (CommPacketHandler<T>, one copy for every T) and
// 0x57d3c0 (CommPacketHandlerMethod<T, C>), both in commhandler.cpp's range.
//
// Not written: slots 2 to 4 of CommPacketHandler<T>, which read, write and
// describe a packet through the reflection (0x5815e0, 0x57f650, 0x5858a0 for
// CommPacketPreGameNotify and the like for each packet, in commhandler.cpp's
// range), and slot 5 of CommPacketHandlerMethod<T, C> (0x587890, one copy for
// every T), which calls the method. None of them is on the way to the main
// menu.

#pragma once

#include <stddef.h>

#include <utility>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/memoryreadstream.h"
#include "engine/serialize/streamserializer.h"
#include "engine/strings/strings.h"

class CommP2PChannel;

// What a packet arrived with (class name not known): the bytes of the packet
// (CommPacketHandler<T>'s slot 4 and 0x587890 make a MemoryReadStream of
// them), at +0x10 what it came from (the handlers read the sender's number
// at +0x18 of it) and at +0x14 its connection. Only these members are
// known.
class CommReceivedMessage {
public:
    const char *m_data;     // +0x0
    unsigned int m_size;    // +0x4
    unsigned long long m_steamId; // +0x8, the sender's Steam id
    void *m_sender;         // +0x10, the sender
    // +0x14, the sender's connection (the file transfer's handlers hand it
    // on, counted, to their messages).
    CommP2PChannel *m_channel;
};

// The checked read of a packet (0x573620 to 0x574500, one for every packet
// type, called by CommPacketHandler<T>'s slot 4): read by the reader the
// reflection has for its type, the result handed on as the caller's. The
// original's is SRead's; this build's generic SRead reads a plain value's
// bytes, so the name here is ours.
template <class T>
Result SReadReflected(const char *file, int line, const char *expression, Stream *stream, T *value)
{
    Result result = PassOn(g_reflectRegistry->read(stream, *value));
    return result;
}

// The base of every handler of a packet (CommPacketHandlerBase, by RTTI;
// 0x2c bytes, a RefCounted). Slots 2 to 4 are pure here.
class CommPacketHandlerBase : public RefCounted {
public:
    // The name moves in.
    CommPacketHandlerBase(unsigned char id, String name, int flag)
        : m_id(id), m_flag(flag), m_name(std::move(name))
    {
    }

    // Slots 2 and 3: the description of a packet read from the bytes (data,
    // size), empty when it does not read (the two differ by the
    // reflection's call only; TODO(decomp): which one the provider's log
    // uses is not settled). Slot 4: the packet read from the bytes a
    // message holds and handled; a failure to read is the result.
    virtual String describePacket(const char *data, unsigned int size) = 0;   // slot 2
    virtual String dumpPacket(const char *data, unsigned int size) = 0;   // slot 3
    virtual Result handleMessage(const CommReceivedMessage &message) = 0;            // slot 4

    // The packet's number, by value (the dictionary's order compares copies).
    unsigned char getId() const { return m_id; }

    unsigned char m_id;             // +0x8, the packet's number (its command)
    int m_flag;                     // +0xc, 2 for the host's state and the Steam provider's ticket, else 0
    String m_name;                  // +0x10
    IntrusiveTreeLink m_link;       // +0x1c, in the provider's dictionary
};

// The order of the provider's dictionary: by the packet's number
// (compareValues<unsigned char>, 0x56b0e0, is called).
struct CommPacketHandlerOrder {
    int operator()(const CommPacketHandlerBase &handler, const CommPacketHandlerBase &other) const
    {
        return compareValues<unsigned char>(handler.getId(), other.getId());
    }
    int operator()(const CommPacketHandlerBase &handler, const unsigned char &id) const
    {
        return compareValues<unsigned char>(handler.getId(), id);
    }
};

// The provider's dictionary of handlers (IComm_Provider+0x2594): it counts a
// reference to each handler (Insert, 0x56df70, adds one).
typedef IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>
    CommPacketHandlers;

// The handler of the packets of type T (CommPacketHandler<T>, by RTTI; 0x2c
// bytes): it reads and writes them, and hands each one it reads to slot 5.
template <class T>
class CommPacketHandler : public CommPacketHandlerBase {
public:
    CommPacketHandler(unsigned char id, String name, int flag) : CommPacketHandlerBase(id, std::move(name), flag) {}

    String describePacket(const char *data, unsigned int size) override;
    String dumpPacket(const char *data, unsigned int size) override;
    Result handleMessage(const CommReceivedMessage &message) override;
    // What to do with a packet that arrived.
    virtual Result handlePacket(const CommReceivedMessage &message, const T &packet) = 0;  // slot 5
};

// The instances lie in game/comm/commhandler/commhandler.cpp's span: slot 2
// from 0x5815e0, slot 3 from 0x57f650 and slot 4 from 0x5858a0, one for
// every T in the order of the types' decorated names. The packet is
// value-initialised (a packet whose constructor is the compiler's is zeroed
// first, as CommPacketPlayerCommand's is). In slots 2 and 3 the executable
// keeps conditional destruction flags of the temporaries (the read's
// result, the description) beside the returned text's: the conditional
// forms below make them (the original's form is not known; 0.93
// to about 0.98; an early return scored worse).
template <class T>
String CommPacketHandler<T>::describePacket(const char *data, unsigned int size)
{
    MemoryReadStream stream(data, size);
    T packet = T();
    String text;
    if (true && g_reflectRegistry->read(&stream, packet))
        text += true ? g_reflectRegistry->describe(packet) : String();
    return text;
}

template <class T>
String CommPacketHandler<T>::dumpPacket(const char *data, unsigned int size)
{
    MemoryReadStream stream(data, size);
    T packet = T();
    String text;
    if (true && g_reflectRegistry->read(&stream, packet))
        text += true ? g_reflectRegistry->dump(packet) : String();
    return text;
}

template <class T>
Result CommPacketHandler<T>::handleMessage(const CommReceivedMessage &message)
{
    MemoryReadStream stream(message.m_data, message.m_size);
    T packet = T();
    {
        const Result checked = SReadReflected("", 0, "& packet", &stream, &packet);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return handlePacket(message, packet);
}

// A handler that hands each packet of type T to a method of an object
// (CommPacketHandlerMethod<T, C>, by RTTI). 0x40 bytes when C has more than
// one base (the comm handler: the method's pointer then has the object's
// offset with it, and the compiler puts it at +0x30), 0x34 when it has one
// (the Steam provider: the method at +0x2c, the object at +0x30).
template <class T, class C>
class CommPacketHandlerMethod : public CommPacketHandler<T> {
public:
    typedef void (C::*Method)(const CommReceivedMessage &message, const T &packet);

    CommPacketHandlerMethod(unsigned char id, String name, Method method, C *object, int flag)
        : CommPacketHandler<T>(id, std::move(name), flag), m_method(method), m_object(object)
    {
    }

    // 0x587890: calls the method with the message and the packet.
    Result handlePacket(const CommReceivedMessage &message, const T &packet) override;

    Method m_method;                // +0x30 (+0x2c with one base)
    C *m_object;                    // +0x38 (+0x30)
};

// A stream over the message's bytes is made and not used. The comm
// handler's instances fold into one (0x587890).
template <class T, class C>
Result CommPacketHandlerMethod<T, C>::handlePacket(const CommReceivedMessage &message, const T &packet)
{
    MemoryReadStream stream(message.m_data, message.m_size);
    (m_object->*m_method)(message, packet);
    return Result("", 0);
}

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommPacketHandlerBase, m_id) == 0x8, "");
static_assert(offsetof(CommPacketHandlerBase, m_flag) == 0xc, "");
static_assert(offsetof(CommPacketHandlerBase, m_name) == 0x10, "");
static_assert(offsetof(CommPacketHandlerBase, m_link) == 0x1c, "");
static_assert(sizeof(CommPacketHandlerBase) == 0x2c, "");
#endif

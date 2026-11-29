// commfiletransfer.cpp: the comm handler's file transfer (commfiletransfer.h):
// the files on their way in and out, the four messages and the handlers of
// their packets, and the instances of the templates they need.
//
// Original path: not known (provisional). The file runs from about 0x56b600
// to 0x573620. In front of it lies game/command/gamecommand.cpp (its path is
// passed at 0x56b450); the functions from 0x56b600 on are instances of
// templates that only this file's functions call (the exchanges of the
// messages' members, 0x56b600 to 0x56b8c0). After the constructors (0x56bd80
// the transfer's, 0x56bf50 its handlers' base's, then those of the files and
// messages), the destructors (0x56cab0 to 0x56ccf0), the deleting destructors
// (0x56cf10 to 0x56d250), and from 0x56d2c0 on the named functions, the
// trees' among them (Find 0x56d5d0 to ToLink 0x56f360, in the order of their
// names). The last of the file is 0x5735b0; from 0x573620 lie the instances
// that CommPacketHandler<T>'s slots in game/comm/commhandler/commhandler.cpp
// call.
//
// 0x572250's name is ours and was not checked against the order of the
// decorated names (it lies among the transfer's other functions, behind
// CommFileTransferPacketHandlerBase's slot 4, 0x571e70).
//
// Not written here, as they come from the compiler or the library:
//   0x56b970, 0x56bc10     std::vector<char>'s range insert and its
//                          _Xlength (MemoryWriteStream::Write's)
//   0x56cf10, 0x56cf90     the deleting destructors of
//                          CommFileTransferPacketHandler<T> (one for every T)
//                          and CommFileTransferPacketHandlerBase
//   0x56d000               CommPacketHandlerBase's deleting destructor
//                          (game/comm/commpackethandler.h)
//   0x56d070, 0x56d0a0     the files' deleting destructors
//   0x56d0d0 to 0x56d1d0   the messages' deleting destructors
//   0x56d250               MemoryWriteStream's deleting destructor
//   0x56f8b0, 0x56f9d0     std::vector<char>'s _Reallocate (reserve's) and
//                          _Xlength
// Not reconstructed yet: nothing from 0x56b600 to 0x573620 but the above.

#include "game/comm/commfiletransfer.h"

#include <typeinfo>

#include "engine/core/errors.h"
#include "engine/core/guid.h"
#include "engine/core/indent.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/memoryreadstream.h"
#include "engine/serialize/memorywritestream.h"
#include "engine/serialize/serializestream.h"
#include "engine/strings/strings.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commpackethandler.h"
#include "game/settings/settingsexchange.h"

// Whether a value is one of a list of values. Inline: the tests of the
// files' states expand it; the list is a temporary array the loop runs
// through.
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

// A result let go: counted as inspected, whatever it was.
inline void ignoreResult(const Result &result)
{
    result.inspected = true;
}

// The most bytes a packet of a file carries (in memory: Min takes it by its
// address).
static const unsigned int s_packetSize = 0x200;

// 0x56b600
template
Result Exchange<unsigned int>(const char *file, int line, const char *expression, SerializeStream *pS,
                              unsigned int *value);

// 0x56b6b0
template
Result Exchange<std::vector<char> >(const char *file, int line, const char *expression, SerializeStream *pS,
                                    std::vector<char> *value);

// 0x56b760
template
Result Exchange<Guid>(const char *file, int line, const char *expression, SerializeStream *pS, Guid *value);

// 0x56b810
template
Result Exchange<UniqueFile>(const char *file, int line, const char *expression, SerializeStream *pS,
                            UniqueFile *value);

// 0x56b8c0
template
Result Exchange<FileAckType>(const char *file, int line, const char *expression, SerializeStream *pS,
                             FileAckType *value);

// 0x56bc40
// A file read by the reader the reflection has for its type; a failure when
// it has none.
template
Result ReflectRegistry::read<UniqueFile>(Stream *pS, UniqueFile &value);

// 0x56bce0
// A file written by the writer the reflection has for its type (the
// reflection's binary serializer); a failure when it has none.
template
Result ReflectRegistry::write<UniqueFile>(Stream *pS, const UniqueFile &value);

// 0x56bd80
// The handlers of the four messages of the transfer, packets 0x61 to 0x64.
CommFileTransfer::CommFileTransfer(CommPacketHandlers *handlers, CommFileTransferCallback *callback)
    : m_callback(callback)
{
    registerHandler(handlers, new CommFileTransferPacketHandler<FileTransferMsgAnnounce>(this, 0x61));
    registerHandler(handlers, new CommFileTransferPacketHandler<FileTransferMsgFilePacket>(this, 0x62));
    registerHandler(handlers, new CommFileTransferPacketHandler<FileTransferMsgAck>(this, 0x63));
    registerHandler(handlers, new CommFileTransferPacketHandler<FileTransferMsgRequestFile>(this, 0x64));
}

// 0x56bf50
// Named after the type of its message.
CommFileTransferPacketHandlerBase::CommFileTransferPacketHandlerBase(CommFileTransfer *owner, unsigned char id,
                                                                     const std::type_info &type)
    : CommPacketHandlerBase(id, type.name(), 0), m_type(&type), m_owner(owner)
{
}

// 0x56c050
// A new GUID names it; the request goes to the player at once.
CommReceiveFile::CommReceiveFile(CommFileTransfer *owner, ref_ptr<CommP2PChannel> channel, const UniqueFile &file)
    : m_owner(owner), m_received(0), m_acknowledged(0), m_state(0), m_file(), m_temporaryPath(), m_target(file),
      m_size(0), m_lastHeard(TimeSystem::GetMilliseconds()), m_channel(std::move(channel)), m_guid(Guid::create()),
      m_result()
{
    m_result.inspected = true;
    owner->m_receiving.Insert(this);
    owner->send(m_channel, FileTransferMsgRequestFile(file, m_guid));
}

// 0x56c230
// Announced: coming in (state 1), by the announcement's GUID.
CommReceiveFile::CommReceiveFile(CommFileTransfer *owner, ref_ptr<CommP2PChannel> channel,
                                 const FileTransferMsgAnnounce &announce)
    : m_owner(owner), m_received(0), m_acknowledged(0), m_state(1), m_file(), m_temporaryPath(),
      m_target(announce.mFile), m_size(announce.mSize), m_lastHeard(TimeSystem::GetMilliseconds()),
      m_channel(std::move(channel)), m_guid(announce.mGuid), m_result()
{
    owner->m_receiving.Insert(this);
    m_result.inspected = true;
}

// 0x56c3b0
// Its size and when it last sent are set when it is opened.
CommSendFile::CommSendFile(CommFileTransfer *owner, const UniqueFile &file, ref_ptr<CommP2PChannel> channel,
                           const Guid &guid)
    : m_file(), m_source(file), m_sent(0), m_acknowledged(0), m_state(0), m_guid(guid),
      m_channel(std::move(channel)), m_tries(0), m_owner(owner)
{
    owner->m_sending.Insert(this);
}

// 0x56c4c0
FileTransferMsgAck::FileTransferMsgAck(SerializeStream *pS, Result &result)
{
    result = FileTransferMsgAck::exchange(pS);
}

// 0x56c590
FileTransferMsgAck::FileTransferMsgAck(FileAckType type, const Guid &guid, unsigned int position)
    : mGuid(guid), mType(type), mPosition(position)
{
}

// 0x56c5c0
FileTransferMsgAnnounce::FileTransferMsgAnnounce(const Guid &guid, const UniqueFile &file, unsigned int size)
    : mGuid(guid), mFile(file), mSize(size)
{
}

// 0x56c670
FileTransferMsgAnnounce::FileTransferMsgAnnounce(SerializeStream *pS, Result &result)
{
    result = FileTransferMsgAnnounce::exchange(pS);
}

// 0x56c780
// Room for the bytes, which the sender reads in.
FileTransferMsgFilePacket::FileTransferMsgFilePacket(const Guid &guid, unsigned int size, unsigned int position)
    : mGuid(guid), mFilePosition(position)
{
    mData.resize(size);
}

// 0x56c810
FileTransferMsgFilePacket::FileTransferMsgFilePacket(SerializeStream *pS, Result &result)
{
    result = FileTransferMsgFilePacket::exchange(pS);
}

// 0x56c900
FileTransferMsgRequestFile::FileTransferMsgRequestFile(const UniqueFile &file, const Guid &guid)
    : mFile(file), mGuid(guid)
{
}

// 0x56c9a0
FileTransferMsgRequestFile::FileTransferMsgRequestFile(SerializeStream *pS, Result &result)
{
    result = FileTransferMsgRequestFile::exchange(pS);
}

// 0x56cab0 (a jump to RemoveAll, which deletes them)
template
IntrusiveTree<CommReceiveFilePacket, &CommReceiveFilePacket::m_link, CommReceiveFilePacketOrder, true>::~IntrusiveTree();

// 0x56cac0
template
IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::~IntrusiveTree();

// 0x56cb00 (a jump to RemoveAll)
template
IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::~IntrusiveTree();

// 0x56cb10 (a jump to RemoveAll)
template
IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::~IntrusiveTree();

// 0x56cbe0
CommReceiveFile::~CommReceiveFile()
{
    m_owner->m_receiving.Remove(this);
}

// 0x56ccf0
CommSendFile::~CommSendFile()
{
    m_owner->m_sending.Remove(this);
}

// 0x56d2c0
template
Result StreamExchange<unsigned int>::Do(SerializeStream *pS, unsigned int *value);

// 0x56d380
Result StreamExchange<std::vector<char> >::Do(SerializeStream *pS, std::vector<char> *value)
{
    if (pS->m_mode == 0)
        return StreamSerializer<std::vector<char> >::Read(pS, value);
    return StreamSerializer<std::vector<char> >::Write(pS, value);
}

// 0x56d3f0
template
Result StreamExchangeBySerializer<Guid>::Do(SerializeStream *pS, Guid *value);

// 0x56d460
// The flags for its returned results are the inline reader's and writer's
// (settingsexchange.h). Guid's reader and writer are
// called (0x56d3f0, no flags).
template
Result StreamExchangeBySerializer<UniqueFile>::Do(SerializeStream *pS, UniqueFile *value);

// 0x56d520
// Written from its place (StreamValueInPlace, serializestream.h: the
// executable's flags for its returned results are the inline reader's and
// writer's).
Result StreamExchange<FileAckType>::Do(SerializeStream *pS, FileAckType *value)
{
    if (pS->m_mode == 0)
        return StreamValueInPlace<FileAckType>::Read(pS, value);
    return StreamValueInPlace<FileAckType>::Write(pS, *value);
}

// 0x56d5d0
template
CommReceiveFilePacket *IntrusiveTree<CommReceiveFilePacket, &CommReceiveFilePacket::m_link, CommReceiveFilePacketOrder,
                                     true>::Find<unsigned int>(const unsigned int &key);

// 0x56d6a0
template
CommFileTransferPacketHandlerBase *IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::Find<std::type_info>(const std::type_info &key);

// 0x56d7c0 (the provider's: the handler of a packet's number)
template
CommPacketHandlerBase *IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false,
                                     true>::Find<unsigned char>(const unsigned char &key);

// 0x56d890
template
CommReceiveFile *IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::Find<Guid>(const Guid &key);

// 0x56da30
template
CommSendFile *IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::Find<Guid>(const Guid &key);

// 0x56dbd0
template
CommFileTransferPacketHandlerBase *IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::FromLink(IntrusiveTreeLink *link);

// 0x56dbe0
template
CommPacketHandlerBase *IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::FromLink(IntrusiveTreeLink *link);

// 0x56dbf0
template
CommReceiveFile *IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::FromLink(IntrusiveTreeLink *link);

// 0x56dc00
template
CommSendFile *IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::FromLink(IntrusiveTreeLink *link);

// 0x56dc10
template
CommFileTransferPacketHandlerBase *IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::GetFirst();

// 0x56dc50
template
CommReceiveFile *IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::GetFirst();

// 0x56dc90
template
CommSendFile *IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::GetFirst();

// 0x56dcd0
template
CommFileTransferPacketHandlerBase *IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::GetNext(CommFileTransferPacketHandlerBase *element);

// 0x56dd10
template
CommReceiveFile *IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::GetNext(CommReceiveFile *element);

// 0x56dd50
template
CommSendFile *IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::GetNext(CommSendFile *element);

// 0x56dd90
template
void IntrusiveTree<CommReceiveFilePacket, &CommReceiveFilePacket::m_link, CommReceiveFilePacketOrder, true>::Insert(
    CommReceiveFilePacket *element);

// 0x56de80
template
void IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::Insert(CommFileTransferPacketHandlerBase *element);

// 0x56df70
template
void IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::Insert(CommPacketHandlerBase *element);

// 0x56e060
template
void IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::Insert(CommReceiveFile *element);

// 0x56e150
template
void IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::Insert(CommSendFile *element);

// 0x56e240
template
void IntrusiveTree<CommReceiveFilePacket, &CommReceiveFilePacket::m_link, CommReceiveFilePacketOrder, true>::InsertHelp(
    IntrusiveTreeLink *z);

// 0x56e300
template
void IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::InsertHelp(IntrusiveTreeLink *z);

// 0x56e3e0
template
void IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::InsertHelp(IntrusiveTreeLink *z);

// 0x56e4a0
// Exact, as 0x56e5e0: the executable expands the
// order's comparison (copies of the two GUIDs, memcmp inline) at both
// places, where this compiler would expand the first and call the second;
// the orders' comparison of two files is __forceinline (commfiletransfer.h).
template
void IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x56e5e0
// Exact (see 0x56e4a0).
template
void IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x56e720
template
Result StreamSerializer<std::vector<char> >::Read(Stream *stream, std::vector<char> *values);

// 0x56ea00
// A GUID read back as its sixteen bytes, into a copy that is then taken.
Result StreamSerializer<Guid>::Read(Stream *stream, Guid *value)
{
    GUID guid;
    {
        const Result checked = stream->Read(&guid, sizeof(GUID));
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    *value = Guid(guid);
    return Result("", 0);
}

// 0x56eb80
// The next bytes, copied one by one; none past the end of the block.
Result MemoryReadStream::Read(void *data, unsigned int size)
{
    if (m_position + size > m_size)
        return Result("", 0, "Attempt to read past end of memory read stream");
    const char *source = m_data + m_position;
    char *target = static_cast<char *>(data);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
    m_position += size;
    return Result("", 0);
}

// 0x56ec80
Result MemoryWriteStream::Read(void *data, unsigned int size)
{
    return Result("", 0, "MemoryWriteStream doesn not support reading!");
}

// 0x56ece0 (deletes it)
template
void IntrusiveTree<CommReceiveFilePacket, &CommReceiveFilePacket::m_link, CommReceiveFilePacketOrder, true>::Remove(
    CommReceiveFilePacket *element);

// 0x56ee00
template
void IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::Remove(CommFileTransferPacketHandlerBase *element);

// 0x56eed0
template
void IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::Remove(CommReceiveFile *element);

// 0x56ef90
template
void IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::Remove(CommSendFile *element);

// 0x56f0a0
template
void IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::RemoveAll();

// 0x56f0f0
template
void IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::RemoveAll();

// 0x56f140
template
void IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::RemoveAll();

// 0x56f190
Result MemoryReadStream::Skip(unsigned int size)
{
    if (m_position + size > m_size)
        return Result("", 0, "Attempt to skip past end of memory file.");
    m_position += size;
    return Result("", 0);
}

// 0x56f260
// The bytes skipped are zeroes.
Result MemoryWriteStream::Skip(unsigned int size)
{
    reserve(m_buffer.size() + size);
    m_buffer.resize(m_buffer.size() + size, 0);
    return Result("", 0);
}

// 0x56f350
template
IntrusiveTreeLink *IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::ToLink(CommPacketHandlerBase *element);

// 0x56f360
template
IntrusiveTreeLink *IntrusiveTree<CommReceiveFile, &CommReceiveFile::m_link, CommReceiveFileOrder>::ToLink(CommReceiveFile *element);

// 0x46ae60 (the linker folded it with other code of the same bytes)
template
IntrusiveTreeLink *IntrusiveTree<CommFileTransferPacketHandlerBase, &CommFileTransferPacketHandlerBase::m_transferLink,
              CommFileTransferPacketHandlerOrder, false, true>::ToLink(CommFileTransferPacketHandlerBase *element);

// 0x46c490 (the linker folded it with other code of the same bytes)
template
IntrusiveTreeLink *IntrusiveTree<CommSendFile, &CommSendFile::m_link, CommSendFileOrder>::ToLink(CommSendFile *element);

// 0x56f370
template
Result StreamSerializer<std::vector<char> >::Write(Stream *stream, std::vector<char> *values);

// 0x56f5e0
// A GUID written as its sixteen bytes, from a copy.
Result StreamSerializer<Guid>::Write(Stream *stream, Guid *value)
{
    Guid copy = *value;
    {
        const Result checked = stream->Write(&copy, sizeof(Guid));
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

// 0x56f740
Result MemoryReadStream::Write(const void *data, unsigned int size)
{
    return Result("", 0, "MemoryReadStream does not support writing!");
}

// 0x56f7a0
Result MemoryWriteStream::Write(const void *data, unsigned int size)
{
    reserve(m_buffer.size() + size);
    m_buffer.insert(m_buffer.end(), static_cast<const char *>(data), static_cast<const char *>(data) + size);
    return Result("", 0);
}

// 0x56fa00
// The bytes written where they belong; the last ones bring the file into
// place, and its CRC must be the announced one. Any failure fails the
// transfer.
void CommReceiveFile::write(unsigned int position, const char *data, unsigned int size)
{
    Result result = m_file.pointer->Seek(position);
    if (result)
        result = m_file.pointer->Write(data, size);
    if (!result) {
        fail(result);
        return;
    }
    m_received += size;
    if (m_received < m_size)
        return;
    m_file = NULL;
    result = g_fileSystem->MoveFile(m_temporaryPath, m_target.m_filePath, true);
    if (!result) {
        fail(result);
        return;
    }
    unsigned int crc = 0;
    result = g_fileSystem->getFileCrc32(m_target.m_filePath, &crc);
    if (!result) {
        fail(result);
        return;
    }
    if (crc != m_target.m_crc) {
        fail(Result(0, "", 0, "Transferred file CRC values don't match!"));
        return;
    }
    m_state = 3;
    m_owner->send(m_channel, FileTransferMsgAck(FILEACK_DONE, m_guid, 0));
}

// 0x56fcf0
int CommSendFile::checkTimeout()
{
    TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
    if (now - m_lastSent > 5000) {
        m_tries++;
        m_lastSent = now;
        if (m_tries > 3) {
            m_state = 5;
            return 2;
        }
        return 1;
    }
    return 0;
}

// 0x56fd30
void CommReceiveFile::fail(const Result &failure)
{
    m_state = 4;
    m_result = failure;
    m_result.inspected = true;
    ignoreResult(g_fileSystem->DeleteFile(m_temporaryPath));
    m_owner->send(m_channel, FileTransferMsgAck(FILEACK_FILE_WRITE_ERROR, m_guid, 0));
}

// 0x56fe20
void FileTransferMsgAck::handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel)
{
    CommSendFile *file = transfer->m_sending.Find(mGuid);
    if (file != NULL)
        file->onAck(*this);
}

// 0x56fe50
// A file this computer asked for, or one the callback takes: started. One
// announced again while it comes in is answered FILEACK_ALREADY_RECEIVING
// and started again.
void FileTransferMsgAnnounce::handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel)
{
    ref_ptr<CommReceiveFile> file = transfer->m_receiving.Find(mGuid);
    if (file.pointer == NULL) {
        file = new CommReceiveFile(transfer, channel, *this);
        if (!transfer->m_callback->vfunc_0(file)) {
            transfer->send(channel, FileTransferMsgAck(FILEACK_NOT_READY, mGuid, 0));
            return;
        }
    } else if (file.pointer->m_state != 0) {
        transfer->send(channel, FileTransferMsgAck(FILEACK_ALREADY_RECEIVING, mGuid, 0));
    }
    file.pointer->start(mSize);
}

// 0x56ffc0
void FileTransferMsgFilePacket::handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel)
{
    CommReceiveFile *file = transfer->m_receiving.Find(mGuid);
    if (file != NULL)
        file->onPacket(*this);
}

// 0x56fff0
// The file the player asks for is opened and announced when the callback
// lets it go.
void FileTransferMsgRequestFile::handle(CommFileTransfer *transfer, const ref_ptr<CommP2PChannel> &channel)
{
    ref_ptr<CommSendFile> file = new CommSendFile(transfer, mFile, channel, mGuid);
    if (transfer->m_callback->vfunc_1(file))
        file.pointer->open();
}

// 0x5700f0, 0x570150, 0x5701b0, 0x570210 (FileTransferMsgAck,
// FileTransferMsgAnnounce, FileTransferMsgFilePacket,
// FileTransferMsgRequestFile)
template <class T>
String CommFileTransferPacketHandler<T>::dumpPacket(const char *data, unsigned int size)
{
    return CommFileTransferPacketHandler::describePacket(data, size);
}

template
String CommFileTransferPacketHandler<FileTransferMsgAck>::dumpPacket(const char *data, unsigned int size);
template
String CommFileTransferPacketHandler<FileTransferMsgAnnounce>::dumpPacket(const char *data, unsigned int size);
template
String CommFileTransferPacketHandler<FileTransferMsgFilePacket>::dumpPacket(const char *data, unsigned int size);
template
String CommFileTransferPacketHandler<FileTransferMsgRequestFile>::dumpPacket(const char *data, unsigned int size);

// 0x570270
String FileTransferMsg::toString() const
{
    return describe();
}

// 0x5702d0, 0x5705e0, 0x570930, 0x570c60 (FileTransferMsgAck,
// FileTransferMsgAnnounce, FileTransferMsgFilePacket,
// FileTransferMsgRequestFile)
// The packet's number, then its message, read; its description indented
// once.
template <class T>
String CommFileTransferPacketHandler<T>::describePacket(const char *data, unsigned int size)
{
    MemoryReadStream stream(data, size);
    SerializeStream reader(&stream, 0);
    unsigned char packetId = 0;
    FatalOnFailure(SRead("", 0, "& packetId", &reader, &packetId));
    Result result;
    T message(&reader, result);
    FatalOnFailure(result);
    String text;
    text += Indent(message.describe(), 1);
    return text;
}

template
String CommFileTransferPacketHandler<FileTransferMsgAck>::describePacket(const char *data, unsigned int size);
template
String CommFileTransferPacketHandler<FileTransferMsgAnnounce>::describePacket(const char *data, unsigned int size);
template
String CommFileTransferPacketHandler<FileTransferMsgFilePacket>::describePacket(const char *data, unsigned int size);
template
String CommFileTransferPacketHandler<FileTransferMsgRequestFile>::describePacket(const char *data, unsigned int size);

// 0x570fb0
String FileTransferMsgAck::describe() const
{
    return String("FileTransferMsgAck: guid: %s type %s position %d", mGuid.toString().cString(),
                  getFileAckTypeName(mType), mPosition);
}

// 0x5710b0
String FileTransferMsgAnnounce::describe() const
{
    return String("FileTransferMsgAnnounce:  %s size: %d", mFile.getDescription(0).cString(), mSize);
}

// 0x571180
String FileTransferMsgFilePacket::describe() const
{
    return String("FileTransferMsgFilePacket: guid: %s pos: %d dataSize: %d", mGuid.toString().cString(),
                  mFilePosition, mData.size());
}

// 0x571270
String FileTransferMsgRequestFile::describe() const
{
    return String("RequestFile: %s Guid: %s", mFile.getDescription(0).cString(), mGuid.toString().cString());
}

// 0x571360
int CommReceiveFile::getProgress()
{
    if (m_state == 3)
        return 100;
    if (m_state != 2)
        return 0;
    if (m_size == 0)
        return 100;
    return (int)((float)m_received / (float)m_size * 100.0f);
}

// 0x5713d0
const char *getFileAckTypeName(FileAckType type)
{
    switch (type) {
    case FILEACK_POS:
        return "FILEACK_POS";
    case FILEACK_ALREADY_RECEIVING:
        return "FILEACK_ALREADY_RECEIVING";
    case FILEACK_FILE_WRITE_ERROR:
        return "FILEACK_FILE_WRITE_ERROR";
    case FILEACK_DONE:
        return "FILEACK_DONE";
    case FILEACK_READY_TO_START:
        return "FILEACK_READY_TO_START";
    case FILEACK_NOT_READY:
        return "FILEACK_NOT_READY";
    }
    return "";
}

// 0x571430
bool CommReceiveFile::isActive()
{
    return isOneOf(m_state, {0, 1, 2});
}

// 0x571470
bool CommSendFile::isActive()
{
    return !isOneOf(m_state, {0, 4, 5});
}

// 0x5714b0
bool CommFileTransfer::isBusy()
{
    for (CommSendFile *file = m_sending.GetFirst(); file != NULL; file = m_sending.GetNext(file)) {
        if (file->isActive())
            return true;
    }
    for (CommReceiveFile *file = m_receiving.GetFirst(); file != NULL; file = m_receiving.GetNext(file)) {
        if (file->isActive())
            return true;
    }
    return false;
}

// 0x571520
// The receiver heard from: the bytes it has (while sending), given up
// (write error), done (sent: 4, else 5), ready (announced: sending), or
// not ready (announced again).
void CommSendFile::onAck(const FileTransferMsgAck &ack)
{
    m_lastSent = TimeSystem::GetMilliseconds();
    FileAckType type = ack.mType;
    if (type == FILEACK_POS) {
        if (m_state == 2 && ack.mPosition > m_acknowledged)
            m_acknowledged = ack.mPosition;
    } else if (type == FILEACK_ALREADY_RECEIVING) {
    } else if (type == FILEACK_FILE_WRITE_ERROR) {
        m_state = 5;
    } else if (type == FILEACK_DONE) {
        m_state = m_state != 3 ? 5 : 4;
    } else if (type == FILEACK_READY_TO_START) {
        if (m_state == 1)
            m_state = 2;
    } else if (type == FILEACK_NOT_READY) {
        announce();
    }
}

// 0x5715a0, 0x5717a0, 0x5719f0, 0x571c20 (FileTransferMsgAck,
// FileTransferMsgAnnounce, FileTransferMsgFilePacket,
// FileTransferMsgRequestFile)
// The message read from the rest of the packet and handled; a failure to
// read it is the result.
template <class T>
Result CommFileTransferPacketHandler<T>::readAndHandleMessage(const ref_ptr<CommP2PChannel> &channel, SerializeStream *pS)
{
    Result result;
    T message(pS, result);
    RESULT_CHECK(result);
    message.handle(m_owner, channel);
    return result;
}

template
Result CommFileTransferPacketHandler<FileTransferMsgAck>::readAndHandleMessage(const ref_ptr<CommP2PChannel> &channel,
                                                                  SerializeStream *pS);
template
Result CommFileTransferPacketHandler<FileTransferMsgAnnounce>::readAndHandleMessage(const ref_ptr<CommP2PChannel> &channel,
                                                                       SerializeStream *pS);
template
Result CommFileTransferPacketHandler<FileTransferMsgFilePacket>::readAndHandleMessage(const ref_ptr<CommP2PChannel> &channel,
                                                                         SerializeStream *pS);
template
Result CommFileTransferPacketHandler<FileTransferMsgRequestFile>::readAndHandleMessage(const ref_ptr<CommP2PChannel> &channel,
                                                                          SerializeStream *pS);

// 0x571e70
// The packet's number is read past; the player's connection is counted for
// the call.
Result CommFileTransferPacketHandlerBase::handleMessage(const CommReceivedMessage &message)
{
    MemoryReadStream stream(message.m_data, message.m_size);
    SerializeStream reader(&stream, 0);
    unsigned char packetId = 0;
    RESULT_CHECK(SRead("", 0, "& packetId", &reader, &packetId));
    RESULT_CHECK(readAndHandleMessage(message.m_channel, &reader));
    return Result("", 0);
}

// 0x572140
// The next bytes are written, then those kept that follow them, and the
// position acknowledged; a packet ahead of its turn is kept (once).
void CommReceiveFile::onPacket(const FileTransferMsgFilePacket &packet)
{
    if (packet.mFilePosition != m_received) {
        unsigned int position = packet.mFilePosition;
        if (m_pending.Find(position) == NULL) {
            CommReceiveFilePacket *pending = new CommReceiveFilePacket;
            pending->m_position = packet.mFilePosition;
            pending->m_data.resize(packet.mData.size());
            copyBytes(pending->m_data.data(), packet.mData.data(), pending->m_data.size());
            m_pending.Insert(pending);
        }
        return;
    }
    write(packet.mFilePosition, packet.mData.data(), packet.mData.size());
    writePending();
    acknowledgePosition();
}

// 0x572250
void CommFileTransfer::registerHandler(CommPacketHandlers *handlers, CommFileTransferPacketHandlerBase *handler)
{
    handlers->Insert(handler);
    m_handlers.Insert(handler);
}

// 0x572280
void CommSendFile::announce()
{
    m_state = 1;
    m_acknowledged = 0;
    m_lastSent = TimeSystem::GetMilliseconds();
    m_sent = 0;
    m_owner->send(m_channel, FileTransferMsgAnnounce(m_guid, m_source, m_size));
}

// The file's read with a named result: the executable's flag on the
// read's temporary in sendPacket (rule 37 d; 0.988).
static __forceinline Result readFile(TFile *file, void *data, unsigned int size)
{
    Result read = file->Read(data, size);
    return read;
}

// 0x572330
// At most 512 bytes from where it is; all of them sent, state 3.
void CommSendFile::sendPacket()
{
    unsigned int left = m_size - m_sent;
    unsigned int size = Min(left, s_packetSize);
    FileTransferMsgFilePacket packet(m_guid, size, m_sent);
    ignoreResult(m_file.pointer->Seek(m_sent));
    ignoreResult(readFile(m_file.pointer, packet.mData.data(), size));
    m_owner->send(m_channel, packet);
    m_sent += size;
    if (m_size - m_sent == 0)
        m_state = 3;
}

// 0x5724c0
// The texts of the message and the player are made (for a log this build
// does not keep); the packet is the number of the message's handler, then
// the message.
void CommFileTransfer::send(const ref_ptr<CommP2PChannel> &channel, const FileTransferMsg &message)
{
    String messageText(message.describe().cString());
    String channelText(channel.pointer->getDescription().cString());
    CommFileTransferPacketHandlerBase *handler = m_handlers.Find(typeid(message));
    MemoryWriteStream stream;
    unsigned char id = handler->m_id;
    ignoreResult(SWrite("", 0, "pP->getId()", &stream, &id));
    SerializeStream writer(&stream, 1);
    ignoreResult(const_cast<FileTransferMsg &>(message).exchange(&writer));
    channel.pointer->sendData(stream.m_buffer.data(), stream.m_buffer.size());
}

// 0x572770
void CommReceiveFile::acknowledgePosition()
{
    TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
    if (m_received - m_acknowledged > 0x2000) {
        m_owner->send(m_channel, FileTransferMsgAck(FILEACK_POS, m_guid, m_received));
        m_acknowledged = m_received;
        m_lastHeard = now;
    }
}

// 0x5727c0
Result FileTransferMsgAck::exchange(SerializeStream *pS)
{
    RESULT_CHECK(Exchange("", 0, "& mGuid", pS, &mGuid));
    RESULT_CHECK(Exchange("", 0, "& mType", pS, &mType));
    RESULT_CHECK(Exchange("", 0, "& mPosition", pS, &mPosition));
    return Result("", 0);
}

// 0x572a00
Result FileTransferMsgAnnounce::exchange(SerializeStream *pS)
{
    RESULT_CHECK(Exchange("", 0, "& mGuid", pS, &mGuid));
    RESULT_CHECK(Exchange("", 0, "& mFile", pS, &mFile));
    RESULT_CHECK(Exchange("", 0, "& mSize", pS, &mSize));
    return Result("", 0);
}

// 0x572c40
Result FileTransferMsgFilePacket::exchange(SerializeStream *pS)
{
    RESULT_CHECK(Exchange("", 0, "& mGuid", pS, &mGuid));
    RESULT_CHECK(Exchange("", 0, "& mFilePosition", pS, &mFilePosition));
    RESULT_CHECK(Exchange("", 0, "& mData", pS, &mData));
    return Result("", 0);
}

// 0x572e80
Result FileTransferMsgRequestFile::exchange(SerializeStream *pS)
{
    RESULT_CHECK(Exchange("", 0, "& mFile", pS, &mFile));
    RESULT_CHECK(Exchange("", 0, "& mGuid", pS, &mGuid));
    return Result("", 0);
}

// 0x573060
void CommReceiveFile::start(unsigned int size)
{
    ref_ptr<TFile> file;
    m_temporaryPath = g_fileSystem->makeTempFilePath();
    Result result = g_fileSystem->CreateFile(&file, m_temporaryPath);
    if (!result) {
        fail(result);
        return;
    }
    m_file = file;
    m_size = size;
    m_state = 2;
    m_owner->send(m_channel, FileTransferMsgAck(FILEACK_READY_TO_START, m_guid, 0));
}

// 0x5731f0
// Scores 0.953 (the file given as a one-element
// array, lever ag, initialised `= {NULL}`, which
// spares the array's `eh vector constructor iterator` call): the calls, tests and stores are the executable's; its frame
// puts the CRC, the file and the result in other slots (layout only, two
// attempts).
void CommSendFile::open()
{
    unsigned int crc = 0;
    Result result = g_fileSystem->getFileCrc32(m_source.m_filePath, &crc);
    ref_ptr<TFile> file[1] = {NULL};
    if (result) {
        result = g_fileSystem->OpenFile(file, m_source.m_filePath, 0x1004);
        if (result && m_source.m_crc != crc)
            result = Result(0, "", 0, "File CRCs don't match");
    }
    if (result) {
        m_file = file[0];
        m_size = (unsigned int)file[0].pointer->m_size;
        m_lastSent = TimeSystem::GetMilliseconds();
        announce();
    } else {
        m_state = 5;
    }
}

// 0x573420
void CommFileTransfer::update()
{
    for (CommReceiveFile *file = m_receiving.GetFirst(); file != NULL; file = m_receiving.GetNext(file))
        file->update();
    for (CommSendFile *file = m_sending.GetFirst(); file != NULL; file = m_sending.GetNext(file))
        file->update();
}

// 0x573480
void CommReceiveFile::update()
{
    if (m_file.pointer == NULL)
        return;
    if (TimeSystem::GetMilliseconds() - m_lastHeard > 120000)
        fail(Result(0, "", 0, "Transfer timed out"));
    else
        acknowledgePosition();
}

// 0x573520
void CommSendFile::update()
{
    if (!m_channel.pointer->isStillExpected()) {
        m_state = 4;
        return;
    }
    if (m_state == 1) {
        if (checkTimeout() == 1)
            announce();
    } else if (m_state == 3) {
        if (checkTimeout() == 1) {
            m_sent = m_acknowledged;
            m_state = 2;
        }
    } else if (m_state == 2) {
        int state = checkTimeout();
        if (state == 2)
            return;
        if (state == 1)
            m_sent = m_acknowledged;
        if (m_sent - m_acknowledged < 0x4000)
            sendPacket();
    }
}

// 0x5735b0
void CommReceiveFile::writePending()
{
    CommReceiveFilePacket *packet = m_pending.GetFirst();
    while (packet != NULL) {
        CommReceiveFilePacket *next = m_pending.GetNext(packet);
        if (packet->m_position < m_received)
            m_pending.Remove(packet);
        else if (packet->m_position == m_received)
            write(packet->m_position, packet->m_data.data(), packet->m_data.size());
        packet = next;
    }
}

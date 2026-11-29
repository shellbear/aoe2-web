// commhandler.cpp: the handler of the network code (commhandler.h). Partly
// reconstructed: what the game's setup, its frames and its end reach (the
// constructor with the registration of the handlers of the game's packets,
// the destructor, the reset, the work of a frame, the setters
// BaseGame::setup_comm calls, the getters the game calls, the setup of a
// game's options that the main menu and the setup screen reach, with the
// getters of this computer's player and the host flag), the registration of
// the packets with the reflection, which Engine::createTypes calls
// twenty-eighth, and the instances of the templates the file holds: the
// packets' checked reads, sends, descriptions, reads and writes,
// CommPacketHandler<T>'s slots 2 to 4 and CommPacketHandlerMethod's slot 5
// (game/comm/commpackethandler.h), and the lists of callbacks' parts and
// calls (engine/core/callback.h, engine/core/intrusivelist.h).
//
// Original path: game/comm/commhandler/commhandler.cpp, the path its checks
// pass (0x587d40 and others). The file runs from about 0x573620 to 0x588ac0
// (game/comm/commpackets.cpp's instances follow). In the order of their
// decorated names come:
// - the instances of function templates (`??$`): the checked reads of the
//   packets (0x573620 to 0x574500), the sends (0x5745e0 to 0x576020), the
//   reflection's descriptions (0x576490, 0x577330), reads (0x578a30 to
//   0x5794d0, "No binary (read) serializer..."), the comm handler's
//   registerHandler (0x579570 to 0x57acd0) and the writes (0x57ae30 to
//   0x57b830), one for every type of packet in the order of the types'
//   decorated names;
// - the constructors: CommHandler's (0x57b980), CommPacketChat's (0x57c0b0,
//   inline in game/comm/commpackets.h: not scored) and
//   others the compiler kept out of line;
// - the destructors, CommHandler's (0x57cb90) among them, then the compiler's
//   copies of the destructors of the members;
// - the methods whose names start with a capital (0x57d460 to 0x57e0a0):
//   the work of a frame (0x57d9f0), the lists' parts, the reset (0x57dbc0)
//   and the setters (0x57dfe0, 0x57e040);
// - the std::function members of the lambdas (`?_Copy` to `?_Target_type`,
//   0x57e160 to 0x57e270);
// - the methods in lower case, from 0x57e280: the getters (0x583640 on), the
//   overrides of the bases' slots (0x584140, 0x5843c0 to 0x584400, 0x585280
//   to 0x5854a0), the handlers of the packets (0x5844a0 to 0x585270), the
//   slots 2 to 5 of every CommPacketHandler<T> and CommPacketHandlerMethod<T,
//   CommHandler> (0x57f650 to 0x587890), the registration (0x587980) and the
//   setters of the turn (0x588870) and of the pace (0x588a70).
// The names of the functions written here are ours but get (the Definitive
// Edition's), chosen to sort where they lie; the setters whose meaning is not
// settled keep their placeholder names. Its data holds the comm handler
// (0xaf1af4).
//
// Not written here, as they come from the standard library or the compiler:
//   0x57b8d0, 0x57e0a0, 0x5761b0 to 0x5763a0, 0x57e280 and the like
//                          std::vector's members (copies, allocation,
//                          destruction)
//   0x57e160 to 0x57e270   the std::function members of the lambdas
// The inline constructors, the compiler's copies and destructors this file
// kept out of line (0x57c0b0 to 0x57d460) are claimed below CommHandler's
// constructor and destructor. Callback<void>'s inline destructor
// (0x57c810) is written, as its template's instance.
// Also the overrides of the three bases' slots, most of the
// handlers of the packets, the work of a frame in state 5, the network's
// watch, the checks of the states other computers send, the choice of a new
// host, and the turn times' longest. The handlers of CHAT,
// NOTIFY_SAVING, PREGAMECLIENTSTATE and PREGAMEHOSTSTATE, the lobby's
// dropped player, whether the turn may end, the multiplayer save's request
// and its notices, hosting and joining, and the methods from 0x587a40
// to 0x588a90 but these. Not reconstructed yet: the logs' instances (from the
// address 0x5781d0, SyncLogger's template; the browser's are no-ops in
// platform/web/subsystems.cpp). Written: the multiplayer save
// itself (0x587d40) and a desynced game's (0x585630). 0x587c90 is Settings' slot 2 (engine/reflect/
// pending.h), an inline function the compiler kept out of line here.
// The game's setup and the main menu reach none of them.

#include "game/comm/commhandler/commhandler.h"

#include "game/comm/providers/icomm_stats.h"

#include <algorithm>
#include <array>

#include <string.h>

#include <memory>

#include <windows.h>
#include <wininet.h>

#include "Decomp/Placeholders.h"
#include "engine/core/callback.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/core/errors.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/memorywritestream.h"
#include "engine/strings/strings.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "command.h"
#include "game/basegame.h"
#include "game/campaign/scenarioserver.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/gameversionmanager.h"
#include "game/ui/gamescreen.h"
#include "game/world.h"
#include "engine/core/strformat.h"
#include "engine/serialize/memoryreadstream.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "engine/core/timesystem.h"
#include "game/comm/com_speed.h"
#include "game/comm/com_sync.h"
#include "game/comm/commcommandlog.h"
#include "game/comm/commfiletransfer.h"
#include "game/ai/taiactns.h"
#include "game/ai/taiscript.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commpacket.h"
#include "game/comm/commpackethandler.h"
#include "game/comm/commpackets.h"
#include "game/comm/commpregameclientstate.h"
#include "game/comm/commpregamehoststate.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/steam/steam_com_provider.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/savegame/multiplayersavegamefileextensions.h"
#include "game/filetypes/savegame/multiplayersavegamefiletype.h"
#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/savegame/savegamefileheader.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "pauserequest.h"
#include "tchat.h"
#include "keptoutofline.h"

// Whether a value is one of a list of values. Inline: the tests of the
// state expand it; the list is a temporary array the loop runs through,
// which leaves the functions without a stack cookie.
template <class T, size_t N>
inline bool isOneOf(const T &value, const T (&values)[N])
{
    for (const T &candidate : values) {
        if (value == candidate)
            return true;
    }
    return false;
}

// The text of a game text's number in the player's language, "" when there
// is no such text. Inline.
static __forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a key of the string tables, or "". Inline (as world.cpp's).
static inline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// A result let go unchecked: it counts as inspected. Ours, and inline (the
// call's result is marked through the reference the call returns).
inline void letGo(const Result &result)
{
    result.inspected = true;
}

// Defined here.

CommHandler *CommHandler::s_instance;   // 0xaf1af4

// The checked reads of the packets (commpackethandler.h), one for every type
// of packet.

// 0x573620
template
Result SReadReflected<CommPacketPreGameNotify>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketPreGameNotify *value);

// 0x573700
template
Result SReadReflected<CommPacket>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacket *value);

// 0x5737e0
template
Result SReadReflected<CommPacketChat>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketChat *value);

// 0x5738c0
template
Result SReadReflected<CommPacketChatGroup>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketChatGroup *value);

// 0x5739a0
template
Result SReadReflected<CommPacketChecksum>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketChecksum *value);

// 0x573a80
template
Result SReadReflected<CommPacketDropPlayer>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketDropPlayer *value);

// 0x573b60
template
Result SReadReflected<CommPacketNotifySaving>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketNotifySaving *value);

// 0x573c40
template
Result SReadReflected<CommPacketPing>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketPing *value);

// 0x573d20
template
Result SReadReflected<CommPacketPlayerCommand>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketPlayerCommand *value);

// 0x573e00
template
Result SReadReflected<CommPacketPong>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketPong *value);

// 0x573ee0
template
Result SReadReflected<CommPacketPreGameClientState>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketPreGameClientState *value);

// 0x573fc0
template
Result SReadReflected<CommPacketPreGameHostState>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketPreGameHostState *value);

// 0x5740a0
template
Result SReadReflected<CommPacketPreGameKickLocalPlayer>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketPreGameKickLocalPlayer *value);

// 0x574180
template
Result SReadReflected<CommPacketResign>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketResign *value);

// 0x574260
template
Result SReadReflected<CommPacketSpeedChange>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketSpeedChange *value);

// 0x574340
template
Result SReadReflected<CommPacketSyncCmdCount>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketSyncCmdCount *value);

// 0x574420
template
Result SReadReflected<CommPacketSyncTurn>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketSyncTurn *value);

// 0x574500
template
Result SReadReflected<CommPacketVote>(const char *file, int line, const char *expression, Stream *stream,
                                   CommPacketVote *value);

// Its instances follow sendToEveryone's template. The executable tracks the
// write's result with a conditional destruction flag (as the command log's
// FILE_OK, commcommandlog.cpp), which a conditional of temporaries makes;
// the original's form is not known (0.964 for each).
template <class T>
void CommHandler::sendToPlayer(unsigned long long steamId, const T &packet, bool reliable)
{
    MemoryWriteStream stream;
    FatalOnFailure(true ? g_reflectRegistry->write(&stream, packet) : Result());
    m_provider->sendPacket(steamId, stream.m_buffer.data(), stream.m_buffer.size(), reliable);
}

// The instances below, with sendToPlayer's, one for every type of packet
// sent so.
template <class T>
void CommHandler::sendToEveryone(const T &packet, bool reliable)
{
    sendToPlayer(2, packet, reliable);
}

// 0x5745e0
template
void CommHandler::sendToEveryone<CommPacketPreGameNotify>(const CommPacketPreGameNotify &packet, bool reliable);

// 0x574600
template
void CommHandler::sendToPlayer<CommPacketPreGameNotify>(unsigned long long steamId, const CommPacketPreGameNotify &packet,
                                   bool reliable);

// 0x574790
template
void CommHandler::sendToPlayer<CommPacket>(unsigned long long steamId, const CommPacket &packet,
                                   bool reliable);

// 0x574920
template
void CommHandler::sendToEveryone<CommPacketChat>(const CommPacketChat &packet, bool reliable);

// 0x574940
template
void CommHandler::sendToPlayer<CommPacketChat>(unsigned long long steamId, const CommPacketChat &packet,
                                   bool reliable);

// 0x574ad0
template
void CommHandler::sendToPlayer<CommPacketChatGroup>(unsigned long long steamId, const CommPacketChatGroup &packet,
                                   bool reliable);

// 0x574c60
template
void CommHandler::sendToEveryone<CommPacketChecksum>(const CommPacketChecksum &packet, bool reliable);

// 0x574c80
template
void CommHandler::sendToPlayer<CommPacketChecksum>(unsigned long long steamId, const CommPacketChecksum &packet,
                                   bool reliable);

// 0x574e10
template
void CommHandler::sendToEveryone<CommPacketDropPlayer>(const CommPacketDropPlayer &packet, bool reliable);

// 0x574e30
template
void CommHandler::sendToPlayer<CommPacketDropPlayer>(unsigned long long steamId, const CommPacketDropPlayer &packet,
                                   bool reliable);

// 0x574fc0
template
void CommHandler::sendToEveryone<CommPacketNotifySaving>(const CommPacketNotifySaving &packet, bool reliable);

// 0x574fe0
template
void CommHandler::sendToPlayer<CommPacketNotifySaving>(unsigned long long steamId, const CommPacketNotifySaving &packet,
                                   bool reliable);

// 0x575170
template
void CommHandler::sendToPlayer<CommPacketPing>(unsigned long long steamId, const CommPacketPing &packet,
                                   bool reliable);

// 0x575300
template
void CommHandler::sendToEveryone<CommPacketPlayerCommand>(const CommPacketPlayerCommand &packet, bool reliable);

// 0x575320
template
void CommHandler::sendToPlayer<CommPacketPlayerCommand>(unsigned long long steamId, const CommPacketPlayerCommand &packet,
                                   bool reliable);

// 0x5754b0
template
void CommHandler::sendToPlayer<CommPacketPong>(unsigned long long steamId, const CommPacketPong &packet,
                                   bool reliable);

// 0x575640
template
void CommHandler::sendToPlayer<CommPacketPreGameClientState>(unsigned long long steamId, const CommPacketPreGameClientState &packet,
                                   bool reliable);

// 0x5757d0
template
void CommHandler::sendToPlayer<CommPacketPreGameHostState>(unsigned long long steamId, const CommPacketPreGameHostState &packet,
                                   bool reliable);

// 0x575960
template
void CommHandler::sendToPlayer<CommPacketPreGameKickLocalPlayer>(unsigned long long steamId, const CommPacketPreGameKickLocalPlayer &packet,
                                   bool reliable);

// 0x575af0
template
void CommHandler::sendToEveryone<CommPacketResign>(const CommPacketResign &packet, bool reliable);

// 0x575b10
template
void CommHandler::sendToPlayer<CommPacketResign>(unsigned long long steamId, const CommPacketResign &packet,
                                   bool reliable);

// 0x575ca0
template
void CommHandler::sendToEveryone<CommPacketSpeedChange>(const CommPacketSpeedChange &packet, bool reliable);

// 0x575cc0
template
void CommHandler::sendToPlayer<CommPacketSpeedChange>(unsigned long long steamId, const CommPacketSpeedChange &packet,
                                   bool reliable);

// 0x575e50
template
void CommHandler::sendToEveryone<CommPacketSyncCmdCount>(const CommPacketSyncCmdCount &packet, bool reliable);

// 0x575e70
template
void CommHandler::sendToPlayer<CommPacketSyncCmdCount>(unsigned long long steamId, const CommPacketSyncCmdCount &packet,
                                   bool reliable);

// 0x576000
template
void CommHandler::sendToEveryone<CommPacketSyncTurn>(const CommPacketSyncTurn &packet, bool reliable);

// 0x576020
template
void CommHandler::sendToPlayer<CommPacketSyncTurn>(unsigned long long steamId, const CommPacketSyncTurn &packet,
                                   bool reliable);

// The reflection's descriptions, reads and writes of the packets
// (engine/reflect/reflect.h), one for every type of packet: describe's for
// CommPacketHandler<T>'s slot 2, dump's for its slot 3, the reads for the
// checked reads and the slots.

// 0x598e30 (in the vote controller's code; the template is defined here)
template
void CommHandler::sendToEveryone<CommPacketVote>(const CommPacketVote &packet, bool reliable);

// 0x598e50 (the same)
template
void CommHandler::sendToPlayer<CommPacketVote>(unsigned long long steamId, const CommPacketVote &packet,
                                               bool reliable);

// 0x576490
template
String ReflectRegistry::describe<CommPacketPreGameNotify>(const CommPacketPreGameNotify &value);

// 0x576560
template
String ReflectRegistry::describe<CommPacket>(const CommPacket &value);

// 0x576630
template
String ReflectRegistry::describe<CommPacketChat>(const CommPacketChat &value);

// 0x576700
template
String ReflectRegistry::describe<CommPacketChatGroup>(const CommPacketChatGroup &value);

// 0x5767d0
template
String ReflectRegistry::describe<CommPacketChecksum>(const CommPacketChecksum &value);

// 0x5768a0
template
String ReflectRegistry::describe<CommPacketDropPlayer>(const CommPacketDropPlayer &value);

// 0x576970
template
String ReflectRegistry::describe<CommPacketNotifySaving>(const CommPacketNotifySaving &value);

// 0x576a40
template
String ReflectRegistry::describe<CommPacketPing>(const CommPacketPing &value);

// 0x576b10
template
String ReflectRegistry::describe<CommPacketPlayerCommand>(const CommPacketPlayerCommand &value);

// 0x576be0
template
String ReflectRegistry::describe<CommPacketPong>(const CommPacketPong &value);

// 0x576cb0
template
String ReflectRegistry::describe<CommPacketPreGameClientState>(const CommPacketPreGameClientState &value);

// 0x576d80
template
String ReflectRegistry::describe<CommPacketPreGameHostState>(const CommPacketPreGameHostState &value);

// 0x576e50
template
String ReflectRegistry::describe<CommPacketPreGameKickLocalPlayer>(const CommPacketPreGameKickLocalPlayer &value);

// 0x576f20
template
String ReflectRegistry::describe<CommPacketResign>(const CommPacketResign &value);

// 0x576ff0
template
String ReflectRegistry::describe<CommPacketSpeedChange>(const CommPacketSpeedChange &value);

// 0x5770c0
template
String ReflectRegistry::describe<CommPacketSyncCmdCount>(const CommPacketSyncCmdCount &value);

// 0x577190
template
String ReflectRegistry::describe<CommPacketSyncTurn>(const CommPacketSyncTurn &value);

// 0x577260
template
String ReflectRegistry::describe<CommPacketVote>(const CommPacketVote &value);

// 0x577330
template
String ReflectRegistry::dump<CommPacketPreGameNotify>(const CommPacketPreGameNotify &value);

// 0x577400
template
String ReflectRegistry::dump<CommPacket>(const CommPacket &value);

// 0x5774d0
template
String ReflectRegistry::dump<CommPacketChat>(const CommPacketChat &value);

// 0x5775a0
template
String ReflectRegistry::dump<CommPacketChatGroup>(const CommPacketChatGroup &value);

// 0x577670
template
String ReflectRegistry::dump<CommPacketChecksum>(const CommPacketChecksum &value);

// 0x577740
template
String ReflectRegistry::dump<CommPacketDropPlayer>(const CommPacketDropPlayer &value);

// 0x577810
template
String ReflectRegistry::dump<CommPacketNotifySaving>(const CommPacketNotifySaving &value);

// 0x5778e0
template
String ReflectRegistry::dump<CommPacketPing>(const CommPacketPing &value);

// 0x5779b0
template
String ReflectRegistry::dump<CommPacketPlayerCommand>(const CommPacketPlayerCommand &value);

// 0x577a80
template
String ReflectRegistry::dump<CommPacketPong>(const CommPacketPong &value);

// 0x577b50
template
String ReflectRegistry::dump<CommPacketPreGameClientState>(const CommPacketPreGameClientState &value);

// 0x577c20
template
String ReflectRegistry::dump<CommPacketPreGameHostState>(const CommPacketPreGameHostState &value);

// 0x577cf0
template
String ReflectRegistry::dump<CommPacketPreGameKickLocalPlayer>(const CommPacketPreGameKickLocalPlayer &value);

// 0x577dc0
template
String ReflectRegistry::dump<CommPacketResign>(const CommPacketResign &value);

// 0x577e90
template
String ReflectRegistry::dump<CommPacketSpeedChange>(const CommPacketSpeedChange &value);

// 0x577f60
template
String ReflectRegistry::dump<CommPacketSyncCmdCount>(const CommPacketSyncCmdCount &value);

// 0x578030
template
String ReflectRegistry::dump<CommPacketSyncTurn>(const CommPacketSyncTurn &value);

// 0x578100
template
String ReflectRegistry::dump<CommPacketVote>(const CommPacketVote &value);

// 0x578a30
template
Result ReflectRegistry::read<CommPacketPreGameNotify>(Stream *pS, CommPacketPreGameNotify &value);

// 0x578ad0
template
Result ReflectRegistry::read<CommPacket>(Stream *pS, CommPacket &value);

// 0x578b70
template
Result ReflectRegistry::read<CommPacketChat>(Stream *pS, CommPacketChat &value);

// 0x578c10
template
Result ReflectRegistry::read<CommPacketChatGroup>(Stream *pS, CommPacketChatGroup &value);

// 0x578cb0
template
Result ReflectRegistry::read<CommPacketChecksum>(Stream *pS, CommPacketChecksum &value);

// 0x578d50
template
Result ReflectRegistry::read<CommPacketDropPlayer>(Stream *pS, CommPacketDropPlayer &value);

// 0x578df0
template
Result ReflectRegistry::read<CommPacketNotifySaving>(Stream *pS, CommPacketNotifySaving &value);

// 0x578e90
template
Result ReflectRegistry::read<CommPacketPing>(Stream *pS, CommPacketPing &value);

// 0x578f30
template
Result ReflectRegistry::read<CommPacketPlayerCommand>(Stream *pS, CommPacketPlayerCommand &value);

// 0x578fd0
template
Result ReflectRegistry::read<CommPacketPong>(Stream *pS, CommPacketPong &value);

// 0x579070
template
Result ReflectRegistry::read<CommPacketPreGameClientState>(Stream *pS, CommPacketPreGameClientState &value);

// 0x579110
template
Result ReflectRegistry::read<CommPacketPreGameHostState>(Stream *pS, CommPacketPreGameHostState &value);

// 0x5791b0
template
Result ReflectRegistry::read<CommPacketPreGameKickLocalPlayer>(Stream *pS, CommPacketPreGameKickLocalPlayer &value);

// 0x579250
template
Result ReflectRegistry::read<CommPacketResign>(Stream *pS, CommPacketResign &value);

// 0x5792f0
template
Result ReflectRegistry::read<CommPacketSpeedChange>(Stream *pS, CommPacketSpeedChange &value);

// 0x579390
template
Result ReflectRegistry::read<CommPacketSyncCmdCount>(Stream *pS, CommPacketSyncCmdCount &value);

// 0x579430
template
Result ReflectRegistry::read<CommPacketSyncTurn>(Stream *pS, CommPacketSyncTurn &value);

// 0x5794d0
template
Result ReflectRegistry::read<CommPacketVote>(Stream *pS, CommPacketVote &value);

// The instances below, one for every type of packet.
template <class T>
void CommHandler::registerHandler(unsigned char id, const char *name,
                                  void (CommHandler::*method)(const CommReceivedMessage &message, const T &packet), int flag)
{
    m_provider->m_handlers.Insert(new CommPacketHandlerMethod<T, CommHandler>(id, name, method, this, flag));
}

// 0x579570
template
void CommHandler::registerHandler<CommPacketPreGameNotify>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketPreGameNotify &packet), int flag);

// 0x5796d0
template
void CommHandler::registerHandler<CommPacket>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacket &packet), int flag);

// 0x579830
template
void CommHandler::registerHandler<CommPacketChat>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketChat &packet), int flag);

// 0x579990
template
void CommHandler::registerHandler<CommPacketChatGroup>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketChatGroup &packet), int flag);

// 0x579af0
template
void CommHandler::registerHandler<CommPacketChecksum>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketChecksum &packet), int flag);

// 0x579c50
template
void CommHandler::registerHandler<CommPacketDropPlayer>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketDropPlayer &packet), int flag);

// 0x579db0
template
void CommHandler::registerHandler<CommPacketNotifySaving>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketNotifySaving &packet), int flag);

// 0x579f10
template
void CommHandler::registerHandler<CommPacketPing>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketPing &packet), int flag);

// 0x57a070
template
void CommHandler::registerHandler<CommPacketPlayerCommand>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketPlayerCommand &packet), int flag);

// 0x57a1d0
template
void CommHandler::registerHandler<CommPacketPong>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketPong &packet), int flag);

// 0x57a330
template
void CommHandler::registerHandler<CommPacketPreGameClientState>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketPreGameClientState &packet), int flag);

// 0x57a490
template
void CommHandler::registerHandler<CommPacketPreGameHostState>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketPreGameHostState &packet), int flag);

// 0x57a5f0
template
void CommHandler::registerHandler<CommPacketPreGameKickLocalPlayer>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketPreGameKickLocalPlayer &packet),
    int flag);

// 0x57a750
template
void CommHandler::registerHandler<CommPacketResign>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketResign &packet), int flag);

// 0x57a8b0
template
void CommHandler::registerHandler<CommPacketSpeedChange>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketSpeedChange &packet), int flag);

// 0x57aa10
template
void CommHandler::registerHandler<CommPacketSyncCmdCount>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketSyncCmdCount &packet), int flag);

// 0x57ab70
template
void CommHandler::registerHandler<CommPacketSyncTurn>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketSyncTurn &packet), int flag);

// 0x57acd0
template
void CommHandler::registerHandler<CommPacketVote>(unsigned char id, const char *name,
    void (CommHandler::*method)(const CommReceivedMessage &message, const CommPacketVote &packet), int flag);

// The writes of the packets, which sendToPlayer calls.

// 0x57ae30
template
Result ReflectRegistry::write<CommPacketPreGameNotify>(Stream *pS, const CommPacketPreGameNotify &value);

// 0x57aed0
template
Result ReflectRegistry::write<CommPacket>(Stream *pS, const CommPacket &value);

// 0x57af70
template
Result ReflectRegistry::write<CommPacketChat>(Stream *pS, const CommPacketChat &value);

// 0x57b010
template
Result ReflectRegistry::write<CommPacketChatGroup>(Stream *pS, const CommPacketChatGroup &value);

// 0x57b0b0
template
Result ReflectRegistry::write<CommPacketChecksum>(Stream *pS, const CommPacketChecksum &value);

// 0x57b150
template
Result ReflectRegistry::write<CommPacketDropPlayer>(Stream *pS, const CommPacketDropPlayer &value);

// 0x57b1f0
template
Result ReflectRegistry::write<CommPacketNotifySaving>(Stream *pS, const CommPacketNotifySaving &value);

// 0x57b290
template
Result ReflectRegistry::write<CommPacketPing>(Stream *pS, const CommPacketPing &value);

// 0x57b330
template
Result ReflectRegistry::write<CommPacketPlayerCommand>(Stream *pS, const CommPacketPlayerCommand &value);

// 0x57b3d0
template
Result ReflectRegistry::write<CommPacketPong>(Stream *pS, const CommPacketPong &value);

// 0x57b470
template
Result ReflectRegistry::write<CommPacketPreGameClientState>(Stream *pS, const CommPacketPreGameClientState &value);

// 0x57b510
template
Result ReflectRegistry::write<CommPacketPreGameHostState>(Stream *pS, const CommPacketPreGameHostState &value);

// 0x57b5b0
template
Result ReflectRegistry::write<CommPacketPreGameKickLocalPlayer>(Stream *pS, const CommPacketPreGameKickLocalPlayer &value);

// 0x57b650
template
Result ReflectRegistry::write<CommPacketResign>(Stream *pS, const CommPacketResign &value);

// 0x57b6f0
template
Result ReflectRegistry::write<CommPacketSpeedChange>(Stream *pS, const CommPacketSpeedChange &value);

// 0x57b790
template
Result ReflectRegistry::write<CommPacketSyncCmdCount>(Stream *pS, const CommPacketSyncCmdCount &value);

// 0x57b830
template
Result ReflectRegistry::write<CommPacketSyncTurn>(Stream *pS, const CommPacketSyncTurn &value);


// 0x57b980, 0x57e220 (lambda)
// The comm handler is the one there is from here on. The file transfer
// registers its own packets' handlers with the provider; the game's packets
// follow, then the provider starts (the lobbies, the statistics, and the
// workshop, which validates the mods), and the comm handler listens to the
// players that leave the provider's lobby.
CommHandler::CommHandler(HWND window, TChat *chat)
    : m_window(window), m_chat(chat), m_provider(new TComm_Provider_Steam()), m_voteController(this),
      m_commandQueue(2000), m_commandCountSent(0), m_speedChangeTurn(0), unk_0xadc(false), unk_0xae0(1),
      m_frameTime(0), m_frames(-1), unk_0x1010(0), m_lastOfflineTime(0), m_lastNetworkCheckTime(0), m_connectionStallTime(0)
{
    s_instance = this;
    CommPacketHandlers *handlers = &m_provider->m_handlers;
    m_fileTransfer = std::make_unique<CommFileTransfer>(handlers, this);
    registerHandler<CommPacketPreGameClientState>(0x52, "PREGAMECLIENTSTATE",
                                                  &CommHandler::onPacketPreGameClientState, 0);
    registerHandler<CommPacketPreGameHostState>(0x5a, "PREGAMEHOSTSTATE", &CommHandler::onPacketPreGameHostState, 2);
    registerHandler<CommPacketPreGameNotify>(0x35, "PREGAME", &CommHandler::onPacketPreGameNotify, 0);
    registerHandler<CommPacketPreGameKickLocalPlayer>(0x6b, "PREGAME_KICKLOCALPLAYER",
                                                      &CommHandler::onPacketPreGameKickLocalPlayer, 0);
    registerHandler<CommPacketPing>(0x31, "PING", &CommHandler::onPacketPing, 0);
    registerHandler<CommPacketPong>(0x32, "PONG", &CommHandler::onPacketPong, 0);
    registerHandler<CommPacketPlayerCommand>(0x3e, "PLAYERCOMMAND", &CommHandler::onPacketPlayerCommand, 0);
    registerHandler<CommPacketChat>(0x43, "CHAT", &CommHandler::onPacketChat, 0);
    registerHandler<CommPacketChatGroup>(0x47, "CHATGROUP", &CommHandler::onPacketChatGroup, 0);
    registerHandler<CommPacketSyncTurn>(0x44, "ALL_DONE", &CommHandler::onPacketSyncTurn, 0);
    registerHandler<CommPacketSyncCmdCount>(0x4e, "ALL_DONE_CMD_CNT", &CommHandler::onPacketSyncCmdCount, 0);
    registerHandler<CommPacketDropPlayer>(0x4b, "KILL_PLAYER", &CommHandler::onPacketDropPlayer, 0);
    registerHandler<CommPacketChecksum>(0x4d, "CHECKSUM", &CommHandler::onPacketChecksum, 0);
    registerHandler<CommPacket>(0x57, "PAUSE", &CommHandler::onPacketPause, 0);
    registerHandler<CommPacketResign>(0x51, "IRESIGN", &CommHandler::onPacketIResign, 0);
    registerHandler<CommPacketSpeedChange>(0x53, "SPEEDCHANGE", &CommHandler::onPacketSpeedChange, 0);
    registerHandler<CommPacket>(0x55, "RESUME", &CommHandler::onPacketResume, 0);
    registerHandler<CommPacketVote>(0x56, "VOTE", &CommHandler::onPacketVote, 0);
    registerHandler<CommPacketNotifySaving>(0x73, "NOTIFY_SAVING", &CommHandler::onPacketNotifySaving, 0);
    registerHandler<CommPacket>(0x36, "LAUNCH_GAME", &CommHandler::onPacketLaunchGame, 0);
    m_provider->start(this, this);
    m_lobbyPlayerDropped.connect(&m_provider->m_matchmaking->m_playerDropped,
                                 [this](Tcomm_PlayerDroppedMessage message) { onLobbyPlayerDropped(message); });
    Reset();
}

// The inline constructors and the compiler's copies this file kept out of
// line (their classes' headers): what the registrations, the chats and the
// pregame states call.

// 0x57c0b0
KEPT_OUT_OF_LINE_CALLED(CommPacketChat::CommPacketChat);

// 0x57c160
KEPT_OUT_OF_LINE_CALLED(CommPacketHandlerBase::CommPacketHandlerBase);

// 0x57c210
// GameOptions' copy constructor, the compiler's.
KEPT_OUT_OF_LINE_CALLED(GameOptions::GameOptions);

// 0x57c5e0
// GameOptionsPlayer's copy constructor, the compiler's (+0x64 is the
// padding of its 8-byte alignment: not copied).
KEPT_OUT_OF_LINE_CALLED(GameOptionsPlayer::GameOptionsPlayer);

// 0x57c710
KEPT_OUT_OF_LINE_CALLED(CommPlayerName::CommPlayerName);

// The lists of callbacks' parts (engine/core/callback.h,
// engine/core/intrusivelist.h): the copies of every kind of callback fold
// into one, CallbackList<void>'s here.

// 0x57c810
template
Callback<void>::~Callback();

// 0x57c900 (a jump to RemoveAll)
template
IntrusiveList<Callback<void>, &Callback<void>::m_link>::~IntrusiveList();

// 0x57c910
template
CallbackList<void>::~CallbackList();

// 0x57ca40
// The options' players' array's destructor (GameOptions::mPlayerInfo, a
// std::array), kept out of line for the unwinding of the options' copy
// constructor (0x57c210).
KEPT_OUT_OF_LINE_CALLED(std::array<GameOptionsPlayer, 8>::~array);

// 0x57cb90
CommHandler::~CommHandler()
{
    Reset();
    if (m_provider != NULL)
        m_provider->vfunc_5();
    s_instance = NULL;
}

// The compiler's destructors of the members and of the packets, kept out
// of line for the unwinding or for the virtual tables (lever ec).

// 0x57c8a0
// Same 0.963: one unwind state number (the executable counts one more
// destructible part: 1 where this build stores 0); the calls and the
// stores are the executable's.
KEPT_OUT_OF_LINE_CALLED(CommPacketHandlerBase::~CommPacketHandlerBase);

// 0x57c9f0
KEPT_OUT_OF_LINE_CALLED(std::array<CommPacketPreGameClientState, 9>::~array);

// 0x57cdf0
// The vote controller's (+0xd8), the compiler's: its dialog's handle goes.
// (compare.py lists the call of the list's Remove as differing: it is
// 0x43c0e0, claimed in engine/core/handleobject.cpp.)
KEPT_OUT_OF_LINE_CALLED(CommHandlerVoteController::~CommHandlerVoteController);

// 0x57ce50
KEPT_OUT_OF_LINE_CALLED(CommPacketChat::~CommPacketChat);

// 0x57cea0
KEPT_OUT_OF_LINE_CALLED(CommPacketPlayerCommand::~CommPacketPlayerCommand);

// 0x57cef0
KEPT_OUT_OF_LINE_CALLED(CommPacketPreGameClientState::~CommPacketPreGameClientState);

// 0x57cf40
KEPT_OUT_OF_LINE_CALLED(CommPacketPreGameHostState::~CommPacketPreGameHostState);

// 0x57cf90
KEPT_OUT_OF_LINE_CALLED(CommPreGameHostState::~CommPreGameHostState);

// 0x57d030
KEPT_OUT_OF_LINE_CALLED(GameOptions::~GameOptions);

// 0x57d170
KEPT_OUT_OF_LINE_CALLED(GameOptionsPlayer::~GameOptionsPlayer);

// 0x57d210
KEPT_OUT_OF_LINE_CALLED(CommPlayerName::~CommPlayerName);

// 0x57d280
// The saved game's header's (savegamefileheader.h).
KEPT_OUT_OF_LINE_CALLED(SaveGameFileHeader::~SaveGameFileHeader);

// 0x57d2e0
// CommPacketPreGameClientState's copy assignment, the compiler's.
KEPT_OUT_OF_LINE_CALLED(CommPacketPreGameClientState::operator=);

// 0x57d350 (deleting)
// One copy for every packet's handler (the linker folded them).
KEPT_OUT_OF_LINE_CALLED(CommPacketHandler<CommPacketChat>::~CommPacketHandler);

// 0x57d3c0 (deleting)
KEPT_OUT_OF_LINE_CALLED(CommPacketHandlerMethod<CommPacketChat, CommHandler>::~CommPacketHandlerMethod);

// 0x57d430 (deleting)
KEPT_OUT_OF_LINE_CALLED(GameOptions::~GameOptions);

// 0x57d460 (deleting)
// Settings' (engine/reflect/pending.h), which the linker folded with
// MapLocationDropDownData's and PlayerMapInfo's.
KEPT_OUT_OF_LINE_CALLED(Settings::~Settings);

// 0x57d4c0
void CommHandler::AddToQueue(unsigned int turn, unsigned int count, const void *data, unsigned int size,
                             CommPlayerIndexIncludingGaia player, int unk)
{
    m_commandQueue.AddItem(turn, count, data, size, player, unk);
}

// The calls of the lists of callbacks (engine/core/callback.h); the
// lambdas' bodies fold into one (0x57e1e0).

// 0x57d4f0
bool CommHandler::AreOthersCaughtUp()
{
    if (!isMultiplayer())
        return false;
    if (m_gameHeld)
        return true;
    int behind = 0;
    if (g_syncLogger->FUN_0076bc60(15))
        g_syncLogger->FUN_0053ce20(__FILE__, 1171, 15, "Ack other players:");
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer &player = g_commPlayers.m_players.m_items[i];
        if (player.m_channel.pointer == NULL)
            continue;
        int lastTurnAck = player.unk_0x4;
        int state = player.m_state;
        bool isBehind = (unsigned int)lastTurnAck < m_turn && state != 2;
        if (isBehind)
            behind++;
        if (g_syncLogger->FUN_0076bc60(15))
            g_syncLogger->FUN_005787e0(__FILE__, 1186, 15,
                                       "  player[%d]: %s lastTurnAck=%d, currentTurn=%d, playerResigned=%s", i,
                                       isBehind ? "I AM BEHIND!!! -- " : "", lastTurnAck, (int)m_turn,
                                       state != 2 ? "no" : "yes");
    }
    return behind == 0;
}

// 0x57d640
template
void CallbackInvoker<void, const CommPlayerDroppedMessage &>::Call(const CommPlayerDroppedMessage &message);

// 0x57d740, 0x57e1e0 (lambda)
template
void CallbackInvoker<void>::Call();

// 0x57d830
template
Callback<void> *IntrusiveList<Callback<void>, &Callback<void>::m_link>::GetNext(Callback<void> *element);

// 0x57d8b0
template
void IntrusiveList<Callback<void>, &Callback<void>::m_link>::Append(Callback<void> *element);

// 0x57d850
CommProviderPlayers *CommHandler::GetProviderPlayers()
{
    return m_provider != NULL ? &m_provider->m_players : NULL;
}

// 0x57d860
int CommHandler::GetRandomSeed()
{
    if (!isMultiplayer()) {
        debug_srand(__FILE__, 0x5bb, TimeSystem::GetMilliseconds());
        m_hostState2.m_randomSeed = debug_rand(__FILE__, 0x5bd);
    }
    return m_hostState2.m_randomSeed;
}

// 0x57d900
bool CommHandler::IsHost()
{
    if (m_hostState2.m_gameOptions.pointer == NULL)
        return false;
    return m_hostState2.m_hostPlayerNumber.m_value == getLocalPlayerNumber().m_value;
}

// 0x57d930
int CommHandler::IsPlayerOutOfSync(CommPlayerIndexIncludingGaia player, int turn)
{
    return m_synchronize->isPlayerOutOfSync(player, turn);
}

// 0x57d950
void CommHandler::Pause(CommPlayerIndexIncludingGaia player)
{
    m_gameHeld = true;
    PostWindowMessage(0x17a2, player.m_value);
}

// 0x57d970
void CommHandler::PauseEnd(CommPlayerIndexIncludingGaia player)
{
    m_gameHeld = false;
    PostWindowMessage(0x17a3, player.m_value);
}

// 0x57d990
void CommHandler::PostWindowMessage(WPARAM wParam, LPARAM lParam)
{
    PostMessageW(m_window, WM_USER, wParam, lParam);
}

// 0x57d9b0
void CommHandler::PrepareLaunch()
{
    g_commPlayers.packPlayers();
    m_provider->m_matchmaking->vfunc_23();
}

// 0x57d9d0
void CommHandler::reportGameEnd(const GameEndReport &report)
{
    m_provider->m_stats->reportGameEnd(report);
}

// 0x57d9f0
// The provider's work comes every frame; in a multiplayer game first the
// network's when it has some. In a game the frame is counted and timed.
void CommHandler::ProcessFrame()
{
    IComm_Provider *provider = m_provider;
    if (!isMultiplayer()) {
        provider->vfunc_10();
        return;
    }
    if (provider->vfunc_8())
        m_provider->vfunc_9();
    m_provider->vfunc_10();
    if (m_state != 0) {
        m_frameTime = TimeSystem::GetMilliseconds();
        m_frames++;
        sendPings(false);
        if (m_state == 5)
            doLobbyCycle();
    }
}

// 0x57da70
template
void IntrusiveList<Callback<void>, &Callback<void>::m_link>::Remove(Callback<void> *element);

// 0x57dad0
template
void IntrusiveList<Callback<void>, &Callback<void>::m_link>::RemoveAll();

// 0x57db20
void CommHandler::RequestPause()
{
    if (!isMultiplayer()) {
        Pause(getLocalPlayerNumber());
        return;
    }
    sendToPlayer(2, CommPacket(0x57), false);
}

// 0x57db70
void CommHandler::RequestResume()
{
    if (!isMultiplayer()) {
        PauseEnd(getLocalPlayerNumber());
        return;
    }
    sendToPlayer(2, CommPacket(0x55), false);
}

// 0x57dbc0
void CommHandler::Reset()
{
    m_state = 0;
    m_dropSpectatorCommands = 1;
    m_desyncSavePath.m_storagePoint = StoragePoint::NONE;
    m_desyncSavePath.m_fileName.Clear(false);
    m_chat->ClearLines();
    PauseRequest::resetRequests();
    m_gameHeld = false;
    m_voteController.reset();
    setTurn(4, __FILE__, __LINE__); // :143
    m_lastTurnTime = 0;
    unk_0xadc = false;
    unk_0xae0 = 1;
    m_turnTimes.clear();
    m_turnStartTime = 0;
    m_commandQueue.FlushAll();
    m_speed = std::make_unique<CommSpeedControl>(this);
    m_synchronize = std::make_unique<RGE_Communications_Synchronize>(this);
    m_restoreFile = NULL;
    g_commPlayers.clear();
    m_hostState1.clear(0);
    m_hostState2.clear(0);
    m_clientConnect = NULL;
    m_commandCount = 0;
    m_turnCommandCount = 0;
    m_commandCountSent = 0;
    m_sentCommandCount = 0;
    if (m_provider != NULL) {
        m_provider->vfunc_11();
        m_provider->vfunc_16();
        m_provider->m_matchmaking->vfunc_6();
    }
    m_frameTime = 0;
    unk_0x1010 = 0;
    m_frames = -1;
    m_lastSaveTime = 0;
    m_lastOfflineTime = 0;
    m_connectionStallTime = 0;
    m_lastNetworkCheckTime = 0;
    unk_0x1020.Clear(false);
}

// 0x57df70
void CommHandler::SendSpeedChange(unsigned int bufferFrames, unsigned int frameSizeMsec)
{
    if (IsHost() && isMultiplayer()) {
        sendToEveryone(CommPacketSpeedChange(bufferFrames, frameSizeMsec, m_turn + 2), false);
        m_speedChangeTurn = m_turn + 2;
    }
}

// 0x57dfe0
void CommHandler::logSpeedSet(int value)
{
    m_speed->logSpeedSet(value);
}

// 0x57dff0
void CommHandler::StartStats()
{
    m_provider->m_stats->vfunc_4();
    if (m_commandLog.m_replaying)
        return;
    if (m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() == 0)
        m_provider->m_stats->vfunc_8();
    m_provider->m_stats->vfunc_13();
}

// 0x57e040
void CommHandler::FUN_0057e040(int value)
{
    m_synchronize->FUN_005aefd0(value);
    m_synchronize->FUN_004c8ad0(value);
}

// 0x57e070
int CommHandler::TogglePause()
{
    if (isHoldingGame()) {
        RequestResume();
        return 1;
    }
    RequestPause();
    return 1;
}

// 0x57df50
void CommHandler::sendToHost(const CommPacketPreGameClientState &packet)
{
    sendToPlayer(getHostSteamId(), packet, true);
}

// 0x57e300
// 0.896: the calls, their arguments, the tests and the stores match; the
// executable sets the packet's sequence, command, turn and count before
// the vector's own zeroing (as a constructor would, after the object's
// value-initializing zero fill), and its inlined vector::assign keeps the
// allocation's own length check, which this build folds; the frame slots
// differ. Two attempts.
void CommHandler::addCommand(void *command, unsigned int size, int unk, WorldPlayerIndexIncludingGaia player,
                             bool reliable)
{
    const char *bytes = (const char *)command;
    bool computer = false;
    if (!(player == g_nullWorldPlayerIndex) && player.m_value < 9
        && g_game->world->m_players[player.m_value]->m_index != 0)
        computer = g_game->world->m_players[player.m_value]->getFirstCommPlayer().pointer->getHumanity() == 4;
    bool spectator = g_commPlayers.getLocalPlayer()->isSpectator();
    if (!computer && spectator && m_dropSpectatorCommands == 1 && !(bytes[0] == 'g' ? bytes[1] == 8 : bytes[0] == ' '))
        return;
    if (isSinglePlayer()) {
        unsigned int count = m_commandCount;
        unsigned int turn = m_turn + 2;
        AddToQueue(turn, count, command, size, getLocalPlayerNumber(), unk);
    }
    CommPacketPlayerCommand packet = CommPacketPlayerCommand();
    packet.m_sequenceNum = DAT_00af1ef0++;
    packet.m_command = 0x3e;
    packet.m_executeOnTurn = m_turn + 2;
    packet.m_execWorldTime = m_commandCount;
    m_commandCount++;
    m_turnCommandCount++;
    packet.m_commandData.assign(bytes, bytes + size);
    sendToEveryone(packet, reliable);
}

// 0x57e550
void CommHandler::applyChatGroups()
{
    if (m_chat != NULL) {
        CommPlayerIndexIncludingGaia number = getLocalPlayerNumber();
        if (number.m_value != g_nullCommPlayerIndexIncludingGaia.m_value && number.m_value < 9)
            m_chatGroups.applyToChat(number, m_chat);
    }
}

// 0x57e5a0
void CommHandler::checkConnection()
{
    DWORD flags = 0;
    unsigned int now = TimeSystem::GetMilliseconds();
    if (!InternetGetConnectedState(&flags, 0))
        m_lastOfflineTime = now;
    if (m_lastNetworkCheckTime != 0) {
        if (now - m_lastNetworkCheckTime >= 15000) {
            m_connectionStallTime = now;
        }
        else if (m_connectionStallTime != 0 && now - m_connectionStallTime > 45000) {
            bool lost = hasPeerDisconnected();
            m_lastNetworkCheckTime = now;
            if (!lost)
                m_connectionStallTime = 0;
            return;
        }
    }
    m_lastNetworkCheckTime = now;
}

// 0x57e650
bool CommHandler::adoptedClientStateDiffers(const CommPacketPreGameClientState &state,
                                            const CommPacketPreGameClientState &other)
{
    CommPacketPreGameClientState adopted(state);
    if (adopted.m_isInLobby != other.m_isInLobby)
        return false;
    adopted.m_isReady = other.m_isReady;
    adopted.m_fileTransferStatuses = other.m_fileTransferStatuses;
    adopted.m_civilizationId = other.m_civilizationId;
    adopted.m_scenarioPlayerIndex = other.m_scenarioPlayerIndex;
    adopted.m_teamIndex = other.m_teamIndex;
    return adopted != other;
}

// 0x57e760
// 0.895 (the adopted state read again by its index
// for the test and the whole copy, lever m): the copies, the calls and the
// tests match in order; this build keeps one more frame slot and other
// registers. Layout only.
bool CommHandler::adoptedHostStateDiffers(const CommPacketPreGameHostState &state,
                                          const CommPacketPreGameHostState &other)
{
    CommPacketPreGameHostState adopted(state);
    for (int i = 0; i < 9; i++) {
        CommPacketPreGameClientState &mine = adopted.m_preGameHostState.m_preGameClientStates[i];
        const CommPacketPreGameClientState &theirs = other.m_preGameHostState.m_preGameClientStates[i];
        if (adopted.m_preGameHostState.m_preGameClientStates[i].m_isInLobby != theirs.m_isInLobby) {
            adopted.m_preGameHostState.m_preGameClientStates[i] = theirs;
        }
        else {
            mine.m_isReady = theirs.m_isReady;
            mine.m_fileTransferStatuses = theirs.m_fileTransferStatuses;
            mine.m_civilizationId = theirs.m_civilizationId;
            mine.m_scenarioPlayerIndex = theirs.m_scenarioPlayerIndex;
            mine.m_teamIndex = theirs.m_teamIndex;
        }
    }
    GameOptions *theirOptions = other.m_preGameHostState.m_gameOptions.pointer;
    GameOptions *myOptions = adopted.m_preGameHostState.m_gameOptions.pointer;
    myOptions->setPlayerCount(ScenarioPlayerIndexNoGaia(theirOptions->mNumPlayersExcludingGaia));
    for (int i = 0; i < 8; i++)
        myOptions->mPlayerInfo[i] = theirOptions->mPlayerInfo[i];
    myOptions->mGameTitle = other.m_preGameHostState.m_gameOptions.pointer->mGameTitle;
    return adopted.m_preGameHostState != other.m_preGameHostState;
}

// 0x57ea40
void CommHandler::adoptNextHost(CommPlayer *host)
{
    unsigned int index = host->m_index.m_value;
    CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
    CommPlayer *next = NULL;
    for (unsigned int i = index + 1; i < count.m_value;) {
        CommPlayer *player = &g_commPlayers.m_players.m_items[i];
        i++;
        if (player->isPeer()) {
            m_hostState2.m_hostPlayerNumber = CommPlayerIndexIncludingGaia(i);
            next = player;
            break;
        }
    }
    if (next == NULL) {
        for (unsigned int i = 0; i < index; i++) {
            CommPlayer *player = &g_commPlayers.m_players.m_items[i];
            if (player->isPeer()) {
                next = player;
                break;
            }
        }
        if (next == NULL)
            return;
    }
    m_hostState2.m_hostPlayerNumber = CommPlayerIndexIncludingGaia(next->m_index.m_value + 1);
    std::vector<WorldPlayer *> computers = g_game->world->getComputerPlayers();
    for (unsigned int i = 0; i < computers.size(); i++)
        computers[i]->setupAiOnHost();
}

// 0x57ebc0
// 0.923 (0.839 with a range for): the calls, arguments and tests
// match; the executable keeps the turn in a register (frame only).
void CommHandler::advanceCleanTurnCmds(unsigned int turn)
{
    if (g_syncLogger->FUN_0076bc60(15))
        g_syncLogger->FUN_0053d540(__FILE__, 1325, 15, "cleanup commands for turn %d", +turn);
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer &player = g_commPlayers.m_players.m_items[i];
        if (player.m_channel.pointer != NULL)
            player.cleanTurnCmds(turn);
    }
}

// 0x43a3d0 (folded with the game's other empty functions of one argument)
void CommHandler::FUN_0043a3d0(bool value)
{
}

// 0x57ec30
void CommHandler::afterPlayerLeft(CommPlayer *player)
{
    player->clear();
    if (m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() == 0)
        player->openSlot();
    sendHostState();
}

// 0x57ec60
void CommHandler::applyGameOptions(const ref_ptr<GameOptions> &options, const ref_ptr<GameFileInfo> &restoreFile,
                                   bool keepPlayers)
{
    options.pointer->makeValid();
    if (restoreFile.pointer != NULL
        && static_cast<SaveGameFileInfo *>(restoreFile.pointer)->getSaveGameExtension()->getSaveFileType() == 2) {
        m_hostState2.m_gameOptions = options;
        m_state = 7;
        return;
    }
    GameOptions *gameOptions = options.pointer;
    if (gameOptions->mMultiPlayerKind == 0) {
        m_state = restoreFile.pointer != NULL ? 1 : 2;
        m_hostState2.m_gameOptions = options;
        m_hostState2.m_hostPlayerNumber = getLocalPlayerNumber();
        if (!keepPlayers) {
            GameOptions *hostOptions = m_hostState2.m_gameOptions.pointer;
            GameOptionsPlayer &player = hostOptions->mPlayerInfo[getLocalPlayerIndex().m_value];
            PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
            String name = profiles->m_profiles[profiles->m_current].pointer->m_name;
            if (name.Length() == 0 || (name.Length() == 7 && _strnicoll(name.cString(), "default", 7) == 0))
                name = m_provider->getPersonaName(0);
            player.setHumanPlayer(m_provider->getLocalSteamId(), name);
        }
    }
    else {
        unsigned int index = 0;
        gameOptions->findPlayerBySteamId(getLocalSteamId(), &index);
        m_hostState2.m_gameOptions = options;
        if (restoreFile.pointer != NULL) {
            GameFileInfo *file = restoreFile.pointer;
            unsigned int crc;
            letGo(file->m_path.getCrc32(&crc));
            m_hostState2.setRestoreGameUniqueFile(UniqueFile(file->m_path, crc));
            m_restoreFile = restoreFile;
        }
        m_hostState2.m_hostPlayerNumber = CommPlayerIndexIncludingGaia(index + 1);
        m_hostState2.m_randomSeed = g_baseGame->getRandomSeedGame();
        m_hostState1 = m_hostState2;
        if (restoreFile.pointer != NULL)
            g_commPlayers.packPlayers();
    }
}

// 0x57efb0
// TODO(decomp): SaveGameFileHeader's constructor (0x5e60b0) is called after the
// object is zeroed, as for a class whose default constructor is the
// compiler's; the placeholder declares one of its own.
SaveGameFileHeader CommHandler::createSaveGameHeader()
{
    SaveGameFileHeader settings;
    settings.m_gameOptions = getGameOptions();
    settings.m_randomSeed = m_hostState2.m_randomSeed;
    return settings;
}

// 0x57f060
void CommHandler::resetForNewGame()
{
    Reset();
}

// 0x57f070
// A game that is not a multiplayer one has a turn of the time that passed
// (-1), unless the handler holds the game; its records and checks are made
// and not used. A multiplayer game's turn waits for the buffer, the players
// and the votes, and returns the pace's time of the turn.
// 0.884 (the +x log arguments): the calls, their
// arguments and the tests match in order; the frame
// is laid out otherwise (the records' array and the totals), and this build
// keeps the ring's index in a register across the store where the
// executable reads it again (and divides by 20 where it multiplies).
unsigned int CommHandler::doInGameCycle()
{
    SyncChecksums records[8];
    if (!isMultiplayer()) {
        g_syncLogger->FUN_0076ce60(2);
        g_syncLogger->FUN_0076c0f0(m_turn);
        CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
        for (unsigned int i = 1; i <= count.m_value; i++)
            records[i - 1] = m_synchronize->getPlayerChecksums(CommPlayerIndexIncludingGaia(i));
        m_synchronize->getWorldChecksum();
        m_synchronize->getVisibilityChecksum();
        setTurn(m_turn + 1, __FILE__, 611);
        if (m_gameHeld)
            return 0;
        return 0xffffffff;
    }
    if (g_syncLogger->FUN_0076bc60(0xf))
        m_provider->vfunc_7();
    sendSyncTurn(m_turn + 2);
    checkConnection();
    if (m_synchronize->isTurnChecked(m_turn)) {
        SyncChecksums total;
        total.m_playerChecksum = 0;
        total.m_positionChecksum = 0;
        total.m_actionChecksum = 0;
        CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
        for (unsigned int i = 1; i <= count.m_value; i++) {
            SyncChecksums record = m_synchronize->getPlayerChecksums(CommPlayerIndexIncludingGaia(i));
            total.m_actionChecksum += record.m_actionChecksum;
            records[i - 1] = record;
            total.m_playerChecksum += record.m_playerChecksum;
            total.m_positionChecksum += record.m_positionChecksum;
        }
        int checksum = m_synchronize->getWorldChecksum();
        int flags = m_synchronize->getVisibilityChecksum();
        m_synchronize->submitTurnChecksums(m_turn, &total, checksum, flags);
    }
    if (m_speed->getBufferFramesRemaining() != 0 && m_turn > 6) {
        unsigned int time = m_speed->takeBufferFrame(m_turn);
        if (g_syncLogger->FUN_0076bc60(0x14)) {
            unsigned int remaining = m_speed->getBufferFramesRemaining();
            g_syncLogger->FUN_00578400(__FILE__, 677, 0x14, "doInGameCycle: return %d (bufferFramesRemaining=%d)", +time,
                                       remaining);
        }
        return time;
    }
    if (m_turnStartTime == 0)
        m_turnStartTime = TimeSystem::GetMilliseconds();
    sendSyncCmdCount();
    if (!isNextTurnReady() && TimeSystem::GetMilliseconds() - unk_0x1010 <= 5000)
        return 0;
    unsigned int now = TimeSystem::GetMilliseconds();
    unk_0x1010 = now;
    if (!m_voteController.canTurnProceed()) {
        m_speed->FUN_005ac420();
        m_speed->restartFrameTimer();
        return 0;
    }
    m_lastTurnTime = now;
    if (m_gameHeld)
        return 0;
    if (m_turn > 6) {
        advanceCleanTurnCmds(m_turn);
        if (m_turn == 7)
            m_provider->m_matchmaking->vfunc_6();
    }
    if (m_speedChangeTurn != 0 && (unsigned int)m_speedChangeTurn <= m_turn + 1)
        m_speedChangeTurn = 0;
    m_speed->takeBufferFrame(m_turn);
    m_speed->startTurn();
    setTurn(m_turn + 1, __FILE__, 742);
    if (IsHost()) {
        unsigned int granularity;
        unsigned int bufferFrames;
        m_speed->adjustSpeed(&granularity, &bufferFrames, 1);
    }
    g_syncLogger->FUN_0076ce60(2);
    g_syncLogger->FUN_0076c0f0(m_turn);
    m_turnCommandCount = 0;
    m_commandCountSent = 0;
    m_sentCommandCount = 0;
    m_turnTimes.m_times[m_turnTimes.m_next] = TimeSystem::GetMilliseconds() - m_turnStartTime;
    m_turnTimes.m_next = (m_turnTimes.m_next + 1) % 20;
    m_turnStartTime = 0;
    resignPlayersAtTurn(m_turn);
    unsigned int time = m_speed->adjustGranularity();
    if (g_syncLogger->FUN_0076bc60(0x14))
        g_syncLogger->FUN_0053d540(__FILE__, 771, 0x14, "doInGameCycle: return %d - buffer granularity adjusted",
                                   +time);
    return time;
}

// 0x57f4e0
void CommHandler::doLobbyCycle()
{
    m_fileTransfer->update();
    if (IsHost()) {
        sendHostStateIfChanged();
        CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
        for (unsigned int i = 0; i < count.m_value; i++) {
            CommPlayer *player = &g_commPlayers.m_players.m_items[i];
            if (player->hasTimedOut(20000))
                kickPlayer(player, (CommPlayerDroppedReason)0);
        }
    }
}

// 0x57f570
CommPlayer *CommHandler::findJoiningPlayer(unsigned long long steamId)
{
    if (m_state == 5) {
        if (m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0) {
            for (unsigned int i = 0; i < 8; i++) {
                CommPlayer *player = &g_commPlayers.m_players.m_items[i];
                if (player->getReservedSteamId() == steamId) {
                    if (!player->isInLobby())
                        return player;
                    return NULL;
                }
            }
        }
        else {
            for (unsigned int i = 0; i < 8; i++) {
                CommPlayer *player = &g_commPlayers.m_players.m_items[i];
                if (player->isOpen())
                    return player;
            }
        }
    }
    return NULL;
}

// CommPacketHandler<T>'s slots 3 and 2 (commpackethandler.h), one for every
// type of packet.

// 0x57f650
template
String CommPacketHandler<CommPacketPreGameNotify>::dumpPacket(const char *data, unsigned int size);

// 0x57f800
template
String CommPacketHandler<CommPacket>::dumpPacket(const char *data, unsigned int size);

// 0x57f9b0
template
String CommPacketHandler<CommPacketChat>::dumpPacket(const char *data, unsigned int size);

// 0x57fbb0
template
String CommPacketHandler<CommPacketChatGroup>::dumpPacket(const char *data, unsigned int size);

// 0x57fd70
template
String CommPacketHandler<CommPacketChecksum>::dumpPacket(const char *data, unsigned int size);

// 0x57ff20
template
String CommPacketHandler<CommPacketDropPlayer>::dumpPacket(const char *data, unsigned int size);

// 0x5800d0
template
String CommPacketHandler<CommPacketNotifySaving>::dumpPacket(const char *data, unsigned int size);

// 0x580280
template
String CommPacketHandler<CommPacketPing>::dumpPacket(const char *data, unsigned int size);

// 0x580430
template
String CommPacketHandler<CommPacketPlayerCommand>::dumpPacket(const char *data, unsigned int size);

// 0x580610
template
String CommPacketHandler<CommPacketPong>::dumpPacket(const char *data, unsigned int size);

// 0x5807c0
template
String CommPacketHandler<CommPacketPreGameClientState>::dumpPacket(const char *data, unsigned int size);

// 0x5809a0
template
String CommPacketHandler<CommPacketPreGameHostState>::dumpPacket(const char *data, unsigned int size);

// 0x580bc0
template
String CommPacketHandler<CommPacketPreGameKickLocalPlayer>::dumpPacket(const char *data, unsigned int size);

// 0x580d70
template
String CommPacketHandler<CommPacketResign>::dumpPacket(const char *data, unsigned int size);

// 0x580f20
template
String CommPacketHandler<CommPacketSpeedChange>::dumpPacket(const char *data, unsigned int size);

// 0x5810d0
template
String CommPacketHandler<CommPacketSyncCmdCount>::dumpPacket(const char *data, unsigned int size);

// 0x581280
template
String CommPacketHandler<CommPacketSyncTurn>::dumpPacket(const char *data, unsigned int size);

// 0x581430
template
String CommPacketHandler<CommPacketVote>::dumpPacket(const char *data, unsigned int size);

// 0x5815e0
template
String CommPacketHandler<CommPacketPreGameNotify>::describePacket(const char *data, unsigned int size);

// 0x581790
template
String CommPacketHandler<CommPacket>::describePacket(const char *data, unsigned int size);

// 0x581940
template
String CommPacketHandler<CommPacketChat>::describePacket(const char *data, unsigned int size);

// 0x581b40
template
String CommPacketHandler<CommPacketChatGroup>::describePacket(const char *data, unsigned int size);

// 0x581d00
template
String CommPacketHandler<CommPacketChecksum>::describePacket(const char *data, unsigned int size);

// 0x581eb0
template
String CommPacketHandler<CommPacketDropPlayer>::describePacket(const char *data, unsigned int size);

// 0x582060
template
String CommPacketHandler<CommPacketNotifySaving>::describePacket(const char *data, unsigned int size);

// 0x582210
template
String CommPacketHandler<CommPacketPing>::describePacket(const char *data, unsigned int size);

// 0x5823c0
template
String CommPacketHandler<CommPacketPlayerCommand>::describePacket(const char *data, unsigned int size);

// 0x5825a0
template
String CommPacketHandler<CommPacketPong>::describePacket(const char *data, unsigned int size);

// 0x582750
template
String CommPacketHandler<CommPacketPreGameClientState>::describePacket(const char *data, unsigned int size);

// 0x582930
template
String CommPacketHandler<CommPacketPreGameHostState>::describePacket(const char *data, unsigned int size);

// 0x582b50
template
String CommPacketHandler<CommPacketPreGameKickLocalPlayer>::describePacket(const char *data, unsigned int size);

// 0x582d00
template
String CommPacketHandler<CommPacketResign>::describePacket(const char *data, unsigned int size);

// 0x582eb0
template
String CommPacketHandler<CommPacketSpeedChange>::describePacket(const char *data, unsigned int size);

// 0x583060
template
String CommPacketHandler<CommPacketSyncCmdCount>::describePacket(const char *data, unsigned int size);

// 0x583210
template
String CommPacketHandler<CommPacketSyncTurn>::describePacket(const char *data, unsigned int size);

// 0x5833c0
template
String CommPacketHandler<CommPacketVote>::describePacket(const char *data, unsigned int size);

// 0x57f600
// 0.906 (safebuffers on the template, lever ax: this build
// would guard the copy of the element whose address goes to the function,
// the executable does not): this build keeps that copy in the argument's
// slot, the executable in a local of its own; layout only.
template
void IntrusiveList<Callback<void>, &Callback<void>::m_link>::ForEach(const std::function<void(Callback<void> *&)> &function);

// 0x583760
// In state 8 (a replay) the commands come from the command log: a failure
// to read one ends the replay (after a message for record 2) and tells the
// handler's +0x34 list. Otherwise from the queue (in any order in state 3,
// else those of the turn), each written into a recording; a failure to
// write ends the recording, with a message.
void *CommHandler::getNextCommand()
{
    void *command = NULL;
    int size = 1;
    if (m_state == 8) {
        int record = m_commandLog.getCommand(&command, &size);
        if (record == 1)
            return command;
        if (record == 2) {
            ScreenPanel *top = g_screenStack->getTop();
            if (top != NULL)
                top->popupOKDialog(localizedText(0x2336), NULL, std::function<void()>());
        } else if (record == 0) {
            CallbackInvoker<void>(&m_replayEnded).Call();
            return command;
        } else if (record == 4) {
            return command;
        }
        m_commandLog.stopReplay();
        CallbackInvoker<void>(&m_replayEnded).Call();
        return command;
    }
    if (m_state == 3)
        command = m_commandQueue.GetNextItemUnordered(&size);
    else
        command = m_commandQueue.GetNextItemOrdered(m_turn, &size);
    if (command != NULL && m_commandLog.m_recording) {
        if (m_commandLog.recordCommand(command, size, g_game->world.get()->m_worldTime) == 0) {
            m_commandLog.stopRecord();
            ScreenPanel *top = g_screenStack->getTop();
            if (top != NULL)
                top->popupOKDialog(localizedText(0x2333), NULL, std::function<void()>());
        }
    }
    return command;
}

// 0x583570
// 0.77: the loads, the clamp and the rounding match; the executable's
// unrolled loop picks the larger of each pair with alternating tests
// (cmova, cmovbe), this build's with one form. Three attempts (std::max
// either way round, a plain test).
unsigned int CommTurnTimes::getLongestTimeCode()
{
    unsigned int longest = 0;
    for (int i = 0; i < 20; i++)
        longest = (std::max)(longest, m_times[i]);
    return ((std::min)((std::max)(0u, longest), 200u) + 5) / 10;
}

// 0x5835e0
// The states looked up in a temporary array (isOneOf: no stack cookie, as
// the executable has; 0.714 to exact).
bool CommHandler::isGameUnderway()
{
    if (isOneOf(m_state, {3, 6, 8})) {
        if (!isMultiplayer())
            return true;
        return m_turn >= 6;
    }
    return false;
}

// 0x583640
const ref_ptr<GameOptions> &CommHandler::getGameOptions()
{
    return m_hostState2.m_gameOptions;
}

// 0x583650
CommPlayerIndexExcludingGaia CommHandler::getHostPlayerIndex()
{
    return CommPlayerIndexExcludingGaia(m_hostState2.m_hostPlayerNumber.m_value - 1);
}

// 0x583670
CommPlayerIndexIncludingGaia CommHandler::getHostPlayerNumber()
{
    return m_hostState2.m_hostPlayerNumber;
}

// 0x583690
unsigned long long CommHandler::getHostSteamId()
{
    GameOptions *options = m_hostState2.m_gameOptions.pointer;
    if (options == NULL)
        return 0;
    return options->mPlayerInfo[m_hostState2.m_hostPlayerNumber.m_value - 1].mSteamId;
}

// 0x5836c0
CommPlayerIndexExcludingGaia CommHandler::getLocalPlayerIndex()
{
    return CommPlayerIndexExcludingGaia(getLocalPlayerNumber().m_value - 1);
}

// 0x5836e0
CommPlayerIndexIncludingGaia CommHandler::getLocalPlayerNumber()
{
    if (!isMultiplayer())
        return g_offlineLocalPlayerNumber;
    GameOptions *options = m_hostState2.m_gameOptions.pointer;
    for (unsigned int i = 0; i < 8; i++) {
        if (options->mPlayerInfo[i].mSteamId == getLocalSteamId())
            return CommPlayerIndexIncludingGaia(i + 1);
    }
    return g_nullCommPlayerIndexIncludingGaia;
}

// 0x583750
unsigned long long CommHandler::getLocalSteamId()
{
    return m_provider->getLocalSteamId();
}

// 0x583960
CommPlayer *CommHandler::getPlayer(CommPlayerIndexExcludingGaia index)
{
    return &g_commPlayers.m_players.m_items[index.m_value];
}

// 0x583980
CommPlayer *CommHandler::getPlayer(CommPlayerIndexIncludingGaia number)
{
    return &g_commPlayers.m_players.m_items[number.m_value - 1];
}

// 0x5839a0
// 0.89: the frame only (the locals' places, and this build zeroes the text
// "Gaia" before constructing it). Gaia's name is copied in, not moved: the
// executable calls String's copy assignment (0x432970).
CommPlayerName CommHandler::getPlayerName(CommPlayerIndexIncludingGaia number)
{
    if (number.m_value == g_nullCommPlayerIndexIncludingGaia.m_value)
        return CommPlayerName(String(""), String(), String());
    if (number.m_value == 0) {
        CommPlayerName name((String()), String(), String());
        String gaia("Gaia");
        name.m_name = gaia;
        return name;
    }
    return g_commPlayers.m_players.m_items[number.m_value - 1].getDisplayName(0);
}

// 0x583c30
int CommHandler::getState()
{
    return m_state;
}

// 0x583c40
bool CommHandler::hasPeerDisconnected()
{
    CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
    for (unsigned int i = 0; i < count.m_value; i++) {
        CommPlayer &player = g_commPlayers.m_players.m_items[i];
        if (player.isPeer() && !player.isLocal() && player.m_channel.pointer != NULL
            && player.getChannel()->getState() != 1)
            return true;
    }
    return false;
}

// 0x583cd0
bool CommHandler::isMultiplayer()
{
    return isOneOf(m_state, {4, 5, 6});
}

// 0x583d10
// 0.896: the calls, their arguments, the tests and the log's order match;
// the executable keeps the queue's address and the player's number in
// other registers and frame slots.
// TODO(decomp): the missing SPEEDCHANGE is looked for only when a player's
// count was missing or different (a loop that ran to its end with every
// count right returns at once), as the executable does.
bool CommHandler::isNextTurnReady()
{
    bool ready = true;
    unsigned int next = m_turn + 1;
    if (m_turn < 6)
        return true;
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer *player = &g_commPlayers.m_players.m_items[i];
        if (!player->isPeer() || player->isLocal() || player->m_channel.pointer == NULL
            || player->getChannel()->getState() != 1)
            continue;
        unsigned int expected;
        if (!player->getTurnCmds(next, &expected)) {
            if (g_syncLogger->FUN_0076bc60(15))
                g_syncLogger->FUN_00578400(__FILE__, 0x4e5, 15,
                                           "    ASSERT: We Don't have player:%d(CommPlayerIndexIncludingGaia) "
                                           "syncturn event for turn %d! We would have desynched now!",
                                           player->m_index.m_value + 1, next);
        } else {
            if (m_commandQueue.countItems(next, player->getIndexIncludingGaia()) == expected)
                continue;
            int count = m_commandQueue.countItems(next, player->getIndexIncludingGaia());
            if (g_syncLogger->FUN_0076bc60(15))
                g_syncLogger->FUN_005781d0(
                    __FILE__, 0x4ee, 15,
                    "    ******ALERT*******: We got commands=%d for turn=%d for Player=%d. Expected %d cmds!", count,
                    next, player->m_index.m_value + 1, expected);
        }
        ready = false;
        if (!g_syncLogger->FUN_0076bc60(15))
            break;
    }
    if (!ready && !IsHost() && next == (unsigned int)m_speedChangeTurn && (unsigned int)m_speed->m_pendingChangeTurn != next) {
        if (g_syncLogger->FUN_0076bc60(15))
            g_syncLogger->FUN_0053d540(__FILE__, 0x500, 15,
                                       "    ******ALERT*******: I didn't get CommPacketSpeedChange for turn=%d from Host.",
                                       next);
        ready = false;
    }
    return ready;
}

// 0x583f00
bool CommHandler::isHoldingGame()
{
    return m_gameHeld;
}

// 0x583f10
bool CommHandler::isSinglePlayer()
{
    return isOneOf(m_state, {1, 2, 3});
}

// 0x583f50
void CommHandler::kickPlayer(CommPlayer *player, CommPlayerDroppedReason reason)
{
    sendToPlayer(player->getOnlineId(), CommPacketPreGameKickLocalPlayer(reason), true);
    m_provider->m_matchmaking->kickMember(player->getOnlineId(), reason);
    afterPlayerLeft(player);
}

// 0x583fc0
void CommHandler::startGameState()
{
    if (m_state == 7) {
        m_state = 8;
        return;
    }
    g_syncLogger->FUN_0076a4c0(1);
    if (isOneOf(m_state, {1, 2})) {
        m_state = 3;
    } else if (m_state == 5) {
        bool host = IsHost();
        if (host) {
            PrepareLaunch();
            sendHostState();
        }
        m_state = 6;
        m_lastTurnTime = TimeSystem::GetMilliseconds();
        if (host)
            sendToPlayer(1, CommPacket(0x36), true);
    }
}

// 0x584090
void CommHandler::executeSaveCommand(bool restore, CommPlayerIndexIncludingGaia player)
{
    if (m_commandLog.m_replaying) {
        debug_srand(__FILE__, 0xa65, debug_rand(__FILE__, 0xa64));
        return;
    }
    if (g_game->getViewedPlayer()->m_gameStatus != 0) {
        if (!restore)
            debug_srand(__FILE__, 0xa6e, debug_rand(__FILE__, 0xa6d));
        return;
    }
    if (!restore) {
        m_lastSaveTime = TimeSystem::GetMilliseconds();
        saveNotifyingOthers();
    } else {
        m_voteController.requestRestoreSave(player);
    }
}

// 0x584140
// Its lambda's std::function members are 0x57e160 and 0x57e240 (the
// standard library's).
bool CommHandler::vfunc_1(const ref_ptr<CommSendFile> &file)
{
    return CallbackInvoker<bool, const ref_ptr<CommSendFile> &>(&m_fileOffered).CallForAnswer(file);
}

// 0x584250
void CommHandler::hostGame()
{
    m_state = 5;
    g_commPlayers.getLocalPlayer()->m_channel = m_provider->FUN_005bbc50().pointer;
}

// 0x5842f0
void CommHandler::joinGame(unsigned long long hostSteamId)
{
    m_state = 4;
    m_clientConnect = m_provider->FUN_005bafe0(hostSteamId);
}

// 0x5843c0
GameOptions *CommHandler::vfunc_0()
{
    return getGameOptions().pointer;
}

// 0x5843d0
String *CommHandler::vfunc_2()
{
    return &unk_0x1020;
}

// 0x5843e0
ref_ptr<GameFileInfo> *CommHandler::vfunc_1()
{
    return &m_restoreFile;
}

// 0x5843f0
bool CommHandler::vfunc_3()
{
    return IsHost();
}

// 0x584400
bool CommHandler::vfunc_4()
{
    return m_state == 5;
}

// 0x584410
// 0.898 for the frame only: this build copies the message passed by
// value (16 bytes) into its frame first, the executable reads it in place
// (two attempts: packing the class did not change it); calls and tests
// match.
void CommHandler::onLobbyPlayerDropped(Tcomm_PlayerDroppedMessage message)
{
    if (m_state != 5)
        return;
    CommPlayer *player = g_commPlayers.getPlayerOfSteamId(message.m_steamId);
    if (player == NULL)
        return;
    CommPlayerDroppedMessage dropped(message.m_reason, player);
    if (IsHost()) {
        afterPlayerLeft(player);
        sendHostState();
    }
    CallbackInvoker<void, const CommPlayerDroppedMessage &>(&m_playerDropped).Call(dropped);
}

// 0x5844a0
// The packet's bytes are put in a stream that is not read.
void CommHandler::onPacketChat(const CommReceivedMessage &message, const CommPacketChat &packet)
{
    MemoryReadStream stream(message.m_data, message.m_size);
    if (packet.m_pregameOnly && m_state != 5)
        return;
    if (packet.m_destinationMap.m_players[getLocalPlayerNumber().m_value])
        m_chat->addMessage(getPlayerName(packet.m_commPlayerFrom).m_name.cString(), packet.m_message.cString(),
                             packet.m_commPlayerFrom, 0, 0, 0);
    int taunt = atoi(packet.m_message.cString());
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer &player = g_commPlayers.m_players.m_items[i];
        bool recipient = player.hasPlayer() && packet.m_destinationMap.m_players[player.m_index.m_value + 1];
        if (recipient && g_game->world.get() != NULL
            && static_cast<World *>(g_game->world.get())->m_aiExpert != NULL) {
            unsigned int from = static_cast<CommPlayer *>(message.m_sender)->m_index.m_value;
            if (taunt != 0 && i != from)
                sendAITaunt(from, i, taunt);
        }
    }
}

// 0x584650
void CommHandler::onPacketChatGroup(const CommReceivedMessage &message, const CommPacketChatGroup &packet)
{
    m_chatGroups.setGroupMask(packet.m_commPlayerFrom, packet.m_chatGroupMask);
    m_chatGroups.setMutedMask(packet.m_commPlayerFrom, packet.m_chatGroupMaskMuted);
}

// 0x584690
// 0.38 for the table's boundary only: the executable's list of functions
// counts onPacketDropPlayer (0x5846d0, no padding between) as part of this
// one; its own 25 instructions match.
void CommHandler::onPacketChecksum(const CommReceivedMessage &message, const CommPacketChecksum &packet)
{
    CommPlayer *sender = static_cast<CommPlayer *>(message.m_sender);
    m_synchronize->addRecord(sender->getIndexIncludingGaia(), packet.m_worldTime, packet.m_worldTurn, packet.m_random,
                             packet.m_cs1, packet.m_cs2, packet.m_cs3, packet.m_cs4, packet.m_cs5);
}

// 0x5846d0
// A player dropped at a turn: its commands from two turns on taken out of
// the queue, and, while it has a connection, a new host when it was the
// host, the game told (reason 1) and the vote controller's flag set.
void CommHandler::onPacketDropPlayer(const CommReceivedMessage &message, const CommPacketDropPlayer &packet)
{
    unsigned int number = packet.m_playerIndexIncludingGaia.m_value;
    CommPlayer *player = &g_commPlayers.m_players.m_items[number - 1];
    m_commandQueue.FlushPlayerFrom(CommPlayerIndexIncludingGaia(number), packet.m_turn + 2);
    if (player->m_channel.pointer == NULL)
        return;
    if (player->isHost())
        adoptNextHost(player);
    CommPlayerDroppedMessage dropped(1, player);
    player->drop();
    CallbackInvoker<void, const CommPlayerDroppedMessage &>(&m_playerDropped).Call(dropped);
    m_voteController.m_playerWasDropped = true;
    if (g_syncLogger->FUN_0076bc60(6))
        g_syncLogger->FUN_005785d0(
            __FILE__, 2604, 6, " onPacketDropPlayer: drop player %d at turn = %d , remove commands from turn=%d",
            (unsigned long)(player->m_index.m_value + 1), packet.m_turn, packet.m_turn + 2);
}

// 0x584930
void CommHandler::onPacketPause(const CommReceivedMessage &message, const CommPacket &packet)
{
    Pause(static_cast<CommPlayer *>(message.m_sender)->getIndexIncludingGaia());
}

// 0x584950
// A ping: the commands of the turn after next sent first, then the answer
// to the sender.
void CommHandler::onPacketPing(const CommReceivedMessage &message, const CommPacketPing &packet)
{
    sendSyncTurn(m_turn + 2);
    sendToPlayer(message.m_steamId, CommPacketPong(packet.m_initiatedTime), false);
}

// 0x5849a0
void CommHandler::onPacketPlayerCommand(const CommReceivedMessage &message, const CommPacketPlayerCommand &packet)
{
    AddToQueue(packet.m_executeOnTurn, packet.m_execWorldTime, packet.m_commandData.data(),
               packet.m_commandData.size(), static_cast<CommPlayer *>(message.m_sender)->getIndexIncludingGaia(), 0);
}

// 0x5849e0
// The answer to a ping: the time it took less the time since this frame
// began (all of it once frames were counted, half on the first one); then
// the commands of the turn after next, and no frame counted.
void CommHandler::onPacketPong(const CommReceivedMessage &message, const CommPacketPong &packet)
{
    unsigned int sinceFrame = TimeSystem::GetMilliseconds() - m_frameTime;
    if (m_frames > 0)
        static_cast<CommPlayer *>(message.m_sender)->answerPing(packet.m_initiatedTime + sinceFrame);
    else if (m_frames == 0)
        static_cast<CommPlayer *>(message.m_sender)->answerPing(packet.m_initiatedTime + sinceFrame / 2);
    sendSyncTurn(m_turn + 2);
    m_frames = -1;
}

// 0x5847c0
// The sender resigned (final state 2) at the packet's turn (its +0x0), and
// the vote controller hears of it (kind 4).
void CommHandler::onPacketIResign(const CommReceivedMessage &message, const CommPacketResign &packet)
{
    CommPlayer *sender = static_cast<CommPlayer *>(message.m_sender);
    sender->setFinalState(2);
    sender->unk_0x0 = packet.m_executeOnTurn;
    m_voteController.showPlayerVote(sender->getIndexIncludingGaia(), 4);
}

// 0x584800
void CommHandler::onPacketLaunchGame(const CommReceivedMessage &message, const CommPacket &packet)
{
    CallbackInvoker<void>(&m_gameLaunched).Call();
}

// 0x584820
// The game screen told another player saves (Begin) or is done (End), with
// the player's name.
void CommHandler::onPacketNotifySaving(const CommReceivedMessage &message, const CommPacketNotifySaving &packet)
{
    if (g_gameScreen == NULL)
        return;
    CommPacketNotifySaving::Type type = packet.m_type;
    CommPlayerName name = static_cast<CommPlayer *>(message.m_sender)->getDisplayName(0);
    String text = name.m_name;
    g_gameScreen->showSaveProgress(type == CommPacketNotifySaving::Begin, text.cString(), 0);
}

// 0x584a40
// The host hears a player's state: a player other than this computer's
// whose data file's CRC differs (unless a mod replaces the data) or whose
// version differs is kicked (CrcErr, VersionErr) with a notice in the
// chat; otherwise the state is taken into the host's, its choices given to
// the player of the options, the state sent when it changed, and the list
// +0x84 told when the state differs in more than the players may change.
// The format's arguments are passed as plain values (an explicit
// FormatArgument costs a copy the executable does not make).
void CommHandler::onPacketPreGameClientState(const CommReceivedMessage &message, const CommPacketPreGameClientState &packet)
{
    if (m_state != 5)
        return;
    unsigned int crc = const_cast<GameDataSet *>(
                           getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer)
                           ->GetDataFileChecksum();
    GameVersion version = g_gameVersionManager->getVersion();
    CommPlayer *sender = static_cast<CommPlayer *>(message.m_sender);
    if (getLocalSteamId() != sender->getOnlineId()) {
        if (crc != packet.m_datFileCrc && g_modManager->getDataMod() == NULL) {
            String text(localizedString("GAMEDATA_CRC_CHECK"),
                        sender->getGameOptionsPlayer()->mHumanPlayerName);
            kickPlayer(sender, CrcErr);
            sayToAll(text.cString());
            return;
        }
        if (version != packet.m_multiPlayerGameVersion) {
            String text(localizedText(9698), sender->getGameOptionsPlayer()->mHumanPlayerName);
            kickPlayer(sender, VersionErr);
            sayToAll(text.cString());
            return;
        }
    }
    CommPacketPreGameClientState &state = m_hostState2.m_preGameClientStates[sender->m_index.m_value + 1];
    bool differs = adoptedClientStateDiffers(state, packet);
    state = packet;
    state.fillPlayer(sender->getGameOptionsPlayer());
    sendHostStateIfChanged();
    if (differs)
        CallbackInvoker<void>(&m_lobbyStateChanged).Call();
}

// 0x584c70
// 0.906 (the unsigned loop indices): the executable
// copies the joining connections into the players through a temporary with
// a flag of its own (a conversion this ref_ptr cannot express: here a move
// assignment; a forced-inline helper with a named result, 0.880, does not
// give it), and assigns the server reading its pointer twice; the calls,
// tests and stores match in order.
// A client hears the host's state (in state 4 or 5): taken as its own,
// keeping the scenario server of its options when it is the same file of a
// custom scenario; in state 4 the client is in the lobby now: state 5, the
// host's and its own player's connections given, the list +0x5c told. A
// client in the lobby then has the connections of the other persons in the
// lobby from the provider and lets go of the rest; the list +0x84 is told
// when the state differs in more than the players may change.
void CommHandler::onPacketPreGameHostState(const CommReceivedMessage &message, const CommPacketPreGameHostState &packet)
{
    if (!isOneOf(m_state, {4, 5}))
        return;
    const ref_ptr<GameOptions> &oldOptions = getGameOptions();
    ref_ptr<RefCounted> server;
    if (oldOptions.pointer != NULL)
        server = oldOptions.pointer->mrefScenarioServer;
    bool differs = false;
    if (m_state == 5)
        differs = adoptedHostStateDiffers(CommPacketPreGameHostState(m_hostState2),
                                          CommPacketPreGameHostState(packet.m_preGameHostState));
    m_hostState2 = packet.m_preGameHostState;
    GameOptions *options = m_hostState2.m_gameOptions.pointer;
    if (server.pointer != NULL && options->mGameMode == 3
        && options->mCustomScenarioOrCampaignFile == static_cast<ScenarioServer *>(server.pointer)->m_file)
        options->setScenarioServer(server);
    if (m_state == 4) {
        m_state = 5;
        g_commPlayers.getHost()->m_channel = ref_ptr<RefCounted>(m_clientConnect.pointer->m_hostChannel.pointer);
        g_commPlayers.getLocalPlayer()->m_channel = ref_ptr<RefCounted>(m_clientConnect.pointer->m_localChannel.pointer);
        m_clientConnect = NULL;
        CallbackInvoker<void>(&m_gameJoined).Call();
    }
    if (!IsHost() && m_state == 5) {
        for (unsigned int i = 0; i < 8; i++) {
            CommPlayer *player = &g_commPlayers.m_players.m_items[i];
            if (!player->isPerson())
                player->m_channel = NULL;
            else if (player->isInLobby())
                player->m_channel = m_provider->FUN_005bb6b0(player->getReservedSteamId()).pointer;
        }
        for (unsigned int i = 0; i < 8; i++) {
            CommPlayer *player = &g_commPlayers.m_players.m_items[i];
            if (player->isPerson() && !player->isLocal() && !player->isInLobby())
                player->m_channel = NULL;
        }
    }
    if (!IsHost() && differs)
        CallbackInvoker<void>(&m_lobbyStateChanged).Call();
}

// 0x5850b0
// The host kicked this computer's player: the game told (reason 1) after
// the player is dropped.
void CommHandler::onPacketPreGameKickLocalPlayer(const CommReceivedMessage &message,
                                                 const CommPacketPreGameKickLocalPlayer &packet)
{
    CommPlayer *player = g_commPlayers.getLocalPlayerIfAny();
    if (player != NULL) {
        CommPlayerDroppedMessage dropped(1, player);
        player->drop();
        CallbackInvoker<void, const CommPlayerDroppedMessage &>(&m_playerDropped).Call(dropped);
    }
}

// 0x585120
void CommHandler::onPacketPreGameNotify(const CommReceivedMessage &message, const CommPacketPreGameNotify &packet)
{
    if (m_state == 5 && packet.m_type == CommPacketPreGameNotify::STARTNOTIFY)
        PostWindowMessage(0x17aa, packet.m_data);
}

// 0x585150
void CommHandler::onPacketResume(const CommReceivedMessage &message, const CommPacket &packet)
{
    PauseEnd(static_cast<CommPlayer *>(message.m_sender)->getIndexIncludingGaia());
}

// 0x585170
void CommHandler::onPacketSpeedChange(const CommReceivedMessage &message, const CommPacketSpeedChange &packet)
{
    m_speed->setPendingChange(packet.m_bufferFrames, packet.m_frameSizeMsec, packet.m_turn);
}

// 0x5851a0
// A turn's count of commands from a player, but a late one before the game
// runs (turn 6) or while it is held; the host's flag 1 sets the turn of the
// pace's change (+0xad8) on the other computers.
void CommHandler::onPacketSyncCmdCount(const CommReceivedMessage &message, const CommPacketSyncCmdCount &packet)
{
    if ((m_gameHeld || m_turn < 6) && packet.m_executeOnTurn < m_turn)
        return;
    CommPlayer *sender = static_cast<CommPlayer *>(message.m_sender);
    sender->addTurnCmds(packet.m_executeOnTurn, packet.m_syncTurnCmds);
    if (!IsHost() && sender->isHost() && (packet.m_miscSyncCmdsBits & 1) != 0)
        m_speedChangeTurn = packet.m_executeOnTurn;
}

// 0x585210
// A player's turn done: its speed and latency kept, and, but for a late one
// as above, the last turn it acknowledged (+0x4) raised to two before it.
void CommHandler::onPacketSyncTurn(const CommReceivedMessage &message, const CommPacketSyncTurn &packet)
{
    CommPlayer *sender = static_cast<CommPlayer *>(message.m_sender);
    sender->setTurnSpeed(packet.m_frameRateMsec, packet.m_highLatencyCentiseconds);
    if ((m_gameHeld || m_turn < 6) && packet.m_executeOnTurn < m_turn)
        return;
    unsigned int acknowledged = packet.m_executeOnTurn - 2;
    sender->unk_0x4 = acknowledged > (unsigned int)sender->unk_0x4 ? acknowledged : sender->unk_0x4;
}

// 0x585270
void CommHandler::onPacketVote(const CommReceivedMessage &message, const CommPacketVote &packet)
{
    m_voteController.onVotePacket(message, packet);
}

// 0x585280
String CommHandler::describePeer(unsigned long long steamId)
{
    CommPlayer *player = g_commPlayers.getPlayerOfSteamId(steamId);
    return String("%s(%llu)[%s]", m_provider->getPersonaName(steamId), steamId,
                  player != NULL ? String("comm:%d", player->m_index.m_value).cString() : "not in game!");
}

// 0x5853d0
CommPlayer *CommHandler::findPeer(unsigned long long steamId)
{
    return g_commPlayers.getPlayerOfSteamId(steamId);
}

// 0x5853f0
unsigned long long CommHandler::hostSteamId()
{
    return getHostSteamId();
}

// 0x585400
CommPlayerIndexIncludingGaia CommHandler::localPlayerNumber()
{
    return getLocalPlayerNumber();
}

// 0x585420
int CommHandler::humanityOf(unsigned int number)
{
    return g_commPlayers.m_players.m_items[number - 1].getHumanity();
}

// 0x585440
bool CommHandler::isPeerExpected(unsigned long long steamId)
{
    CommPlayer *player = g_commPlayers.getPlayerOfSteamId(steamId);
    return player != NULL && getHostSteamId() != steamId && player->isPerson() && player->isInLobby();
}

// 0x5854a0
bool CommHandler::onPeerConnected(const ref_ptr<CommP2PChannel> &channel)
{
    if (!IsHost())
        return true;
    CommPlayer *player = findJoiningPlayer(channel.pointer->getOnlineId());
    if (player == NULL) {
        m_provider->m_matchmaking->kickMember(channel.pointer->getOnlineId(), 0);
        return false;
    }
    unsigned long long steamId = channel.pointer->getOnlineId();
    if (m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0 && player->isSpectator())
        player->setSpectator(steamId, m_provider->getPersonaName(steamId));
    else
        player->setHuman(steamId, m_provider->getPersonaName(steamId));
    player->m_channel = channel.pointer;
    sendHostState();
    return true;
}

// 0x585630
// The game saved as a restored game's save (the multiplayer saves' default
// extension, under the temporary name of the game's identifier, a free
// one), the others told this computer saves meanwhile; a failure told in
// the chat (text 9009). The file's path is kept (+0xfc0).
// 0.90 (the info's out parameter a std::reference_wrapper
// made in place from `file`); the rest of the frame differs as
// saveMultiplayerGame's (0x587d40).
void CommHandler::saveDesyncedGame()
{
    CommSavingNotice notice(this);
    String name = g_multiPlayerSaveGameFileType.pointer->getTemporarySaveName(m_hostState2.m_gameOptions.pointer->mGuid);
    ref_ptr<SaveGameFileInfo> file;
    g_multiPlayerSaveGameFileType.pointer->getDefaultSaveExtension()->makeUniqueSaveInfo(file, name, createSaveGameHeader());
    Result result = g_game->world->saveGame(file.pointer);
    if (!result)
        m_chat->addMessage("", localizedText(9009), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
    m_desyncSavePath = static_cast<GameFileInfo *>(file.pointer)->m_path;
}

// 0x585870
void CommHandler::readyLaunch()
{
    if (m_state == 5 && IsHost()) {
        g_commPlayers.packPlayers();
        sendHostState();
    }
}

// CommPacketHandler<T>'s slot 4 (commpackethandler.h), one for every type
// of packet.

// 0x5858a0
template
Result CommPacketHandler<CommPacketPreGameNotify>::handleMessage(const CommReceivedMessage &message);

// 0x585a50
template
Result CommPacketHandler<CommPacket>::handleMessage(const CommReceivedMessage &message);

// 0x585c00
template
Result CommPacketHandler<CommPacketChat>::handleMessage(const CommReceivedMessage &message);

// 0x585e20
template
Result CommPacketHandler<CommPacketChatGroup>::handleMessage(const CommReceivedMessage &message);

// 0x585ff0
template
Result CommPacketHandler<CommPacketChecksum>::handleMessage(const CommReceivedMessage &message);

// 0x5861a0
template
Result CommPacketHandler<CommPacketDropPlayer>::handleMessage(const CommReceivedMessage &message);

// 0x586350
template
Result CommPacketHandler<CommPacketNotifySaving>::handleMessage(const CommReceivedMessage &message);

// 0x586500
template
Result CommPacketHandler<CommPacketPing>::handleMessage(const CommReceivedMessage &message);

// 0x5866b0
template
Result CommPacketHandler<CommPacketPlayerCommand>::handleMessage(const CommReceivedMessage &message);

// 0x5868a0
template
Result CommPacketHandler<CommPacketPong>::handleMessage(const CommReceivedMessage &message);

// 0x586a50
template
Result CommPacketHandler<CommPacketPreGameClientState>::handleMessage(const CommReceivedMessage &message);

// 0x586c50
template
Result CommPacketHandler<CommPacketPreGameHostState>::handleMessage(const CommReceivedMessage &message);

// 0x586e70
template
Result CommPacketHandler<CommPacketPreGameKickLocalPlayer>::handleMessage(const CommReceivedMessage &message);

// 0x587020
template
Result CommPacketHandler<CommPacketResign>::handleMessage(const CommReceivedMessage &message);

// 0x5871d0
template
Result CommPacketHandler<CommPacketSpeedChange>::handleMessage(const CommReceivedMessage &message);

// 0x587380
template
Result CommPacketHandler<CommPacketSyncCmdCount>::handleMessage(const CommReceivedMessage &message);

// 0x587530
template
Result CommPacketHandler<CommPacketSyncTurn>::handleMessage(const CommReceivedMessage &message);

// 0x5876e0
template
Result CommPacketHandler<CommPacketVote>::handleMessage(const CommReceivedMessage &message);

// 0x587890 (every CommPacketHandlerMethod<T, CommHandler>'s: the copies fold)
template
Result CommPacketHandlerMethod<CommPacketPreGameClientState, CommHandler>::handlePacket(
    const CommReceivedMessage &message, const CommPacketPreGameClientState &packet);

// 0x587980
// The registrations of the packets, of the players' and the host's states
// before a game, in an order of their own; the last call is a jump.
void registerCommPackets()
{
    registerCommPreGameHostState();
    registerCommPacketPlayerCommand();
    registerCommPacketNotifySaving();
    registerCommPacketPreGameKickLocalPlayer();
    registerCommPacketVote();
    registerCommPacketPreGameHostState();
    registerCommPacketPreGameClientState();
    registerCommPacketSyncTurn();
    registerCommPacketSyncCmdCount();
    registerCommPacketPong();
    registerCommPacketPing();
    registerCommPacketChat();
    registerCommPacketChatGroup();
    registerCommPacketSpeedChange();
    registerCommPacketChecksum();
    registerCommPacketResign();
    registerCommPacketDropPlayer();
    registerCommPacketPreGameNotify();
}

// 0x5879e0
template
void CallbackList<void>::remove(Callback<void> *callback);

// 0x588870
// The turn, logged with the caller's file and line when the synchronisation
// log takes category 20.
// 0.927 (the turn passed as a temporary, +turn): the
// calls and arguments match; the rest is registers (layout only).
void CommHandler::setTurn(unsigned int turn, const char *file, int line)
{
    m_turn = turn;
    if (g_syncLogger->FUN_0076bc60(20))
        g_syncLogger->FUN_0053d540(file, line, 20, "Turn: %d", +turn);
}

// 0x587a40
void CommHandler::requestSave(bool restore)
{
    if (g_game->getViewedPlayer()->m_gameStatus != 0)
        return;
    TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
    if (now - m_lastSaveTime < 10000) {
        g_game->notify(0x9a, 0, 0, 0, 0);
        return;
    }
    m_lastSaveTime = now;
    RGE_Command_Multiplayer_Save command;
    command.m_command = 27;
    command.m_restore = restore;
    command.m_player = g_commPlayers.getLocalPlayer()->getIndexIncludingGaia().m_value;
    addCommand(&command, sizeof(command), 0, g_commPlayers.getLocalPlayer()->getWorldPlayerIndex(), false);
}

// CallbackInvoker's Call (engine/core/callback.h) spelled out, for the one
// place the executable expands it (lever c).
static __forceinline void callPlayerDropped(const CallbackInvoker<void, const CommPlayerDroppedMessage &> &invoker,
                                            const CommPlayerDroppedMessage &message)
{
    typedef Callback<void, const CommPlayerDroppedMessage &> CallbackType;
    invoker.m_list->m_callbacks.ForEach(
        [&invoker](CallbackType *callback) { invoker.m_list->m_calling.push_back(callback); });
    while (invoker.m_list->m_calling.size() > 0) {
        CallbackType *callback = invoker.m_list->m_calling[invoker.m_list->m_calling.size() - 1];
        invoker.m_list->m_calling.erase(invoker.m_list->m_calling.end() - 1);
        callback->m_function(message);
    }
    invoker.m_list->m_calling.clear();
}

// 0x587b00
// The players who resigned at this turn: each with a connection is told the
// game dropped (reason 1), then resigns; a host's leaving makes a new host.
// The executable expands CallbackInvoker's Call here (the same lambda as its
// copy at 0x57d640): callPlayerDropped spells it out.
void CommHandler::resignPlayersAtTurn(unsigned int turn)
{
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer *player = &g_commPlayers.m_players.m_items[i];
        if ((unsigned int)player->unk_0x0 != turn)
            continue;
        if (player->m_channel.pointer != NULL) {
            CommPlayerDroppedMessage dropped(1, player);
            callPlayerDropped(CallbackInvoker<void, const CommPlayerDroppedMessage &>(&m_playerDropped), dropped);
        }
        player->resign();
        if (player->isHost())
            adoptNextHost(player);
    }
}

// 0x587d40
// The game saved under the options' save name, as the multiplayer saved
// games' default extension's file of a free name, with the handler's
// settings; the random numbers drawn and seeded again around the world's
// save (the save draws none of the game's own). A failure is told in the
// chat, the text 9009 above its description.
// 0.90 with the info's out parameter a std::reference_wrapper
// made in place from `file` (0.84 with the settings' destructor declared out of line in savegamefileheader.h;
// it is the compiler's, 0x57d280
// its copy): the calls, their arguments, the random draws and the stores
// are the executable's in order. What differs is the frame: the executable
// keeps the counted `file` and the place of the stack argument at other
// offsets and sets up makeUniqueSaveInfo's arguments in another order, as
// BaseWorld::autoSave (baseworld.cpp). Left.
void CommHandler::saveMultiplayerGame()
{
    ref_ptr<SaveGameFileInfo> file;
    g_multiPlayerSaveGameFileType.pointer->getDefaultSaveExtension()->makeUniqueSaveInfo(
        file, getGameOptions().pointer->getSaveGameName(), createSaveGameHeader());
    int seed = debug_rand(__FILE__, 0xa93);
    debug_srand(__FILE__, 0xa94, seed);
    Result result = g_game->world->saveGame(file.pointer);
    debug_srand(__FILE__, 0xa98, seed);
    if (!result) {
        String text("%s\n%s", g_game->getStringText(0x2331), result.description().c_str());
        g_gameScreen->addChatNotice(text.cString(), 0);
    }
}

// 0x587f90
void CommHandler::saveNotifyingOthers()
{
    CommSavingNotice notice(this);
    saveMultiplayerGame();
}

// 0x588010
void CommHandler::saveToRestoreAndExit()
{
    saveMultiplayerGame();
    CallbackInvoker<void>(&m_notice).Call();
}

// 0x588030
void CommHandler::sayToAll(const char *text)
{
    AIChatRecipients everyone(true);
    sendChat(g_commPlayers.getLocalPlayer()->getIndexIncludingGaia(), everyone, text, 0);
}

// 0x588090
// A player's chat groups, to everyone.
void CommHandler::sendChatMasks(CommPlayerIndexIncludingGaia number, unsigned short groupMask, unsigned short mutedMask)
{
    CommPacketChatGroup packet;
    packet.m_commPlayerFrom = number;
    packet.m_chatGroupMask = groupMask;
    packet.m_chatGroupMaskMuted = mutedMask;
    sendToPlayer(1, packet, false);
}

// 0x5880f0
// 0.921: the calls, arguments, tests and stores match in order; the
// executable walks the recipients with a pointer and keeps the distance to
// the packet's map (frame slots and registers only).
void CommHandler::sendChat(CommPlayerIndexIncludingGaia from, const AIChatRecipients &recipients, const char *text,
                           int unk)
{
    WorldPlayer *sender = g_commPlayers.m_players.m_items[from.m_value - 1].getWorldPlayer();
    WorldPlayerIndexIncludingGaia senderIndex = g_nullWorldPlayerIndex;
    if (sender != NULL)
        senderIndex = WorldPlayerIndexIncludingGaia(sender->m_index);
    CommPacketChat packet(from, m_state == 5, String(text));
    int taunt = atoi(text);
    for (unsigned int i = 1; i < 9; i++) {
        packet.m_destinationMap.m_players[i] = recipients.m_players[i];
        if (taunt != 0 && g_game->world.get() != NULL && recipients.m_players[i]) {
            WorldPlayer *recipient = g_commPlayers.m_players.m_items[i - 1].getWorldPlayer();
            if (sender != NULL && recipient != NULL && recipient->m_index != senderIndex.m_value)
                sendAITaunt(senderIndex.m_value, recipient->m_index, taunt);
        }
    }
    if (isSinglePlayer()) {
        if (packet.m_destinationMap.m_players[g_commPlayers.getLocalPlayer()->getIndexIncludingGaia().m_value])
            m_chat->addMessage(getPlayerName(from).m_name.cString(), text, from, 0, 0, 0);
    } else {
        sendToEveryone(packet, false);
    }
}

// 0x5882f0
void CommHandler::sendChecksums(unsigned int worldTime, int random, int worldChecksum, int playerChecksum,
                               int positionChecksum, int actionChecksum, int visibilityChecksum)
{
    sendToEveryone(CommPacketChecksum(worldTime, m_turn, random, worldChecksum, playerChecksum, positionChecksum,
                                      actionChecksum, visibilityChecksum),
                   false);
}

// 0x588350
void CommHandler::sendDropPlayer(CommPlayer *player, unsigned int turn)
{
    sendToEveryone(CommPacketDropPlayer(player->getIndexIncludingGaia(), turn), false);
}

// 0x588390
void CommHandler::sendChatFromLocal(const char *text)
{
    AIChatRecipients recipients;
    for (unsigned int i = 1; i < 9; i++) {
        if (m_chat->getDestination(CommPlayerIndexIncludingGaia(i)))
            recipients.m_players[i] = true;
    }
    sendChat(g_commPlayers.getLocalPlayer()->getIndexIncludingGaia(), recipients, text, 0);
}

// 0x588420
void CommHandler::sendResign()
{
    sendToEveryone(CommPacketResign(m_turn + 2), false);
}

// 0x588460
void CommHandler::sendChatGroups()
{
    CommPlayerIndexIncludingGaia number = getLocalPlayerNumber();
    if (number == g_nullCommPlayerIndexIncludingGaia)
        return;
    if ((unsigned int)number.m_value < 9)
        sendChatMasks(number, m_chatGroups.getGroupMask(number), m_chatGroups.getMutedMask(number));
}

// 0x5884c0
void CommHandler::sendSavingBegin()
{
    sendToEveryone(CommPacketNotifySaving(CommPacketNotifySaving::Begin), false);
}

// 0x5884f0
void CommHandler::sendSavingEnd()
{
    sendToEveryone(CommPacketNotifySaving(CommPacketNotifySaving::End), false);
}

// 0x588520
void CommHandler::sendToAll(const CommPacketPreGameNotify &packet)
{
    sendToEveryone(packet, true);
}

// 0x588540
// The count of the commands of the turn after next sent (packet
// SYNCCMDCOUNT), once per change of the count (+0xac8, last sent +0xacc,
// +0xad0 once one was); the host marks the turn of its pace's change (bit 1).
void CommHandler::sendSyncCmdCount()
{
    if (!isMultiplayer() || m_state == 5)
        return;
    if (m_turnCommandCount == m_sentCommandCount && m_commandCountSent != 0)
        return;
    unsigned int turn = m_turn + 2;
    m_commandCountSent = 1;
    unsigned int bits = 0;
    if (IsHost() && (unsigned int)m_speedChangeTurn == turn)
        bits = 1;
    sendToEveryone(CommPacketSyncCmdCount(turn, m_turnCommandCount, bits), false);
    m_sentCommandCount = m_turnCommandCount;
}

// 0x5885f0
// 0.896 for the frame only: the executable zeroes a slot behind the
// packet first and lays the packet out 4 bytes lower; calls and stores match.
// This computer's turn done (packet SYNCTURN, for `turn`), once a turn:
// from turn 7 on with its latency (the pace's code and the longest of the
// last turns' times) and its average turn time, which the pace also takes
// as this player's.
void CommHandler::sendSyncTurn(unsigned int turn)
{
    if (!isMultiplayer() || m_state == 5)
        return;
    CommPlayer *local = g_commPlayers.getLocalPlayer();
    if ((unsigned int)local->unk_0x4 == m_turn)
        return;
    local->unk_0x4 = m_turn;
    unsigned char latency = 0;
    unsigned char turnTime = 0;
    if (m_turn > 6) {
        latency = m_speed->getLatencyCode();
        latency += m_turnTimes.getLongestTimeCode();
        turnTime = m_speed->getAverageTurnTime();
        m_speed->setReportedSpeed(getLocalPlayerNumber(), turnTime, latency);
    }
    sendToEveryone(CommPacketSyncTurn(turn, latency, turnTime), false);
}

// 0x5886d0
// Pings: each player with a connection is sent one (packet PING, with the
// time) when `force` or 8 seconds after its last; a connection that is not
// connected ends the round. Once one was sent, the frames count from 0.
void CommHandler::sendPings(bool force)
{
    TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
    bool sent = false;
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer *player = &g_commPlayers.m_players.m_items[i];
        if (player->m_channel.pointer == NULL)
            continue;
        if (!force && now - player->m_timer.getStartTime() <= 8000)
            continue;
        if (player->getChannel()->getState() != 1)
            return;
        player->addPing();
        sendToPlayer(player->getChannel()->getOnlineId(), CommPacketPing(now), false);
        sent = true;
    }
    if (sent)
        m_frames = 0;
}

// 0x5888b0
void CommHandler::setGameOptions(GameOptions *options)
{
    if (IsHost()) {
        m_hostState1.setGameOptions(new GameOptions(*options));
        m_hostState2.setGameOptions(options);
        sendHostStateIfChanged();
    } else {
        m_hostState2.setGameOptions(options);
    }
}

// 0x588a40
void CommHandler::setTurnRandomNumber(int randomNumber)
{
    m_synchronize->setTurnRandomNumber(randomNumber);
}

// 0x588a50
void CommHandler::FUN_00588a50(const String &text)
{
    if (text.m_Length > 0)
        unk_0x1020 = text;
}

// 0x588a70
void CommHandler::setSpeedAdjustEnabled(bool value)
{
    m_speed->setSpeedAdjustEnabled(value);
}

// 0x588790
// The packet is a temporary: a named one is zero-filled first (/sdl) and
// guarded by a cookie, which the executable's is not (0.796 to
// exact).
void CommHandler::sendHostState()
{
    m_hostState2.m_gameOptions.pointer->makeValid();
    sendToPlayer(1, CommPacketPreGameHostState(m_hostState2), true);
    m_hostState1 = m_hostState2;
}

// 0x588840
void CommHandler::sendHostStateIfChanged()
{
    if (!(m_hostState2 == m_hostState1))
        sendHostState();
}

// 0x588a90
void CommHandler::restartTurns()
{
    m_lastTurnTime = TimeSystem::GetMilliseconds();
    sendSyncTurn(m_turn + 2);
    sendSyncCmdCount();
}

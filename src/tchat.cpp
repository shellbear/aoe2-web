// tchat.cpp: the chat and the players' chat groups (tchat.h). Partly
// reconstructed: what the game's setup and its comm handler's reset reach:
// the chat's constructor and destructor, the emptying of its lines, a line
// of a number, the count of lines and the most (the world's turn), the
// setters of its destination maps that the game setup screen calls, and the
// chat groups' constructor and reset.
//
// Original path: not known (provisional). The file lies among the old files
// directly under the source tree, between pathsys.cpp (0x8005e0) and
// command.cpp (0x80dad0); its first function is not settled (the functions
// from 0x802f40 may be its instances of templates). In the order of their
// decorated names come ChatGroups' constructor (0x803630), TChat's
// constructor (0x803640) and destructor (0x803730), then the methods: those
// whose names start with a capital (0x8037b0 to 0x8040e0: 0x8037b0, 2192
// bytes, the handling of a message; ClearLines; the line of a number:
// at 0x804090 and 0x8040b0; the count of lines, 0x8040d0; the most lines,
// 50, 0x8040e0), the std::function members of a lambda (0x8040f0, 0x804110),
// then those in lower case (0x804120 to 0x8042e0, among them the chat
// groups' destination maps, 0x804120 and 0x804200, the masks of a
// player, 0x8042a0 and 0x8042b0, and ChatGroups::reset). The file ends before the
// constructor at 0x804a10 (a class of 0x2bc bytes the comm code makes).
//
// Also the handling of a message (0x8037b0) and the index's
// check (0x8042e0), the masks given back to the chat (0x804120)
// and the chat groups' load and save (0x804300, 0x804580).
// Not reconstructed yet: the functions from 0x8040f0 to
// the end of the file that the list above does not name.

#include "tchat.h"

#include <stdlib.h>
#include <string.h>

#include "engine/core/strformat.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "taunts.h"
#include "ucs2utf8.h"

// A read or write that fails is handed on as the caller's (the loads and
// saves of the chat groups).
#define CHAT_RESULT_CHECK(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// The index's check (0x8042e0, below).
template <>
bool CommPlayerIndexIncludingGaia::isValid() const;
// 0x803610
// The text copies' instance for the messages' 2048 bytes (ucs2utf8.h),
// which the handling of a message calls (0x8037b0).
template
void CopyText<2048>(char (&buffer)[2048], const char *text);

// 0x803630
ChatGroups::ChatGroups()
{
    reset();
}

// 0x803640
// 0.924 (above the glue bar): the executable clears the two destination
// maps one by one (eight bytes and one each), where this build clears both
// with one 16-byte store and a word; the rest is slot order.
TChat::TChat(HWND window) : m_chatGroup(), m_mutedPlayers(), m_taunts(new TauntPlayer())
{
    m_window = window;
    m_wrapped = 0;
    for (int i = 0; i < 51; i++) {
        m_lines[i].type = 0;
        m_lines[i].text = NULL;
    }
    m_lineCount = 0;
}

// 0x803730
TChat::~TChat()
{
    ClearLines();
    delete m_taunts;
}

// A text formatted into a buffer of 0x1000 characters whatever its size,
// the arguments taken by value (each made where the text is formatted;
// inline).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return FormatToBuffer(buffer, 0x1000, format, 3, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3};
    return FormatToBuffer(buffer, 0x1000, format, 4, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3, FormatArgument a4)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4};
    return FormatToBuffer(buffer, 0x1000, format, 5, arguments);
}

// 0x8037b0
// 0.897 with the two vector tests as `size() > 0` (lever de,
// the executable's sub/sar/test).
// 0.889 (0.797 with the format's arguments passed by value),
// below the bar. The copies are the game's CopyText instances
// (0x803610 for 2048 bytes, 0x664da0 for 1024) and memcpy_s where
// strcpy_s and strncpy_s stood, as the executable calls them: the calls, tests and stores follow the executable's; the
// buffers sit in other frame slots and the frame is 0x10 bytes smaller
// (layout only; the buffers' declaration order changes nothing).
// A message put into the next line of the chat (the lines wrap after 50,
// +0x1c4 then set): the text, without its first character when that marks
// its kind (unless `plain`): ';', '#' and '*' get the texts 0x2f4c, 0x2f5a
// and 0x2f5b in front, '@' and '%' nothing. The line is made to the
// message's size (with the name and ": ", the prefix, and "@#<n>" for a
// player's message) and kept with its kind. A message of a player (or a
// notice, from none) that is not muted (the second destination map) and
// neither a notice (`kind`) nor `quiet` is looked at by the taunts: a taunt
// of a computer's player plays and leaves only the text behind its number,
// nothing at all when that is empty (0). Formatted: "@#<n><prefix><name>:
// <text>" from a player with a name, "<prefix><name>: <text>" without a
// player, "@#<n><prefix><text>" from a player without a name, the text
// alone for a notice (1), "<prefix><text>" otherwise; the formatter is
// told 0x1000 whatever the line's size. Then (but for kind 2 with a
// format) the listeners told of the line. 1.
int TChat::addMessage(const char *name, const char *text, CommPlayerIndexIncludingGaia from, int kind, int plain,
                        int quiet)
{
    char message[2048];
    char prefix[1024];
    if (plain == 0) {
        if (text[0] == ';') {
            memcpy_s(message, 0x800, text + 1, strlen(text) - 1);
            CopyText(prefix, g_game->getStringText(0x2f4c));
            message[strlen(text) - 1] = '\0';
        }
        else if (text[0] == '#') {
            memcpy_s(message, 0x800, text + 1, strlen(text) - 1);
            CopyText(prefix, g_game->getStringText(0x2f5a));
            message[strlen(text) - 1] = '\0';
        }
        else if (text[0] == '*') {
            memcpy_s(message, 0x800, text + 1, strlen(text) - 1);
            CopyText(prefix, g_game->getStringText(0x2f5b));
            message[strlen(text) - 1] = '\0';
        }
        else if (text[0] == '@') {
            memcpy_s(message, 0x800, text + 1, strlen(text) - 1);
            CopyText(prefix, "");
            message[strlen(text) - 1] = '\0';
        }
        else if (text[0] == '%') {
            memcpy_s(message, 0x800, text + 1, strlen(text) - 1);
            CopyText(prefix, "");
            message[strlen(text) - 1] = '\0';
        }
        else
            goto plainText;
    }
    else {
    plainText:
        CopyText(message, text);
        CopyText(prefix, "");
    }

    if (++m_lineCount > 50) {
        m_lineCount = 0;
        m_wrapped = 1;
    }
    if (m_lines[m_lineCount].text != NULL) {
        free(m_lines[m_lineCount].text);
        m_lines[m_lineCount].text = NULL;
    }
    size_t size = strlen(message) + 1;
    if (name != NULL)
        size += strlen(name) + 2;
    size += strlen(prefix);
    if (!(g_nullCommPlayerIndexIncludingGaia == from))
        size += 3;
    m_lines[m_lineCount].text = (char *)calloc(size, 1);
    if (m_lines[m_lineCount].text == NULL)
        return 0;

    if (quiet == 0 && kind == 0 && m_taunts != NULL && (g_nullCommPlayerIndexIncludingGaia == from || !m_mutedPlayers.m_players[from.m_value])) {
        int taunt = m_taunts->handleChatMessage(message, g_commHandler->getLocalPlayerNumber() == from);
        if (from.isValid() && taunt > 0) {
            WorldPlayerIndexIncludingGaia player = g_game->getWorldPlayerIndex(from);
            if (!(player == g_nullWorldPlayerIndex) && player.m_value < 9) {
                BaseWorld *world = g_game->world.get();
                if (world != NULL && world->m_players.size() > 0 && world->m_players[player.m_value].get() != NULL
                    && world->m_players[player.m_value]->isComputer()) {
                    char copy[2048];
                    CopyText(copy, message);
                    char *rest;
                    if (taunt < 10)
                        rest = copy + 1;
                    else if (taunt < 100)
                        rest = copy + 2;
                    else if (taunt < 1000)
                        rest = copy + 3;
                    else
                        rest = copy + 4;
                    CopyText(message, rest);
                    if (strlen(message) == 0)
                        return 0;
                }
            }
        }
    }

    m_lines[m_lineCount].type = kind;
    if (name != NULL) {
        if (from == g_nullCommPlayerIndexIncludingGaia || from.m_value >= 9) {
            formatText(m_lines[m_lineCount].text, "%s%s: %s", prefix, name, message);
        }
        else {
            formatText(m_lines[m_lineCount].text, "@%c%d%s%s: %s", '#', from.m_value, prefix, name, message);
        }
    }
    else if (!(from == g_nullCommPlayerIndexIncludingGaia) && from.m_value < 9) {
        formatText(m_lines[m_lineCount].text, "@%c%d%s%s", '#', from.m_value, prefix, message);
    }
    else if (kind == 1) {
        formatMessage(m_lines[m_lineCount].text, "%s", message);
        goto tell;
    }
    else {
        formatText(m_lines[m_lineCount].text, "%s%s", prefix, message);
    }
    if (kind == 2)
        return 1;

tell: {
    CallbackList<void, const ChatMessage &> *callbacks = &m_messageListeners;
    ChatMessage line = {};
    line.m_line = m_lineCount;
    line.m_notice = kind == 1;
    line.m_chat = this;
    line.m_text = m_lines[m_lineCount].text;
    callbacks->m_callbacks.ForEach([&callbacks](Callback<void, const ChatMessage &> *&callback) {
        callbacks->m_calling.push_back(callback);
    });
    while (callbacks->m_calling.size() > 0) {
        Callback<void, const ChatMessage &> *callback = callbacks->m_calling[callbacks->m_calling.size() - 1];
        callbacks->m_calling.erase(callbacks->m_calling.end() - 1);
        callback->m_function(line);
    }
    callbacks->m_calling.clear();
}
    return 1;
}

// 0x804050
void TChat::ClearLines()
{
    for (int i = 0; i < 51; i++) {
        if (m_lines[i].text != NULL)
            free(m_lines[i].text);
        m_lines[i].text = NULL;
        m_lines[i].type = 1;
    }
    m_lineCount = 0;
}

// 0x804090
char *TChat::GetLine(unsigned int index)
{
    if (index <= 50)
        return m_lines[index].text;
    return NULL;
}

// 0x8040b0
char *TChat::GetShownLine(unsigned int index)
{
    if (index <= 50 && m_lines[index].type != 2)
        return m_lines[index].text;
    return NULL;
}

// 0x8040d0
int TChat::GetLineCount()
{
    return m_lineCount;
}

// 0x8040e0
int TChat::GetMaxLines()
{
    return 50;
}

// 0x4907a0 (folded with StyledPanel::get_popup_info_name)
int TChat::hasWrapped()
{
    return m_wrapped;
}

// 0x804120
// 0.76: the calls, their arguments and order match; the executable passes
// the player as a one-word struct by value (an index type, as
// tribesendmessagedialog.cpp's calls do) and spills the flag before pushing
// it. setDestination's callers elsewhere pass an int. Two attempts.
// The bits tested `> 0` for the executable's seta (the same
// value on an unsigned mask); the score stays 0.846.
// The reverse of setFromChat: a player's two masks given to the chat's
// destinations, players 0 to 8 (the comm handler's 0x57e550, after a load).
void ChatGroups::applyToChat(CommPlayerIndexIncludingGaia number, TChat *chat)
{
    unsigned int groupMask = m_groupMasks[number.m_value];
    for (unsigned int i = 0; i < 9; i++)
        chat->setDestination(CommPlayerIndexIncludingGaia(i), (groupMask & (1 << i)) > 0);
    unsigned int mutedMask = m_mutedMasks[number.m_value];
    for (unsigned int i = 0; i < 9; i++)
        chat->setOtherDestination(CommPlayerIndexIncludingGaia(i), (mutedMask & (1 << i)) > 0);
}

// 0x8041a0
// The chat's destinations of this computer's player, taken into the comm
// handler's chat groups, and told the others when they changed (__cdecl;
// the world's new game calls it).
void updateChatGroups(CommHandler *comm, TChat *chat)
{
    if (comm != NULL && chat != NULL) {
        if (comm->m_chatGroups.setFromChat(comm->getLocalPlayerNumber(), chat))
            comm->sendChatGroups();
    }
}

// 0x8041e0
void ChatGroups::reset()
{
    for (int i = 0; i < 9; i++)
        m_groupMasks[i] = 0x1fe;
    for (int i = 0; i < 9; i++)
        m_mutedMasks[i] = 0;
}

// 0x804200
unsigned short ChatGroups::maskOf(const ChatDestinationMap &map)
{
    unsigned short mask = 0;
    for (int i = 0; i < 9; i++) {
        if (map.m_players[i])
            mask |= 1 << i;
    }
    return mask;
}

// 0x8042a0
unsigned short ChatGroups::getGroupMask(CommPlayerIndexIncludingGaia number)
{
    return m_groupMasks[number.m_value];
}

// 0x8042b0
unsigned short ChatGroups::getMutedMask(CommPlayerIndexIncludingGaia number)
{
    return m_mutedMasks[number.m_value];
}

// 0x8042c0
TauntPlayer *TChat::getTaunts()
{
    return m_taunts;
}

// 0x8042d0
int TChat::getDestination(CommPlayerIndexIncludingGaia player)
{
    return m_chatGroup.m_players[player.m_value];
}

// 0x8042e0
// Whether a comm player's index is one of the nine: this file's instance of
// the index's check (CommPlayerIndexIncludingGaia's; the class spelled out,
// as tools/compare.py does not read the typedef).
template <>
bool TypedIndex<CommPlayerIndexIncludingGaiaPhantomType, unsigned int, 9, 0xffffffff>::isValid() const
{
    return !(*this == g_nullCommPlayerIndexIncludingGaia) && m_value < 9;
}

// 0x804300
// The nine group masks, then the nine muted masks, two bytes each, as
// saveChatGroup wrote them; each read into a local first and kept once read.
// Same 0.86 (the save 0.88): the same reads, sizes, order and tests; the
// executable keeps a failure's cleanup for each loop where this build's
// compiler shares one, and allocates the frame differently (two attempts:
// a local per loop, one local for both).
Result ChatGroups::loadChatGroup(Stream *infile)
{
    unsigned short mask;
    for (unsigned int i = 0; i < 9; i++) {
        CHAT_RESULT_CHECK(infile->Read(&mask, sizeof(mask)));
        m_groupMasks[i] = mask;
    }
    for (unsigned int i = 0; i < 9; i++) {
        CHAT_RESULT_CHECK(infile->Read(&mask, sizeof(mask)));
        m_mutedMasks[i] = mask;
    }
    return Result();
}

// 0x804570
bool TChat::getOtherDestination(CommPlayerIndexIncludingGaia player)
{
    return m_mutedPlayers.m_players[player.m_value];
}

// 0x804580
// The masks' part of a multiplayer saved game: the nine group masks, then
// the nine muted masks, two bytes each, each from a copy.
// 0.875, layout only: as the load's note (0x804300) says.
Result ChatGroups::saveChatGroup(Stream *outfile)
{
    for (unsigned int i = 0; i < 9; i++) {
        unsigned short mask = m_groupMasks[i];
        CHAT_RESULT_CHECK(outfile->Write(&mask, sizeof(mask)));
    }
    for (unsigned int i = 0; i < 9; i++) {
        unsigned short mask = m_mutedMasks[i];
        CHAT_RESULT_CHECK(outfile->Write(&mask, sizeof(mask)));
    }
    return Result();
}

// 0x8047f0
// 0.875, as 0x804860: the executable reads the number from its argument again
// after the call; this build keeps it in a register it saves. With
// the global first (`g_nullCommPlayerIndexIncludingGaia == number`, as the executable's cmp
// reads): the same 0.875.
int ChatGroups::setGroupMask(CommPlayerIndexIncludingGaia number, const ChatDestinationMap &map)
{
    if (number == g_nullCommPlayerIndexIncludingGaia)
        return false;
    unsigned short mask = maskOf(map);
    unsigned short old = m_groupMasks[number.m_value];
    m_groupMasks[number.m_value] = mask;
    return old != mask;
}

// 0x804830
int ChatGroups::setGroupMask(CommPlayerIndexIncludingGaia number, unsigned short mask)
{
    unsigned short old = m_groupMasks[number.m_value];
    m_groupMasks[number.m_value] = mask;
    return old != mask;
}

// 0x804860
// 0.875, as 0x8047f0 (layout only): the number read again from the argument
// after the call in the executable, kept in a saved register here.
int ChatGroups::setMutedMask(CommPlayerIndexIncludingGaia number, const ChatDestinationMap &map)
{
    if (number == g_nullCommPlayerIndexIncludingGaia)
        return false;
    unsigned short mask = maskOf(map);
    unsigned short old = m_mutedMasks[number.m_value];
    m_mutedMasks[number.m_value] = mask;
    return old != mask;
}

// 0x8048a0
int ChatGroups::setMutedMask(CommPlayerIndexIncludingGaia number, unsigned short mask)
{
    unsigned short old = m_mutedMasks[number.m_value];
    m_mutedMasks[number.m_value] = mask;
    return old != mask;
}

// 0x8048d0
int ChatGroups::setFromChat(CommPlayerIndexIncludingGaia number, TChat *chat)
{
    if (chat != NULL) {
        int groupChanged = setGroupMask(number, chat->m_chatGroup);
        int mutedChanged = setMutedMask(number, chat->m_mutedPlayers);
        if (groupChanged || mutedChanged)
            return true;
    }
    return false;
}

// 0x804930
void TChat::setDestination(CommPlayerIndexIncludingGaia player, bool value)
{
    m_chatGroup.m_players[player.m_value] = value;
}

// 0x804950
void TChat::setOtherDestination(CommPlayerIndexIncludingGaia player, bool value)
{
    m_mutedPlayers.m_players[player.m_value] = value;
}

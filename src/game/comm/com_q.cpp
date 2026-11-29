// com_q.cpp: the queue of the players' commands (com_q.h). Every function
// but the template instances is written.
//
// Original path: game/comm/com_q.cpp, the path its check passes (0x5ab5d0).
// The file runs from 0x5aabe0 to 0x5ab950:
// - in front of it lie RGE_Combat_Object's methods (game/comm/com_obj.cpp,
//   up to 0x5aabe0). It starts with an instance of SyncLogger's log template
//   (0x5aabe0, `??$`, which GetNextItemOrdered calls), then the constructors
//   (the item's at 0x5aae90, the queue's at 0x5aaef0), two destructors of the
//   std::map's (0x5aafc0, 0x5ab020), the destructors (the item's at 0x5ab080,
//   the queue's at 0x5ab0d0) and the methods in the order of their names;
//   std::_Tree::clear (0x5ab820, `?clear@`) lies among them, so the methods
//   in front of it have names that sort before "clear" (GetNextItemOrdered,
//   at 0x5ab5d0, is named by its log text) and the two behind it (at
//   0x5ab8b0 and 0x5ab900) names that sort after it.
// - at 0x5ab950 CopyText<80> (a template) starts the next file
//   (game/comm/com_players.cpp, the provider's table of players).
// Its data are the two results GetNextItemOrdered and 0x5ab730 keep
// (0xaf1e38, 0xaf1e3c).
//
// The names but GetNextItemOrdered's are ours, chosen to sort where the
// functions lie.
//
// Not written here, as they come from templates:
//   0x5aabe0               SyncLogger's log for four arguments
//   0x5aafc0, 0x5ab020     the destructors of the std::map of the skipped
//                          sequence numbers
//   0x5ab820               std::_Tree::clear of that map
// Every other function of the file is written.

#include "game/comm/com_q.h"

#include <string.h>

#include "Decomp/Placeholders.h"

// The command GetNextItemUnordered gave last (0xaf1e38), and the one
// GetNextItemOrdered gave (0xaf1e3c).
char *g_lastUnorderedCommand;
char *g_lastOrderedCommand;

// Not reconstructed yet.

// The debugging log (0xdda27c) and its printf-like log, whose body this build
// compiles to nothing, folded with the game's other empty functions
// (0x44a090). It is a variadic method of TDebuggingLog, so the log goes on
// the stack as the first argument; declared here as the free function it
// compiles the same as.
extern TDebuggingLog *g_debuggingLog;
void FUN_0044a090(TDebuggingLog *log, const char *format, ...);

// 0x5aae90
CommQueue::Item::Item()
{
    m_data = NULL;
    Clear();
}

// 0x5aaef0
// The slots, at least 20 of them, and no sequence number to skip.
CommQueue::CommQueue(int size)
{
    m_lastFilledSlot = 0;
    m_lastSlot = 0;
    m_nextSlot = 0;
    m_size = size < 20 ? 20 : size;
    unk_0x8e8 = 0;
    unk_0x8e0 = 0;
    for (int i = 0; i < 500; i++)
        unk_0x110[i] = -1;
    m_items = NULL;
    CreateItems(m_size);
}

// 0x5ab080
CommQueue::Item::~Item()
{
    Clear();
}

// 0x5ab0d0
CommQueue::~CommQueue()
{
    delete[] m_items;
}

// 0x5ab180
// The slots are a ring: past the last comes the first again. A slot still
// holding a command has it destroyed in place (the item's destructor, which
// clears it) before the new one is kept.
int CommQueue::AddItem(unsigned int turn, unsigned int count, const void *data, unsigned int size,
                         CommPlayerIndexIncludingGaia player, int unk)
{
    int index = m_nextSlot;
    unsigned int next = index + 1;
    if (next == m_size)
        next = 0;
    m_nextSlot = next;
    if (m_items[index].m_size != 0)
        m_items[index].~Item();
    m_items[index].SetData(size, data);
    m_items[index].m_size = size;
    m_items[index].m_turn = turn;
    m_items[index].m_count = count;
    m_items[index].m_player = player.m_value;
    m_items[index].m_key = player.m_value * 1000;
    m_items[index].unk_0x18 = unk;
    m_items[index].unk_0x1c = -1;
    m_lastFilledSlot = index;
    return 1;
}

// 0x5ab240
void CommQueue::ClearItem(unsigned int index)
{
    if (index < m_size)
        m_items[index].unk_0x1c = 1;
}

// 0x5ab260
// The commands of the old slots move to the same slots of the new ones.
int CommQueue::CreateItems(unsigned int count)
{
    if (count < m_size)
        return 0;
    Item *items = new Item[count + 1];
    if (items == NULL)
        return 0;
    m_lastSlot = count;
    if (m_items != NULL) {
        for (unsigned int i = 0; i <= m_size; i++) {
            if (m_items[i].m_size != 0) {
                items[i].Init();
                items[i].m_key = m_items[i].m_key;
                items[i].m_turn = m_items[i].m_turn;
                items[i].SetData(m_items[i].m_size, m_items[i].m_data);
                items[i].m_player = m_items[i].m_player;
                items[i].m_size = m_items[i].m_size;
                items[i].unk_0x18 = m_items[i].unk_0x18;
            }
        }
        delete[] m_items;
    }
    m_items = items;
    m_size = count;
    m_skipped.clear();
    return 1;
}

// 0x5ab450
void CommQueue::EmptySkipped()
{
    m_skipped.clear();
}

// 0x5ab460
void CommQueue::FlushAll()
{
    FlushRange(0, 0);
    EmptySkipped();
}

// 0x5ab480
// TODO(decomp): the original's doing: the log's text has 7 conversions and the
// executable passes 6 arguments after it (0x5ab4c0 to 0x5ab4d0; FlushPlayerFrom
// the same, 0x5ab537 to 0x5ab544): Ctrl=%d reads past them.
void CommQueue::FlushPlayer(CommPlayerIndexIncludingGaia player)
{
    FUN_0044a090(g_debuggingLog, "Flushing queue for player %d", player.m_value);
    for (unsigned int i = 0; i <= m_lastSlot; i++) {
        if (player.m_value == m_items[i].m_player && m_items[i].m_size != 0 && m_items[i].unk_0x1c == -1) {
            FUN_0044a090(g_debuggingLog, "Remove Q #%d Seq=%d ToExecute %ld From P#%d Size=%d Code=%d Ctrl=%d ", i,
                         m_items[i].m_turn, m_items[i].m_player, m_items[i].m_size, m_items[i].unk_0x18,
                         m_items[i].m_key);
            ClearItem(i);
        }
    }
}

// 0x5ab500
// 0.952 (0.988 with a plain unsigned player): the player is a typed index
// by value, as the caller 0x5846d0 builds it on the stack (exact so); this
// build compares the item's player in a register with the argument in
// memory where the executable loads the argument (as FlushPlayer 0x5ab480);
// operand order, raw() and a typed compare tried (layout only).
// TODO(decomp): the original's doing: 6 arguments for the log's 7 conversions
// (0x5ab537 to 0x5ab544), as FlushPlayer.
void CommQueue::FlushPlayerFrom(CommPlayerIndexIncludingGaia player, unsigned int sequence)
{
    for (unsigned int i = 0; i <= m_lastSlot; i++) {
        if (player.m_value == m_items[i].m_player && m_items[i].m_turn >= sequence && m_items[i].m_size != 0
            && m_items[i].unk_0x1c == -1) {
            FUN_0044a090(g_debuggingLog, "Remove Q #%d Seq=%d ToExecute %ld From P#%d Size=%d Code=%d Ctrl=%d ", i,
                         m_items[i].m_turn, m_items[i].m_player, m_items[i].m_size, m_items[i].unk_0x18,
                         m_items[i].m_key);
            ClearItem(i);
        }
    }
}

// 0x5ab570
int CommQueue::FlushRange(unsigned int first, unsigned int last)
{
    int count = 0;
    for (unsigned int i = 0; i <= m_lastSlot; i++) {
        if (m_items[i].m_turn >= first && m_items[i].m_turn <= last || first == 0 && last == 0) {
            count++;
            if (m_items[i].m_size > 0)
                ClearItem(i);
        }
    }
    return count;
}

// 0x5ab5d0
// Only a command of the turn with the lowest key counts; of those, the one
// with the lowest count is taken.
void *CommQueue::GetNextItemOrdered(unsigned int turn, int *size)
{
    int found = -1;
    unsigned int lowestKey = 0xffffffff;
    for (unsigned int i = 0; i <= m_lastSlot; i++) {
        unsigned int key = m_items[i].m_key;
        if (key != 0 && m_items[i].m_size != 0 && m_items[i].unk_0x1c == -1 && !isSkipped(key) && key < lowestKey
            && m_items[i].m_turn == turn)
            lowestKey = key;
    }
    unsigned int lowestCount = 0xffffffff;
    for (unsigned int i = 0; i <= m_lastSlot; i++) {
        if (lowestKey == 0xffffffff)
            break;
        unsigned int key = m_items[i].m_key;
        if (key != 0 && m_items[i].m_size != 0 && m_items[i].unk_0x1c == -1 && key == lowestKey
            && m_items[i].m_turn == turn && m_items[i].m_count < lowestCount) {
            lowestKey = key;
            found = i;
            lowestCount = m_items[i].m_count;
        }
    }
    if (found == -1)
        return NULL;
    if (*size != 0)
        *size = m_items[found].m_size;
    g_lastOrderedCommand = m_items[found].m_data;
    ClearItem(found);
    if (g_syncLogger->FUN_0076bc60(6)) {
        Item &item = m_items[found];
        g_syncLogger->FUN_005aabe0(__FILE__, 398, 6,
                                   "--- GetNextItemOrdered => with comm: %d; @ worldTime: %d; Execturn: %d; From player:%d;  ---",
                                   item.m_data, item.m_count, item.m_turn, item.m_key / 1000);
    }
    return g_lastOrderedCommand;
}

// 0x5ab730
void *CommQueue::GetNextItemUnordered(int *size)
{
    for (unsigned int i = 0; i <= m_lastSlot; i++) {
        if (m_items[i].m_size != 0 && m_items[i].unk_0x1c == -1) {
            char *data = m_items[i].m_data;
            g_lastUnorderedCommand = data;
            *size = m_items[i].m_size;
            ClearItem(i);
            return data;
        }
    }
    return NULL;
}

// 0x5ab790
void CommQueue::Item::SetData(unsigned int size, const void *data)
{
    m_data = new char[size + 1];
    if (m_data != NULL && size != 0)
        memcpy_s(m_data, size + 1, data, size);
}

// 0x5ab8b0
int CommQueue::countItems(unsigned int turn, CommPlayerIndexIncludingGaia player)
{
    int count = 0;
    for (unsigned int i = 0; i <= m_lastSlot; i++) {
        if (m_items[i].m_size > 0 && m_items[i].unk_0x1c == -1 && player.m_value == m_items[i].m_player
            && m_items[i].m_turn == turn)
            count++;
    }
    return count;
}

// 0x5ab900
bool CommQueue::isSkipped(unsigned int key)
{
    return m_skipped.find(key) != m_skipped.end();
}

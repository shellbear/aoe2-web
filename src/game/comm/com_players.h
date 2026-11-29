// com_players.h: the players a network provider knows (IComm_Provider holds
// the table at its +0x4): for each a name, an address of 16 bytes and two
// flags. Partly reconstructed: com_players.cpp says what is written.
//
// Original path: not known; game/comm/com_players.cpp and .h are provisional
// (the file lies between game/comm/com_q.cpp and the provider's speed
// control). No name of the class survives (it has no virtual table); the
// names are ours.

#pragma once

#include <stddef.h>

// What the table keeps of a player's address: 16 bytes, copied whole.
struct CommPlayerAddress {
    unsigned int unk_0x0[4];
};

class CommProviderPlayers {
public:
    // A player, 0x60 bytes.
    struct Entry {
        char m_name[80];                // +0x0
        CommPlayerAddress *m_address;         // +0x50
        int unk_0x54;                   // +0x54
        int unk_0x58;                   // +0x58
        int unk_0x5c;                   // +0x5c, 1 once the player is added
    };

    // A hundred empty entries.
    CommProviderPlayers();                                      // 0x5ab970
    // Empty: its code is the game's other empty functions' (0x44a090).
    ~CommProviderPlayers();

    // Each setter does nothing for an index below 0 or above the count.
    void assignAddress(int index, CommPlayerAddress *address); // 0x5ab9d0
    int count();                                        // 0x5aba00
    // The address of a player; the first player's for an index out of
    // range.
    CommPlayerAddress getAddress(int index);                  // 0x5aba10
    int increaseCount();                                // 0x5aba50, the new count
    void setActive(int index, int active);              // 0x5aba60
    // 1 when the index was in range.
    int setName(int index, const char *name);           // 0x5aba90

    Entry m_entries[100];       // +0x0
    int m_count;                // +0x2580
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommProviderPlayers::Entry, m_address) == 0x50, "");
static_assert(sizeof(CommProviderPlayers::Entry) == 0x60, "");
static_assert(offsetof(CommProviderPlayers, m_count) == 0x2580, "");
static_assert(sizeof(CommProviderPlayers) == 0x2584, "");
#endif

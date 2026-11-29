// com_q.h: the queue of the commands the players send each other, kept until
// the turn they are to be carried out in (the comm handler's, at its +0xf0).
// Partly reconstructed: com_q.cpp says what is written.
//
// Original path: game/comm/com_q.cpp is the path its checks pass (0x5ab5d0);
// the header's is not known. No name of the class survives (it has no
// virtual table); the names are ours but GetNextItemOrdered, which its log
// text gives.

#pragma once

#include <stddef.h>

#include <map>

#include "engine/reflect/pending.h"

class CommQueue {
public:
    // A command in the queue, 0x24 bytes: who sent it, its key, the turn it
    // is for (+0x4), a count, and a copy of its bytes. +0x1c is -1 while the
    // command waits, 1 once it is taken out.
    class Item {
    public:
        Item();                                 // 0x5aae90
        ~Item();                                // 0x5ab080

        // Every field but the copy back to nothing; the command waits.
        void Init()
        {
            m_key = 0;
            m_turn = 0;
            m_count = 0;
            m_player = 0;
            m_size = 0;
            unk_0x18 = 0;
            unk_0x1c = -1;
        }
        // Init, and the copy freed.
        void Clear()
        {
            Init();
            if (m_data != NULL)
                delete m_data;
            m_data = NULL;
        }
        // Keeps a copy of a command's bytes, with a 0 after them.
        void SetData(unsigned int size, const void *data);     // 0x5ab790

        unsigned int m_key;   // +0x0
        unsigned int m_turn;   // +0x4, the turn (the log's "Execturn"; the flush logs' "Seq")
        unsigned int m_count;   // +0x8
        char *m_data;           // +0xc, the copy of the bytes
        unsigned int m_player;  // +0x10, the player who sent it
        unsigned int m_size;    // +0x14, the size of the bytes, 0 for a free slot
        unsigned int unk_0x18;  // +0x18
        int unk_0x1c;           // +0x1c, -1 while it waits
        int unk_0x20;           // +0x20
    };

    // A queue of at least 20 slots.
    CommQueue(int size);                                      // 0x5aaef0
    ~CommQueue();                                             // 0x5ab0d0

    // A command put in the next slot (a command left in it goes): the turn
    // it is for, its count in the turn, a copy of its bytes, the player who
    // gave it (and the player times 1000 at +0x0); it waits. Always 1.
    int AddItem(unsigned int turn, unsigned int count, const void *data, unsigned int size,
                CommPlayerIndexIncludingGaia player, int unk);    // 0x5ab180
    // Takes the command in a slot out of the queue.
    void ClearItem(unsigned int index);                         // 0x5ab240
    // Makes room for `count` slots and one more, keeping the commands
    // waiting; 0 when the queue is larger already or no memory is left.
    int CreateItems(unsigned int count);                        // 0x5ab260
    // Forgets the sequence numbers to skip.
    void EmptySkipped();                                        // 0x5ab450
    // Takes every command out.
    void FlushAll();                                            // 0x5ab460
    // Takes out the commands a player sent. The index comes by value in
    // memory: CommPlayer::clear (0x597760) builds it in its argument's
    // place.
    void FlushPlayer(CommPlayerIndexIncludingGaia player);      // 0x5ab480
    // Takes out the commands a player sent from a sequence number on.
    void FlushPlayerFrom(CommPlayerIndexIncludingGaia player, unsigned int sequence); // 0x5ab500
    // Takes out the commands whose sequence numbers lie from `first` to
    // `last` (every command when both are 0); how many there were.
    int FlushRange(unsigned int first, unsigned int last);     // 0x5ab570
    // The next command of a turn, in order (GetNextItemOrdered, 0x5ab5d0:
    // of the lowest key not skipped, the lowest count; kept in 0xaf1e3c and
    // taken out of the queue, its size given when *size is not 0), and the
    // first waiting in any order (0x5ab730, the comm handler's in its state
    // 3; kept in 0xaf1e38 and taken out of the queue, its bytes left in
    // place), with its size; NULL for none.
    void *GetNextItemOrdered(unsigned int turn, int *size);
    void *GetNextItemUnordered(int *size);
    // The commands of a player waiting for a turn (0x5ab8b0).
    int countItems(unsigned int turn, CommPlayerIndexIncludingGaia player);
    // Whether a key (the player times 1000) is among the skipped ones
    // (0x5ab900).
    bool isSkipped(unsigned int key);

    int m_lastFilledSlot;                        // +0x0, the slot last filled
    unsigned int m_lastSlot;               // +0x4, the last slot (the size)
    unsigned int m_size;                // +0x8, the slots in use
    char unk_0xc[0x100];
    Item *m_items;                      // +0x10c, m_size + 1 slots
    int unk_0x110[500];                 // +0x110
    int unk_0x8e0;                      // +0x8e0
    unsigned int m_nextSlot;             // +0x8e4, the next slot to fill
    int unk_0x8e8;                      // +0x8e8
    char unk_0x8ec[0x8];
    // +0x8f4, sequence numbers GetNextItemOrdered skips (only searched and
    // emptied in this build; a std::map of a key and a 4-byte value: its
    // nodes are 0x18 bytes and the key is compared as an unsigned int).
    std::map<unsigned int, unsigned int> m_skipped;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommQueue::Item, m_data) == 0xc, "");
static_assert(offsetof(CommQueue::Item, unk_0x1c) == 0x1c, "");
static_assert(sizeof(CommQueue::Item) == 0x24, "");
static_assert(offsetof(CommQueue, m_items) == 0x10c, "");
static_assert(offsetof(CommQueue, unk_0x8e0) == 0x8e0, "");
static_assert(offsetof(CommQueue, m_skipped) == 0x8f4, "");
static_assert(sizeof(CommQueue) == 0x8fc, "");
#endif

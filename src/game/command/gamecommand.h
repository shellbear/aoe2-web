// gamecommand.h: the kinds of command a player can give (GameCommandBase and
// GameCommand<T>, by RTTI): each has a number and a name, and describes a
// command of its kind as text. RGE_Command (command.h) keeps one of each in a
// tree by their numbers.
//
// Original path: game/command/gamecommand.cpp, the path its checks pass
// (0x56b450). Partly reconstructed: GameCommandBase's constructor and the
// order of its numbers. The names of the members and of the order are ours.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivetree.h"
#include "engine/strings/strings.h"

// 0x24 bytes. Its one slot is pure (0x8d6fc9, _purecall): each kind of
// command describes its own commands.
class GameCommandBase {
public:
    // 0x56b2e0: the number and the name, which it takes over.
    GameCommandBase(unsigned char id, String name);

    // Slot 0: a command of this kind (its record, starting with its number)
    // as text, for the logs.
    virtual String describe(const char *command) = 0;

    unsigned char m_id;             // +0x4
    String m_name;                  // +0x8, "RGE_COMMAND_STOP"...
    IntrusiveTreeLink m_link;       // +0x14, in RGE_Command's tree
};

// A kind of command whose record is T. The constructor is inline: the
// executable expands it, except for the kind of RGE_Command_Order, whose
// copy it kept out of line (0x805120, in command.cpp).
template <typename T>
class GameCommand : public GameCommandBase {
public:
    GameCommand(unsigned char id, String name) : GameCommandBase(id, name) {}

    // Each kind's own, an explicit specialisation (command.cpp from 0x806a90,
    // tcommand.cpp from 0x810670): it returns what an inline function of the
    // record makes.
    String describe(const char *command) override;
};

// 0x56b0e0: the order of two numbers of commands.
int compareCommandIds(const unsigned char &id, const unsigned char &other);

// The order of the tree of kinds of command: by their numbers.
struct GameCommandOrder {
    int operator()(const GameCommandBase &command, const GameCommandBase &other) const
    {
        return compareCommandIds(command.m_id, other.m_id);
    }
    int operator()(const GameCommandBase &command, const unsigned char &id) const
    {
        return compareCommandIds(command.m_id, id);
    }
};

// The kinds of command a world knows, by their numbers (class name not
// known): the tree, with one function of its own.
class GameCommandTypes : public IntrusiveTree<GameCommandBase, &GameCommandBase::m_link, GameCommandOrder> {
public:
    // 0x56b450: logs a command (its record, its number first) when the
    // channel's logging is on: what its kind says of it, "   %s at Turn#%d",
    // and for a command sent (11) or received (12) the world's time. The
    // kind is found by the tree's Find (0x56b440 jumps to its instance,
    // 0x56b370).
    void logCommand(unsigned char id, const void *command, int channel, unsigned int turn);
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(GameCommandBase, m_id) == 0x4, "");
static_assert(offsetof(GameCommandBase, m_name) == 0x8, "");
static_assert(offsetof(GameCommandBase, m_link) == 0x14, "");
static_assert(sizeof(GameCommandBase) == 0x24, "");
#endif

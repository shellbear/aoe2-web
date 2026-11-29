// interfacemessages.h: the interface's messages, the tables that say for
// each class of object what a click on one does and the help line that says
// so. There is a set for a mouse with two buttons ("Right-click to attack
// this unit!") and one for a mouse with one ("Click to attack this unit!");
// each has a table for the player with units selected (what they will do)
// and one without (what selects the object). Game::set_interface_messages
// (game/game.cpp) hands the game the set the options ask for.
//
// Original path: not known; interfacemessages.h is provisional
// (interfacemessages.cpp says where the data lie). The names are ours: the
// log calls the function that hands the tables on set_interface_messages.

#pragma once

#include <stddef.h>

// What a click on an object does and the help line that says so.
struct InterfaceMessage {
    int action;     // +0x0, what the click does, and the cursor that shows it
    int text;       // +0x4, the number of the help line's string; 0 for none
};

// The messages of a class of object, by whom the object belongs to.
// WorldPlayer's slot 41 (0x7403b0) picks the pair by the player's relation
// to the owner: the player himself (1), nature (0), an ally (2), a neutral
// player (3) and an enemy (4), in that order here.
struct InterfaceMessages {
    int object_class;           // +0x0, the class of the object: the entry's index
    InterfaceMessage own;       // +0x4
    InterfaceMessage gaia;      // +0xc
    InterfaceMessage ally;      // +0x14
    InterfaceMessage neutral;   // +0x1c
    InterfaceMessage enemy;     // +0x24
};

// The tables of the mouse with two buttons (0xab1fd8, 0xab2a80) and their
// counts (0xab3528, 0xab352c, 62 each), and those of the mouse with one
// (0xab3530, 0xab3fd8; 0xab4a80, 0xab4a84). The first table of a set is for
// the player with units selected, the second for the player without.
extern InterfaceMessages g_twoButtonActionMessages[62];
extern InterfaceMessages g_twoButtonSelectMessages[62];
extern int g_twoButtonActionMessageCount;
extern int g_twoButtonSelectMessageCount;
extern InterfaceMessages g_oneButtonActionMessages[62];
extern InterfaceMessages g_oneButtonSelectMessages[62];
extern int g_oneButtonActionMessageCount;
extern int g_oneButtonSelectMessageCount;

// What a selected object of each class lets the selection do (0xab4a88, the
// bits of WorldPlayer's +0x250: see WorldPlayer::vfunc_41), and the number
// of classes (0xab4b80, 62). WorldPlayer's slot 40 reads them.
extern unsigned int g_classAbilities[62];
extern int g_classAbilityCount;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(InterfaceMessage) == 0x8, "");
static_assert(offsetof(InterfaceMessages, own) == 0x4, "");
static_assert(offsetof(InterfaceMessages, enemy) == 0x24, "");
static_assert(sizeof(InterfaceMessages) == 0x2c, "");
#endif

// victorytype.h: the kinds of victory a game can have (VictoryType) and the
// amounts some of them take (VictoryAmountType), with the table of the kinds
// by their numbers (victorytype.cpp).
//
// Original path: not known; game/settings/victorytype.h is provisional. The
// class names are from RTTI (VictoryType, VictoryAmountType, both derived
// from RefCounted; their deleting destructors are 0x627b20 and 0x627a80, the
// compiler's). Every member name is ours.

#pragma once

#include <stddef.h>

#include <array>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"

// One choice of a list of a kind of victory: its text and the value it
// stands for. 0x18 bytes; its copies and its destructor are the compiler's.
class VictoryChoice {
public:
    // Inline. Takes the text by reference: the executable copies each text
    // of the table's lists from a temporary into the choice (0x41ea20).
    VictoryChoice(const LocalizedString &text, int value) : m_text(text), m_value(value) {}

    LocalizedString m_text;             // +0x0
    int m_value;                        // +0x14
};

// The amounts a kind of victory takes (a score, a number of years...): the
// text that describes them, the rollover of their list, and the choices.
class VictoryAmountType : public RefCounted {
public:
    // 0x627e80
    VictoryAmountType(const LocalizedString &title, const LocalizedString &rollover,
                      const std::vector<VictoryChoice> &choices);

    LocalizedString m_title;            // +0x8
    LocalizedString m_rollover;         // +0x1c
    std::vector<VictoryChoice> m_choices; // +0x30
};

// A kind of victory: its number, its name, the text that describes it,
// whether teams may be locked in it, and the amounts it takes. 0x50 bytes.
class VictoryType : public RefCounted {
public:
    // 0x627f60
    VictoryType(const int &id, const LocalizedString &name, const LocalizedString &description,
                int allowsLockedTeams, const ref_ptr<VictoryAmountType> &amounts);

    int m_id;                           // +0x8
    LocalizedString m_name;             // +0xc
    LocalizedString m_description;      // +0x20
    LocalizedString unk_0x34;           // +0x34, no text (the constructor's)
    // Nonzero for the kinds that keep teams locked when the options lock
    // them (the options' validation unlocks the teams otherwise); 0 only
    // for kind 11.
    int m_allowsLockedTeams;            // +0x48
    ref_ptr<VictoryAmountType> m_amounts; // +0x4c, NULL for a kind without an amount
};

// The kinds of victory by their numbers (0xaf2ba8, 13 of them; static
// initialiser 380 makes them). A std::array: the initialiser makes a
// temporary one and copies it in (the eh vector copy), and the temporary's
// unwinding calls the array's destructor, 0x6280d0.
extern std::array<ref_ptr<VictoryType>, 13> g_victoryTypes;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(VictoryChoice) == 0x18, "");
static_assert(offsetof(VictoryChoice, m_value) == 0x14, "");
static_assert(offsetof(VictoryAmountType, m_choices) == 0x30, "");
static_assert(offsetof(VictoryType, m_allowsLockedTeams) == 0x48, "");
static_assert(sizeof(VictoryType) == 0x50, "");
static_assert(sizeof(VictoryAmountType) == 0x3c, "");
static_assert(offsetof(VictoryType, m_amounts) == 0x4c, "");
#endif

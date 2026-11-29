// taunts.h: the taunts, the numbered sound files a player sends through the
// chat (TauntPlayer: class name not known; it has no virtual table). The
// chat keeps one (TChat::m_taunts). Written in taunts.cpp.
//
// Original path: not known; taunts.h is provisional. Its code lies among the
// old files directly under the source tree (0x84b140 on), behind
// RGE_Task_List's. Its methods read a taunt's number from a chat line
// (0x84b1c0) and play the taunt of a number from 1 to 999, looking for the
// file "%.2d *.mp3" (0x84b2a0).

#pragma once

#include <stddef.h>

#include <array>

#include "engine/core/refcounted.h"

// A struct: /sdl does not zero it before its constructor (the chat's `new`
// does not).
struct TauntPlayer {
    TauntPlayer();                  // 0x84b140
    // Out of line (the chat's destructor calls it); its copy is folded with
    // others of the same code (0x4726a0).
    ~TauntPlayer();

    // 0x84b550: a chat message looked at: "!MUTE" and "!UNMUTE" from the
    // local player turn the taunts off and on (0x84b5e0); unless they are
    // off, the taunt of the number the message starts with played; that
    // number (0 for none).
    int handleChatMessage(const char *message, bool fromLocal);
    // 0x84b5e0: the taunts turned off (or on), kept in option 15 of the
    // registry (1 when on), and the options written.
    void setDisabled(bool disabled);
    // 0x84b1c0: the number a message starts with (0 for none).
    int parseTauntNumber(const char *message);
    // 0x84b2a0: the taunt of a number played (the file "%.2d *.mp3" of the
    // taunts' folder looked for); whether a file was found.
    bool playTaunt(int number);

    // +0x0, the taunts playing (each a sound of the sound manager).
    // TODO(decomp): the element type is not settled.
    std::array<ref_ptr<RefCounted>, 4> unk_0x0;
    bool m_disabled;                // +0x10, option 15 of the registry is not 1
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TauntPlayer, m_disabled) == 0x10, "");
static_assert(sizeof(TauntPlayer) == 0x14, "");
#endif

// commplayerinfo.h: what the interface shows of a network player's
// connection: a text and the style it is drawn in (commplayerinfo.cpp).
//
// Original path: not known; game/comm/commhandler/commplayerinfo.h is
// provisional. The class has no virtual table, so RTTI does not name it; the
// name CommPlayerInfo and the member names are ours. The class is only a
// String and a ui::TextStyle (0x24 bytes): the game setup screen keeps the
// value this makes in a control's own fields, the text and its style, and
// draws it with the control (0x65e104: the text and the style go to the
// control at the screen's +0x2f4). The text is the player's state as the
// network code sees it: the ping in milliseconds while its connection is up,
// "hndshkng" (the language's 180001) while it handshakes, nothing while it is
// dead, and "[R]" in front of it when the connection goes through Steam's
// relay network. The style's foreground colour is the connection's state
// (ColorPreset's ConnectionDead, ConnectionHandShaking and the three ping
// colours), its background the outline of the interface's seventh player
// colour (g_uiPlayerColors[6].m_outline, black in UiColors.txt) and its style
// DropShadow.
//
// The file of its own: the function lies at 0x5960a0, after the comm player
// stopwatch's methods (game/comm/commhandler/commplayertimer.cpp, 0x596010 to
// 0x596080) and before the comm players' file (commplayer.cpp, from
// 0x5963a0). Within a file the compiler emits the functions in the order of
// their decorated names, constructors in front of methods, so a constructor
// that sorts behind CommPlayerTimer's methods but in a file of its own lies
// where this one does. It is the only function of the file the executable
// keeps out of line.

#pragma once

#include <stddef.h>

#include "engine/strings/strings.h"
#include "engine/ui/textstyle.h"

class CommPlayer;

class CommPlayerInfo {
public:
    // The state of a player's connection as the interface shows it, with a
    // ping of at most 500 ms when `clampPing` is set (the setup screen's
    // block makes one to show a player; 0x5960a0).
    CommPlayerInfo(CommPlayer *player, bool clampPing);

    String m_text;              // +0x0, the ping, "hndshkng", "" or "[R]..."
    ui::TextStyle m_textStyle;  // +0xc, the colour of the state
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommPlayerInfo, m_text) == 0x0, "");
static_assert(offsetof(CommPlayerInfo, m_textStyle) == 0xc, "");
static_assert(sizeof(CommPlayerInfo) == 0x24, "");
#endif

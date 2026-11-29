// commplayerinfo.cpp: what the interface shows of a network player's
// connection (commplayerinfo.h).
//
// Original path: not known; game/comm/commhandler/commplayerinfo.cpp is
// provisional. The function is 0x5960a0, the only one of its file the
// executable keeps out of line: the comm player stopwatch's file
// (game/comm/commhandler/commplayertimer.cpp, which ends at 0x596080) lies in
// front of it, the comm players' file (commplayer.cpp, from 0x5963a0)
// behind. The file's constructor sorts behind the stopwatch's methods (a
// constructor is emitted before them within one file, so this is another
// file's) and in front of the comm players' template instances (`??$`, which
// start their file).
//
// The function at 0x5960a0 is a constructor: `this` comes in ecx and is the object it fills,
// it returns that in eax, and it pops two arguments, a CommPlayer * and a
// bool. It fills a String (the state's text) and a ui::TextStyle (the state's
// colour, on the outline of the seventh player colour, as a drop shadow).
// Three of the interface's call sites make one, each of a player and a flag
// that says whether to clamp the ping to 500 ms: the game setup screen's
// refresh (0x65e104, false), which hands the text and the style to the
// control at its +0x2f4, and two screens that walk the players (0x703d34,
// true, and 0x6b147a, false). The default TextStyle, inlined here, is the
// first four fields: White on Black, DropShadow, true.
//
// The player (its own file is not reconstructed): the state checks
// at 0x598880, 0x598a20 and 0x598a60, the stopwatch's elapsed time at 0x598450,
// and the players' local player at 0x598330. The connection at the player's
// +0x8 is a RefCounted whose third and fourth virtual functions this file
// calls: the state (0 handshaking, 2 dead, anything else up) and whether it
// goes through Steam's relay network.

#include "game/comm/commhandler/commplayerinfo.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/core/timesystem.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/uicolor.h"
#include "game/comm/commhandler/commplayer.h"

// The text of a number in the language, or "" (written out as the other
// files have it; the original's helper is not known).
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x5960a0
CommPlayerInfo::CommPlayerInfo(CommPlayer *player, bool clampPing)
{
    if (!player->hasWorldPlace() && !player->isSpectator())
        return;

    if (!player->isPerson())
        player = g_commPlayers.getHost();

    ref_ptr<RefCounted> connection = player->m_channel;
    CommP2PChannel *connectionState = static_cast<CommP2PChannel *>(connection.pointer);
    // A player without a connection is shown as a dead one.
    int state = connection.pointer != NULL ? connectionState->getState() : 2;

    ui::Color colour;
    if (state == 0) {
        // "hndshkng".
        m_text = localizedText(180001);
        colour = g_uiColors[ColorPreset::ConnectionHandShaking];
    } else if (state == 2) {
        colour = g_uiColors[ColorPreset::ConnectionDead];
    } else {
        TimeSystem::TimeMs ping = player->isPerson() ? player->getPingTime() : 0;
        if (clampPing && ping > 500)
            ping = 500;
        m_text = String("%d", ping);
        if (ping <= 200)
            colour = g_uiColors[ColorPreset::ConnectionLowPing];
        else if (ping <= 400)
            colour = g_uiColors[ColorPreset::ConnectionMediumPing];
        else
            colour = g_uiColors[ColorPreset::ConnectionHighPing];
    }
    if (connection.pointer != NULL && connectionState->isRelayed())
        m_text = "[R]" + m_text;
    m_textStyle = ui::TextStyle(colour, g_uiPlayerColors[6].m_outline, ui::TextStyle::DropShadow);
}

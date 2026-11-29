// playernamedropdowndata.cpp: the choices of the game setup screen's
// player-name drop-down lists (playernamedropdowndata.h).
//
// Original path: not known. The functions below are the game setup screen
// file's (game/ui/gamesetupscreen.cpp, 0x644550 to 0x662330), split out with
// their classes: the addresses in the comments are that file's. The four
// constructors are defined in the header, where the screen's code inlines them
// as the executable does; 0x6485a0, between them, is the copy of the computer
// player's the compiler kept out of line. Each class's deleting destructor
// (0x64a570 and 0x64a5f0, and 0x475850 folded for the two slots) is the
// compiler's, made from the destructor.
//
// Not written here, as they are not methods of these classes: 0x654d10 and
// 0x654f90, which fill the screen's drop-down lists, take the GameSetupScreen
// (their `this` has the screen's members at +0x898 and +0xbd8 and the player
// slots at +0x2dc); 0x647110, 0x6471a0, 0x647200 and 0x647260 read the lines
// of the panels' text lists (their `this` has the list of lines at +0x180 and
// the chosen line at +0x18c, or a pointer to such a panel at +0x22c).

#include "game/ui/gamesetupscreen/playernamedropdowndata.h"

#include <stddef.h>
#include <stdlib.h>

#include <utility>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "game/settings/gameoptionsplayer.h"

// Defined here.

// 0x605a70
String PlayerNameDropDownDataRealPerson::getName() const
{
    return m_name;
}

// The same bytes as the person's, which the linker folded with them at
// 0x605a70.
String PlayerNameDropDownDataAi::getName() const
{
    return m_name;
}

// 0x655060
void PlayerNameDropDownDataAi::setPlayer(GameOptionsPlayer *player) const
{
    player->setComputer(m_aiScriptBaseName);
}

// 0x6550e0
void PlayerNameDropDownDataClosed::setPlayer(GameOptionsPlayer *player) const
{
    player->setClosed();
}

// 0x6550f0
void PlayerNameDropDownDataOpen::setPlayer(GameOptionsPlayer *player) const
{
    player->setOpen();
}

// 0x655100
void PlayerNameDropDownDataRealPerson::setPlayer(GameOptionsPlayer *player) const
{
    player->setHumanPlayer(m_steamId, m_playerName);
}

// 0x6557c0
// 0.898 with the null test first, returning
// false: the executable calls the string's comparison and returns; the
// compiler here returns with a jump to it (a tail call), the same code.
bool PlayerNameDropDownDataAi::equals(const PlayerNameDropDownData *other) const
{
    const PlayerNameDropDownDataAi *ai = dynamic_cast<const PlayerNameDropDownDataAi *>(other);
    if (ai == NULL)
        return false;
    return ai->m_aiScriptBaseName == m_aiScriptBaseName;
}

// 0x655800
bool PlayerNameDropDownDataClosed::equals(const PlayerNameDropDownData *other) const
{
    return dynamic_cast<const PlayerNameDropDownDataClosed *>(other) != NULL;
}

// 0x655830
bool PlayerNameDropDownDataOpen::equals(const PlayerNameDropDownData *other) const
{
    return dynamic_cast<const PlayerNameDropDownDataOpen *>(other) != NULL;
}

// 0x655860
bool PlayerNameDropDownDataRealPerson::equals(const PlayerNameDropDownData *other) const
{
    const PlayerNameDropDownDataRealPerson *person =
        dynamic_cast<const PlayerNameDropDownDataRealPerson *>(other);
    if (person == NULL)
        return false;
    return !(person->PlayerNameDropDownDataRealPerson::getName() != m_name ||
             person->m_steamId != m_steamId);
}

// 0x655bb0
String PlayerNameDropDownDataClosed::getName() const
{
    _itoa_s(9684, DAT_00ada368, 100, 10); // "Closed"
    const char *text = g_localization->GetString(DAT_00ada368);
    if (text == NULL)
        text = "";
    return String(text);
}

// 0x655c50
String PlayerNameDropDownDataOpen::getName() const
{
    _itoa_s(9685, DAT_00ada368, 100, 10); // "Open"
    const char *text = g_localization->GetString(DAT_00ada368);
    if (text == NULL)
        text = "";
    return String(text);
}

// 0x656e40
bool PlayerNameDropDownDataAi::matches(const GameOptionsPlayer *player) const
{
    if (player->mHumanity != 4)
        return false;
    if (player->mAiScriptBaseName != m_aiScriptBaseName)
        return false;
    return true;
}

// 0x656e70
bool PlayerNameDropDownDataClosed::matches(const GameOptionsPlayer *player) const
{
    return player->mHumanity == 1;
}

// 0x656e90
bool PlayerNameDropDownDataOpen::matches(const GameOptionsPlayer *player) const
{
    return player->mHumanity == 0;
}

// 0x656eb0
// Same 0.82: the executable walks the three values with a pointer and the
// source indexes them; the code does the same. A range-for and a
// pointer loop both unroll the walk here (0.734); kept the index.
bool PlayerNameDropDownDataRealPerson::matches(const GameOptionsPlayer *player) const
{
    const int humanities[] = {2, 3, 6};
    for (int i = 0; i != 3; ++i) {
        if (player->mHumanity == humanities[i])
            return player->mSteamId == m_steamId;
    }
    return false;
}

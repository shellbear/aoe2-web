// gamespeed.cpp: the speeds of a game (gamespeed.h).
//
// Original path: not known (provisional). The file runs from 0x6165b0
// to 0x616610: in front of it the file of the options of the game's screen
// (the score's mode, whether the score and the time are shown: its reading
// and writing, 0x616120 and 0x616360, whose names the Definitive Edition's
// Game/Settings/GameScreenOptions.cpp keeps behind GameOptionsPlayer.cpp)
// ends; behind it game/settings/hotkeyhandlerbase.cpp starts. It is a file
// of its own: the two functions cannot sort behind the screen options'
// methods. The directory's files lie in the order of their names, so its
// name sorts between "gamescreenoptions" and "hotkeyhandlerbase". The two
// functions lie in the order of their decorated names. Its static
// initialiser is the 355th (0x41e4c0), which makes the table; the
// constructor it calls is the instance of std::vector's of the earlier
// file game/dlc/gameversionmanager.cpp (0x5d7900), and 0x9a84f0 destroys
// the table at exit.

#include "game/settings/gamespeed.h"

#include <utility>
#include <vector>

// Defined here.

// 0x41e4c0 (static initialiser 355)
std::vector<std::pair<int, float>> g_gameSpeeds = {
    {0, 1.0f}, {1, 1.5f}, {2, 2.0f}, {3, 4.0f}, {4, 8.0f},
};

// 0x6165b0
int findGameSpeed(float speed)
{
    for (std::vector<std::pair<int, float>>::const_iterator it = g_gameSpeeds.begin(); it != g_gameSpeeds.end(); ++it) {
        if (it->second >= speed)
            return it->first;
    }
    return g_gameSpeeds[g_gameSpeeds.size() - 1].first;
}

// 0x6165f0
// The speed passes through a local: the binary copies it to the stack before
// it loads it.
float getGameSpeed(int id)
{
    float speed = g_gameSpeeds[id].second;
    return speed;
}

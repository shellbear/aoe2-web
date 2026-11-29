// gamespeed.h: the speeds a game can be played at, by their numbers: 0 to 4
// for 1.0, 1.5, 2.0, 4.0 and 8.0 (a game's options keep the speed itself,
// game/settings/gameoptions.h).
//
// Original path: not known; game/settings/gamespeed.cpp is provisional
// (gamespeed.cpp says why). The names are ours.

#pragma once

#include <utility>
#include <vector>

// 0x6165b0: the number of the first speed at least as fast as `speed`, or
// the last one's when none is.
int findGameSpeed(float speed);
// 0x6165f0: the speed of a number.
float getGameSpeed(int id);

// The speeds by their numbers (0xaf290c): the number and the speed.
extern std::vector<std::pair<int, float>> g_gameSpeeds;

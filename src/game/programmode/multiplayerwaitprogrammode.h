// multiplayerwaitprogrammode.h: the program mode a multiplayer game starts
// in (MultiPlayerWaitProgramMode, by RTTI; 0x58 bytes, a class /sdl zeroes
// before its constructor): the game waits there for the other players. Not
// reconstructed yet: declared for Game's start of a game's screen.
//
// Original path: not known; game/programmode/multiplayerwaitprogrammode.h is
// provisional (its constructor, 0x5ef770, follows MovieProgramMode's code).

#pragma once

#include "game/basegame.h"

class Game;

class MultiPlayerWaitProgramMode : public ProgramMode {
public:
    MultiPlayerWaitProgramMode(Game *game);                         // 0x5ef770

    // A pointer member, as /sdl's zeroing of a new object shows the class has.
    void *unk_0xc;                                                  // +0xc
    char unk_0x10[0x48];
};

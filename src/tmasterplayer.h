// tmasterplayer.h: the game's template of a player of a civilization
// (TRIBE_Master_Player, by RTTI): the engine's (masterplayer.h) with the
// game's kinds of master object.
//
// Original path: not known; tmasterplayer.cpp is provisional, after the
// class. Reconstructed: the constructor, the destructor and slots 2 and 4.

#pragma once

#include "masterplayer.h"

// 0x34 bytes; slots 0, 2 and 4 are its own.
class TRIBE_Master_Player : public RGE_Master_Player {
public:
    // 0x8d1b30: the engine's reading, then +0x30 set.
    TRIBE_Master_Player(Result *result, Stream *stream);
    ~TRIBE_Master_Player() override;                                    // slot 0, 0x8d1c60 (0x8d1c10)
    // Slot 2 (0x8d1c90): the game's master types (15 tree, 70 combat, 80
    // building), the engine's for the others.
    Result createObject(Stream *stream, unsigned char type, MasterSprites *sprites, MasterSounds *sounds,
                        short index) override;
    // Slot 4 (0x8d2010): the game's master types from the text form, the
    // engine's for the others.
    void createObjectText(FILE *infile, unsigned char type, MasterSprites *sprites, MasterSounds *sounds,
                          short index) override;
};

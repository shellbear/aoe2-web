// rgesound.h: a sound of the game's data (RGE_Sound, by RTTI): the sounds
// the data file lists, each a set of wave files to choose from.
//
// Original path: not known; rgesound.h is provisional. The class name is
// from RTTI; the names of its fields are the texts of its reading's checks
// ("&id", "&play_at_update_count", "&sound_num", "&(soundInfo.percent)",
// "&(soundInfo.player_id)", "&(soundInfo.culture)"). Reconstructed in
// rgesound.cpp: the constructor, which reads one, and an item's loading of
// its file. The item's constructor (0x603b40) and destructor (0x6042d0) are
// the compiler's, kept out of line; 0x6038d0 is std::vector's growth for
// push_back, from the template.
//
// In the data file (checked against empires2_x2_p1.dat: 548 sounds, ids 0
// to 547, 2241 files): id, play_at_update_count and sound_num (shorts), a
// 4-byte cache time, then sound_num items of 23 bytes: a 13-byte file name,
// a 4-byte resource number, and the percent, player id and culture
// (shorts). This build keeps the id only: play_at_update_count, sound_num
// and the cache time are read into locals and dropped.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"

class StaticSound;

class Stream;

// One file of a sound (the reading's soundInfo). 0x20 bytes. Its
// constructor and destructor are implicit: the reading value-initialises one
// (the zeroed block, then 0x603b40, which clears the numbers again: their
// initialisers below). TODO(decomp): 0x603b40 also clears the name's first
// byte after the sound's pointer is made, which no initialiser here gives.
struct RGE_Sound_Info {
    // 0x604590: the sound of its file, a wave resource of the manager's.
    void load();

    char m_fileName[13];            // +0x0
    int m_resource = 0;             // +0x10
    short m_percent = 0;            // +0x14
    short m_playerId = 0;           // +0x16
    short m_culture = 0;            // +0x18
    ref_ptr<StaticSound> m_sound;   // +0x1c, loaded only when the sounds are preloaded
};

// 0x18 bytes. Slot 1 is the deleting destructor (0x604380).
class RGE_Sound : public RefCounted {
public:
    // 0x603ba0: reads the sound from the data file and, when `preload` is
    // set, loads its files; the first failure goes to `result`.
    RGE_Sound(Result *result, Stream *stream, bool preload);
    // 0x604320: out of line, its body the compiler's (the infos' vector
    // destroyed); only the deleting destructor (0x604380) calls it.
    ~RGE_Sound() override;
    // 0x604790: one of its files for the player and the culture (-1 in a
    // file for any) played, chosen at random by their percents (none when
    // a draw of 0 to 100 is above their sum), with a pan and a volume (in
    // hundredths of a decibel); mode 2 plays only when that file is not
    // playing, any other cuts it first. Nothing while the world's new game
    // runs (DAT_00af2740). An object's making passes (1, 0, 0, -1, -1).
    void play(int playMode, int pan, int volume, short playerId, short culture);
    // 0x604750: one of its files chosen at random by their percents (a
    // draw of 0 to 100), NULL when the draw is above their sum (the game
    // screen's terrain sound).
    RGE_Sound_Info *pickInfo();
    // Stops the sound: empty in this build, and not inline (the world's slot
    // 8 calls it for each sound; the linker folded it with the other empty
    // functions, at 0x44a090).
    void stop();

    short m_id;                                 // +0x8
    std::vector<RGE_Sound_Info> m_infos;        // +0xc
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Sound_Info, m_resource) == 0x10, "");
static_assert(sizeof(RGE_Sound_Info) == 0x20, "");
static_assert(offsetof(RGE_Sound, m_infos) == 0xc, "");
static_assert(sizeof(RGE_Sound) == 0x18, "");
#endif

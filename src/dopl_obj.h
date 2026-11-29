// dopl_obj.h: RGE_Doppleganger_Object (by RTTI; 0xf0 bytes, derived from
// RGE_Animated_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9e76bc); its members are laid out from its constructor.
//
// Original path: not known; dopl_obj.cpp is provisional. Reconstructed,
// its save, load and rehook (slots 12, 143 and 11) included.

#pragma once

#include <stddef.h>

#include "ani_obj.h"

struct RGE_Tile;

class RGE_Master_Doppleganger_Object;

class RGE_Doppleganger_Object : public RGE_Animated_Object {
public:
    // 0x88b980: the animated object's part, its own members' defaults, set
    // up (init, slot 198) when `setUp` is set; then the object it stands for
    // is copied: its master, owner, id, sprite (a building's head unit's
    // when it has one), sprites, frame and colours.
    RGE_Doppleganger_Object(RGE_Master_Doppleganger_Object *master, WorldPlayerBase *owner, float x, float y,
                            float z, int setUp, RGE_Static_Object *original);
    // 0x88bc10: the animated object's part made empty (its constructor
    // from a stream without the load), its own members cleared, the load
    // (slot 143) when asked to, then its own part read.
    RGE_Doppleganger_Object(Result *result, Stream *stream, class BaseWorld *world, int load);
    // Slot 0 (0x88c0b0 deleting) is the compiler's, not declared
    // (no vtable store before the base's destructor, as the
    // executable's). The class's key function is destroy.
    // Slot 2 (0x88c750): before it is let go, the doppleganger of a dead
    // farm (master 357 on farm ground, 7) or of a dead rice farm (1188 on
    // 63) with no farm of its kind (50, 1187) on its tile any more gives
    // its ground back (dirt 27, or 54) when the viewed player sees it (one
    // of its footprint's tiles, or the fog off and the map shown or
    // explored); then let go as any object.
    void destroy() override;
    unsigned char update() override;                                    // slot 9, 0x88d3b0
    Result rehook() override;                                           // slot 11, 0x88c950
    Result save(Stream *stream) override;                               // slot 12, 0x88cc20
    Result load(Stream *stream, class BaseWorld *world) override;       // slot 143, 0x88d1b0
    // Slot 196 (0x88c4e0): made again, as recycle is, for another original.
    virtual void recycleAs(RGE_Master_Doppleganger_Object *master, WorldPlayerBase *owner, float x, float y,
                           float z, RGE_Static_Object *original);
    // Slot 197 (0x88d530): the other dopplegangers of the same original on
    // its tile: one of its own owner's is let go (slot 29); another
    // player's and this one each note the other's owner (+0xe0).
    virtual void mergeOnTile();
    // Slot 198 (0x88d340): the animated object's set-up, then its class
    // (25) and the visibility word of its tile; returns 1.
    virtual int init(RGE_Master_Doppleganger_Object *master, WorldPlayerBase *owner, float x, float y, float z);

    // 0x88c110: whether an object of a master (not a doppleganger) stands
    // on a tile.
    int tileHasObject(RGE_Tile *tile, short masterId);
    // 0x88cfb0: the tiles under the original's size given a terrain (27,
    // dirt, takes only the ground of farms and of terrains 0, 3, 9, 12, 32
    // and 34), but for four tiles a town centre (109) keeps; the map made
    // again where any changed.
    void restoreGround(unsigned char terrain);

    RGE_Static_Object *m_original;      // +0xc8, the object it stands for; NULL once that is gone
    WorldPlayerBase *m_originalOwner;   // +0xcc
    RGE_Master_Static_Object *m_originalMaster; // +0xd0
    int m_originalPlayer;               // +0xd4, the original's owner's index
    unsigned int *m_tileVisibility;     // +0xd8, its tile's word in g_unifiedVisMapRows
    unsigned int m_lastVisibility;              // +0xdc, the visibility it last saw
    // +0xe0: a bit for each player known to see it too (one with a
    // doppleganger of the same original here, or one its owner shares
    // sight through: update).
    unsigned int m_alsoSeenByBits;
    unsigned char m_mapDrawLevel;       // +0xe4, the original's master's
    unsigned char m_mapColor;           // +0xe5, with draw level 3
    unsigned char m_multiUnifiedPoints;             // +0xe6, a combat object's +0x188 (its footprint's points, 1 on)
    unsigned char m_isPendingRemoval;             // +0xe7, set to be let go once it is seen (update)
    int m_originalId;                   // +0xe8, -1 for none
    int unk_0xec;                       // +0xec
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Doppleganger_Object, m_original) == 0xc8, "");
static_assert(offsetof(RGE_Doppleganger_Object, m_originalId) == 0xe8, "");
static_assert(sizeof(RGE_Doppleganger_Object) == 0xf0, "");
#endif

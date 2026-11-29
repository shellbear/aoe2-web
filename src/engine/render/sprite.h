// sprite.h: the sprites of the engine: a sprite of the game's data (an
// animation of shapes, with its sounds and the sprites drawn with it) and the
// table of frame offsets. Partly reconstructed (see sprite.cpp).
//
// Original path: engine/render/sprite.cpp is the source path the table's
// constructor passes (the header's name is assumed). The class names
// RGE_Sprite and SpriteFrameOffsetTable (Singleton<SpriteFrameOffsetTable>)
// are from RTTI; RGE_Sprite's member names follow the community's names for
// the data file's fields ("Graphic" there); the others are ours.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"

class RGE_Color_Table;
class RGE_Sound;
class Stream;
class TShape;

// A sprite drawn with another (a delta): 16 bytes, as the data file has them.
// The sprite is found by its number once every sprite is read (0x45c860).
struct RGE_Sprite_Delta {
    // 0x45bb30: the frame the delta's sprite shows at the sprite's frame:
    // for a sprite of the sequence type 4, offset by the table of frame
    // offsets' number at the delta's index (the deltas out of step), within
    // its frame count.
    int frameAt(int frame, int index);

    short m_spriteId;               // +0x0
    short unk_0x2;                  // +0x2
    class RGE_Sprite *m_sprite;     // +0x4, a number in the file
    short m_offsetX;                // +0x8
    short m_offsetY;                // +0xa
    short m_displayAngle;           // +0xc
    short unk_0xe;                  // +0xe
};

// The sounds of one angle: three, each at a frame. 0x14 bytes; the file has
// the frames and the sounds' numbers, 12 bytes an angle.
struct RGE_Sprite_Angle_Sounds {
    RGE_Sound *m_sounds[3];         // +0x0
    short m_frames[3];              // +0xc
};

// 0x84 bytes. Slot 1 is the deleting destructor (0x45bb00); the destructor
// is 0x45ba20.
class RGE_Sprite : public RefCounted {
public:
    // 0x45b060: reads the sprite from the data file: its fields in the
    // file's order, its sound found among the world's by number, its deltas
    // and, when it has them, its angles' sounds; with `preload`, loads its
    // shapes (0x45c3a0). The first failure goes to `result`.
    RGE_Sprite(Result *result, Stream *stream, std::vector<ref_ptr<RefCounted>> *sounds,
               std::vector<ref_ptr<RGE_Color_Table>> *colorTables, bool preload);
    ~RGE_Sprite();                                          // 0x45ba20

    // 0x45bb70: the edits' `A`: another sprite added as a delta at an
    // offset, drawn at every angle (-1); its index, or -1 when there is no
    // memory for it.
    short addDelta(RGE_Sprite *sprite, short x, short y);
    // 0x45c3a0: loads the sprite's shape ("<file name>.shp", or its
    // resource), once; false when it is not to be loaded or could not be.
    bool loadShape();
    // 0x45c4e0: lets go of the shape, to be loaded again when drawn.
    void releaseShape(std::vector<ref_ptr<RGE_Sprite>> *sprites);
    // 0x45c550: the edits' `C`: a delta moved to an offset.
    void moveDelta(short index, short x, short y);
    // 0x45c860: once every sprite is read, its deltas' sprites found by their
    // numbers among the world's (-1 for itself); then its shape let go.
    Result resolveDeltas(std::vector<ref_ptr<RGE_Sprite>> *sprites);
    // 0x45c940: the edits' `D`: a delta dropped.
    void removeDelta(short index);
    // 0x45bc30: whether it draws on one of the low layers (5 or below): its
    // own layer, or with deltas any delta's sprite's.
    int drawsLow();
    // 0x45bdc0: the sprite drawn at a facet (the first for one beyond its
    // facets) and a frame: each of its deltas shown at the facet (or at
    // all), at the facet scaled to the delta's facets and the frame
    // (frameAt), at its offset from the place (the shadow's place for a
    // sprite of a layer up to 10); without deltas, itself. The deltas gone
    // through (as a byte), or 1.
    unsigned char draw(int facet, int frame, int x, int y, int shadowX, int shadowY, RGE_Color_Table *colorTable,
                       class TDrawArea *area, unsigned char layer, int unk);
    // 0x45c590 and 0x45ca20: the same at one place, of only the deltas (or
    // only itself) on the layer 20 (normal_draw), or below it but not on
    // `skipLayer` (shadow_draw: its deltas drawn with the index -1).
    unsigned char normal_draw(int facet, int frame, int x, int y, RGE_Color_Table *colorTable,
                              class TDrawArea *area, int unk);
    unsigned char shadow_draw(int facet, int frame, int x, int y, RGE_Color_Table *colorTable,
                              class TDrawArea *area, unsigned char skipLayer, int unk);
    // 0x45bc80: one sprite's frame drawn (its shape loaded first; a frame
    // beyond its frames is the first), mirrored for a facet its mirroring
    // gives, in the player's colour of the sprite's own colour table or the
    // one given, on the higher of its layer and `layer`. `unk` and the
    // delta's index are not read.
    void drawFrame(int facet, int frame, int x, int y, RGE_Color_Table *colorTable, class TDrawArea *area,
                   unsigned char layer, int unk, int index);
    // 0x45bee0: the index in its shape of a frame at a facet; true when the
    // facet is drawn mirrored (a facet past the mirroring mode or below a
    // quarter of the facets, given by the opposite one). With two facets
    // the frame itself, and the facet as the answer.
    unsigned char getFrameIndex(int facet, int frame, int *index);
    // 0x45bf80: the bounds of the sprite drawn at a facet and a frame (its
    // shape loaded first): its own coordinates when it has them, else its
    // frame's, or with deltas each delta's sprite's (only for a sprite
    // whose selection is transparent, +0x34) at its offset, scaled to the
    // delta's facets and at the delta's frame; true when they are not empty.
    int getBounds(short *left, short *top, short *right, short *bottom, int facet, int frame);
    // 0x45c1f0: the lowest layer of its deltas' sprites (0x14 at most), or
    // its own (+0x31) without deltas.
    unsigned char getLowestLayer();
    // 0x45c0f0: the bounds widened by a frame's at a facet (a frame past
    // the last is the first), mirrored for a mirrored facet, at an offset;
    // 0 when the frame has no bounds.
    int addFrameBounds(short *left, short *top, short *right, short *bottom, int facet, int frame, short x,
                       short y);
    // 0x45c240: a frame's bounds about its hot spot (the shape loaded
    // first); false when there is none.
    int getFrameBounds(int *left, int *top, int *right, int *bottom, int index);
    // 0x45c280: whether a pixel (x, y) from the place it is drawn at shows
    // the sprite at a facet and a frame: within its own coordinates, else
    // on one of its deltas' sprites (from each one's offset, scaled to its
    // facets, at its frame), or without deltas on its frame (0x45cb30).
    unsigned char isPixelAt(short x, short y, int facet, int frame);
    // 0x45cb30: whether a pixel is on a frame at a facet (a frame past the
    // last is the first), by its selection (+0x34): 1 the shape's pixel, 2
    // its frame's box, 0 never.
    bool isFramePixelAt(short x, short y, int facet, int frame);
    // 0x45c510: the active sprite drawn of the sprite for an object at a
    // frame (RGE_Active_Sprite_List::addSprite): a still one for a sprite
    // whose sequence type has bit 0, else an animated one.
    class RGE_Active_Sprite *makeActiveSprite(class RGE_Static_Object *object, unsigned short frame);
    // 0x45c690: the sounds of the frames passed from one frame to another
    // at an angle played (its own sound when the animation starts or wraps,
    // its angle's three at their frames), with a pan and a volume, or from
    // an object's place on the screen (0x8b5370) when one is given.
    void playFrameSounds(short fromFrame, short toFrame, short angle, class RGE_Static_Object *object, int pan,
                         int volume);

    char m_fileName[13];                                    // +0x8
    int m_slp;                                              // +0x18
    bool m_isLoaded;                                        // +0x1c
    std::vector<ref_ptr<RGE_Color_Table>> *m_colorTables;   // +0x20
    char m_loadFailed;                                          // +0x24
    int unk_0x28;                                           // +0x28
    int unk_0x2c;                                           // +0x2c
    char m_oldColorFlag;                                    // +0x30
    char m_layer;                                           // +0x31
    short m_playerColor;                                    // +0x32
    char m_transparentSelection;                            // +0x34
    short m_coordinates[4];                                 // +0x36
    short m_deltaCount;                                     // +0x3e
    RGE_Sprite_Delta *m_deltas;                             // +0x40
    RGE_Sound *m_sound;                                     // +0x44
    char m_angleSoundsUsed;                                 // +0x48
    RGE_Sprite_Angle_Sounds *m_angleSounds;                 // +0x4c
    char m_name[21];                                        // +0x50
    short m_frameCount;                                     // +0x66
    short m_angleCount;                                     // +0x68
    float m_speedMultiplier;                                // +0x6c
    float m_frameDuration;                                  // +0x70
    float m_replayDelay;                                    // +0x74
    char m_sequenceType;                                    // +0x78
    short m_id;                                             // +0x7a
    char m_mirroringMode;                                   // +0x7c
    char m_editorFlag;                                      // +0x7d, from version 10.72
    ref_ptr<TShape> m_shape;                                // +0x80, loaded when drawn (loadShape)
};

class SpriteFrameOffsetTable;
// The table (0xada120).
extern SpriteFrameOffsetTable *g_spriteFrameOffsetTable;

// 256 random numbers, made once. A sprite whose flags ask for it starts its
// animation at a frame offset by one of them, chosen by the object (0x45bb30
// takes the offset at the low byte of a number it is given), so that objects
// of one kind do not all move in step.
class SpriteFrameOffsetTable {
public:
    // Fills the table from the game's random numbers.
    SpriteFrameOffsetTable();           // 0x45b9f0

    static Result create()
    {
        g_spriteFrameOffsetTable = new SpriteFrameOffsetTable();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_spriteFrameOffsetTable;
        g_spriteFrameOffsetTable = NULL;
        return Result("", 0);
    }

    int m_offsets[256];                 // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Sprite_Delta) == 0x10, "");
static_assert(sizeof(RGE_Sprite_Angle_Sounds) == 0x14, "");
static_assert(offsetof(RGE_Sprite, m_slp) == 0x18, "");
static_assert(offsetof(RGE_Sprite, m_colorTables) == 0x20, "");
static_assert(offsetof(RGE_Sprite, m_coordinates) == 0x36, "");
static_assert(offsetof(RGE_Sprite, m_deltas) == 0x40, "");
static_assert(offsetof(RGE_Sprite, m_name) == 0x50, "");
static_assert(offsetof(RGE_Sprite, m_frameCount) == 0x66, "");
static_assert(offsetof(RGE_Sprite, m_speedMultiplier) == 0x6c, "");
static_assert(offsetof(RGE_Sprite, m_id) == 0x7a, "");
static_assert(offsetof(RGE_Sprite, m_editorFlag) == 0x7d, "");
static_assert(sizeof(RGE_Sprite) == 0x84, "");
static_assert(sizeof(SpriteFrameOffsetTable) == 0x400, "");
#endif

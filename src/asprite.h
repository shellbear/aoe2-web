// asprite.h: a sprite drawn for an object (RGE_Active_Sprite, by RTTI) and
// the animated kind (RGE_Active_Animated_Sprite, by RTTI): what a sprite
// makes for an object (RGE_Sprite's 0x45c510) and what the object's list of
// sprites (aspritelist.h) keeps. The pool of them the world makes once is in
// aspritelist.h.
//
// Original path: asprite.cpp, the path the code from 0x82fb50 on passes. The
// class names are from RTTI; every other name is ours (the members' after the
// Definitive Edition's reconstruction: init, offset_x and offset_y, frame,
// invis_flag, animate_interval, animate_last, last_frame, frame_changed).
// Partly reconstructed: the constructors and destructors, init (slot 2),
// the save (slot 4) and the load (slot 1, with the constructors from a
// stream),
// slot 12 (a frame's sound), slot 13 (a frame passed), the draw (slot 6), the frame's index (15) and
// the bounds (16). The virtual functions are declared in slot
// order under the addresses of their code, with the number of their
// arguments from their `ret`; most of their meanings are not known yet.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"

class RGE_Sprite;
class RGE_Static_Object;
class Stream;

class RGE_Active_Sprite {
public:
    // 0x8303c0: no sprite, of the kind 1 (a still one).
    RGE_Active_Sprite();
    // 0x830050: a still sprite of a sprite for an object, as init sets one
    // up (its own copy of init's code, with its own lines for the random
    // number and the sync log).
    RGE_Active_Sprite(RGE_Sprite *sprite, int facet, RGE_Static_Object *object, bool playSound);
    // 0x830140: a still sprite read from a saved game (what slot 1 reads),
    // the reading's result into `result`.
    RGE_Active_Sprite(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites);
    virtual ~RGE_Active_Sprite();                       // slot 0, 0x830440 (0x830480 the deleting one)
    // Slot 1 (0x830c20): read back from a saved game what slot 4 wrote
    // after its kind (which the list reads): its sprite by its number in
    // the world's, its offsets, its frame and whether it is invisible; the
    // reading's result into `result`, the reads stopping at a failure. An
    // animated one (0x830830) then its animation's fields.
    virtual void load(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites);
    // Slot 2 (0x830b40): set up again for a sprite and an object (the pool
    // of sprites reuses one so): no offsets, visible, the frame its first
    // (a random one for a sprite of the sequence type 4), the sync log told
    // (category 2), and the sounds of its first frame played when asked.
    virtual void init(RGE_Sprite *sprite, int facet, RGE_Static_Object *object, bool playSound);
    // Slot 3 (0x6cc810): the two numbers the list is given with the sprite.
    // An inline method of the header: its one copy lies at the end of
    // game/ui/gamescreen.cpp's code.
    virtual void setOffsets(int unk1, int unk2)
    {
        m_offsetX = unk1;
        m_offsetY = unk2;
    }
    // Slot 4 (0x8312b0): what a saved game keeps of it: its kind, its
    // sprite's number (-1 for none), its offsets, its frame and whether it
    // is invisible; an animated one (0x830f70) then its animation's times,
    // last frame, flags, state and speed.
    virtual Result save(Stream *stream);
    // Slot 5: its animation stepped by a time at an object's speed
    // (nothing for a still one: 0x43c7b0, folded).
    virtual void animate(float timeStep, float speed);
    // Slot 6 (0x830550): its sprite drawn at a facet and its frame, at a
    // place (its offsets added) and its shadow's, in a colour table, for an
    // object (the list's draw, with its index); an invisible one only for
    // an object of the viewed player. An animated one (0x8304c0) then plays
    // the sounds of the frames its last turn passed, unless the frames go
    // with the sprite drawer's flags.
    virtual void draw(short facet, int x, int y, int shadowX, int shadowY, class RGE_Color_Table *colorTable,
                      class TDrawArea *area, RGE_Static_Object *object, int index);
    // Slots 7 (0x830f30) and 8 (0x831610): the parts of its sprite on the
    // layer 20 (its sprite's normal_draw, at its place with its offsets),
    // or below it but a layer to leave out (shadow_draw, at the place as
    // given: the offsets are not added), at a facet and its frame, in a
    // colour table, with the list's index. An animated one's slot 7
    // (0x830ed0) then plays the sounds of the frames its last turn passed.
    virtual void normal_draw(short facet, int x, int y, class RGE_Color_Table *colorTable, class TDrawArea *area,
                             RGE_Static_Object *object, int index);
    virtual void shadow_draw(short facet, int x, int y, class RGE_Color_Table *colorTable, class TDrawArea *area,
                             unsigned char skipLayer, int index);
    // Slot 9: the frame it shows (0x440d60, folded).
    virtual short getFrame();
    // Slot 10: non-zero while it plays (never for a still one: 0x428c50,
    // folded).
    virtual char isPlaying();
    virtual void setFrame(short frame);                 // 0x831600: the frame set
    // Slot 12 (0x8315b0): the object's frame changed (its list's slot 8):
    // the sound of the sprite's first frame at the facet played, from the
    // object's place. Nothing for an animated sprite (0x43c7b0, folded).
    virtual void onObjectFrameChanged(int facet, RGE_Static_Object *object);
    // Slot 13: whether its animation passed a frame in its last turn
    // (always for a still one: 0x4b0ab0, folded). An animated one
    // (0x8305b0): its frame moved on and either came round or went from
    // before the frame to it or past it.
    virtual char passedFrame(short frame);
    // Slot 14: non-zero when its animation came round (never for a still
    // one: 0x428c50, folded).
    virtual char hasLooped();
    // Slot 15 (0x830630): the index in its sprite's shape of its first
    // frame at a facet (an animated one's of its frame, 0x8305e0); 0 with
    // no sprite.
    virtual short getFrameIndex(short facet);
    // Slot 16 (0x8306a0): the bounds of its sprite drawn at a facet, at
    // its first frame (an animated one's at its frame, 0x830670); false
    // with no sprite or no bounds.
    virtual unsigned char getBounds(short *left, short *top, short *right, short *bottom, int facet);
    // Slot 17: back to the first frame; nothing for a still one (0x44a090,
    // folded). An animated one (0x831590): its frame kept as the last one,
    // marked moved on, and set to 0.
    virtual void rewind();

    // 0x8304b0: whether its sprite draws on one of the low layers (the
    // sprite's drawsLow); 0 with no sprite.
    int drawsLow();
    // 0x8306d0: the lowest layer its sprite draws on (RGE_Sprite's
    // 0x45c1f0); 20 with no sprite.
    unsigned char lowestLayer();

    RGE_Sprite *m_sprite;               // +0x4
    int m_offsetX;                      // +0x8, the two numbers the list is given with the sprite
    int m_offsetY;                      // +0xc
    short m_frame;                      // +0x10
    unsigned char m_invisible;          // +0x12
    unsigned char m_kind;               // +0x13, 1 a still sprite, 2 an animated one
};

class RGE_Active_Animated_Sprite : public RGE_Active_Sprite {
public:
    // 0x82ffd0: no sprite, of the kind 2.
    RGE_Active_Animated_Sprite();
    // 0x82fb50: an animated sprite of a sprite for an object (no sound): the
    // still one's constructor, then its own copy of init's code.
    RGE_Active_Animated_Sprite(RGE_Sprite *sprite, int facet, RGE_Static_Object *object);
    // 0x82fce0: an animated sprite read from a saved game (the still one's
    // constructor, then what slot 1 reads after it).
    RGE_Active_Animated_Sprite(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites);
    ~RGE_Active_Animated_Sprite() override;                 // slot 0, 0x8303f0 (0x830450 the deleting one)
    void load(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites) override; // 0x830830
    // Slot 2 (0x8306e0): the still sprite's init (without its sounds), then
    // the frame's time (the sprite's frame duration, at least 0.001) and,
    // for a sprite of the sequence type 4, a random first frame: by the
    // frame count when its frames take no time, else a random time into
    // its whole run (its frames and the delay before it plays again).
    void init(RGE_Sprite *sprite, int facet, RGE_Static_Object *object, bool playSound) override;
    Result save(Stream *stream) override;                   // 0x830f70
    void animate(float timeStep, float speed) override;     // 0x831650
    void draw(short facet, int x, int y, int shadowX, int shadowY, class RGE_Color_Table *colorTable,
              class TDrawArea *area, RGE_Static_Object *object, int index) override; // 0x8304c0
    void normal_draw(short facet, int x, int y, class RGE_Color_Table *colorTable, class TDrawArea *area,
                     RGE_Static_Object *object, int index) override; // 0x830ed0
    char isPlaying() override;                              // 0x830ea0
    void setFrame(short frame) override;                    // 0x8315e0
    void onObjectFrameChanged(int facet, RGE_Static_Object *object) override; // 0x43c7b0 (folded)
    char passedFrame(short frame) override;                 // 0x8305b0
    char hasLooped() override;                              // 0x830ec0
    short getFrameIndex(short facet) override;              // 0x8305e0
    unsigned char getBounds(short *left, short *top, short *right, short *bottom, int facet) override; // 0x830670
    void rewind() override;                                 // 0x831590

    float m_animateInterval;            // +0x14
    float m_animateLast;                // +0x18
    short m_lastFrame;                  // +0x1c
    // +0x1e: set when a turn moved its frame on, +0x1f when the frame ran
    // past the last (animate clears both as one).
    union {
        short unk_0x1e;
        struct {
            unsigned char m_frameAdvanced;
            unsigned char m_looped;
        };
    };
    // +0x20: 1 while it plays, 2 while it waits its replay delay, 0 when
    // it stopped.
    unsigned char m_animState;
    float m_lastSpeed;                  // +0x24, the speed its frame time was worked out for
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Active_Sprite, m_kind) == 0x13, "");
static_assert(sizeof(RGE_Active_Sprite) == 0x14, "");
static_assert(offsetof(RGE_Active_Animated_Sprite, m_lastSpeed) == 0x24, "");
static_assert(sizeof(RGE_Active_Animated_Sprite) == 0x28, "");
#endif

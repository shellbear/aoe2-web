// aspritelist.h: the sprites an object draws (RGE_Active_Sprite_List, by
// RTTI; 0xc bytes, a vtable and a list): an animated object keeps one at its
// +0x1c (RGE_Static_Object's slot 146 makes it).
//
// Original path: not known; aspritelist.cpp is provisional, after the class
// (its code lies just before asprite.cpp's, from 0x82dd30). Reconstructed:
// the constructor, adding and taking out a sprite, the copy of the list and
// emptying it, the manager's sprites handed out, a sprite's bounds
// (0x82e920), the save (0x82f290) and the load (0x82ea50, slot 12), and slots 1 to 11. The other virtual functions are not reconstructed yet, declared
// in slot order under the addresses of their code.

#pragma once

#include <stddef.h>

#include <vector>

#include "asprite.h"

class RGE_Sprite;
class RGE_Static_Object;
class Stream;

// An entry of the list (0xc bytes): the active sprite, the order the list
// keeps (the lowest first), and how many more times it was added.
struct RGE_Active_Sprite_Node {
    RGE_Active_Sprite *m_activeSprite;  // +0x0
    unsigned char m_order;              // +0x4
    unsigned char m_flags;              // +0x5
    unsigned char m_count;              // +0x6, added again while it was in the list
    RGE_Active_Sprite_Node *m_next;     // +0x8
};

// What makes and keeps the active sprites and the list's entries
// (RGE_Active_Sprite_Node_Manager, the name its log gives; 0x30 bytes, no
// virtual function): the world makes one, once, at 0xddeec0, and ends it with
// itself. It starts with 15,000 entries, 10,000 still sprites and 5,000
// animated ones made, and keeps what is given back for the next.
class RGE_Active_Sprite_Node_Manager {
public:
    // 0x82dd50
    RGE_Active_Sprite_Node_Manager();
    // 0x82dfa0: deletes what it keeps.
    ~RGE_Active_Sprite_Node_Manager();
    // 0x82e590: an empty entry, a kept one or a new one (counted and logged:
    // "hightwatermarker").
    RGE_Active_Sprite_Node *getNode();
    // 0x82e330: an animated sprite of a sprite at a facet for an object: a
    // kept one set up again (init, without sounds) or a new one (counted
    // and logged: "mAnimatedSpriteHightWaterMark"). 0x82e680: the same for
    // a still one ("mSpriteHightWaterMark"), its first frame's sounds
    // played when asked (RGE_Sprite's 0x45c510 asks).
    RGE_Active_Sprite *getAnimatedSprite(RGE_Sprite *sprite, unsigned short facet, RGE_Static_Object *object);
    RGE_Active_Sprite *getSprite(RGE_Sprite *sprite, unsigned short facet, RGE_Static_Object *object,
                                 bool playSound);
    // 0x82e460, 0x82e7c0: an animated or a still sprite read from a saved
    // game: a kept one read into (its slot 1) or a new one read by its
    // constructor (counted and logged; the still one's text names
    // "RGE_Active_Sprite_Manager"); the reading's result into `result`.
    RGE_Active_Sprite *loadAnimatedSprite(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites);
    RGE_Active_Sprite *loadSprite(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites);
    // 0x82f200: an entry given back.
    void releaseNode(RGE_Active_Sprite_Node *node);
    // 0x82f230: an active sprite given back, kept by its kind.
    void releaseSprite(RGE_Active_Sprite *sprite);

    std::vector<RGE_Active_Sprite_Node *> m_freeNodes;                  // +0x0
    unsigned int m_nodeCount;                                           // +0xc, 15,000 and the ones made since
    std::vector<RGE_Active_Sprite *> m_freeSprites;                     // +0x10
    unsigned int m_spriteCount;                                         // +0x1c, 10,000
    std::vector<RGE_Active_Animated_Sprite *> m_freeAnimatedSprites;    // +0x20
    unsigned int m_animatedSpriteCount;                                 // +0x2c, 5,000
};
// The manager (0xddeec0), NULL until the world makes it.
extern RGE_Active_Sprite_Node_Manager *g_activeSpriteNodeManager;
// 0x82e9a0: makes the manager if it is not there yet. 0x82f7d0: ends it.
void createActiveSpriteNodeManager();
void destroyActiveSpriteNodeManager();

class RGE_Active_Sprite_List {
public:
    // 0x82dd30: an empty list of an object's sprites.
    RGE_Active_Sprite_List(RGE_Static_Object *object);
    virtual ~RGE_Active_Sprite_List();                      // slot 0, 0x82df50 (0x82e0a0 the deleting one)
    // Slot 1 (0x82e2c0): the frame a sprite of the list shows, 0 for one
    // not in it.
    virtual short getFrame(RGE_Sprite *sprite);
    // Slot 2 (0x82f800): the sprites' animations stepped by the world's
    // time step at the object's speed (an animated object's turn); one
    // flagged (+0x5 bit 0) is taken out when its animation came round.
    virtual void animate(float timeStep, float speed);
    // Slot 3 (0x82e240): the sprites drawn at a facet, at a place and its
    // shadow's, in a colour table: each sprite's draw (its slot 6) with the
    // object and its index; past one flagged (+0x5 bit 1) the ones of the
    // same order (+0x4) after it are not.
    virtual void draw(int facet, short x, short y, short shadowX, short shadowY, class RGE_Color_Table *colorTable,
                      class TDrawArea *area);
    // Slots 4 (0x82f0e0) and 5 (0x82f790): each sprite's normal_draw (the
    // parts on the layer 20, for the object) or shadow_draw (the parts
    // below it but a layer to leave out), at a facet and a place, in a
    // colour table, with its index.
    virtual void normal_draw(int facet, short x, short y, class RGE_Color_Table *colorTable, class TDrawArea *area);
    virtual void shadow_draw(int facet, short x, short y, class RGE_Color_Table *colorTable, class TDrawArea *area,
                             unsigned char skipLayer);
    // Slot 6 (0x82ea20): asked of a sprite of the list (an animated
    // object's dying one): non-zero while it still plays.
    virtual char isPlaying(RGE_Sprite *sprite);
    virtual void setSpriteFrame(RGE_Sprite *sprite, int unk);      // 0x82f730
    // Slot 8 (0x82f700): the object's frame changed (setFrame, with its
    // tile, unused): each sprite's slot 12 told.
    virtual void onObjectFrameChanged(int frame, int x, int y);
    // Slot 9 (0x82e2f0): whether a sprite of the list passed a frame in
    // its last turn (its active sprite's slot 13); 0 when it is not in the
    // list.
    virtual char passedFrame(RGE_Sprite *sprite, short frame);
    // Slot 10 (0x82f0b0): asked of a sprite of the list (an animated
    // object's standing one): non-zero when its animation came round.
    virtual char hasLooped(RGE_Sprite *sprite);
    // Slot 11 (0x82e8f0): the index in its shape of a sprite of the list at
    // a facet (its active sprite's slot 15); 0 when it is not in the list.
    virtual short getFrameIndex(RGE_Sprite *sprite, short facet);
    // Slot 12 (0x82ec50): an entry read from a saved game, after its
    // sprite's kind (1 still, 2 animated): its sprite (the manager's), and
    // from 9.23 its order, its +0x5 and its count; put at the head. Any
    // other kind fails ("Unknown sprite type"), which is how the 0 byte
    // that ends the list ends its reading.
    virtual Result loadEntry(Stream *stream, unsigned char kind, std::vector<ref_ptr<RGE_Sprite>> *sprites);

    // 0x82e0d0: a sprite to draw added in its order (one already there is
    // counted again); the object's view is told when the sprite is drawn
    // low. 0x82f130: a sprite taken out (once per time it was added).
    void addSprite(RGE_Sprite *sprite, unsigned char order, int offsetX, int offsetY, int frame);
    void removeSprite(RGE_Sprite *sprite);
    // 0x82f760: the +0x5 of a sprite's entry set (2 for a combat object's
    // special graphic); nothing when it is not in the list.
    void setSpriteFlags(RGE_Sprite *sprite, unsigned char flags);
    // 0x82f1c0: a sprite of the list started again (its active sprite's
    // frame set to 0, slot 11); false when it is not in the list.
    bool restartSprite(RGE_Sprite *sprite);
    // 0x82e960: the lowest layer of the list's sprites (0x14 at most).
    unsigned char getLowestLayer();
    // 0x82e920: the bounds of a sprite of the list drawn at a facet (its
    // active sprite's slot 16); false when it is not in the list.
    unsigned char getSpriteBounds(short *left, short *top, short *right, short *bottom, RGE_Sprite *sprite,
                                  int facet);
    // 0x82e190: a copy of the list's entries (new entries and active
    // sprites, the list itself unchanged). 0x82f8b0: the list emptied and
    // given those entries. 0x82e1e0: emptied.
    RGE_Active_Sprite_Node *copySprites();
    void setSprites(RGE_Active_Sprite_Node *sprites);
    void clearSprites();
    // 0x82f290: what a saved game keeps of the list: each entry's active
    // sprite (its slot 4), its order, its +0x5 and its count, then a 0 byte
    // to end it; the first failure of the stream the result.
    Result save(Stream *stream);
    // 0x82ea50: the list read back from a saved game: each sprite's kind
    // and its entry (slot 12) until slot 12 fails (the end's 0 byte, or any
    // failure of the stream, which is not passed on), the entries then put
    // back in the saved order; the result a failure only when a kind's byte
    // cannot be read.
    Result load(Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites);

    RGE_Active_Sprite_Node *m_sprites;  // +0x4, the list's head
    RGE_Static_Object *m_object;        // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Active_Sprite_List) == 0xc, "");
static_assert(offsetof(RGE_Active_Sprite_Node_Manager, m_animatedSpriteCount) == 0x2c, "");
static_assert(sizeof(RGE_Active_Sprite_Node_Manager) == 0x30, "");
#endif

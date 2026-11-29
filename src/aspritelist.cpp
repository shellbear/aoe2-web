// aspritelist.cpp: the sprites an object draws (aspritelist.h).

#include "aspritelist.h"

#include <stddef.h>

#include <windows.h>

#include "engine/render/sprite.h"
#include "engine/serialize/stream.h"
#include "engine/strings/strings.h"
#include "game/baseworld.h"
#include "stat_obj.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0xddeec0
RGE_Active_Sprite_Node_Manager *g_activeSpriteNodeManager;

// 0x82dd30
RGE_Active_Sprite_List::RGE_Active_Sprite_List(RGE_Static_Object *object)
{
    m_object = object;
    m_sprites = NULL;
}

// 0x82dd50
RGE_Active_Sprite_Node_Manager::RGE_Active_Sprite_Node_Manager()
    : m_nodeCount(15000), m_spriteCount(10000), m_animatedSpriteCount(5000)
{
    m_freeNodes.reserve(m_nodeCount);
    for (unsigned int i = 0; i < m_nodeCount; i++)
        m_freeNodes.push_back(new RGE_Active_Sprite_Node());
    for (unsigned int i = 0; i < m_spriteCount; i++)
        m_freeSprites.push_back(new RGE_Active_Sprite());
    for (unsigned int i = 0; i < m_animatedSpriteCount; i++)
        m_freeAnimatedSprites.push_back(new RGE_Active_Animated_Sprite());
}

// 0x82df50, 0x82e0a0 (deleting)
RGE_Active_Sprite_List::~RGE_Active_Sprite_List()
{
    clearSprites();
    m_sprites = NULL;
    m_object = NULL;
}

// 0x82dfa0
// TODO(decomp): each kept list is walked up to its count, not its size: with
// entries or sprites given out and not back, the walk reads past the kept
// ones. As the executable does.
RGE_Active_Sprite_Node_Manager::~RGE_Active_Sprite_Node_Manager()
{
    for (unsigned int i = 0; i < m_nodeCount; i++) {
        RGE_Active_Sprite_Node *node = m_freeNodes[i];
        m_freeNodes[i] = NULL;
        delete node;
    }
    m_freeNodes.clear();
    for (unsigned int i = 0; i < m_spriteCount; i++) {
        RGE_Active_Sprite *sprite = m_freeSprites[i];
        m_freeSprites[i] = NULL;
        delete sprite;
    }
    m_freeSprites.clear();
    for (unsigned int i = 0; i < m_animatedSpriteCount; i++) {
        RGE_Active_Animated_Sprite *sprite = m_freeAnimatedSprites[i];
        m_freeAnimatedSprites[i] = NULL;
        delete sprite;
    }
    m_freeAnimatedSprites.clear();
}

// 0x82e0d0
// Exact with the list's head read again after the search
// (the executable tests it once more before the ordered walk).
void RGE_Active_Sprite_List::addSprite(RGE_Sprite *sprite, unsigned char order, int offsetX, int offsetY, int frame)
{
    if (sprite != NULL) {
        if (sprite->drawsLow() && m_object != NULL)
            m_object->redrawTiles();
        for (RGE_Active_Sprite_Node *entry = m_sprites; entry != NULL; entry = entry->m_next) {
            if (entry->m_activeSprite->m_sprite == sprite) {
                entry->m_count++;
                return;
            }
        }
        RGE_Active_Sprite_Node **link = &m_sprites;
        RGE_Active_Sprite_Node *node = m_sprites;
        while (node != NULL && node->m_order < order) {
            link = &node->m_next;
            node = *link;
        }
        RGE_Active_Sprite_Node *entry = g_activeSpriteNodeManager->getNode();
        RGE_Active_Sprite *activeSprite = sprite->makeActiveSprite(m_object, frame);
        entry->m_activeSprite = activeSprite;
        activeSprite->setOffsets(offsetX, offsetY);
        entry->m_order = order;
        entry->m_next = *link;
        entry->m_flags = 0;
        *link = entry;
    }
}

// 0x82e190
// Exact written without the empty list's own branch:
// the compiler makes it (the list's word known to be 0 there).
RGE_Active_Sprite_Node *RGE_Active_Sprite_List::copySprites()
{
    RGE_Active_Sprite_Node *sprites = m_sprites;
    m_sprites = NULL;
    for (RGE_Active_Sprite_Node *node = sprites; node != NULL; node = node->m_next) {
        RGE_Active_Sprite *activeSprite = node->m_activeSprite;
        addSprite(activeSprite->m_sprite, node->m_order, activeSprite->m_offsetX, activeSprite->m_offsetY, 0);
    }
    RGE_Active_Sprite_Node *copy = m_sprites;
    m_sprites = sprites;
    return copy;
}

// 0x82e1e0
void RGE_Active_Sprite_List::clearSprites()
{
    RGE_Active_Sprite_Node *node = m_sprites;
    while (node != NULL) {
        RGE_Active_Sprite_Node *next = node->m_next;
        if (node->m_activeSprite->drawsLow() && m_object != NULL)
            m_object->redrawTiles();
        g_activeSpriteNodeManager->releaseSprite(node->m_activeSprite);
        g_activeSpriteNodeManager->releaseNode(node);
        node = next;
    }
    m_sprites = NULL;
}

// 0x82e240
void RGE_Active_Sprite_List::draw(int facet, short x, short y, short shadowX, short shadowY,
                                  RGE_Color_Table *colorTable, TDrawArea *area)
{
    bool skipping = false;
    unsigned char order = 0;
    int index = 0;
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (skipping) {
            if (node->m_order == order)
                continue;
            skipping = false;
        }
        node->m_activeSprite->draw(facet, x, y, shadowX, shadowY, colorTable, area, m_object, index);
        if (node->m_flags & 2) {
            order = node->m_order;
            skipping = true;
        }
        index++;
    }
}

// 0x82e2c0
short RGE_Active_Sprite_List::getFrame(RGE_Sprite *sprite)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite)
            return node->m_activeSprite->getFrame();
    }
    return 0;
}

// 0x82e2f0
char RGE_Active_Sprite_List::passedFrame(RGE_Sprite *sprite, short frame)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite)
            return node->m_activeSprite->passedFrame(frame);
    }
    return 0;
}

// 0x82e330
RGE_Active_Sprite *RGE_Active_Sprite_Node_Manager::getAnimatedSprite(RGE_Sprite *sprite, unsigned short facet,
                                                                     RGE_Static_Object *object)
{
    RGE_Active_Sprite *activeSprite;
    if (m_freeAnimatedSprites.size() != 0) {
        activeSprite = m_freeAnimatedSprites.back();
        activeSprite->init(sprite, facet, object, false);
        m_freeAnimatedSprites.pop_back();
    } else {
        activeSprite = new RGE_Active_Animated_Sprite(sprite, facet, object);
        m_animatedSpriteCount++;
        OutputDebugStringA(String("  RGE_Active_Sprite_Node_Manager::mAnimatedSpriteHightWaterMark = %d \n",
                                  m_animatedSpriteCount)
                               .cString());
    }
    return activeSprite;
}

// 0x82e460
RGE_Active_Sprite *RGE_Active_Sprite_Node_Manager::loadAnimatedSprite(Result *result, Stream *stream,
                                                                      std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    RGE_Active_Sprite *activeSprite;
    if (m_freeAnimatedSprites.size() != 0) {
        activeSprite = m_freeAnimatedSprites.back();
        activeSprite->load(result, stream, sprites);
        m_freeAnimatedSprites.pop_back();
    } else {
        activeSprite = new RGE_Active_Animated_Sprite(result, stream, sprites);
        m_animatedSpriteCount++;
        OutputDebugStringA(String("  RGE_Active_Sprite_Node_Manager::mAnimatedSpriteHightWaterMark = %d \n",
                                  m_animatedSpriteCount)
                               .cString());
    }
    return activeSprite;
}

// 0x82e590
// Exact with the free list's test as `size() != 0` and the
// reuse first (the executable's test and block order, as getSprite).
RGE_Active_Sprite_Node *RGE_Active_Sprite_Node_Manager::getNode()
{
    RGE_Active_Sprite_Node *node;
    if (m_freeNodes.size() != 0) {
        node = m_freeNodes.back();
        m_freeNodes.pop_back();
    } else {
        node = new RGE_Active_Sprite_Node();
        m_nodeCount++;
        OutputDebugStringA(
            String("  RGE_Active_Sprite_Node_Manager::hightwatermarker = %d \n", m_nodeCount).cString());
    }
    *node = RGE_Active_Sprite_Node();
    return node;
}

// 0x82e680
RGE_Active_Sprite *RGE_Active_Sprite_Node_Manager::getSprite(RGE_Sprite *sprite, unsigned short facet,
                                                             RGE_Static_Object *object, bool playSound)
{
    RGE_Active_Sprite *activeSprite;
    if (m_freeSprites.size() != 0) {
        activeSprite = m_freeSprites.back();
        activeSprite->init(sprite, facet, object, playSound);
        m_freeSprites.pop_back();
    } else {
        activeSprite = new RGE_Active_Sprite(sprite, facet, object, playSound);
        m_spriteCount++;
        OutputDebugStringA(
            String("  RGE_Active_Sprite_Node_Manager::mSpriteHightWaterMark = %d \n", m_spriteCount).cString());
    }
    return activeSprite;
}

// 0x82e7c0
RGE_Active_Sprite *RGE_Active_Sprite_Node_Manager::loadSprite(Result *result, Stream *stream,
                                                              std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    RGE_Active_Sprite *activeSprite;
    if (m_freeSprites.size() != 0) {
        activeSprite = m_freeSprites.back();
        activeSprite->load(result, stream, sprites);
        m_freeSprites.pop_back();
    } else {
        activeSprite = new RGE_Active_Sprite(result, stream, sprites);
        m_spriteCount++;
        OutputDebugStringA(
            String("  RGE_Active_Sprite_Manager::mSpriteHightWaterMark = %d \n", m_spriteCount).cString());
    }
    return activeSprite;
}

// 0x82e8f0
short RGE_Active_Sprite_List::getFrameIndex(RGE_Sprite *sprite, short facet)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite)
            return node->m_activeSprite->getFrameIndex(facet);
    }
    return 0;
}

// 0x82e920
unsigned char RGE_Active_Sprite_List::getSpriteBounds(short *left, short *top, short *right, short *bottom,
                                                      RGE_Sprite *sprite, int facet)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite)
            return node->m_activeSprite->getBounds(left, top, right, bottom, facet);
    }
    return 0;
}

// 0x82e960
unsigned char RGE_Active_Sprite_List::getLowestLayer()
{
    unsigned char lowest = 20;
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        unsigned char layer = node->m_activeSprite->lowestLayer();
        if (layer < lowest)
            lowest = layer;
    }
    return lowest;
}

// 0x82e9a0
void createActiveSpriteNodeManager()
{
    if (g_activeSpriteNodeManager == NULL)
        g_activeSpriteNodeManager = new RGE_Active_Sprite_Node_Manager();
}

// 0x82ea20
char RGE_Active_Sprite_List::isPlaying(RGE_Sprite *sprite)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite)
            return node->m_activeSprite->isPlaying();
    }
    return 0;
}

// 0x82ea50
// The entries are read at the head, so the list is turned round after.
Result RGE_Active_Sprite_List::load(Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    bool read;
    do {
        unsigned char kind;
        RESULT_CHECK(stream->Read(&kind, 1));
        read = loadEntry(stream, kind, sprites);
    } while (read);
    RGE_Active_Sprite_Node *reversed = NULL;
    while (m_sprites != NULL) {
        RGE_Active_Sprite_Node *next = m_sprites->m_next;
        m_sprites->m_next = reversed;
        reversed = m_sprites;
        m_sprites = next;
    }
    m_sprites = reversed;
    return Result();
}

// 0x82ec50
// The version is compared as a double (9.23), as the executable does.
Result RGE_Active_Sprite_List::loadEntry(Stream *stream, unsigned char kind, std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    switch (kind) {
    case 0:
        return Result("", 0, "Unknown sprite type");
    case 1: {
        RGE_Active_Sprite_Node *node = g_activeSpriteNodeManager->getNode();
        Result result;
        node->m_activeSprite = g_activeSpriteNodeManager->loadSprite(&result, stream, sprites);
        node->m_next = m_sprites;
        RESULT_CHECK(result);
        if (g_readVersion >= 9.23) {
            RESULT_CHECK(stream->Read(&node->m_order, 1));
            RESULT_CHECK(stream->Read(&node->m_flags, 1));
            RESULT_CHECK(stream->Read(&node->m_count, 1));
        }
        m_sprites = node;
        break;
    }
    case 2: {
        Result result;
        RGE_Active_Sprite_Node *node = g_activeSpriteNodeManager->getNode();
        node->m_activeSprite = g_activeSpriteNodeManager->loadAnimatedSprite(&result, stream, sprites);
        node->m_next = m_sprites;
        RESULT_CHECK(result);
        if (g_readVersion >= 9.23) {
            RESULT_CHECK(stream->Read(&node->m_order, 1));
            RESULT_CHECK(stream->Read(&node->m_flags, 1));
            RESULT_CHECK(stream->Read(&node->m_count, 1));
        }
        m_sprites = node;
        break;
    }
    }
    return Result();
}

// 0x82f0b0
char RGE_Active_Sprite_List::hasLooped(RGE_Sprite *sprite)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite)
            return node->m_activeSprite->hasLooped();
    }
    return 0;
}

// 0x82f0e0
void RGE_Active_Sprite_List::normal_draw(int facet, short x, short y, RGE_Color_Table *colorTable, TDrawArea *area)
{
    int index = 0;
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        node->m_activeSprite->normal_draw(facet, x, y, colorTable, area, m_object, index);
        index++;
    }
}

// 0x82f130
// Exact with the walk's end written `if (node != NULL)
// continue; return;` (the executable returns from inside the loop).
void RGE_Active_Sprite_List::removeSprite(RGE_Sprite *sprite)
{
    RGE_Active_Sprite_Node *node = m_sprites;
    RGE_Active_Sprite_Node **link = &m_sprites;
    if (sprite != NULL && node != NULL) {
        while (node->m_activeSprite->m_sprite != sprite) {
            link = &node->m_next;
            node = *link;
            if (node != NULL)
                continue;
            return;
        }
        if (node->m_count != 0) {
            node->m_count--;
            return;
        }
        *link = node->m_next;
        if (node->m_activeSprite->drawsLow() && m_object != NULL)
            m_object->redrawTiles();
        g_activeSpriteNodeManager->releaseSprite(node->m_activeSprite);
        g_activeSpriteNodeManager->releaseNode(node);
    }
}

// 0x82f1c0
bool RGE_Active_Sprite_List::restartSprite(RGE_Sprite *sprite)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite) {
            node->m_activeSprite->setFrame(0);
            return true;
        }
    }
    return false;
}

// 0x82f200
void RGE_Active_Sprite_Node_Manager::releaseNode(RGE_Active_Sprite_Node *node)
{
    if (node != NULL)
        m_freeNodes.push_back(node);
}

// 0x82f230
void RGE_Active_Sprite_Node_Manager::releaseSprite(RGE_Active_Sprite *sprite)
{
    if (sprite == NULL)
        return;
    switch (sprite->m_kind) {
    case 1:
        m_freeSprites.push_back(sprite);
        break;
    case 2:
        m_freeAnimatedSprites.push_back(static_cast<RGE_Active_Animated_Sprite *>(sprite));
        break;
    }
}

// 0x82f290
Result RGE_Active_Sprite_List::save(Stream *stream)
{
    unsigned char end = 0;
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        RESULT_CHECK(node->m_activeSprite->save(stream));
        RESULT_CHECK(stream->Write(&node->m_order, 1));
        RESULT_CHECK(stream->Write(&node->m_flags, 1));
        RESULT_CHECK(stream->Write(&node->m_count, 1));
    }
    RESULT_CHECK(stream->Write(&end, 1));
    return Result();
}

// 0x82f700
void RGE_Active_Sprite_List::onObjectFrameChanged(int frame, int x, int y)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next)
        node->m_activeSprite->onObjectFrameChanged(frame, m_object);
}

// 0x82f730
// Each of the list's active sprites of a sprite told (their slot 11).
void RGE_Active_Sprite_List::setSpriteFrame(RGE_Sprite *sprite, int unk)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite)
            node->m_activeSprite->setFrame(unk);
    }
}

// 0x82f760
void RGE_Active_Sprite_List::setSpriteFlags(RGE_Sprite *sprite, unsigned char flags)
{
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        if (node->m_activeSprite->m_sprite == sprite) {
            node->m_flags = flags;
            return;
        }
    }
}

// 0x82f790
void RGE_Active_Sprite_List::shadow_draw(int facet, short x, short y, RGE_Color_Table *colorTable, TDrawArea *area,
                                         unsigned char skipLayer)
{
    int index = 0;
    for (RGE_Active_Sprite_Node *node = m_sprites; node != NULL; node = node->m_next) {
        node->m_activeSprite->shadow_draw(facet, x, y, colorTable, area, skipLayer, index);
        index++;
    }
}

// 0x82f7d0
void destroyActiveSpriteNodeManager()
{
    if (g_activeSpriteNodeManager != NULL) {
        delete g_activeSpriteNodeManager;
        g_activeSpriteNodeManager = NULL;
    }
}

// 0x82f800
// Exact with the flag's test in the executable's sense (the
// flagged case first; ifflip skips `else if` chains).
// TODO(decomp): a flagged sprite that has not come round does not move the
// link on, so that taking out a later one also drops it from the list (it
// is neither given back nor drawn again), as the executable has it.
void RGE_Active_Sprite_List::animate(float timeStep, float speed)
{
    RGE_Active_Sprite_Node **link = &m_sprites;
    RGE_Active_Sprite_Node *node = *link;
    while (node != NULL) {
        RGE_Active_Sprite_Node *next = node->m_next;
        node->m_activeSprite->animate(timeStep, speed);
        if ((node->m_flags & 1) != 0) {
            if (node->m_activeSprite->hasLooped()) {
                *link = node->m_next;
                if (node->m_activeSprite->drawsLow() && m_object != NULL)
                    m_object->redrawTiles();
                g_activeSpriteNodeManager->releaseSprite(node->m_activeSprite);
                g_activeSpriteNodeManager->releaseNode(node);
            }
        } else {
            link = &node->m_next;
        }
        node = next;
    }
}

// 0x82f8b0
void RGE_Active_Sprite_List::setSprites(RGE_Active_Sprite_Node *sprites)
{
    clearSprites();
    m_sprites = sprites;
}

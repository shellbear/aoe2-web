// asprite.cpp: a sprite drawn for an object, still or animated (asprite.h).

#include "asprite.h"

#include <stddef.h>

#include "Decomp/Placeholders.h"
#include "engine/render/shape.h"
#include "engine/render/sprite.h"
#include "engine/serialize/stream.h"
#include "game/world/worldplayerbase.h"
#include "game/basegame.h"
#include "m_s_obj.h"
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

// 0x82fb50
// The frame's time is compared as a double (0.001), as the executable does.
RGE_Active_Animated_Sprite::RGE_Active_Animated_Sprite(RGE_Sprite *sprite, int facet, RGE_Static_Object *object)
    : RGE_Active_Sprite(sprite, facet, object, false)
{
    m_lastSpeed = 0;
    m_kind = 2;
    m_lastFrame = 0;
    m_animateInterval = m_sprite->m_frameDuration;
    if (m_animateInterval < 0.001)
        m_animateInterval = 0.001f;
    if (m_sprite->m_sequenceType & 4) {
        if (m_sprite->m_frameDuration <= 0.0f) {
            m_frame = (short)(debug_rand(__FILE__, __LINE__) * m_sprite->m_frameCount / 0x7fff); // :326
            m_lastFrame = m_frame;
        } else {
            float length = (float)m_sprite->m_frameCount * m_sprite->m_frameDuration + m_sprite->m_replayDelay;
            float time = (float)debug_rand(__FILE__, __LINE__) * length / 32767.0f; // :330
            m_frame = (short)(time / m_sprite->m_frameDuration);
            if (m_frame >= m_sprite->m_frameCount) {
                m_frame = m_sprite->m_frameCount - 1;
                m_animateInterval = time - (float)m_frame * m_sprite->m_frameDuration;
            }
            m_lastFrame = m_frame;
        }
    } else {
        m_frame = 0;
    }
    m_animateLast = 0.0f;
    m_frameAdvanced = 0;
    m_looped = 0;
    m_animState = 1;
}

// 0x82fce0
// The still sprite's result is copied and assigned back before the test,
// as the executable does (a copy constructed from the result, then assigned
// to it).
RGE_Active_Animated_Sprite::RGE_Active_Animated_Sprite(Result *result, Stream *stream,
                                                       std::vector<ref_ptr<RGE_Sprite>> *sprites)
    : RGE_Active_Sprite(result, stream, sprites)
{
    *result = Result(*result);
    if (result->failure)
        return;
    m_kind = 2;
    *result = stream->Read(&m_animateInterval, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_animateLast, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_lastFrame, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_frameAdvanced, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_looped, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_animState, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_lastSpeed, 4);
}

// 0x82ffd0
RGE_Active_Animated_Sprite::RGE_Active_Animated_Sprite()
{
    m_animateInterval = 0.0f;
    m_animateLast = 0.0f;
    m_lastFrame = 0;
    m_frameAdvanced = 0;
    m_looped = 0;
    m_animState = 0;
    m_lastSpeed = 0;
    m_kind = 2;
}

// 0x830050
// Exact: the flags read through the member, not
// the copy, so the compiler keeps the copy's NULL test before the sounds.
RGE_Active_Sprite::RGE_Active_Sprite(RGE_Sprite *sprite, int facet, RGE_Static_Object *object, bool playSound)
{
    m_frame = 0;
    m_invisible = 0;
    m_kind = 1;
    m_sprite = sprite;
    m_offsetX = 0;
    m_offsetY = 0;
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0082f8d0(__FILE__, __LINE__, 2, "asp %s %d %s", sprite->m_name, object->m_id, // :46
                                   object->m_master->m_name.cString());
    RGE_Sprite *own = m_sprite;
    if (m_sprite->m_sequenceType & 4) {
        m_frame = (short)(debug_rand(__FILE__, __LINE__) * own->m_frameCount / 0x7fff); // :55
        if (m_frame >= own->m_frameCount)
            m_frame = own->m_frameCount - 1;
    } else {
        m_frame = 0;
    }
    if (playSound && own != NULL)
        own->playFrameSounds(0, 1, (short)facet, object, 0, 0);
}

// 0x830140
RGE_Active_Sprite::RGE_Active_Sprite(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    m_kind = 1;
    short spriteId;
    *result = stream->Read(&spriteId, 2);
    if (result->failure)
        return;
    if (spriteId >= 0)
        m_sprite = (*sprites)[spriteId].pointer;
    else
        m_sprite = NULL;
    *result = stream->Read(&m_offsetX, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_offsetY, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_frame, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_invisible, 1);
}

// 0x8303c0
RGE_Active_Sprite::RGE_Active_Sprite()
{
    m_sprite = NULL;
    m_offsetX = 0;
    m_offsetY = 0;
    m_frame = 0;
    m_invisible = 0;
    m_kind = 1;
}

// 0x8303f0, 0x830450 (deleting)
RGE_Active_Animated_Sprite::~RGE_Active_Animated_Sprite()
{
}

// 0x830440, 0x830480 (deleting)
RGE_Active_Sprite::~RGE_Active_Sprite()
{
    m_sprite = NULL;
}

// 0x8304b0
int RGE_Active_Sprite::drawsLow()
{
    if (m_sprite != NULL)
        return m_sprite->drawsLow();
    return 0;
}

// 0x8304c0
void RGE_Active_Animated_Sprite::draw(short facet, int x, int y, int shadowX, int shadowY,
                                      RGE_Color_Table *colorTable, TDrawArea *area, RGE_Static_Object *object,
                                      int index)
{
    if (m_sprite == NULL)
        return;
    if (!m_invisible || (object != NULL && object->m_owner->isViewedPlayer()))
        m_sprite->draw(facet, m_frame, m_offsetX + x, m_offsetY + y, shadowX, shadowY, colorTable, area, 0, index);
    if (m_frameAdvanced) {
        if (g_shapeDrawFlags == 0)
            m_sprite->playFrameSounds(m_lastFrame, m_frame, facet, object, 0, 0);
        m_frameAdvanced = 0;
    }
}

// 0x830550
void RGE_Active_Sprite::draw(short facet, int x, int y, int shadowX, int shadowY, RGE_Color_Table *colorTable,
                             TDrawArea *area, RGE_Static_Object *object, int index)
{
    if (m_invisible && (object == NULL || !object->m_owner->isViewedPlayer()))
        return;
    if (m_sprite != NULL)
        m_sprite->draw(facet, m_frame, m_offsetX + x, m_offsetY + y, shadowX, shadowY, colorTable, area, 0, index);
}

// 0x8305b0
char RGE_Active_Animated_Sprite::passedFrame(short frame)
{
    if (m_frameAdvanced && (m_looped || (m_frame >= frame && m_lastFrame < frame)))
        return 1;
    return 0;
}

// 0x8305e0
short RGE_Active_Animated_Sprite::getFrameIndex(short facet)
{
    int index = 0;
    if (m_sprite != NULL)
        m_sprite->getFrameIndex(facet, m_frame, &index);
    return (short)index;
}

// 0x830630
short RGE_Active_Sprite::getFrameIndex(short facet)
{
    int index = 0;
    if (m_sprite != NULL)
        m_sprite->getFrameIndex(facet, 0, &index);
    return (short)index;
}

// 0x830670
unsigned char RGE_Active_Animated_Sprite::getBounds(short *left, short *top, short *right, short *bottom, int facet)
{
    if (m_sprite == NULL)
        return 0;
    return m_sprite->getBounds(left, top, right, bottom, facet, m_frame);
}

// 0x8306a0
unsigned char RGE_Active_Sprite::getBounds(short *left, short *top, short *right, short *bottom, int facet)
{
    if (m_sprite == NULL)
        return 0;
    return m_sprite->getBounds(left, top, right, bottom, facet, 0);
}

// 0x8306d0
unsigned char RGE_Active_Sprite::lowestLayer()
{
    if (m_sprite != NULL)
        return m_sprite->getLowestLayer();
    return 20;
}

// 0x8306e0
void RGE_Active_Animated_Sprite::init(RGE_Sprite *sprite, int facet, RGE_Static_Object *object, bool playSound)
{
    RGE_Active_Sprite::init(sprite, facet, object, false);
    m_lastSpeed = 0;
    m_lastFrame = 0;
    m_animateInterval = m_sprite->m_frameDuration;
    if (m_animateInterval < 0.001)
        m_animateInterval = 0.001f;
    if (m_sprite->m_sequenceType & 4) {
        if (m_sprite->m_frameDuration <= 0.0f) {
            m_frame = (short)(debug_rand(__FILE__, __LINE__) * m_sprite->m_frameCount / 0x7fff); // :389
            m_lastFrame = m_frame;
        } else {
            float length = (float)m_sprite->m_frameCount * m_sprite->m_frameDuration + m_sprite->m_replayDelay;
            float time = (float)debug_rand(__FILE__, __LINE__) * length / 32767.0f; // :393
            m_frame = (short)(time / m_sprite->m_frameDuration);
            if (m_frame >= m_sprite->m_frameCount) {
                m_frame = m_sprite->m_frameCount - 1;
                m_animateInterval = time - (float)m_frame * m_sprite->m_frameDuration;
            }
            m_lastFrame = m_frame;
        }
    } else {
        m_frame = 0;
    }
    m_animateLast = 0.0f;
    m_frameAdvanced = 0;
    m_looped = 0;
    m_animState = 1;
}

// 0x830830
// As the constructor from a stream: the still sprite's result copied and
// assigned back before the test.
void RGE_Active_Animated_Sprite::load(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    RGE_Active_Sprite::load(result, stream, sprites);
    *result = Result(*result);
    if (result->failure)
        return;
    *result = stream->Read(&m_animateInterval, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_animateLast, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_lastFrame, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_frameAdvanced, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_looped, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_animState, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_lastSpeed, 4);
}

// 0x830b40
// Exact: the flags read through the member, as in
// the constructor (0x830050).
void RGE_Active_Sprite::init(RGE_Sprite *sprite, int facet, RGE_Static_Object *object, bool playSound)
{
    m_sprite = sprite;
    m_offsetX = 0;
    m_offsetY = 0;
    m_frame = 0;
    m_invisible = 0;
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0082f8d0(__FILE__, __LINE__, 2, "asp %s %d %s", sprite->m_name, object->m_id, // :99
                                   object->m_master->m_name.cString());
    RGE_Sprite *own = m_sprite;
    if (m_sprite->m_sequenceType & 4) {
        m_frame = (short)(debug_rand(__FILE__, __LINE__) * own->m_frameCount / 0x7fff); // :108
        if (m_frame >= own->m_frameCount)
            m_frame = own->m_frameCount - 1;
    } else {
        m_frame = 0;
    }
    if (playSound && own != NULL)
        own->playFrameSounds(0, 1, (short)facet, object, 0, 0);
}

// 0x830c20
// 0.874 with the sprite tested as the executable tests it: the
// reads, their order and the stores match the constructor's
// from a stream (0x830140, 0.995); the gap is where the compiler keeps
// `this` and the stream (frame slots and registers only; one attempt).
void RGE_Active_Sprite::load(Result *result, Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    short spriteId;
    *result = stream->Read(&spriteId, 2);
    if (result->failure)
        return;
    if (spriteId >= 0)
        m_sprite = (*sprites)[spriteId].pointer;
    else
        m_sprite = NULL;
    *result = stream->Read(&m_offsetX, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_offsetY, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_frame, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_invisible, 1);
}

// 0x830ea0
char RGE_Active_Animated_Sprite::isPlaying()
{
    return m_sprite != NULL && m_animState && (m_sprite->m_sequenceType & 1);
}

// 0x830ec0
char RGE_Active_Animated_Sprite::hasLooped()
{
    return m_looped;
}

// 0x830ed0
void RGE_Active_Animated_Sprite::normal_draw(short facet, int x, int y, RGE_Color_Table *colorTable,
                                             TDrawArea *area, RGE_Static_Object *object, int index)
{
    if (m_sprite == NULL)
        return;
    m_sprite->normal_draw(facet, m_frame, m_offsetX + x, m_offsetY + y, colorTable, area, index);
    if (m_frameAdvanced) {
        m_sprite->playFrameSounds(m_lastFrame, m_frame, facet, object, 0, 0);
        m_frameAdvanced = 0;
    }
}

// 0x830f30
void RGE_Active_Sprite::normal_draw(short facet, int x, int y, RGE_Color_Table *colorTable, TDrawArea *area,
                                    RGE_Static_Object *object, int index)
{
    if (m_sprite != NULL)
        m_sprite->normal_draw(facet, m_frame, m_offsetX + x, m_offsetY + y, colorTable, area, index);
}

// 0x830f70
Result RGE_Active_Animated_Sprite::save(Stream *stream)
{
    RESULT_CHECK(RGE_Active_Sprite::save(stream));
    RESULT_CHECK(stream->Write(&m_animateInterval, 4));
    RESULT_CHECK(stream->Write(&m_animateLast, 4));
    RESULT_CHECK(stream->Write(&m_lastFrame, 2));
    RESULT_CHECK(stream->Write(&m_frameAdvanced, 1));
    RESULT_CHECK(stream->Write(&m_looped, 1));
    RESULT_CHECK(stream->Write(&m_animState, 1));
    RESULT_CHECK(stream->Write(&m_lastSpeed, 4));
    return Result("", 0);
}

// 0x8312b0
// The sprite's number is worked out first and written after the kind.
Result RGE_Active_Sprite::save(Stream *stream)
{
    int spriteId;
    if (m_sprite == NULL)
        spriteId = -1;
    else
        spriteId = (unsigned short)m_sprite->m_id;
    RESULT_CHECK(stream->Write(&m_kind, 1));
    RESULT_CHECK(stream->Write(&spriteId, 2));
    RESULT_CHECK(stream->Write(&m_offsetX, 4));
    RESULT_CHECK(stream->Write(&m_offsetY, 4));
    RESULT_CHECK(stream->Write(&m_frame, 2));
    RESULT_CHECK(stream->Write(&m_invisible, 1));
    return Result("", 0);
}

// 0x831590
void RGE_Active_Animated_Sprite::rewind()
{
    m_lastFrame = m_frame;
    m_frameAdvanced = 1;
    m_frame = 0;
}

// 0x8315b0
void RGE_Active_Sprite::onObjectFrameChanged(int facet, RGE_Static_Object *object)
{
    if (m_sprite != NULL)
        m_sprite->playFrameSounds(0, 1, (short)facet, object, 0, 0);
}

// See asprite.h (at 0x44a090, folded).
void RGE_Active_Sprite::rewind()
{
}

// See asprite.h (at 0x43c7b0, folded).
void RGE_Active_Animated_Sprite::onObjectFrameChanged(int facet, RGE_Static_Object *object)
{
}

// See asprite.h (at 0x43c7b0, folded).
void RGE_Active_Sprite::animate(float timeStep, float speed)
{
}

// See asprite.h (at 0x4b0ab0, folded).
char RGE_Active_Sprite::passedFrame(short frame)
{
    return 1;
}

// See asprite.h (at 0x428c50, folded).
char RGE_Active_Sprite::isPlaying()
{
    return 0;
}

// See asprite.h (at 0x428c50, folded).
char RGE_Active_Sprite::hasLooped()
{
    return 0;
}

// 0x8315e0
// Slot 11: the frame set (and the animation's last frame with it).
void RGE_Active_Animated_Sprite::setFrame(short frame)
{
    m_frame = frame;
    m_lastFrame = frame;
}

// 0x831600
// Slot 11: the frame set.
void RGE_Active_Sprite::setFrame(short frame)
{
    m_frame = frame;
}

// 0x831610
// TODO(decomp): the offsets (+0x8, +0xc) are not added, as the executable
// has it.
void RGE_Active_Sprite::shadow_draw(short facet, int x, int y, RGE_Color_Table *colorTable, TDrawArea *area,
                                    unsigned char skipLayer, int index)
{
    if (m_sprite != NULL)
        m_sprite->shadow_draw(facet, m_frame, x, y, colorTable, area, skipLayer, index);
}

// 0x831650
// The frame moved on by the time passed over the frame's time (the
// sprite's, scaled by its speed multiplier over the object's speed, at
// least 0.001); past the last frame it wraps round, or waits the replay
// delay first; a sprite of sequence bit 8 stops on its last frame.
// 0.935: the executable keeps the frame in a register where this build
// spills it to the argument's slot; the reads, tests and stores match in
// order (the two flags' store merged as the executable's).
void RGE_Active_Animated_Sprite::animate(float timeStep, float speed)
{
    RGE_Sprite *sprite = m_sprite;
    m_frameAdvanced = 0;
    m_looped = 0;
    if (sprite != NULL && m_animState != 0) {
        if (m_frame >= sprite->m_frameCount)
            m_frame = sprite->m_frameCount - 1;
        if (sprite->m_sequenceType & 1) {
            m_animateLast += timeStep;
            if (m_lastSpeed != speed) {
                if (sprite->m_speedMultiplier == 0.0 || speed == 0.0)
                    m_animateInterval = sprite->m_frameDuration;
                else
                    m_animateInterval = sprite->m_frameDuration * sprite->m_speedMultiplier / speed;
                if (m_animateInterval < 0.001)
                    m_animateInterval = 0.001f;
                m_lastSpeed = speed;
            }
            if (m_animateLast >= m_animateInterval) {
                m_frameAdvanced = 1;
                sprite = m_sprite;
                short frame = m_frame;
                m_lastFrame = frame;
                unsigned short steps = (unsigned short)(int)(m_animateLast / m_animateInterval);
                m_animateLast -= (short)steps * m_animateInterval;
                if (speed > 0.0 || sprite->m_speedMultiplier == 0.0) {
                    frame += (unsigned char)steps;
                    m_frame = frame;
                    if (frame >= sprite->m_frameCount)
                        m_looped = 1;
                }
                if (sprite->m_speedMultiplier == 0.0 || speed == 0.0)
                    m_animateInterval = sprite->m_frameDuration;
                else
                    m_animateInterval = sprite->m_frameDuration * sprite->m_speedMultiplier / speed;
                if (m_animateInterval < 0.001)
                    m_animateInterval = 0.001f;
                m_lastSpeed = speed;
                if (m_looped) {
                    if (sprite->m_replayDelay > 0.0 && m_animState != 2) {
                        m_animateInterval =
                            sprite->m_replayDelay - (float)(frame - sprite->m_frameCount) * sprite->m_frameDuration;
                        m_looped = 0;
                        m_animState = 2;
                        m_frame = sprite->m_frameCount - 1;
                    } else {
                        m_animState = 1;
                        while (frame >= sprite->m_frameCount) {
                            frame -= sprite->m_frameCount;
                            m_frame = frame;
                        }
                    }
                }
            }
        }
    }
    if (m_looped && (m_sprite->m_sequenceType & 8)) {
        m_animState = 0;
        m_frame = m_sprite->m_frameCount - 1;
    }
}

// See asprite.h (at 0x440d60, folded).
short RGE_Active_Sprite::getFrame()
{
    return m_frame;
}

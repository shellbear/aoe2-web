// sprite.cpp: the sprites of the engine (sprite.h). Partly reconstructed:
// RGE_Sprite's reading from the game's data file and its destructor, and the
// table of frame offsets, which the engine's start creates.
//
// Original path: engine/render/sprite.cpp, the path the table's constructor
// passes with each random number it takes. The unit's bounds are not settled:
// it holds at least RGE_Sprite's destructor (0x45ba20, slot 1 at 0x45bb00) and
// the function that reads the table (0x45bb30), and probably starts before
// 0x45b060. Also written: the sounds of its frames (0x45c690), the draw
// (0x45bdc0), a delta's frame (0x45bb30), the frame's draw (0x45bc80) and
// its index (0x45bee0), the bounds (0x45bf80, 0x45c0f0, 0x45c240) and the
// picks (0x45c280, 0x45cb30), the draws of one layer (0x45c590, 0x45ca20).
// Not reconstructed yet: the rest of RGE_Sprite
// past 0x45c940.

#include "engine/render/sprite.h"

#include <stdlib.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "aspritelist.h"
#include "colortable.h"
#include "engine/core/timesystem.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "view.h"
#include "keptoutofline.h"

// 0x45b060
// The fields in the data file's order (checked against empires2_x2_p1.dat:
// 11175 places, 10832 sprites, each one's id its place); the first failure
// stops the reading and stays in `result`. Each sound is looked up in
// place: a counted pointer made for the moment (none for a negative number,
// or the world's) whose pointer is kept.
// 0.966 (0.806 with an inline helper, which the compiler kept out of
// line): the frame's slots and registers differ (layout only).
RGE_Sprite::RGE_Sprite(Result *result, Stream *stream, std::vector<ref_ptr<RefCounted>> *sounds,
                       std::vector<ref_ptr<RGE_Color_Table>> *colorTables, bool preload)
    : m_colorTables(colorTables), m_loadFailed(0), unk_0x28(0), unk_0x2c(0)
{
    *result = stream->Read(m_name, 21);
    if (result->failure)
        return;
    *result = stream->Read(m_fileName, 13);
    if (result->failure)
        return;
    *result = stream->Read(&m_slp, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_isLoaded, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_oldColorFlag, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_layer, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_playerColor, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_transparentSelection, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_coordinates[0], 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_coordinates[1], 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_coordinates[2], 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_coordinates[3], 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_deltaCount, 2);
    if (result->failure)
        return;
    short soundId;
    *result = stream->Read(&soundId, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_angleSoundsUsed, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_frameCount, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_angleCount, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_speedMultiplier, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_frameDuration, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_replayDelay, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_sequenceType, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_id, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_mirroringMode, 1);
    if (result->failure)
        return;
    if (g_readVersion >= 10.72f) {     // a NaN version reads no flag (lever be)
        *result = stream->Read(&m_editorFlag, 1);
        if (result->failure)
            return;
    } else {
        m_editorFlag = 0;
    }
    m_sound = static_cast<RGE_Sound *>((soundId < 0 ? ref_ptr<RefCounted>() : (*sounds)[soundId]).pointer);
    if (m_deltaCount < 1) {
        m_deltas = NULL;
    } else {
        m_deltas = (RGE_Sprite_Delta *)calloc(m_deltaCount, 0x10);
        *result = stream->Read(m_deltas, m_deltaCount << 4);
        if (result->failure)
            return;
    }
    if (!m_angleSoundsUsed) {
        m_angleSounds = NULL;
    } else {
        m_angleSounds = (RGE_Sprite_Angle_Sounds *)calloc(m_angleCount, 0x14);
        for (int i = 0; i < m_angleCount; i++) {
            for (int j = 0; j < 3; j++) {
                *result = stream->Read(&m_angleSounds[i].m_frames[j], 2);
                if (result->failure)
                    return;
                short id;
                *result = stream->Read(&id, 2);
                if (result->failure)
                    return;
                m_angleSounds[i].m_sounds[j] =
                    static_cast<RGE_Sound *>((id < 0 ? ref_ptr<RefCounted>() : (*sounds)[id]).pointer);
            }
        }
    }
    if (preload)
        loadShape();
}

// 0x45ba20, 0x45bb00 (deleting)
RGE_Sprite::~RGE_Sprite()
{
    if (m_angleSounds != NULL) {
        free(m_angleSounds);
        m_angleSounds = NULL;
    }
    if (m_deltas != NULL) {
        free(m_deltas);
        m_deltas = NULL;
    }
}

// 0x45bac0
// Result's assignment (inline in engine/result.h): the copy this file calls.
KEPT_OUT_OF_LINE(Result::operator=);

// 0x45bb30
int RGE_Sprite_Delta::frameAt(int frame, int index)
{
    if (m_sprite->m_sequenceType & 4)
        return (g_spriteFrameOffsetTable->m_offsets[index % 256] + frame) % m_sprite->m_frameCount;
    return frame;
}

// 0x45bb70
short RGE_Sprite::addDelta(RGE_Sprite *sprite, short x, short y)
{
    RGE_Sprite_Delta *deltas = (RGE_Sprite_Delta *)calloc(m_deltaCount + 1, sizeof(RGE_Sprite_Delta));
    if (deltas == NULL)
        return -1;
    if (m_deltas != NULL) {
        if (m_deltaCount > 0)
            memcpy(deltas, m_deltas, m_deltaCount << 4);
        free(m_deltas);
    }
    short index = m_deltaCount;
    m_deltas = deltas;
    m_deltaCount = index + 1;
    m_deltas[index].m_spriteId = 0;
    m_deltas[index].m_sprite = sprite;
    m_deltas[index].m_offsetX = x;
    m_deltas[index].m_offsetY = y;
    m_deltas[index].m_displayAngle = -1;
    return index;
}

// 0x45bc30
int RGE_Sprite::drawsLow()
{
    if (m_deltaCount > 0 && m_deltas != NULL) {
        for (int i = 0; i < m_deltaCount; i++) {
            if ((unsigned char)m_deltas[i].m_sprite->m_layer <= 5)
                return 1;
        }
        return 0;
    }
    if ((unsigned char)m_layer > 5)
        return 0;
    return 1;
}

// 0x45bc80
void RGE_Sprite::drawFrame(int facet, int frame, int x, int y, RGE_Color_Table *colorTable, TDrawArea *area,
                           unsigned char layer, int unk, int index)
{
    int shown = frame < m_frameCount ? frame : 0;
    if (!loadShape())
        return;
    unk_0x2c = 0;
    g_shapeDrawUnk2 = (unsigned char)m_layer < layer ? layer : (unsigned char)m_layer;
    if (g_shapeRenderer != NULL) {
        g_shapeRenderer->m_pendingBox = NULL;
        if (m_coordinates[0] != 0)
            g_shapeRenderer->m_pendingBox = m_coordinates;
    }
    short playerColor = m_playerColor;
    int frameIndex;
    if (getFrameIndex(facet, shown, &frameIndex)) {
        ShapeDrawOptions options;
        RGE_Color_Table *table = playerColor < 0 ? colorTable : (*m_colorTables)[playerColor].pointer;
        if (table != NULL)
            options.m_playerColor = (unsigned char)table->m_playerColorBase;
        m_shape.pointer->shape_mirror(area, x, y, frameIndex, NULL, &options);
    } else {
        ShapeDrawOptions options;
        RGE_Color_Table *table = playerColor < 0 ? colorTable : (*m_colorTables)[playerColor].pointer;
        if (table != NULL)
            options.m_playerColor = (unsigned char)table->m_playerColorBase;
        m_shape.pointer->shape_draw(area, x, y, frameIndex, NULL, &options);
    }
}

// 0x45bdc0
// 0.865 (two attempts): the tests, the calls and their arguments are the
// executable's; it tests a delta's layer once and selects both places in
// one branch, keeps the delta's offset in a frame slot and the scaled facet
// in the facet's, where this build tests twice (layout only).
unsigned char RGE_Sprite::draw(int facet, int frame, int x, int y, int shadowX, int shadowY,
                               RGE_Color_Table *colorTable, TDrawArea *area, unsigned char layer, int unk)
{
    int angle = facet < m_angleCount ? facet : 0;
    if (m_deltaCount > 0 && m_deltas != NULL) {
        int i;
        for (i = 0; i < m_deltaCount; i++) {
            RGE_Sprite_Delta *delta = &m_deltas[i];
            if (delta->m_displayAngle < 0 || delta->m_displayAngle == angle) {
                int deltaAngle = delta->m_sprite->m_angleCount * angle / m_angleCount;
                bool high = (unsigned char)delta->m_sprite->m_layer > 10;
                delta->m_sprite->drawFrame(deltaAngle, delta->frameAt(frame, i),
                                           delta->m_offsetX + (high ? x : shadowX),
                                           delta->m_offsetY + (high ? y : shadowY), colorTable, area, layer, unk, i);
            }
        }
        return (unsigned char)i;
    }
    if ((unsigned char)m_layer > 10) {
        shadowX = x;
        shadowY = y;
    }
    drawFrame(angle, frame, shadowX, shadowY, colorTable, area, layer, unk, 0);
    return 1;
}

// 0x45bee0
// 0.88: the executable tests the mirroring again before the last case and
// branches where this build drops the test and picks the half's case
// without a branch; the reads, stores and answers match.
unsigned char RGE_Sprite::getFrameIndex(int facet, int frame, int *index)
{
    unsigned char mirroring = m_mirroringMode;
    if (mirroring != 0) {
        if (m_angleCount == 2) {
            *index = frame;
            return (unsigned char)facet;
        }
        int angles = m_angleCount;
        if (facet > mirroring || facet < angles >> 2) {
            int half = angles >> 1;
            if (facet > half)
                *index = half - facet + angles;
            else
                *index = half - facet;
            *index = (*index - (m_angleCount >> 2)) * m_frameCount + frame;
            return 1;
        }
    }
    if (mirroring != 0)
        facet -= m_angleCount >> 2;
    *index = frame + facet * m_frameCount;
    return 0;
}

// 0x45bf80
int RGE_Sprite::getBounds(short *left, short *top, short *right, short *bottom, int facet, int frame)
{
    if (loadShape()) {
        if ((m_coordinates[0] != 0 || m_coordinates[2] != 0) && (m_coordinates[1] != 0 || m_coordinates[3] != 0)) {
            *left = m_coordinates[0];
            *top = m_coordinates[1];
            *right = m_coordinates[2];
            *bottom = m_coordinates[3];
            return 1;
        }
        *left = 0;
        *top = 0;
        *right = 0;
        *bottom = 0;
        if (m_deltaCount > 0 && m_deltas != NULL) {
            for (int i = 0; i < m_deltaCount; i++) {
                if ((unsigned char)m_transparentSelection > 0) {
                    RGE_Sprite_Delta *delta = &m_deltas[i];
                    RGE_Sprite *sprite = delta->m_sprite;
                    sprite->addFrameBounds(left, top, right, bottom, sprite->m_angleCount * facet / m_angleCount,
                                           delta->frameAt(frame, i), delta->m_offsetX, delta->m_offsetY);
                }
            }
        } else {
            addFrameBounds(left, top, right, bottom, facet, frame, 0, 0);
        }
        if ((*left != 0 || *right != 0) && (*top != 0 || *bottom != 0))
            return 1;
    }
    return 0;
}

// 0x45c0f0
// The frame's index and its left bound share one variable (the index is
// passed first, then the bound is written over it).
int RGE_Sprite::addFrameBounds(short *left, short *top, short *right, short *bottom, int facet, int frame, short x,
                               short y)
{
    int frameLeft;
    int mirrored = getFrameIndex(facet, frame < m_frameCount ? frame : 0, &frameLeft);
    int frameTop;
    int frameRight;
    int frameBottom;
    int found = getFrameBounds(&frameLeft, &frameTop, &frameRight, &frameBottom, frameLeft);
    if (!found)
        return found;
    if (mirrored) {
        int mirroredRight = -frameLeft;
        frameLeft = -frameRight;
        frameRight = mirroredRight;
    }
    frameBottom += y;
    frameLeft += x;
    frameTop += y;
    frameRight += x;
    if (frameLeft < *left)
        *left = (short)frameLeft;
    if (frameTop < *top)
        *top = (short)frameTop;
    if (frameRight > *right)
        *right = (short)frameRight;
    if (frameBottom > *bottom)
        *bottom = (short)frameBottom;
    return 1;
}

// 0x45c1f0
unsigned char RGE_Sprite::getLowestLayer()
{
    if (m_deltaCount == 0)
        return (unsigned char)m_layer;
    unsigned char lowest = 20;
    for (short i = 0; i < m_deltaCount; i++) {
        unsigned char layer = (unsigned char)m_deltas[i].m_sprite->m_layer;
        if (layer < lowest)
            lowest = layer;
    }
    return lowest;
}

// 0x45c240
int RGE_Sprite::getFrameBounds(int *left, int *top, int *right, int *bottom, int index)
{
    if (!loadShape())
        return 0;
    return m_shape.pointer->shape_minmax(left, top, right, bottom, index);
}

// 0x45c280
unsigned char RGE_Sprite::isPixelAt(short x, short y, int facet, int frame)
{
    short pixelX = x;
    short pixelY = y;
    if ((m_coordinates[0] != 0 || m_coordinates[2] != 0) && (m_coordinates[1] != 0 || m_coordinates[3] != 0)
        && m_coordinates[0] <= pixelX && pixelX <= m_coordinates[2] && m_coordinates[1] <= pixelY
        && pixelY <= m_coordinates[3])
        return 1;
    if (m_deltaCount > 0 && m_deltas != NULL) {
        for (int i = 0; i < m_deltaCount; i++) {
            RGE_Sprite_Delta *delta = &m_deltas[i];
            int deltaFacet = delta->m_sprite->m_angleCount * facet / m_angleCount;
            if (delta->m_sprite->isFramePixelAt(pixelX - delta->m_offsetX, pixelY - delta->m_offsetY, deltaFacet,
                                                delta->frameAt(frame, i)))
                return 1;
        }
        return 0;
    }
    return isFramePixelAt(x, y, facet, frame);
}

// 0x45c3a0
// The time the reading took goes to the game's timer 11 as the time it
// started (TODO(decomp): the executable passes the start, not the time
// taken).
bool RGE_Sprite::loadShape()
{
    if (!m_isLoaded)
        return false;
    if (m_shape.pointer != NULL)
        return true;
    if (m_loadFailed)
        return false;
    String name("%s.shp", m_fileName);
    TimeSystem::TimeMs start = TimeSystem::GetMilliseconds();
    m_shape = TShape::Load(name.cString(), m_slp != -1 ? m_slp : 0, (StoragePoint)0x12);
    g_game->addTiming(11, start);
    bool loaded;
    if (m_shape.pointer == NULL) {
        m_loadFailed = 1;
        loaded = false;
    } else {
        loaded = true;
    }
    return loaded;
}

// 0x45c4e0
void RGE_Sprite::releaseShape(std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    m_shape = NULL;
    m_isLoaded = true;
}

// 0x45c510
RGE_Active_Sprite *RGE_Sprite::makeActiveSprite(RGE_Static_Object *object, unsigned short frame)
{
    if (m_sequenceType & 1)
        return g_activeSpriteNodeManager->getAnimatedSprite(this, frame, object);
    return g_activeSpriteNodeManager->getSprite(this, frame, object, true);
}

// 0x45c550
void RGE_Sprite::moveDelta(short index, short x, short y)
{
    if (index >= 0 && index < m_deltaCount) {
        m_deltas[index].m_offsetX = x;
        m_deltas[index].m_offsetY = y;
    }
}

// 0x45c590
unsigned char RGE_Sprite::normal_draw(int facet, int frame, int x, int y, RGE_Color_Table *colorTable,
                                      TDrawArea *area, int unk)
{
    int angle = facet < m_angleCount ? facet : 0;
    if (m_deltaCount > 0 && m_deltas != NULL) {
        int i;
        for (i = 0; i < m_deltaCount; i++) {
            RGE_Sprite_Delta *delta = &m_deltas[i];
            RGE_Sprite *sprite = delta->m_sprite;
            if (sprite->m_layer == 20 && (delta->m_displayAngle < 0 || delta->m_displayAngle == angle))
                sprite->drawFrame(sprite->m_angleCount * angle / m_angleCount, delta->frameAt(frame, i),
                                  delta->m_offsetX + x, delta->m_offsetY + y, colorTable, area, 0, unk, i);
        }
        return (unsigned char)i;
    }
    if (m_layer == 20)
        drawFrame(angle, frame, x, y, colorTable, area, 0, unk, 0);
    return 1;
}

// 0x45c690
// 0.909, registers and frame slots: the tests, the calls and their
// arguments are the executable's in order (it keeps the sound in a register
// across the first test, the facet's row in another slot).
// TODO(decomp): without an object, the angle's sounds of an animation
// running forward play with a pan and a volume of 0, not the ones given, as
// the executable does.
void RGE_Sprite::playFrameSounds(short fromFrame, short toFrame, short angle, RGE_Static_Object *object, int pan,
                                 int volume)
{
    short facet = angle < m_angleCount ? angle : 0;
    if (fromFrame == toFrame)
        return;
    if (m_sound != NULL && (fromFrame == 0 || (toFrame < fromFrame && toFrame != 0))) {
        if (object == NULL || object->getSoundPlace(&pan, &volume))
            m_sound->play(2, pan, volume, -1, -1);
    }
    if (!m_angleSoundsUsed)
        return;
    if (fromFrame < toFrame) {
        for (int i = 0; i < 3; i++) {
            int frame = m_angleSounds[facet].m_frames[i];
            if (frame <= -1)
                return;
            if (frame >= fromFrame && frame < toFrame) {
                if (object != NULL) {
                    if (object->getSoundPlace(&pan, &volume))
                        m_angleSounds[facet].m_sounds[i]->play(2, pan, volume, -1, -1);
                } else {
                    m_angleSounds[facet].m_sounds[i]->play(2, 0, 0, -1, -1);
                }
            }
        }
    } else {
        for (int i = 0; i < 3; i++) {
            int frame = m_angleSounds[facet].m_frames[i];
            if (frame <= -1)
                return;
            if (frame >= fromFrame || frame < toFrame) {
                if (object == NULL || object->getSoundPlace(&pan, &volume))
                    m_angleSounds[facet].m_sounds[i]->play(2, pan, volume, -1, -1);
            }
        }
    }
}

// 0x45c860
Result RGE_Sprite::resolveDeltas(std::vector<ref_ptr<RGE_Sprite>> *sprites)
{
    if (m_deltaCount > 0 && m_deltas != NULL) {
        for (short i = 0; i < m_deltaCount; i++) {
            RGE_Sprite_Delta *delta = &m_deltas[i];
            if (delta->m_spriteId == -1)
                delta->m_sprite = this;
            else
                delta->m_sprite = (*sprites)[delta->m_spriteId].pointer;
        }
    }
    releaseShape(sprites);
    return Result();
}

// 0x45c940
// The deltas but one copied byte by byte into a smaller block.
void RGE_Sprite::removeDelta(short index)
{
    if (index < 0 || index >= m_deltaCount)
        return;
    if (m_deltaCount == 1) {
        free(m_deltas);
        m_deltas = NULL;
        m_deltaCount = 0;
        return;
    }
    RGE_Sprite_Delta *deltas = (RGE_Sprite_Delta *)calloc(m_deltaCount - 1, sizeof(RGE_Sprite_Delta));
    if (deltas == NULL)
        return;
    short kept = 0;
    for (short i = 0; i < m_deltaCount; i++) {
        if (i != index) {
            char *to = (char *)&deltas[kept];
            const char *from = (const char *)&m_deltas[i];
            for (int b = 0; b < (int)sizeof(RGE_Sprite_Delta); b++)
                to[b] = from[b];
            kept++;
        }
    }
    free(m_deltas);
    m_deltaCount--;
    m_deltas = deltas;
}

// 0x45ca20
// 0.915 (two attempts, a draw): the tests, the calls and their arguments
// are the executable's; it keeps the facet in its argument's slot and the
// delta's sprite in a frame slot (registers and frame slots only).
unsigned char RGE_Sprite::shadow_draw(int facet, int frame, int x, int y, RGE_Color_Table *colorTable,
                                      TDrawArea *area, unsigned char skipLayer, int unk)
{
    int angle = facet < m_angleCount ? facet : 0;
    if (m_deltaCount > 0 && m_deltas != NULL) {
        int i;
        for (i = 0; i < m_deltaCount; i++) {
            RGE_Sprite *sprite = m_deltas[i].m_sprite;
            RGE_Sprite_Delta *delta = &m_deltas[i];
            unsigned char layer = (unsigned char)sprite->m_layer;
            if (layer != skipLayer && layer < 20 && (delta->m_displayAngle < 0 || delta->m_displayAngle == angle))
                sprite->drawFrame(sprite->m_angleCount * angle / m_angleCount, delta->frameAt(frame, i),
                                  delta->m_offsetX + x, delta->m_offsetY + y, colorTable, area, 0, unk, -1);
        }
        return (unsigned char)i;
    }
    if ((unsigned char)m_layer != skipLayer && (unsigned char)m_layer < 20)
        drawFrame(angle, frame, x, y, colorTable, area, 0, unk, 0);
    return 1;
}

// 0x45cb30
bool RGE_Sprite::isFramePixelAt(short x, short y, int facet, int frame)
{
    if (loadShape()) {
        int index;
        unsigned char mirrored = getFrameIndex(facet, frame > m_frameCount ? 0 : frame, &index);
        switch ((unsigned char)m_transparentSelection) {
        case 0:
            break;
        case 1:
            if (m_shape.pointer != NULL)
                return m_shape.pointer->shape_check(x, y, index, mirrored != 0, 0, 1);
            break;
        case 2:
            if (m_shape.pointer != NULL) {
                int left;
                int top;
                int right;
                int bottom;
                m_shape.pointer->shape_minmax(&left, &top, &right, &bottom, index);
                if (mirrored) {
                    if (x < -right || x > -left)
                        break;
                } else if (x < left || x > right) {
                    break;
                }
                if (y >= top && y <= bottom)
                    return true;
            }
            break;
        }
    }
    return false;
}

// Defined here.

SpriteFrameOffsetTable *g_spriteFrameOffsetTable;

// 0x45b9a0
// ShapeDrawOptions's constructor (inline in shape.h): the copy this file
// calls.
KEPT_OUT_OF_LINE_CALLED(ShapeDrawOptions::ShapeDrawOptions);

// 0x45b9f0
SpriteFrameOffsetTable::SpriteFrameOffsetTable()
{
    for (int i = 0; i < 256; i++)
        m_offsets[i] = debug_rand(__FILE__, __LINE__); // :48
}

// worldevents.cpp: the world's sprite particles, the object a world keeps
// at its +0xc4 (ParticleSystem, game/baseworld.h; the class is not known, the
// Definitive Edition's TYPE_1035ead90): sprites shown at a place of the map
// for a time (the moving objects' tracks, the terrains' passing graphics),
// kept in blocks of a hundred, on their tiles and in sixty buckets by the
// second they run out at. Partly reconstructed: the constructor, which the
// world's constructor reaches, a particle added (0x845090) with its block
// (0x844f80), its place on its tile (0x845330) and its sound (0x845e80),
// one taken out and the reset, and a tile's particles drawn (0x8455c0);
// a sprite's particle added (0x845010) and found (0x845690), the turn's
// update (0x846810), the save (0x8460a0) and the load (0x8456d0); the
// rest (0x844f50, 0x8460b0 to 0x846810 and after it) is not.
//
// Original path: not known (provisional). The file starts at 0x844f00,
// where the order of decorated names starts over after spanlist.cpp's.

#include "game/baseworld.h"

#include "engine/core/timesystem.h"
#include "engine/render/drawsystem.h"
#include "engine/render/shape.h"
#include "engine/render/sprite.h"
#include "game/game.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// 0x844f00
ParticleSystem::ParticleSystem(BaseWorld *world)
{
    m_world = world;
    m_time = world->m_worldTime;
    m_blocks = NULL;
    m_free = NULL;
    m_first = NULL;
    for (int i = 0; i < 60; i++)
        m_buckets[i] = NULL;
    m_bucketNow = 0;
    m_randomStart = 0;
}

// 0x844f50
// The blocks let go of, each in turn.
ParticleSystem::~ParticleSystem()
{
    while (m_blocks != NULL) {
        SpriteParticleBlock *block = m_blocks;
        m_blocks = block->m_next;
        delete block;
    }
}

// 0x844f80
// The block is cleared a word at a time, as the executable's rep stos does
// (no null test after the allocation, so not a value-initialisation).
void ParticleSystem::addBlock()
{
    SpriteParticleBlock *block = new SpriteParticleBlock;
    int *word = reinterpret_cast<int *>(block);
    for (int i = sizeof(SpriteParticleBlock) / sizeof(int); i != 0; i--)
        *word++ = 0;
    block->m_next = m_blocks;
    m_blocks = block;
    for (int i = 0; i < 100; i++) {
        m_blocks->m_entries[i].m_next = m_free;
        m_free = &m_blocks->m_entries[i];
    }
}

// 0x845010
SpriteParticle *ParticleSystem::addSpriteParticle(int spriteId, float x, float y, float z, int facet,
                                                  unsigned char flags, int passes, int level)
{
    BaseWorld *world = m_world;
    if (world != NULL && spriteId < (int)world->m_sprites.size() && spriteId >= 0) {
        RGE_Sprite *sprite = world->m_sprites[spriteId].pointer;
        if (sprite != NULL)
            return addParticle(sprite, x, y, z, facet, flags, passes, level);
    }
    return NULL;
}

// 0x845090
SpriteParticle *ParticleSystem::addParticle(RGE_Sprite *sprite, float x, float y, float z, int facet,
                                            unsigned char flags, int passes, int level)
{
    if (sprite == NULL)
        return NULL;
    BaseWorld *world = m_world;
    if (x < 0.0f)
        x = 0.0f;
    else if (x >= (float)world->m_map->m_width)
        x = (float)(world->m_map->m_width - 1);
    if (y < 0.0f)
        y = 0.0f;
    else if (y >= (float)world->m_map->m_height)
        y = (float)(world->m_map->m_height - 1);
    unsigned char count = world->m_map->m_tileRows[(int)y][(int)x].m_particleCount;
    if (count >= 40)
        return NULL;
    if (level > -1 && count >= level)
        return NULL;
    if (m_free == NULL)
        addBlock();
    SpriteParticle *entry = m_free;
    entry->m_flags = flags | 4;
    entry->m_x = x;
    entry->m_y = y;
    entry->m_z = z;
    if (entry->m_flags & 0x20)
        entry->m_startTime = TimeSystem::GetMilliseconds();
    else
        entry->m_startTime = m_world->m_worldTime;
    entry->m_facet = facet;
    entry->m_sprite = sprite;
    entry->m_passes = 0;
    entry->m_frameTime = (int)(sprite->m_frameDuration * 1000.0f);
    placeParticle(entry);
    SpriteParticle *next = entry->m_next;
    SpriteParticle *first = NULL;
    if (m_first != NULL) {
        m_first->m_previous = entry;
        first = m_first;
    }
    entry->m_next = first;
    entry->m_previous = NULL;
    m_first = entry;
    if (next != NULL)
        next->m_previous = NULL;
    m_free = next;
    if (passes < 0)
        passes = (int)((float)sprite->m_frameCount * sprite->m_frameDuration) + 1;
    if (sprite->m_sequenceType & 4) {
        float length = (float)sprite->m_frameCount * sprite->m_frameDuration;
        m_randomStart++;
        int start = m_randomStart;
        if (start > 100) {
            m_randomStart = 0;
            start = 0;
        }
        start += g_game->world->m_randomNumber;
        if (start > 0x7fff)
            start = 0x7fff;
        float offset = (float)start * length / 32767.0f;
        entry->m_startTime += (int)(offset * -1000.0f);
        if (passes > 0) {
            passes -= (int)offset;
            if (passes < 1)
                passes = 1;
        }
    }
    if (passes > 0 && (flags & 0x20) == 0) {
        if (passes > 60)
            m_first->m_passes += passes / 60;
        int bucket = m_bucketNow + passes;
        if (bucket >= 60)
            bucket -= 60;
        entry->m_bucketNext = m_buckets[bucket];
        m_buckets[bucket] = entry;
        entry->m_bucket = bucket;
        playParticleSound(entry);
        return entry;
    }
    entry->m_bucket = -1;
    playParticleSound(entry);
    return entry;
}

// 0x845330
void ParticleSystem::placeParticle(SpriteParticle *entry)
{
    float rise = 0.0f;
    float flat = 0.0f;
    int tileX = (int)entry->m_x;
    int tileY = (int)entry->m_y;
    float fx = entry->m_x - (float)tileX;
    float fy = entry->m_y - (float)tileY;
    if (entry->m_owner != NULL) {
        entry->m_owner->m_particleCount--;
        if (entry->m_ownerPrevious != NULL)
            entry->m_ownerPrevious->m_ownerNext = entry->m_ownerNext;
        else
            entry->m_owner->m_particles = entry->m_ownerNext;
        if (entry->m_ownerNext != NULL)
            entry->m_ownerNext->m_ownerPrevious = entry->m_ownerPrevious;
    }
    RGE_Tile *tile = &m_world->m_map->m_tileRows[tileY][tileX];
    entry->m_owner = tile;
    tile->m_particleCount++;
    entry->m_ownerNext = tile->m_particles;
    entry->m_ownerPrevious = NULL;
    if (entry->m_ownerNext != NULL)
        entry->m_ownerNext->m_ownerPrevious = entry;
    tile->m_particles = entry;
    // The rise of the ground at the place by the tile's slope; flat, the
    // slopes that rise from the tile's lower corner.
    switch (tile->m_type) {
    case 0:
        rise = 0.0f;
        break;
    case 1:
        rise = fy + fx < 1.0f ? fy : 1.0f - fx;
        break;
    case 2:
        rise = fy + fx < 1.0f ? fx : 1.0f - fy;
        flat = 1.0f;
        break;
    case 3:
        rise = fx > fy ? 1.0f - fx : 1.0f - fy;
        break;
    case 4:
        rise = fy < fx ? fy : fx;
        break;
    case 5:
        rise = 1.0f - fx;
        break;
    case 6:
        rise = 1.0f - fy;
        flat = 1.0f;
        break;
    case 7:
        rise = fy;
        break;
    case 8:
        rise = fx;
        flat = 1.0f;
        break;
    case 9:
        if (fx - fy < 0.0f)
            rise = -(fx - fy);
        break;
    case 10:
        rise = fx - fy > 0.0f ? fx - fy : 0.0f;
        flat = 1.0f;
        break;
    case 11:
        if (fy + fx < 1.0f)
            rise = 1.0f - (fy + fx);
        break;
    case 12:
        if (fy + fx > 1.0f)
            rise = fy + fx - 1.0f;
        break;
    case 13:
        rise = fy + fx < 1.0f ? 1.0f - fx : fy;
        break;
    case 14:
        rise = fy + fx < 1.0f ? 1.0f - fy : fx;
        flat = 1.0f;
        break;
    case 15:
        rise = fx > fy ? fx : fy;
        flat = 1.0f;
        break;
    case 16:
        rise = fx > fy ? 1.0f - fy : 1.0f - fx;
        flat = 1.0f;
        break;
    }
    float ground = (float)tile->m_height + rise;
    float z = entry->m_z;
    if (ground > z) {
        entry->m_z = ground;
        z = ground;
    }
    entry->m_offsetX = (short)(int)((float)m_world->m_map->m_tileHalfWidth * (fy + fx));
    entry->m_offsetY = (short)(int)((float)m_world->m_map->m_tileHalfHeight * (flat + 1.0f + fy - fx - z));
}

// 0x8455c0
// 0.939: the tests, calls and stores follow the executable's; it reads the
// frame time from the entry at each use where this build keeps it in the frame
// (layout only).
void ParticleSystem::drawParticles(SpriteParticle *entry, int x, int y, TDrawArea *area, unsigned char visibility)
{
    for (; entry != NULL; entry = entry->m_ownerNext) {
        if ((visibility == 15 || (entry->m_flags & 2)) && !(entry->m_flags & 0x10)) {
            int drawX = entry->m_offsetX + x;
            int drawY = entry->m_offsetY + y;
            int frame = 0;
            if (entry->m_frameTime > 0) {
                unsigned int now = (entry->m_flags & 0x20) ? TimeSystem::GetMilliseconds() : m_world->m_worldTime;
                frame = (now - entry->m_startTime) / entry->m_frameTime;
                if (entry->m_flags & 1)
                    frame = frame % entry->m_sprite->m_frameCount;
            }
            if (frame < entry->m_sprite->m_frameCount) {
                g_shapeDrawOptions.m_playerColor = 0x10;
                g_shapeDrawUnk1 = drawY;
                entry->m_sprite->draw(entry->m_facet, frame, drawX, drawY, drawX, drawY, NULL, area, 0, 0);
            }
        }
    }
}

// 0x845690
// The first used particle of a sprite (by its number) after `after` in the
// used list, from the first with none; none (NULL) when there is no more.
SpriteParticle *ParticleSystem::findParticle(SpriteParticle *after, int spriteId)
{
    SpriteParticle *entry = after == NULL ? m_first : after->m_next;
    for (; entry != NULL; entry = entry->m_next) {
        if (entry->m_sprite->m_id == spriteId)
            return entry;
    }
    return NULL;
}

// 0x8456d0
// The flags are read only from version 9.57 and keep the last particle's
// before (0 for the first). A particle timed by the clock (flag 0x20)
// restarts from the clock's time, moved back by how far the world's time
// is ahead of it (0 at least).
// TODO(decomp): the start read is dropped for such a particle: the
// executable subtracts the world's lead from the clock's time itself
// (twice the clock less the world's time), not from the start read.
Result ParticleSystem::load(Stream *infile)
{
    unsigned char flags = 0;
    RESULT_CHECK(infile->Read(&m_time, 4));
    int count;
    RESULT_CHECK(infile->Read(&count, 4));
    for (; count > 0; count--) {
        unsigned int startTime;
        int facet;
        int passes;
        short spriteId;
        float x;
        float y;
        float z;
        RESULT_CHECK(infile->Read(&startTime, 4));
        RESULT_CHECK(infile->Read(&facet, 4));
        RESULT_CHECK(infile->Read(&passes, 4));
        RESULT_CHECK(infile->Read(&spriteId, 2));
        RESULT_CHECK(infile->Read(&x, 4));
        RESULT_CHECK(infile->Read(&y, 4));
        RESULT_CHECK(infile->Read(&z, 4));
        if (g_readVersion >= 9.57f)
            RESULT_CHECK(infile->Read(&flags, 1));
        if (flags & 0x20) {
            startTime = TimeSystem::GetMilliseconds();
            if (startTime < m_world->m_worldTime) {
                int start = startTime + startTime - m_world->m_worldTime;
                startTime = start < 0 ? 0 : start;
            }
        }
        // addParticle puts the particle first, so the list comes back in
        // the other order (a save of a reload shows them reversed; the
        // executable's load is the same).
        addParticle(m_world->m_sprites[spriteId].pointer, x, y, z, facet, flags, -1, -1);
        m_first->m_startTime = startTime;
        m_first->m_passes = passes;
    }
    return Result();
}

// 0x845e40
void ParticleSystem::moveParticle(SpriteParticle *entry, float x, float y, float z)
{
    if (entry != NULL) {
        entry->m_x = x;
        entry->m_y = y;
        entry->m_z = z;
        placeParticle(entry);
    }
}

// 0x845e80
// 0.943, frame slots: the reads, the arithmetic and the call are the
// executable's; this build keeps the particle in a local and reads its
// screen offset before the draw system's size, where the executable reads
// it from the particle after.
void ParticleSystem::playParticleSound(SpriteParticle *entry)
{
    if ((entry->m_flags & 8) == 0)
        return;
    BaseWorld *world = m_world;
    float dy = entry->m_y - world->m_soundListenerY;
    float dx = entry->m_x - world->m_soundListenerX;
    int pan = (int)((dy + dx) * world->m_soundPanScale);
    int distance = (int)((dy - dx) * m_world->m_soundPanScale +
                         (float)entry->m_offsetY * 2000.0f / (float)g_game->draw_system->getSize().x);
    int falloff = distance > 0 ? 1000 - distance : distance + 1000;
    int volume;
    if (falloff > 0)
        volume = 0;
    else
        volume = falloff * 3;
    if (pan < -1000) {
        volume += (pan + 1000) * 6;
        pan = -1000;
    } else if (pan > 1000) {
        volume += (1000 - pan) * 6;
        pan = 1000;
    }
    if (volume > -5000)
        entry->m_sprite->playFrameSounds(0, 1, (short)entry->m_facet, NULL, pan, volume);
}

// 0x845f90
// TODO(decomp): the owner's count is lowered outside the test that it has
// one, as the executable does.
void ParticleSystem::removeEntry(SpriteParticle *entry)
{
    if (entry != NULL && (entry->m_flags & 4) != 0) {
        entry->m_flags = 0;
        if (entry->m_owner != NULL) {
            if (entry->m_ownerPrevious == NULL)
                entry->m_owner->m_particles = entry->m_ownerNext;
            else
                entry->m_ownerPrevious->m_ownerNext = entry->m_ownerNext;
            if (entry->m_ownerNext != NULL)
                entry->m_ownerNext->m_ownerPrevious = entry->m_ownerPrevious;
        }
        entry->m_owner->m_particleCount--;
        entry->m_owner = NULL;
        if (entry->m_bucket >= 0) {
            SpriteParticle **link = &m_buckets[entry->m_bucket];
            for (SpriteParticle *other = *link; other != NULL; other = *link) {
                if (other == entry) {
                    *link = other->m_bucketNext;
                    break;
                }
                link = &other->m_bucketNext;
            }
        }
        SpriteParticle *next = NULL;
        if (entry->m_next != NULL) {
            entry->m_next->m_previous = entry->m_previous;
            next = entry->m_next;
        }
        if (entry->m_previous == NULL)
            m_first = next;
        else
            entry->m_previous->m_next = next;
        entry->m_next = m_free;
        entry->m_previous = NULL;
        if (m_free != NULL)
            m_free->m_previous = entry;
        m_free = entry;
        entry->m_owner = NULL;
        entry->m_ownerNext = NULL;
        entry->m_ownerPrevious = NULL;
    }
}

// 0x846060
void ParticleSystem::reset()
{
    m_time = m_world->m_worldTime;
    while (m_first != NULL)
        removeEntry(m_first);
    for (int i = 0; i < 60; i++)
        m_buckets[i] = NULL;
}

// 0x8460a0
// A check written success-if, failure-else
// (RESULT_CHECK_ELSE, tools/greedy/elsegreedy.py): 0.880.
// The particles' part of a saved game: the time they count from, the number
// of used particles, then each one's start, facet, passes, sprite (by its
// number), place and flags.
// 0.877: the writes, their sizes and order match; the executable gives each
// result in the loop a frame slot of its own and destroys it inline (the
// first two through 0x431a30), this build shares two slots and calls
// Result's destructor (two attempts, layout only).
Result ParticleSystem::save(Stream *outfile)
{
    int count = 0;
    for (SpriteParticle *entry = m_first; entry != NULL; entry = entry->m_next)
        count++;
    RESULT_CHECK(outfile->Write(&m_time, 4));
    RESULT_CHECK_ELSE(outfile->Write(&count, 4));
    for (SpriteParticle *entry = m_first; entry != NULL; entry = entry->m_next) {
        RESULT_CHECK(outfile->Write(&entry->m_startTime, 4));
        RESULT_CHECK(outfile->Write(&entry->m_facet, 4));
        RESULT_CHECK(outfile->Write(&entry->m_passes, 4));
        RESULT_CHECK(outfile->Write(&entry->m_sprite->m_id, 2));
        RESULT_CHECK(outfile->Write(&entry->m_x, 4));
        RESULT_CHECK(outfile->Write(&entry->m_y, 4));
        RESULT_CHECK(outfile->Write(&entry->m_z, 4));
        RESULT_CHECK(outfile->Write(&entry->m_flags, 1));
    }
    return Result();
}

// 0x8467e0
void ParticleSystem::setParticleShown(SpriteParticle *entry, int shown)
{
    if (entry == NULL)
        return;
    if (shown)
        entry->m_flags &= ~0x10;
    else
        entry->m_flags |= 0x10;
}

// 0x846810
// Once for each second of the world's time since the last: the particles of
// the current second's bucket with passes left lose one, the others are
// taken out; then the next bucket's turn.
void ParticleSystem::update()
{
    while ((unsigned int)(m_world->m_worldTime - m_time) > 1000) {
        SpriteParticle **link = &m_buckets[m_bucketNow];
        while (*link != NULL) {
            if ((*link)->m_passes > 0) {
                (*link)->m_passes--;
                link = &(*link)->m_bucketNext;
            } else {
                (*link)->m_bucket = -1;
                removeEntry(*link);
                *link = (*link)->m_bucketNext;
            }
        }
        m_bucketNow++;
        if (m_bucketNow >= 60)
            m_bucketNow -= 60;
        m_time += 1000;
    }
}

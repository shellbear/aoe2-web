// dopl_obj.cpp: the objects left in another's place (dopl_obj.h).

#include "dopl_obj.h"

#include <stddef.h>
#include <stdlib.h>

#include "aspritelist.h"
#include "comb_obj.h"
#include "engine/core/rect.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "engine/serialize/stream.h"
#include "keptoutofline.h"
#include "m_s_obj.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }
#include "map.h"
#include "masterobject.h"
#include "terrain.h"
#include "tmasterobject.h"

// While a doppleganger copies its original's sprites (the count the world's
// new game raises, game/baseworld.h).
class DopplegangerCopyScope {
public:
    DopplegangerCopyScope() { DAT_00af2740++; }
    ~DopplegangerCopyScope() { DAT_00af2740--; }
};

// A copy byte by byte (inline: the executable expands it at each use), as
// an indexed loop: the executable addresses the source by its distance
// from the target.
static inline void copyBytes(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x88b930
BuildingTileList::BuildingTileList(WorldPlayerBase *player, int capacity)
{
    m_objects = static_cast<RGE_Static_Object **>(calloc(capacity, 4));
    m_tiles = static_cast<unsigned int **>(calloc(capacity, 4));
    m_visibility = static_cast<unsigned int *>(calloc(capacity, 4));
    m_ids = static_cast<int *>(calloc(capacity, 4));
    m_player = player;
    m_capacity = capacity;
    m_count = 0;
}

// 0x88b980
RGE_Doppleganger_Object::RGE_Doppleganger_Object(RGE_Master_Doppleganger_Object *master, WorldPlayerBase *owner,
                                                 float x, float y, float z, int setUp, RGE_Static_Object *original)
    : RGE_Animated_Object(master, owner, x, y, z, 0)
{
    m_original = NULL;
    m_originalOwner = NULL;
    m_originalMaster = NULL;
    m_originalPlayer = 0;
    m_tileVisibility = NULL;
    m_lastVisibility = 0;
    m_alsoSeenByBits = 0;
    m_mapDrawLevel = 0;
    m_mapColor = 0;
    m_multiUnifiedPoints = 0;
    m_isPendingRemoval = 0;
    m_originalId = -1;
    if (setUp)
        init(master, owner, x, y, z);
    m_original = original;
    if (original != NULL) {
        bool headSprite = false;
        m_originalMaster = original->m_master;
        m_originalPlayer = original->m_owner->m_index;
        m_originalId = original->m_id;
        m_sprite = original->m_sprite;
        RGE_Master_Static_Object *originalMaster = original->m_master;
        if (originalMaster->m_masterType == 80 && originalMaster->m_objectClass != 0x27) {
            short head = static_cast<TRIBE_Master_Building_Object *>(originalMaster)->m_headUnit;
            if (head > -1) {
                headSprite = true;
                m_sprite = original->m_owner->m_masterObjects[head]->m_standingSprite;
            }
        }
        {
            DopplegangerCopyScope scope;
            if (m_original->m_spriteList != NULL && !headSprite) {
                m_spriteList->setSprites(m_original->m_spriteList->copySprites());
            } else {
                m_spriteList->clearSprites();
                if (m_sprite != NULL)
                    m_spriteList->addSprite(m_sprite, 0, 0, 0, 0);
            }
        }
        m_frame = m_original->m_frame;
        setSpriteFrame(m_original->getSpriteFrame());
        m_originalOwner = m_original->m_owner;
        m_mapDrawLevel = m_original->m_master->m_mapDrawLevel;
        if (m_mapDrawLevel == 3)
            m_mapColor = m_original->m_master->m_mapColor;
        else
            m_mapColor = 0;
        if (m_originalMaster->m_masterType >= 50)
            m_multiUnifiedPoints = static_cast<RGE_Combat_Object *>(m_original)->m_multiUnifiedPoints;
        if (m_original->m_state >= 7) {
            m_original = NULL;
            m_originalId = -1;
        }
    } else {
        m_originalId = -1;
        m_originalMaster = NULL;
        m_originalPlayer = 0;
        RGE_Static_Object::flagForDeletion();
    }
    RGE_Doppleganger_Object::mergeOnTile();
}

// 0x88bc10
// The load of what save writes after the animated object's part: the
// original's number and its master's (into their places, for rehook), the
// draw level, the colour (four bytes, as save writes them), the original's
// owner's index, from 7.06 the players known to see it and from 9.09 +0xe6.
// 0.895: the reads, tests and stores follow the executable's in order; the
// difference is registers, frame slots, and which of the result's
// assignments the compiler expands (the executable calls 0x45bac0 for five).
RGE_Doppleganger_Object::RGE_Doppleganger_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : RGE_Animated_Object(result, stream, world, 0)
{
    *result = Result(*result);
    if (result->failure)
        return;
    m_original = NULL;
    m_originalMaster = NULL;
    m_originalPlayer = 0;
    m_tileVisibility = NULL;
    m_lastVisibility = 0;
    m_alsoSeenByBits = 0;
    // TODO(decomp): +0xe4 to +0xe7 zeroed as one word.
    *reinterpret_cast<int *>(&m_mapDrawLevel) = 0;
    m_originalId = -1;
    if (load) {
        *result = RGE_Doppleganger_Object::load(stream, world);
        if (result->failure)
            return;
    }
    int value;
    *result = stream->Read(&value, 4);
    if (result->failure)
        return;
    m_original = reinterpret_cast<RGE_Static_Object *>(value);
    m_originalId = -1;
    *result = stream->Read(&m_mapDrawLevel, 1);
    if (result->failure)
        return;
    // TODO(decomp): four bytes from the colour on (+0xe5 to +0xe8), as
    // save writes them.
    *result = stream->Read(&m_mapColor, 4);
    if (result->failure)
        return;
    *result = stream->Read(&value, 4);
    if (result->failure)
        return;
    m_originalMaster = reinterpret_cast<RGE_Master_Static_Object *>(value);
    *result = stream->Read(&m_originalPlayer, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 7.06f) {
        *result = stream->Read(&m_alsoSeenByBits, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 9.09f)
        *result = stream->Read(&m_multiUnifiedPoints, 1);
}

// 0x88bfe0, 0x88c0b0 (deleting)
// The compiler's destructor, not declared (see the header). Written
// empty, 0.977 (a vtable store the executable lacks);
// exact as the implicit one.
KEPT_OUT_OF_LINE_CALLED(RGE_Doppleganger_Object::~RGE_Doppleganger_Object);

// 0x88c030
BuildingTileList::~BuildingTileList()
{
    if (m_objects != NULL)
        free(m_objects);
    if (m_tiles != NULL)
        free(m_tiles);
    if (m_visibility != NULL)
        free(m_visibility);
    if (m_ids != NULL)
        free(m_ids);
}

// 0x88c110
// 0.92: the executable keeps its three returns of 0 apart where the
// compiler here merges them; the tests and the loop match. Nine
// more forms (nested ifs, a while, a pointer walk, split tests, the count
// re-read, a result local, a found flag with break: 0.923 but one more
// register) leave the merge; layout only.
int RGE_Doppleganger_Object::tileHasObject(RGE_Tile *tile, short masterId)
{
    if (tile == NULL || tile->m_objectCount == 0)
        return 0;
    int count = tile->m_objectCount;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *object = tile->m_objectArray[i];
        if (object != NULL && object->m_type != 25 && object->m_master->m_id == masterId)
            return 1;
    }
    return 0;
}

// 0x88c170
int BuildingTileList::addBuilding(RGE_Static_Object *object, unsigned int *tile)
{
    if (m_count >= m_capacity)
        grow(30);
    if (object->m_owner->m_index != m_player->m_index)
        return 0;
    int count = m_count;
    for (int i = 0; i < count; i++) {
        if (m_objects[i] == object)
            return 0;
    }
    m_objects[count] = object;
    m_tiles[m_count] = tile;
    m_visibility[m_count] = *tile & 0x1ff01ff;
    m_ids[m_count] = object->m_id;
    if (object->m_master->m_masterType >= 50 && static_cast<RGE_Combat_Object *>(object)->m_multiUnifiedPoints != 0)
        m_tiles[m_count] = reinterpret_cast<unsigned int *>(&static_cast<RGE_Combat_Object *>(object)->m_visibility);
    m_count++;
    return 1;
}

// 0x88c220
// Exact: the copies written as indexed loops
// (lever ch) give the executable's source addressed by its distance from
// the target.
void BuildingTileList::grow(int more)
{
    m_capacity += more;
    RGE_Static_Object **objects = static_cast<RGE_Static_Object **>(calloc(m_capacity, 4));
    unsigned int **tiles = static_cast<unsigned int **>(calloc(m_capacity, 4));
    unsigned int *visibility = static_cast<unsigned int *>(calloc(m_capacity, 4));
    int *ids = static_cast<int *>(calloc(m_capacity, 4));
    copyBytes(objects, m_objects, m_count * 4);
    copyBytes(tiles, m_tiles, m_count * 4);
    copyBytes(visibility, m_visibility, m_count * 4);
    copyBytes(ids, m_ids, m_count * 4);
    free(m_objects);
    free(m_tiles);
    free(m_visibility);
    free(m_ids);
    m_tiles = tiles;
    m_visibility = visibility;
    m_objects = objects;
    m_ids = ids;
}

// 0x88c350
// Each building whose tile's players' bits changed: a building no longer in
// the world is taken out (the last such one, after the pass); for one still
// there, each other player (1 to 15) that stopped seeing it gets a
// doppleganger of it (master 243's slot 24) and, when a computer plays it,
// is told so (0x20d). The bits are kept for the next pass.
void BuildingTileList::update()
{
    RGE_Static_Object *gone = NULL;
    for (int i = 0; i < m_count; i++) {
        unsigned int bits = *m_tiles[i] & 0x1ff01ff;
        if (bits == m_visibility[i])
            continue;
        if (m_objects[i] == NULL || m_player->m_world->getObject(m_ids[i]) != m_objects[i]) {
            gone = m_objects[i];
        } else {
            int player = 1;
            for (unsigned int lost = ((m_visibility[i] ^ bits) >> 1) & (m_visibility[i] >> 1) & 0x7fff; lost != 0;
                 lost >>= 1, player++) {
                if ((lost & 1) == 0 || player == m_player->m_index)
                    continue;
                WorldPlayer *other = m_player->m_world->m_players[player].get();
                static_cast<RGE_Master_Doppleganger_Object *>(other->m_masterObjects[243])
                    ->make_new_doppleganger(other, m_objects[i]->m_x, m_objects[i]->m_y, m_objects[i]->m_z, m_objects[i]);
                if (m_player->m_world->m_players[player].get()->isComputer())
                    m_player->m_world->m_players[player].get()->notify(-1, player, 0x20d, m_objects[i]->m_id, 0, 0);
            }
        }
        m_visibility[i] = bits;
    }
    if (gone != NULL)
        removeBuilding(gone);
}

// 0x88c4e0
// As the constructor, from the animated object's recycle; its class (25)
// and its tile's word set here.
void RGE_Doppleganger_Object::recycleAs(RGE_Master_Doppleganger_Object *master, WorldPlayerBase *owner, float x,
                                        float y, float z, RGE_Static_Object *original)
{
    m_original = NULL;
    m_originalMaster = NULL;
    m_originalPlayer = 0;
    m_tileVisibility = NULL;
    m_lastVisibility = 0;
    m_alsoSeenByBits = 0;
    m_mapDrawLevel = 0;
    m_mapColor = 0;
    m_multiUnifiedPoints = 0;
    m_isPendingRemoval = 0;
    m_originalId = -1;
    RGE_Animated_Object::recycle(master, owner, x, y, z);
    m_type = 25;
    m_original = original;
    if (original != NULL) {
        bool headSprite = false;
        m_originalMaster = original->m_master;
        m_originalPlayer = original->m_owner->m_index;
        m_originalId = original->m_id;
        m_sprite = original->m_sprite;
        RGE_Master_Static_Object *originalMaster = original->m_master;
        if (originalMaster->m_masterType == 80 && originalMaster->m_objectClass != 0x27) {
            short head = static_cast<TRIBE_Master_Building_Object *>(originalMaster)->m_headUnit;
            if (head > -1) {
                headSprite = true;
                m_sprite = original->m_owner->m_masterObjects[head]->m_standingSprite;
            }
        }
        {
            DopplegangerCopyScope scope;
            if (m_original->m_spriteList != NULL && !headSprite) {
                m_spriteList->setSprites(m_original->m_spriteList->copySprites());
            } else {
                m_spriteList->clearSprites();
                if (m_sprite != NULL)
                    m_spriteList->addSprite(m_sprite, 0, 0, 0, 0);
            }
        }
        m_frame = m_original->m_frame;
        setSpriteFrame(m_original->getSpriteFrame());
        m_originalOwner = m_original->m_owner;
        m_mapDrawLevel = m_original->m_master->m_mapDrawLevel;
        if (m_mapDrawLevel == 3)
            m_mapColor = m_original->m_master->m_mapColor;
        else
            m_mapColor = 0;
        m_tileVisibility = &g_unifiedVisMapRows[(int)y][(int)x];
        m_lastVisibility = 0;
        m_alsoSeenByBits = 0;
        if (m_originalMaster->m_masterType >= 50)
            m_multiUnifiedPoints = static_cast<RGE_Combat_Object *>(m_original)->m_multiUnifiedPoints;
        if (m_original->m_state >= 7) {
            m_original = NULL;
            m_originalId = -1;
        }
    } else {
        m_originalId = -1;
        m_originalMaster = NULL;
        m_originalPlayer = 0;
        flagForDeletion();
    }
    mergeOnTile();
}

// 0x88c750
// 0.949 with the master's number and the map's shown
// flag held in one-element arrays (lever s/ag), the place's x
// converted first (order 0.876); the farm's test in a one-byte
// array changes nothing.
// 0.93: the executable keeps the farm's test in a byte of the frame and the
// viewed player in another slot; the calls, tests and stores match.
void RGE_Doppleganger_Object::destroy()
{
    int left = (int)m_x;
    int top = (int)m_y;
    int right = left;
    int bottom = top;
    RGE_Map *map = g_game->world->m_map;
    Clip(&left, &top, &right, &bottom, 0, 0, map->m_width - 1, map->m_height - 1);
    BaseWorld *world = g_game->world.get();
    RGE_Tile *tile = &world->m_map->m_tileRows[top][left];
    if (m_originalMaster != NULL) {
        short id[1] = {m_originalMaster->m_id};
        bool farm = id[0] == 0x165 && tile->m_terrain == 7 && !tileHasObject(tile, 50);
        bool riceFarm = id[0] == 0x4a4 && tile->m_terrain == 63 && !tileHasObject(tile, 0x4a3);
        if (farm || riceFarm) {
            WorldPlayer *viewer = world->getViewPlayer();
            char seen = viewer->m_visibleMap->get_visible((int)m_x, (int)m_y);
            if (m_multiUnifiedPoints != 0 && seen != 15) {
                int x = (int)m_x;
                int y = (int)m_y;
                UMV_Offset_Point *points = g_game->world->m_map->m_umvDataPoints[m_multiUnifiedPoints - 1];
                int count = points[0].m_x;
                for (int i = 1; i <= count; i++) {
                    seen = viewer->m_visibleMap->get_visible(points[i].m_x + x, points[i].m_y + y);
                    if (seen == 15)
                        break;
                }
            }
            bool visible = seen == 15;
            if (!visible) {
                RGE_Map *viewedMap = viewer->m_world->m_map;
                unsigned char fog = viewedMap->m_fogFlag;
                unsigned char shown[1] = {viewedMap->m_mapVisibleFlag};
                visible = fog == 0 && (shown[0] != 0 || seen == -128);
            }
            if (visible) {
                if (tile->m_terrain == 7)
                    restoreGround(27);
                else
                    restoreGround(54);
            }
        }
    }
    RGE_Static_Object::destroy();
}

// 0x88c950
// After every object is read: the static object's rehook, then the
// original and its master from the numbers the load left in their places.
// An original's number below 0 is its owner's index, inverted (it was gone
// when saved): no original then, and that player its owner; else the
// world's object of that number (a failure without one), its number and
// owner kept. The master is the original's owner's master of its number;
// for none (below 0 or past the count) it is let go (slot 29), and a
// failure when that master is missing.
Result RGE_Doppleganger_Object::rehook()
{
    RESULT_CHECK(RGE_Static_Object::rehook());
    int id = reinterpret_cast<int>(m_original);
    WorldPlayerBase *owner;
    if (id >= 0) {
        m_original = getObject(id);
        if (m_original == NULL)
            return Result(0, "", 0, "Failed to resolved doppled object reference: %d", id);
        m_originalId = m_original->m_id;
        owner = m_original->m_owner;
    } else {
        m_original = NULL;
        m_originalId = -1;
        owner = m_owner->m_world->m_players[~id].get();
    }
    m_originalOwner = owner;
    int master = reinterpret_cast<int>(m_originalMaster);
    if (master < 0 || master >= m_owner->m_world->m_players[m_originalPlayer]->m_masterObjectCount) {
        m_originalMaster = NULL;
        flagForDeletion();
    } else {
        m_originalMaster = m_owner->m_world->m_players[m_originalPlayer]->m_masterObjects[master];
        if (m_originalMaster == NULL)
            return Result(0, "", 0, "Failed to resolved doppled master object");
    }
    return Result("", 0);
}

// 0x88cb80
int BuildingTileList::removeBuilding(RGE_Static_Object *object)
{
    int count = m_count;
    for (int i = 0; i < count; i++) {
        if (m_objects[i] == object) {
            m_count = --count;
            if (i < count) {
                m_objects[i] = m_objects[count];
                m_tiles[i] = m_tiles[m_count];
                m_visibility[i] = m_visibility[m_count];
                m_ids[i] = m_ids[m_count];
                count = m_count;
            }
            m_objects[count] = NULL;
            m_tiles[m_count] = NULL;
            m_visibility[m_count] = 0;
            m_ids[m_count] = 0;
            return 1;
        }
    }
    return 0;
}

// 0x88cc20
// Its part of a saved game, after the animated object's: the original's
// number (or its owner's index, inverted, once the original is gone),
// the map's draw level and colour (the colour written with the three bytes
// behind it), the original's master's number (-1 for none), the
// original's owner's index, from version 7.06 the players known to see
// it, and +0xe6.
Result RGE_Doppleganger_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Animated_Object::save(stream));
    int value;
    if (m_original == NULL)
        value = ~m_originalPlayer;
    else
        value = m_original->m_id;
    RESULT_CHECK(stream->Write(&value, 4));
    RESULT_CHECK(stream->Write(&m_mapDrawLevel, 1));
    // TODO(decomp): four bytes from the colour on (+0xe5 to +0xe8).
    RESULT_CHECK(stream->Write(&m_mapColor, 4));
    if (m_originalMaster == NULL)
        value = -1;
    else
        value = m_originalMaster->m_id;
    RESULT_CHECK(stream->Write(&value, 4));
    RESULT_CHECK(stream->Write(&m_originalPlayer, 4));
    if (g_readVersion >= 7.06f)
        RESULT_CHECK(stream->Write(&m_alsoSeenByBits, 4));
    RESULT_CHECK(stream->Write(&m_multiUnifiedPoints, 1));
    return Result("", 0);
}

// 0x88cfb0
void RGE_Doppleganger_Object::restoreGround(unsigned char terrain)
{
    RGE_Map *map = g_game->world->m_map;
    float width = m_originalMaster->m_clearanceSize[0];
    float height = m_originalMaster->m_clearanceSize[1];
    int left = (int)(m_x - width);
    int top = (int)(m_y - height);
    int right = (int)((m_x + width) - 0.001);
    int bottom = (int)((m_y + height) - 0.001);
    Clip(&left, &top, &right, &bottom, 0, 0, map->m_width - 1, map->m_height - 1);
    int changed = 0;
    int keptCount = 0;
    int keptY[4];
    int keptX[4];
    if (m_master->m_id == 109) {
        keptCount = 4;
        keptY[0] = top + 2;
        keptY[1] = top + 3;
        keptY[2] = top + 2;
        keptY[3] = top + 3;
        keptX[0] = left;
        keptX[1] = left;
        keptX[2] = left + 1;
        keptX[3] = left + 1;
    }
    for (int y = top; y <= bottom; y++) {
        RGE_Tile *row = map->m_tileRows[y];
        for (int x = left; x <= right; x++) {
            unsigned char old = row[x].m_terrain;
            Terrain *ground = g_terrains[old].pointer;
            if (terrain == 27) {
                if (old != 0 && old != 12 && old != 9 && old != 3 && !ground->isFarm() && old != 32 && old != 34)
                    continue;
            } else if (terrain == old) {
                continue;
            }
            bool kept = false;
            for (int i = 0; i < keptCount; i++) {
                if (x == keptX[i] && y == keptY[i]) {
                    kept = true;
                    break;
                }
            }
            if (kept)
                continue;
            row[x].m_terrain = terrain;
            row[x].unk_0x21 = 0xff;
            changed = 1;
        }
    }
    if (changed)
        map->setTerrainRect(NULL, NULL, left, top, right, bottom, terrain, 0, 0);
}

// 0x88d1b0
// Read back from a saved game: the animated object's part, then its class
// (25) and its tile's visibility word set again, the visibility seen and
// the players known to see it cleared.
Result RGE_Doppleganger_Object::load(Stream *stream, BaseWorld *world)
{
    RESULT_CHECK(RGE_Animated_Object::load(stream, world));
    m_type = 25;
    m_tileVisibility = &g_unifiedVisMapRows[(int)m_y][(int)m_x];
    m_lastVisibility = 0;
    m_alsoSeenByBits = 0;
    return Result("", 0);
}

// 0x88d340
int RGE_Doppleganger_Object::init(RGE_Master_Doppleganger_Object *master, WorldPlayerBase *owner, float x, float y,
                                  float z)
{
    RGE_Animated_Object::init(master, owner, x, y, z);
    m_type = 25;
    m_tileVisibility = &g_unifiedVisMapRows[(int)y][(int)x];
    m_lastVisibility = 0;
    m_alsoSeenByBits = 0;
    return 1;
}

// 0x88d3b0
// One flagged to go (+0xe7) goes while it is still standing (slot 29).
// Otherwise its original is forgotten once gone; the players' bits of its
// tiles (its own, with its footprint's when it has one) are compared with
// the last ones: when its owner sees it now and it still stands, it goes,
// unless its original is a building whose footprint its owner does not
// see while its own tile is not seen either (then flagged for later); the
// players its owner shares sight through are added to +0xe0.
unsigned char RGE_Doppleganger_Object::update()
{
    unsigned char result = RGE_Animated_Object::update();
    if (m_isPendingRemoval != 0 && m_state < 3) {
        flagForDeletion();
        return result;
    }
    if (m_original != NULL) {
        if (m_original->m_state >= 7) {
            m_original = NULL;
            m_originalId = -1;
        }
    } else {
        m_originalId = -1;
    }
    unsigned char footprint = m_multiUnifiedPoints;
    unsigned int tile = *m_tileVisibility;
    unsigned int bits = tile & 0x1ff01ff;
    if (footprint != 0) {
        int x = (int)m_x;
        int y = (int)m_y;
        UMV_Offset_Point *points = m_owner->m_world->m_map->m_umvDataPoints[footprint - 1];
        for (int i = 1; i <= points[0].m_x; i++)
            bits |= g_unifiedVisMapRows[points[i].m_y + y][points[i].m_x + x] & 0x1ff01ff;
    }
    bits &= 0x1ff01ff;
    if (bits != m_lastVisibility) {
        unsigned int visible = m_owner->m_visibleBits;
        if ((bits & visible) != 0 && m_state < 3) {
            if (footprint != 0 && m_original != NULL &&
                (static_cast<RGE_Combat_Object *>(m_original)->m_visibility & visible) == 0 &&
                (visible & tile & 0x1ff01ff) == 0)
                m_isPendingRemoval = 1;
            if (m_isPendingRemoval == 0)
                flagForDeletion();
        }
        WorldPlayerBase *owner = m_owner;
        unsigned int through = owner->m_indirectSightBits & bits;
        for (int *player = owner->m_indirectSightVia; through != 0; through >>= 1, player++) {
            if ((through & 1) != 0)
                m_alsoSeenByBits |= *player;
        }
        m_lastVisibility = bits;
    }
    return result;
}

// 0x88d530
void RGE_Doppleganger_Object::mergeOnTile()
{
    RGE_Tile *row = m_owner->m_world->m_map->m_tileRows[(int)m_y];
    int x = (int)m_x;
    int count = row[x].m_objectCount;
    if (count != 0) {
        for (int i = 0; i < count; i++) {
            RGE_Doppleganger_Object *other = static_cast<RGE_Doppleganger_Object *>(row[x].m_objectArray[i]);
            if (other != NULL && other->m_type == 25 && other->m_id != m_id && other->m_originalId == m_originalId &&
                other->m_state == 2) {
                int player = m_owner->m_index;
                if (other->m_owner->m_index == player) {
                    other->flagForDeletion();
                } else {
                    other->m_alsoSeenByBits |= 1 << player;
                    m_alsoSeenByBits |= 1 << other->m_owner->m_index;
                }
            }
        }
    }
}

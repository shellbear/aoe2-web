// tileset.cpp: a terrain's exchange with the data file (RGE_Tile_Set, map.h).
//
// Original path: not known; tileset.cpp is provisional, after the Definitive
// Edition's Game/Terrain/TileSet.cpp, which holds the same function
// (Serializer<RGE_Tile_Set>::Do). The file runs from about 0x774f60 to
// 0x776cd0: the instances of the exchange's templates for the terrain's
// fields (0x774f80 the tile sizes, 0x775030 and 0x7750e0 the objects'
// arrays, 0x775190 the names, 0x775240 a short, 0x7752f0 the borders,
// 0x775480 std::vector<short>'s resize), this function, then more instances
// (0x776270 on) that other code shares.

#include "map.h"

#include "engine/serialize/serializestream.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x775640
// The fields in the data file's order, then two bytes skipped. The borders
// are made as many as the table has terrains, then exchanged one by one.
Result StreamExchange<RGE_Tile_Set>::Do(unsigned int terrainTableSize, SerializeStream *pS, RGE_Tile_Set *pTileSet)
{
    RESULT_CHECK(Exchange("", 0, "& pTileSet->loaded", pS, &pTileSet->m_enabled));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->random", pS, &pTileSet->m_random));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->name", pS, &pTileSet->m_name));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->pict_name", pS, &pTileSet->m_pictName));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->resource_id", pS, &pTileSet->m_resourceId));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( pTileSet->shape )", pS, ptr_to_int(&pTileSet->m_shape)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( pTileSet->sound )", pS, ptr_to_int(&pTileSet->m_sound)));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->draw_level", pS, &pTileSet->m_drawLevel));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->draw_class", pS, &pTileSet->m_drawClass));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->map_hi_color", pS, &pTileSet->m_mapHiColor));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->map_med_color", pS, &pTileSet->m_mapMedColor));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->map_low_color", pS, &pTileSet->m_mapLowColor));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->map_lt_cliff_color", pS, &pTileSet->m_mapLtCliffColor));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->map_rt_cliff_color", pS, &pTileSet->m_mapRtCliffColor));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->passable_terrain", pS, &pTileSet->m_passableTerrain));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->impassable_terrain", pS, &pTileSet->m_impassableTerrain));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->is_animated", pS, &pTileSet->m_isAnimated));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->animation_frames", pS, &pTileSet->m_animationFrames));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->pause_frames", pS, &pTileSet->m_pauseFrames));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->interval", pS, &pTileSet->m_interval));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->pause_between_loops", pS, &pTileSet->m_pauseBetweenLoops));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->frame", pS, &pTileSet->m_frame));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->draw_frame", pS, &pTileSet->m_drawFrame));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->animate_last", pS, &pTileSet->m_animateLast));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->frame_changed", pS, &pTileSet->m_frameChanged));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->drawn", pS, &pTileSet->m_drawn));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->tiles", pS, &pTileSet->m_tiles));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->terrain_to_draw", pS, &pTileSet->m_terrainToDraw));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->rows", pS, &pTileSet->m_rows));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->cols", pS, &pTileSet->m_cols));
    pTileSet->mBorders.resize(terrainTableSize);
    RESULT_CHECK(Exchange("", 0, "& pTileSet->mBorders[ 0 ]", pS, &pTileSet->mBorders[0], terrainTableSize));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->obj_types", pS, &pTileSet->m_objTypes));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->obj_density", pS, &pTileSet->m_objDensity));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->obj_placement_flag", pS, &pTileSet->m_objPlacementFlag));
    RESULT_CHECK(Exchange("", 0, "& pTileSet->num_obj_type", pS, &pTileSet->m_numObjType));
    RESULT_CHECK(pS->Skip(2));
    return Result("", 0);
}

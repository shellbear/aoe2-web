// worldplayergaia.cpp: see worldplayergaia.h.

#include "game/world.h"
#include "game/world/worldplayergaia.h"

#include <stddef.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "game/basegame.h"
#include "m_s_obj.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "game/baseworld.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// A read of a load: its result is the load's, and a failure ends it. A
// plain block, not do { } while (0): the compiler weighs a loop's body as
// hot and expands Result's assignment and destructor at many more reads
// than the executable, which expands them at the first few.
#define LOAD_CHECK(expression)                 \
    {                                          \
        *result = (expression);                \
        if (result->failure)                   \
            return;                            \
    }
// The same read with its failure in the else: the compiler then puts the
// failure's return out of line (tools/greedy/elsegreedy.py
// --macro=LOAD_CHECK). No site of this file gains from it.
#define LOAD_CHECK_ELSE(expression)            \
    {                                          \
        *result = (expression);                \
        if (!result->failure)                  \
            ;                                  \
        else                                   \
            return;                            \
    }

// The place of 0xaad4e0 among the executable's data is not settled; it is
// defined here, where the only reader is.
ScenarioPlayerIndexNoGaia g_gaiaScenarioPlayerIndex = ScenarioPlayerIndexNoGaia(8);    // 0xaad4e0

// 0x7581f0
// 0.973 with the version test written
// `!(g_readVersion > 9.07f)` first (ifflip; the same test, NaN included).
// The load of what save (0x758e90) wrote after WorldPlayer's part; its
// first read replaces the result of WorldPlayer's load unchecked, as the
// executable does. Up to 9.07 two more words follow +0x2710 (read and
// dropped) and the lists' numbers are not saved (the first and the last
// cleared); the words from +0x2768 on are read from 9.97, after which
// +0x27ec and +0x2984 are -1 and +0x27c0 0 until the words from +0x27c0
// on are read (after 9.98); before 9.97 those keep what they held.
// LOAD_CHECK a plain block: the
// reads, tests (in the executable's branch order) and stores match; what
// is left is which reads expand Result's assignment and which call it out
// of line (0x45bac0), and the frame's slots with it (layout only).
WorldPlayerGaia::WorldPlayerGaia(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index)
    : WorldPlayer(result, stream, world, index)
{
    m_type = 2;
    unk_0x2764 = false;
    LOAD_CHECK(stream->Read(&unk_0x270c, 4));
    LOAD_CHECK(stream->Read(&unk_0x2710, 4));
    if (g_readVersion <= 9.07f) {
        int unused;
        LOAD_CHECK(stream->Read(&unused, 4));
        LOAD_CHECK(stream->Read(&unused, 4));
    }
    for (int i = 0; i < 5; i++) {
        m_lists[i].list = new RGE_Object_List();
        if (!(g_readVersion > 9.07f)) {
            m_lists[i].unk_0x4 = 0.0f;
            m_lists[i].unk_0xc = 0;
        } else {
            LOAD_CHECK(stream->Read(&m_lists[i].unk_0x4, 4));
            LOAD_CHECK(stream->Read(&m_lists[i].unk_0x8, 4));
            LOAD_CHECK(stream->Read(&m_lists[i].unk_0xc, 4));
        }
    }
    if (g_readVersion >= 9.97f) {
        LOAD_CHECK(stream->Read(&unk_0x2768, 4));
        LOAD_CHECK(stream->Read(&unk_0x276c, 4));
        LOAD_CHECK(stream->Read(&unk_0x2770, 4));
        LOAD_CHECK(stream->Read(&unk_0x2774, 4));
        LOAD_CHECK(stream->Read(unk_0x2778, 0x24));
        LOAD_CHECK(stream->Read(unk_0x279c, 0x24));
        unk_0x27ec = -1;
        unk_0x27c0 = 0;
        unk_0x2984 = -1;
    }
    if (g_readVersion > 9.98f) {
        LOAD_CHECK(stream->Read(&unk_0x27c0, 4));
        LOAD_CHECK(stream->Read(unk_0x27c4, 0x28));
        LOAD_CHECK(stream->Read(&unk_0x27ec, 4));
        LOAD_CHECK(stream->Read(&unk_0x27f0, 4));
        LOAD_CHECK(stream->Read(unk_0x27f4, 200));
        LOAD_CHECK(stream->Read(&unk_0x2984, 4));
        LOAD_CHECK(stream->Read(unk_0x2988, 0x28));
    }
}

// 0x7589c0
WorldPlayerGaia::WorldPlayerGaia(World *world, const WorldPlayerSettings &settings)
    : WorldPlayer(world, settings)
{
    unk_0x2764 = false;
    unk_0x270c = 0;
    unk_0x2710 = 59;
    for (int i = 0; i < 5; i++) {
        m_lists[i].list = new RGE_Object_List();
        m_lists[i].unk_0x4 = 1.0f;
        m_lists[i].unk_0x8 = 0;
        m_lists[i].unk_0xc = 100;
    }
    unk_0x2768 = 0;
    unk_0x276c = 1000;
    unk_0x2770 = (debug_rand(__FILE__, __LINE__) * 360 / 0x7fff + 1320) * 1000; // :103
    unk_0x2774 = 40.0f;
    for (int i = 0; i < 9; i++) {
        unk_0x2778[i] = -1.0f;
        unk_0x279c[i] = -1.0f;
    }
    unk_0x27c0 = 0;
    memset(unk_0x27c4, 0, sizeof unk_0x27c4);
    unk_0x27ec = -1;
    unk_0x27f0 = 0;
    for (int i = 0; i < 100; i++)
        unk_0x27f4[i] = 0;
    unk_0x2984 = -1;
    memset(unk_0x2988, 0, sizeof unk_0x2988);
}

// 0x758c10, 0x758c90 (deleting)
WorldPlayerGaia::~WorldPlayerGaia()
{
    for (int i = 0; i < 5; i++) {
        if (m_lists[i].list != NULL)
            delete m_lists[i].list;
    }
}

// 0x758cc0
RGE_Static_Object **WorldPlayerGaia::addObject(RGE_Static_Object *object, int alive, int doppleganger)
{
    short id = object->m_master->m_id;
    if (id == 0x405 || id == 0x7e || id == 0x32c || id == 0x1e6 || id == 0x407 || id == 0x471 || id == 0x46f) {
        m_lists[2].list->addNode(object);
        RGE_Object_List *list = m_lists[2].list;
        list->moveTo(object, debug_rand(__FILE__, __LINE__) * (list->m_count - 1) / 0x7fff); // :292
    }
    return WorldPlayer::addObject(object, alive, doppleganger);
}

// 0x758d80
ScenarioPlayerIndexNoGaia WorldPlayerGaia::getScenarioPlayerIndex()
{
    return g_gaiaScenarioPlayerIndex;
}

// 0x758da0
void WorldPlayerGaia::placeStart()
{
    for (int i = 0; i < 5; i++) {
        m_lists[i].unk_0x4 = 0;
        m_lists[i].unk_0xc = 0;
    }
}

// 0x758e10
void WorldPlayerGaia::removeObject(RGE_Static_Object *object, int alive, int doppleganger, RGE_Static_Object **entry)
{
    short id = object->m_master->m_id;
    if (id == 0x405 || id == 0x7e || id == 0x32c || id == 0x1e6 || id == 0x407 || id == 0x471 || id == 0x46f)
        m_lists[2].list->removeNode(object, NULL);
    WorldPlayer::removeObject(object, alive, doppleganger, entry);
}

// 0x758e90
// Gaia's part of a saved game, after WorldPlayer's: its +0x270c and
// +0x2710, the three numbers of each of its five lists (not the lists),
// then, by the version (both while saving: the world's saveGame sets
// g_readVersion to 12.5), the words from +0x2768 on (9.97 and later) and
// from +0x27c0 on (after 9.98).
Result WorldPlayerGaia::save(Stream *outfile)
{
    RESULT_CHECK(WorldPlayer::save(outfile));
    RESULT_CHECK(outfile->Write(&unk_0x270c, 4));
    RESULT_CHECK(outfile->Write(&unk_0x2710, 4));
    for (int i = 0; i < 5; i++) {
        RESULT_CHECK(outfile->Write(&m_lists[i].unk_0x4, 4));
        RESULT_CHECK(outfile->Write(&m_lists[i].unk_0x8, 4));
        RESULT_CHECK(outfile->Write(&m_lists[i].unk_0xc, 4));
    }
    if (g_readVersion >= 9.97f) {
        RESULT_CHECK(outfile->Write(&unk_0x2768, 4));
        RESULT_CHECK(outfile->Write(&unk_0x276c, 4));
        RESULT_CHECK(outfile->Write(&unk_0x2770, 4));
        RESULT_CHECK(outfile->Write(&unk_0x2774, 4));
        RESULT_CHECK(outfile->Write(unk_0x2778, 0x24));
        RESULT_CHECK(outfile->Write(unk_0x279c, 0x24));
    }
    if (g_readVersion > 9.98f) {
        RESULT_CHECK(outfile->Write(&unk_0x27c0, 4));
        RESULT_CHECK(outfile->Write(unk_0x27c4, 0x28));
        RESULT_CHECK(outfile->Write(&unk_0x27ec, 4));
        RESULT_CHECK(outfile->Write(&unk_0x27f0, 4));
        RESULT_CHECK(outfile->Write(unk_0x27f4, 200));
        RESULT_CHECK(outfile->Write(&unk_0x2984, 4));
        RESULT_CHECK(outfile->Write(unk_0x2988, 0x28));
    }
    return Result("", 0);
}

// 0x7595d0
void WorldPlayerGaia::resetColor()
{
    setColor(6);
}

// 0x7595e0
void WorldPlayerGaia::update()
{
    unk_0x270c += getWorld()->m_worldTimeDeltaSeconds;
    WorldPlayerBase::update();
}

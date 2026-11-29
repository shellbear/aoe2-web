// victoryconditions.cpp: see victoryconditions.h.

#include "victoryconditions.h"

#include <math.h>
#include <stdlib.h>

#include "game/world.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "engine/serialize/stream.h"
#include "stat_obj.h"
#include "obj_list.h"
#include "map.h"
#include "m_s_obj.h"
#include "engine/core/strformat.h"
#include "engine/strings/strings.h"
#include "game/game.h"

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

// Result's assignment as the executable calls it here: out of line,
// through a pointer this compiler does not expand.
static Result &(Result::*const s_assignResult)(const Result &) = &Result::operator=;

// 0x86fec0
// 0.938: the executable expands Result's
// assignment at the first two reads and calls it out of line (0x45bac0)
// after them; written so through s_assignResult. The player's world is
// read at each use (lever
// m): the reads, tests, stores and their order follow the executable's; the
// frame's slots differ throughout, and the executable shares the store of
// +0x1c's 0 between a version below 1 and a negative +0x1c where this build
// makes it twice (layout only).
// Ifflip and loopwhile (lever cb: 0.743 with the entries'
// loop as a while) keep nothing.
// The executable keeps the version at [ebp-0x14] and the
// entries' count at [ebp-0x18]; this build puts a point's 4-byte read
// there and the version a word lower. Both as one-element arrays (lever
// ag): no change, the version still at [ebp-0x18]; not kept.
// The conditions read back from a saved game, what save wrote, for a
// player: the version (when `withVersion` is 1; 0 otherwise), the count of
// points and the state, each point (its player's index mapped to the
// world's through 0x72cf40, with `mapPlayers`; its object looked for among
// every player's objects, its target among this player's, or the point's
// player's when it has one), each one that names a player, object or
// target not found settled failed (3); then, from version 1, the four
// numbers (the last two from version 2) and each entry (an entry's score
// for each step cleared when +0x1c is below 0; its second attribute and
// amount from version 2). +0x1c is held to 0 at least. A failure is left
// in `result` and ends the read.
RGE_Victory_Conditions::RGE_Victory_Conditions(Result *result, WorldPlayerBase *player, Stream *stream,
                                               bool mapPlayers, unsigned char withVersion)
{
    float version;
    if (withVersion == 1) {
        *result = stream->Read(&version, 4);
        if (result->failure)
            return;
    } else {
        version = 0.0f;
    }
    *result = stream->Read(&m_pointCount, 4);
    if (result->failure)
        return;
    (result->*s_assignResult)(stream->Read(&m_state, 1));
    if (result->failure)
        return;
    RGE_Victory_Point **link = &m_points;
    *link = NULL;
    m_player = player;
    for (int i = 0; i < m_pointCount; i++) {
        RGE_Victory_Point *point = static_cast<RGE_Victory_Point *>(calloc(1, sizeof(RGE_Victory_Point)));
        int playerIndex;
        int objectId;
        int targetId;
        (result->*s_assignResult)(stream->Read(&point->m_type, 1));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_count, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&playerIndex, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_x1, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_y1, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_x2, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_y2, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_attribute, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_amount, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&objectId, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&targetId, 4));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_group, 1));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_includesAllies, 1));
        if (result->failure)
            return;
        (result->*s_assignResult)(stream->Read(&point->m_state, 1));
        if (result->failure)
            return;
        point->m_target = NULL;
        point->m_object = NULL;
        point->m_objectId = 0;
        *link = point;
        link = &point->m_next;
        if (objectId >= 0) {
            for (int j = 0; j < (int)m_player->m_world->m_players.size(); j++) {
                point->m_object = m_player->m_world->m_players[j]->m_objects->findById(objectId);
                if (point->m_object != NULL)
                    break;
            }
            if (objectId >= 0 && point->m_object == NULL)
                point->m_state = 3;
        }
        if (targetId >= 0)
            point->m_target = m_player->m_objects->findById(targetId);
        if (playerIndex >= 0) {
            playerIndex = player->m_world->findPlayerIndexByScenarioIndex(WorldPlayerIndexIncludingGaia(playerIndex), mapPlayers).m_value;
            if (playerIndex >= 0) {
                WorldPlayer *owner = m_player->m_world->m_players[playerIndex].get();
                point->m_objectId = reinterpret_cast<int>(owner);
                if (owner != NULL && point->m_target == NULL && targetId >= 0)
                    point->m_target = owner->m_objects->findById(targetId);
            } else {
                point->m_state = 3;
            }
        } else {
            point->m_objectId = 0;
        }
        if (targetId >= 0 && point->m_target == NULL)
            point->m_state = 3;
    }
    m_entries = NULL;
    m_entryCount = 0;
    if (version >= 1.0) {
        (result->*s_assignResult)(stream->Read(&m_score, 4));
        if (result->failure)
            return;
        int entryCount;
        (result->*s_assignResult)(stream->Read(&entryCount, 4));
        if (result->failure)
            return;
        if (version >= 2.0) {
            (result->*s_assignResult)(stream->Read(&unk_0x20, 4));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&unk_0x24, 4));
            if (result->failure)
                return;
        }
        // addEntry puts each entry in front, so the list comes back in the
        // other order and turns over at each load (a save of a reload shows
        // the 56 entries reversed): the executable's load calls 0x871020
        // too (checked), kept.
        for (int i = 0; i < entryCount; i++) {
            RGE_Victory_Entry *entry = addEntry(0, 0);
            (result->*s_assignResult)(stream->Read(&entry->m_type, 1));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&entry->m_isSettled, 1));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&entry->m_attribute, 4));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&entry->m_stepAmount, 4));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&entry->m_stepScore, 4));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&entry->m_currentScore, 4));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&entry->unk_0x2, 1));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&entry->m_group, 1));
            if (result->failure)
                return;
            (result->*s_assignResult)(stream->Read(&entry->m_lastAmount, 4));
            if (result->failure)
                return;
            if (m_score < 0)
                entry->m_stepScore = 0;
            if (version >= 2.0) {
                (result->*s_assignResult)(stream->Read(&entry->m_attribute2, 4));
                if (result->failure)
                    return;
                (result->*s_assignResult)(stream->Read(&entry->m_lastAmount2, 4));
                if (result->failure)
                    return;
            } else {
                entry->m_attribute2 = 0;
                entry->m_lastAmount2 = 0;
            }
        }
        if (m_score >= 0)
            return;
    }
    m_score = 0;
}

// 0x870c50
RGE_Victory_Conditions::RGE_Victory_Conditions(WorldPlayerBase *player)
{
    m_player = player;
    m_pointCount = 0;
    m_points = NULL;
    m_entries = NULL;
    m_state = false;
    m_entryCount = 0;
    m_score = 0;
    unk_0x20 = 0;
    unk_0x24 = -1;
}

// 0x870ca0
RGE_Victory_Conditions::~RGE_Victory_Conditions()
{
    while (m_points != NULL)
        removePoint(m_points);
    while (m_entries != NULL)
        removeEntry(m_entries);
    m_pointCount = 0;
    m_entryCount = 0;
    m_state = false;
    m_player = NULL;
}

// 0x870d30
RGE_Victory_Point *RGE_Victory_Conditions::addPoint(unsigned char first, unsigned char second)
{
    RGE_Victory_Point *point = static_cast<RGE_Victory_Point *>(calloc(1, sizeof(RGE_Victory_Point)));
    if (point != NULL) {
        point->m_group = first;
        point->m_includesAllies = second;
        point->m_state = 0;
        point->m_amount = 0;
        point->m_next = m_points;
        m_pointCount++;
        m_points = point;
    }
    return point;
}

// 0x870d80
bool RGE_Victory_Conditions::addAttributePoint(unsigned char first, int attribute, int amount, unsigned char second)
{
    if (m_player != NULL && attribute >= 0 && attribute < m_player->m_attributeCount) {
        RGE_Victory_Point *point = addPoint(first, second);
        if (point != NULL) {
            point->m_attribute = attribute;
            point->m_type = 6;
            point->m_amount = amount;
            return true;
        }
    }
    return false;
}

// 0x870dc0
bool RGE_Victory_Conditions::addDeliverPoint(unsigned char first, RGE_Static_Object *object,
                                             RGE_Static_Object *target)
{
    RGE_Victory_Point *point = addPoint(first, 0);
    if (point != NULL) {
        point->m_object = object;
        point->m_type = 5;
        point->m_target = target;
        point->m_objectId = reinterpret_cast<int>(target->m_owner);
        return true;
    }
    return false;
}

// 0x870e00
bool RGE_Victory_Conditions::addAreaPoint(unsigned char first, RGE_Static_Object *object, float x1, float y1,
                                          float x2, float y2)
{
    RGE_Victory_Point *point = addPoint(first, 0);
    if (point != NULL) {
        point->m_x1 = x1;
        point->m_y1 = y1;
        point->m_x2 = x2;
        point->m_type = 4;
        point->m_object = object;
        point->m_y2 = y2;
        return true;
    }
    return false;
}

// 0x870e50
bool RGE_Victory_Conditions::addObjectPoint(unsigned char first, RGE_Static_Object *object, unsigned char second)
{
    RGE_Victory_Point *point = addPoint(first, second);
    if (point != NULL) {
        point->m_type = 0;
        point->m_target = object;
        point->m_objectId = reinterpret_cast<int>(object->m_owner);
        return true;
    }
    return false;
}

// 0x870e80
bool RGE_Victory_Conditions::addCountPoint(unsigned char first, int count, int kind, unsigned char second)
{
    RGE_Victory_Point *point = addPoint(first, second);
    if (point != NULL) {
        point->m_count = count;
        point->m_type = 1;
        point->m_attribute = kind;
        return true;
    }
    return false;
}

// 0x870eb0
bool RGE_Victory_Conditions::addCountInAreaPoint(unsigned char first, int count, int kind, float x1, float y1,
                                                 float x2, float y2, unsigned char second)
{
    RGE_Victory_Point *point = addPoint(first, second);
    if (point != NULL) {
        point->m_x1 = x1;
        point->m_y1 = y1;
        point->m_x2 = x2;
        point->m_count = count;
        point->m_type = 8;
        point->m_attribute = kind;
        point->m_y2 = y2;
        return true;
    }
    return false;
}

// 0x870f10
bool RGE_Victory_Conditions::addPlayerObjectsPoint(unsigned char first, int count, int kind, int player)
{
    RGE_Victory_Point *point = addPoint(first, 0);
    if (point != NULL) {
        point->m_count = count;
        point->m_attribute = kind;
        point->m_type = 3;
        point->m_objectId = player;
        return true;
    }
    return false;
}

// 0x870f50
bool RGE_Victory_Conditions::addKind9Point(unsigned char first, int count, int unk)
{
    RGE_Victory_Point *point = addPoint(first, 0);
    if (point != NULL) {
        point->m_count = count;
        point->m_type = 9;
        point->m_objectId = unk;
        return true;
    }
    return false;
}

// 0x870f80
bool RGE_Victory_Conditions::addDestroyPoint(unsigned char first, RGE_Static_Object *object)
{
    RGE_Victory_Point *point = addPoint(first, 0);
    if (point != NULL) {
        point->m_type = 2;
        point->m_target = object;
        point->m_objectId = reinterpret_cast<int>(object->m_owner);
        return true;
    }
    return false;
}

// 0x870fb0
bool RGE_Victory_Conditions::addPlayerPoint(unsigned char first, int player)
{
    RGE_Victory_Point *point = addPoint(first, 0);
    if (point != NULL) {
        point->m_type = 10;
        point->m_objectId = player;
        return true;
    }
    return false;
}

// 0x870fe0
// Exact with the floor as `percent >= 1 ? percent : 1` and
// the cap as a ternary.
bool RGE_Victory_Conditions::addExplorationPoint(unsigned char first, int percent, unsigned char second)
{
    RGE_Victory_Point *point = addPoint(first, second);
    if (point != NULL) {
        point->m_type = 7;
        int amount = percent >= 1 ? percent : 1;
        point->m_amount = amount > 100 ? 100 : amount;
        return true;
    }
    return false;
}

// 0x871020
RGE_Victory_Entry *RGE_Victory_Conditions::addEntry(unsigned char first, unsigned char second)
{
    RGE_Victory_Entry *entry = static_cast<RGE_Victory_Entry *>(calloc(1, sizeof(RGE_Victory_Entry)));
    if (entry != NULL) {
        entry->m_type = 0xff;
        entry->m_isSettled = 0;
        entry->m_attribute = -1;
        entry->m_attribute2 = -1;
        entry->m_stepAmount = 0;
        entry->m_stepScore = 0;
        entry->m_currentScore = 0;
        entry->m_lastAmount = 0;
        entry->m_lastAmount2 = 0;
        entry->m_next = m_entries;
        entry->unk_0x2 = first;
        entry->m_group = second;
        m_entryCount++;
        m_entries = entry;
    }
    return entry;
}

// 0x871090
bool RGE_Victory_Conditions::addAttribute(unsigned char second, unsigned char first, int attribute, int value,
                                          int unk)
{
    if (m_player != NULL && attribute >= 0 && attribute < m_player->m_attributeCount) {
        RGE_Victory_Entry *entry = addEntry(first, second);
        if (entry != NULL) {
            entry->m_stepAmount = value;
            entry->m_attribute = attribute;
            entry->m_type = 0;
            entry->m_stepScore = unk;
            return true;
        }
    }
    return false;
}

// 0x8710e0
bool RGE_Victory_Conditions::addAttributePair(unsigned char second, unsigned char first, int attribute,
                                              int attribute2, int value, int unk)
{
    if (m_player != NULL && attribute >= 0 && attribute < m_player->m_attributeCount && attribute2 >= 0 &&
        attribute2 < m_player->m_attributeCount) {
        RGE_Victory_Entry *entry = addEntry(first, second);
        if (entry != NULL) {
            entry->m_attribute2 = attribute2;
            entry->m_stepAmount = value;
            entry->m_attribute = attribute;
            entry->m_type = 7;
            entry->m_stepScore = unk;
            return true;
        }
    }
    return false;
}

// 0x871140
bool RGE_Victory_Conditions::addAttributeOfKind4(unsigned char second, unsigned char first, int attribute,
                                                 int value, int unk)
{
    if (m_player != NULL && attribute >= 0 && attribute < m_player->m_attributeCount) {
        RGE_Victory_Entry *entry = addEntry(first, second);
        if (entry != NULL) {
            entry->m_stepAmount = value;
            entry->m_attribute = attribute;
            entry->m_type = 4;
            entry->m_stepScore = unk;
            return true;
        }
    }
    return false;
}

// 0x871190
bool RGE_Victory_Conditions::addAttributeOfKind3(unsigned char second, unsigned char first, int attribute,
                                                 int value, int unk)
{
    if (m_player != NULL && attribute >= 0 && attribute < m_player->m_attributeCount) {
        RGE_Victory_Entry *entry = addEntry(first, second);
        if (entry != NULL) {
            entry->m_stepAmount = value;
            entry->m_attribute = attribute;
            entry->m_type = 3;
            entry->m_stepScore = unk;
            return true;
        }
    }
    return false;
}

// 0x8711e0
bool RGE_Victory_Conditions::addAmount(unsigned char first, int amount, unsigned char second)
{
    RGE_Victory_Point *point = addPoint(first, second);
    if (point != NULL) {
        point->m_type = 12;
        point->m_amount = amount;
        return true;
    }
    return false;
}

// 0x871210
void RGE_Victory_Conditions::updateState()
{
    int failed = 0;
    int groups = 0;
    int settled = 0;
    if (m_points == NULL)
        return;
    m_state = 0;
    for (RGE_Victory_Point *point = m_points; point != NULL; point = point->m_next)
        point->m_isGrouped = 0;
    for (;;) {
        RGE_Victory_Point *point = m_points;
        while (point != NULL && point->m_isGrouped != 0)
            point = point->m_next;
        if (point == NULL)
            break;
        unsigned char group = point->m_group;
        groups++;
        int count = 0;
        int met = 0;
        int hasSettled = 0;
        for (; point != NULL; point = point->m_next) {
            if (point->m_group == group) {
                count++;
                point->m_isGrouped = 1;
                switch (point->m_state) {
                case 1:
                    hasSettled = 1;
                    break;
                case 2:
                    met++;
                    break;
                case 3:
                    failed++;
                    break;
                }
            }
        }
        if (hasSettled == 1) {
            settled++;
            continue;
        }
        if (met > 0 && count == met + failed) {
            m_state = 2;
            break;
        }
    }
    if (groups == settled)
        m_state = 1;
}

// The formatting into a buffer the executable inlines here (of one, three,
// five and six arguments; that of two is formatMessage's, out of line),
// with a size of 0x1000 whatever the buffer's, its arguments taken by value
// (as world.cpp's).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return FormatToBuffer(buffer, 0x1000, format, 3, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3, FormatArgument a4)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4};
    return FormatToBuffer(buffer, 0x1000, format, 5, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5};
    return FormatToBuffer(buffer, 0x1000, format, 6, arguments);
}

// The master of a point's kind (its +0x4) of the player its +0x8 holds.
static inline const char *pointMasterName(RGE_Victory_Point *point)
{
    return reinterpret_cast<WorldPlayerBase *>(point->m_objectId)->m_masterObjects[point->m_count]->m_name.cString();
}

// 0x871300
// Slot 2: a point's text (a new block, the caller's to free) by its kind,
// as a developer would read it; a kind from 10 on gives none.
// TODO(decomp): the executable formats into a stack buffer of 200 bytes
// (0xc8: -0xcc to the cookie at -0x4) with a limit of 0x1000 (pushed
// at 0x87171e, and formatMessage's), so a scenario's long master name would
// overflow it; a kind from 10 on (the test at 0x871324 jumps to the copy)
// copies the buffer unwritten;
// the kinds 1, 3, 8 and 9 read the point's +0x8 as the player (only the
// kinds 3 and 10 keep a player's number there, others an owner); kept.
char *RGE_Victory_Conditions::describePoint(RGE_Victory_Point *point)
{
    char *text = NULL;
    char buffer[200];
    switch (point->m_type) {
    case 0:
        formatText(buffer, "Capture %s", point->m_object->m_master->m_name.cString());
        break;
    case 1:
        formatMessage(buffer, "Create %d %s", (long)point->m_attribute, pointMasterName(point));
        break;
    case 8:
        formatText(buffer, "Create %d %s in area (%f, %f) - (%f, %f)", (long)point->m_attribute, pointMasterName(point),
                   point->m_x1, point->m_y1, point->m_x2, point->m_y2);
        break;
    case 2:
        formatText(buffer, "Destroy %s", point->m_object->m_master->m_name.cString());
        break;
    case 3:
        formatText(buffer, "Destroy %d %s of player %d", (long)point->m_attribute, pointMasterName(point),
                   reinterpret_cast<WorldPlayerBase *>(point->m_objectId)->m_index);
        break;
    case 9:
        formatMessage(buffer, "Destroy all %s of player %d", pointMasterName(point),
                      reinterpret_cast<WorldPlayerBase *>(point->m_objectId)->m_index);
        break;
    case 4:
        formatText(buffer, "Bring %s to area (%f, %f) - (%f, %f)", point->m_object->m_master->m_name.cString(),
                   point->m_x1, point->m_y1, point->m_x2, point->m_y2);
        break;
    case 5:
        formatMessage(buffer, "Bring %s to %s", point->m_object->m_master->m_name.cString(),
                      point->m_target->m_master->m_name.cString());
        break;
    case 6:
        formatMessage(buffer, "aqquire %d of attribute %d", (long)point->m_amount, (long)point->m_attribute);
        break;
    case 7:
        formatText(buffer, "explore %d percent of the map", (long)point->m_amount);
        break;
    }
    assignText(&text, buffer);
    return text;
}

// 0x871790
RGE_Victory_Point *RGE_Victory_Conditions::getPoint(int index)
{
    RGE_Victory_Point *point = m_points;
    int i = 0;
    while (point != NULL) {
        if (i == index)
            return point;
        point = point->m_next;
        i++;
    }
    return NULL;
}

// 0x8717c0
void RGE_Victory_Conditions::clearPoints()
{
    while (m_points != NULL)
        removePoint(m_points);
}

// 0x8717f0
int RGE_Victory_Conditions::getEntryAmount(unsigned char kind)
{
    int amount = 0;
    for (RGE_Victory_Entry *entry = m_entries; entry != NULL; entry = entry->m_next) {
        if ((char)entry->unk_0x2 == (char)kind)
            amount = (int)entry->m_lastAmount;
    }
    return amount;
}

// 0x871820
int RGE_Victory_Conditions::getScore()
{
    return m_score;
}

// 0x871830
int RGE_Victory_Conditions::getEntriesScore(unsigned char group)
{
    int score = 0;
    for (RGE_Victory_Entry *entry = m_entries; entry != NULL; entry = entry->m_next) {
        if (entry->m_group == group || group == 0xff)
            score += entry->m_currentScore;
    }
    return score;
}

// 0x871860
int RGE_Victory_Conditions::getEntryScore(char kind)
{
    int score = 0;
    for (RGE_Victory_Entry *entry = m_entries; entry != NULL; entry = entry->m_next) {
        if ((char)entry->unk_0x2 == kind)
            score = entry->m_currentScore;
    }
    return score;
}

// 0x871890
// Kind 6: the attribute's amount (+0x1c) of the player, with its allies'
// when the point counts them (+0x2d) and the player shares its victory
// (+0xf8), at least the amount (+0x20).
void RGE_Victory_Conditions::checkAttributePoint(RGE_Victory_Point *point)
{
    WorldPlayerBase *player = m_player;
    if (player == NULL)
        return;
    int attribute = point->m_attribute;
    float amount = player->m_attributes[attribute];
    if (point->m_includesAllies != 0 && player->m_alliedVictory) {
        std::vector<std::shared_ptr<WorldPlayer>> &players = player->m_world->m_players;
        for (int i = (int)players.size() - 1; i >= 0; i--) {
            if (player->m_relations[i] == 0) {
                WorldPlayer *other = players[i].get();
                if (other->m_relations[player->m_index] == 0 && i != player->m_index && other->m_alliedVictory)
                    amount += other->m_attributes[attribute];
            }
        }
    }
    point->m_state = amount >= (float)point->m_amount ? 2 : 0;
}

// 0x871940
// Kind 4: the object (+0x24) inside the area: failed (3) without one; once
// it is gone (its state past 2) let go of, settled (1) if not met; else met
// (2) inside, 0 outside.
void RGE_Victory_Conditions::checkInAreaPoint(RGE_Victory_Point *point)
{
    RGE_Static_Object *object = point->m_object;
    if (object != NULL) {
        if (object->m_state >= 3) {
            if (point->m_state == 0)
                point->m_state = 1;
            point->m_object = NULL;
            return;
        }
        if (point->m_x1 <= object->m_x && object->m_x <= point->m_x2 && point->m_y1 <= object->m_y &&
            object->m_y <= point->m_y2) {
            point->m_state = 2;
            return;
        }
        point->m_state = 0;
        return;
    }
    point->m_state = 3;
}

// 0x8719b0
// Exact with both magnitudes taken into locals before the tests
// (lever ch; 0.893 with the ternaries in the tests).
// Kind 5: the object (+0x24) at the other (+0x28): their centres no
// further apart on each axis than their radii and a tile. Failed (3)
// without both; once either is gone both are let go of, settled (1) if
// not met.
void RGE_Victory_Conditions::checkDeliverPoint(RGE_Victory_Point *point)
{
    RGE_Static_Object *object = point->m_object;
    RGE_Static_Object *target;
    if (object == NULL || (target = point->m_target) == NULL) {
        point->m_state = 3;
        return;
    }
    if (object->m_state < 3 && target->m_state < 3) {
        float dx = object->m_x - target->m_x;
        float dy = object->m_y - target->m_y;
        float adx = dx < 0.0f ? -dx : dx;
        float ady = dy < 0.0f ? -dy : dy;
        if (adx <= object->m_master->m_radiusX + target->m_master->m_radiusX + 1.0f &&
            ady <= object->m_master->m_radiusY + target->m_master->m_radiusY + 1.0f) {
            point->m_state = 2;
            return;
        }
        point->m_state = 0;
        return;
    }
    point->m_object = NULL;
    point->m_target = NULL;
    if (point->m_state == 0)
        point->m_state = 1;
}

// 0x871a70
// Kind 0: the object (+0x28) the player's, or an ally's sharing the victory
// when the point counts allies: met (2) when it becomes so, back to 0 when
// it no longer is; once it is gone let go of, settled (1) if not met.
void RGE_Victory_Conditions::checkOwnPoint(RGE_Victory_Point *point)
{
    RGE_Static_Object *target = point->m_target;
    if (target == NULL)
        return;
    unsigned char state = point->m_state;
    if (target->m_state < 3) {
        if (state == 0) {
            WorldPlayerBase *owner = target->m_owner;
            WorldPlayerBase *player = m_player;
            if (owner == player
                || (point->m_includesAllies != 0 && player->m_alliedVictory && player->m_relations[owner->m_index] == 0
                    && owner->m_relations[player->m_index] == 0 && owner->m_alliedVictory)) {
                point->m_state = 2;
                return;
            }
        } else if (state == 2) {
            if (target->m_owner != m_player
                && (point->m_includesAllies == 0 || m_player->m_relations[target->m_owner->m_index] != 0))
                point->m_state = 0;
        }
    } else {
        point->m_target = NULL;
        if (state == 0) {
            point->m_state = 1;
            return;
        }
    }
}

// 0x871b20 (slot 1)
// A point brought up to date by its kind (+0x0; 11 and the others none).
void RGE_Victory_Conditions::checkPoint(RGE_Victory_Point *point)
{
    switch (point->m_type) {
    case 0:
        checkOwnPoint(point);
        return;
    case 1:
        checkCountPoint(point);
        return;
    case 2:
        checkDestroyPoint(point);
        return;
    case 3:
        checkKilledPoint(point);
        return;
    case 4:
        checkInAreaPoint(point);
        return;
    case 5:
        checkDeliverPoint(point);
        return;
    case 6:
        checkAttributePoint(point);
        return;
    case 7:
        checkExplorationPoint(point);
        return;
    case 8:
        checkCountInAreaPoint(point);
        return;
    case 9:
        checkNoneLeftPoint(point);
        return;
    case 10:
        checkPlayerPoint(point);
        return;
    case 12:
        checkScorePoint(point);
        return;
    }
}

// 0x871be0
// 0.82: the loads, tests and counts are the executable's in order; it
// walks each list by an index it keeps in a frame slot and the players by
// a pointer, the source's build walks the list by a pointer (two attempts:
// the count hoisted or not). The player and the count as
// one-element arrays (lever ag) give 0.837, and 0.865 in
// checkCountInAreaPoint: frame slots only, not kept.
// Kind 1: the objects of a master's number (+0x4) the player has alive
// (state 2), with its allies' sharing the victory when the point counts
// them, at least the count (+0x1c).
void RGE_Victory_Conditions::checkCountPoint(RGE_Victory_Point *point)
{
    WorldPlayerBase *player = m_player;
    int count = 0;
    for (int i = 0; i < player->m_objects->m_count; i++) {
        RGE_Static_Object *object = player->m_objects->m_list[i];
        if (object->m_master->m_copyId == point->m_count && object->m_state == 2)
            count++;
    }
    if (point->m_includesAllies != 0 && player->m_alliedVictory) {
        int players = (int)player->m_world->m_players.size();
        for (int i = 1; i < players; i++) {
            if (player->m_relations[i] == 0) {
                WorldPlayer *other = player->m_world->m_players[i].get();
                if (other->m_relations[player->m_index] == 0 && i != player->m_index && other->m_alliedVictory) {
                    for (int j = 0; j < other->m_objects->m_count; j++) {
                        RGE_Static_Object *object = other->m_objects->m_list[j];
                        if (object->m_master->m_copyId == point->m_count && object->m_state == 2)
                            count++;
                    }
                }
            }
        }
    }
    point->m_state = count < point->m_attribute ? 0 : 2;
}

// 0x871d20
// 0.85: as checkCountPoint, the loops' induction only.
// Kind 8: as kind 1, of the objects inside the area.
void RGE_Victory_Conditions::checkCountInAreaPoint(RGE_Victory_Point *point)
{
    WorldPlayerBase *player = m_player;
    int count = 0;
    for (int i = 0; i < player->m_objects->m_count; i++) {
        RGE_Static_Object *object = player->m_objects->m_list[i];
        if (object->m_master->m_copyId == point->m_count && object->m_state == 2 && point->m_x1 <= object->m_x
            && object->m_x <= point->m_x2 && point->m_y1 <= object->m_y && object->m_y <= point->m_y2)
            count++;
    }
    if (point->m_includesAllies != 0 && player->m_alliedVictory) {
        int players = (int)player->m_world->m_players.size();
        for (int i = 1; i < players; i++) {
            if (player->m_relations[i] == 0) {
                WorldPlayer *other = player->m_world->m_players[i].get();
                if (other->m_relations[player->m_index] == 0 && i != player->m_index && other->m_alliedVictory) {
                    for (int j = 0; j < other->m_objects->m_count; j++) {
                        RGE_Static_Object *object = other->m_objects->m_list[j];
                        if (object->m_master->m_copyId == point->m_count && object->m_state == 2
                            && point->m_x1 <= object->m_x && object->m_x <= point->m_x2 && point->m_y1 <= object->m_y
                            && object->m_y <= point->m_y2)
                            count++;
                    }
                }
            }
        }
    }
    point->m_state = count < point->m_attribute ? 0 : 2;
}

// 0x871ea0
// Kind 2: the object (+0x28) dead (state 7): met, and let go of.
void RGE_Victory_Conditions::checkDestroyPoint(RGE_Victory_Point *point)
{
    if (point->m_target != NULL && point->m_target->m_state == 7) {
        point->m_state = 2;
        point->m_target = NULL;
    }
}

// 0x871ed0
// 0.942: the reads, tests and stores in order; the players' loop keeps
// its pointer and count in other registers (two attempts: branch order).
// Kind 9: no object of a master's number (+0x4) left with the player the
// point names (+0x8, a player's pointer), or without one with any player
// not allied to this one (its relation not 0) but itself: met (2), else 0.
void RGE_Victory_Conditions::checkNoneLeftPoint(RGE_Victory_Point *point)
{
    WorldPlayerBase *of = reinterpret_cast<WorldPlayerBase *>(point->m_objectId);
    if (of != NULL) {
        RGE_Player_Object_List *objects = of->m_objects;
        for (int j = 0; j < objects->m_count; j++) {
            if (objects->m_list[j]->m_master->m_copyId == point->m_count) {
                point->m_state = 0;
                return;
            }
        }
    } else {
        WorldPlayerBase *player = m_player;
        int players = (int)player->m_world->m_players.size();
        for (int i = 0; i < players; i++) {
            if (player->m_relations[i] != 0 && i != player->m_index) {
                RGE_Player_Object_List *objects = player->m_world->m_players[i].get()->m_objects;
                for (int j = 0; j < objects->m_count; j++) {
                    if (objects->m_list[j]->m_master->m_copyId == point->m_count) {
                        point->m_state = 0;
                        return;
                    }
                }
            }
        }
    }
    point->m_state = 2;
}

// 0x871fc0
// Kind 3: the dead objects (state 7) of a master's number (+0x4) of the
// player the point names (+0x8, a player's pointer), or without one of
// every player not allied to this one, added to the count (+0x20) at each
// check; met (2) once it reaches the goal (+0x1c).
// TODO(decomp): the dead are counted again at each check (a dead object
// stays in its list until it is let go of), as the executable does.
void RGE_Victory_Conditions::checkKilledPoint(RGE_Victory_Point *point)
{
    if (point->m_state != 0)
        return;
    WorldPlayerBase *of = reinterpret_cast<WorldPlayerBase *>(point->m_objectId);
    if (of != NULL) {
        RGE_Player_Object_List *objects = of->m_objects;
        int count = objects->m_count;
        RGE_Static_Object **list = objects->m_list;
        for (int j = 0; j < count; j++) {
            RGE_Static_Object *object = list[j];
            if (object->m_master->m_copyId == point->m_count && object->m_state == 7)
                point->m_amount++;
        }
    } else {
        for (int i = 0; i < (int)m_player->m_world->m_players.size(); i++) {
            if (m_player->m_relations[i] != 0) {
                RGE_Player_Object_List *objects = m_player->m_world->m_players[i].get()->m_objects;
                RGE_Static_Object **list = objects->m_list;
                int count = objects->m_count;
                for (int j = 0; j < count; j++) {
                    RGE_Static_Object *object = list[j];
                    if (object->m_master->m_copyId == point->m_count && object->m_state == 7)
                        point->m_amount++;
                }
            }
        }
    }
    if (point->m_amount >= point->m_attribute)
        point->m_state = 2;
}

// 0x8720d0
// Kind 10: the player the point names (+0x8, a player's pointer) has lost
// (its +0x35 at 2): met (2), else 0.
void RGE_Victory_Conditions::checkPlayerPoint(RGE_Victory_Point *point)
{
    WorldPlayerBase *of = reinterpret_cast<WorldPlayerBase *>(point->m_objectId);
    if (of != NULL)
        point->m_state = of->m_gameStatus != 2 ? 0 : 2;
}

// 0x8720f0
// Kind 7: the share of the map explored, in hundredths, at least the
// amount (+0x20): the player's, or with allies counted any of the player's
// or its allies' sharing the victory.
void RGE_Victory_Conditions::checkExplorationPoint(RGE_Victory_Point *point)
{
    if (point->m_state != 0 || m_player == NULL)
        return;
    if (point->m_includesAllies != 0 && m_player->m_alliedVictory) {
        BaseWorld *world = m_player->m_world;
        for (int i = (int)world->m_players.size() - 1; i >= 0; i--) {
            WorldPlayerBase *player = m_player;
            if ((player->m_relations[i] == 0 && world->m_players[i].get()->m_relations[player->m_index] == 0
                 && world->m_players[i].get()->m_alliedVictory)
                || i == player->m_index) {
                if (world->m_players[i].get()->m_visibleMap->explored_share() * 100.0f >= (float)point->m_amount) {
                    point->m_state = 2;
                    return;
                }
            }
        }
    } else if (m_player->m_visibleMap->explored_share() * 100.0f >= (float)point->m_amount) {
        point->m_state = 2;
    }
}

// 0x872200
void RGE_Victory_Conditions::checkEntry(RGE_Victory_Entry *entry)
{
    switch (entry->m_type) {
    case 0:
        checkAttributeSteps(entry);
        return;
    case 1:
        checkFirstToReach(entry);
        return;
    case 2:
        checkHighest(entry);
        return;
    case 3:
        checkMostAgainstOthers(entry);
        return;
    case 4:
        checkMostSteps(entry);
        return;
    case 5:
        checkLowest(entry);
        return;
    case 7:
        checkAttributeDifference(entry);
        return;
    }
}

// 0x872280
void RGE_Victory_Conditions::checkAttributeSteps(RGE_Victory_Entry *entry)
{
    if (entry->m_isSettled != 0)
        return;
    int value = (int)m_player->m_attributes[entry->m_attribute];
    entry->m_lastAmount = (float)value;
    int steps = entry->m_stepAmount == 0 ? 0 : value / entry->m_stepAmount;
    int score = (steps >= 0 ? steps : 0) * entry->m_stepScore;
    if (score != entry->m_currentScore) {
        m_score += score - entry->m_currentScore;
        entry->m_currentScore = score;
    }
}

// 0x8722e0
void RGE_Victory_Conditions::checkAttributeDifference(RGE_Victory_Entry *entry)
{
    if (entry->m_isSettled != 0)
        return;
    int value = (int)m_player->m_attributes[entry->m_attribute];
    entry->m_lastAmount = (float)value;
    int value2 = (int)m_player->m_attributes[entry->m_attribute2];
    entry->m_lastAmount2 = (float)value2;
    int steps = entry->m_stepAmount == 0 ? 0 : (value - value2) / entry->m_stepAmount;
    int score = (steps >= 0 ? steps : 0) * entry->m_stepScore;
    if (score != entry->m_currentScore) {
        m_score += score - entry->m_currentScore;
        entry->m_currentScore = score;
    }
}

// 0x872360
void RGE_Victory_Conditions::checkFirstToReach(RGE_Victory_Entry *entry)
{
    if (entry->m_isSettled != 0)
        return;
    int value = (int)m_player->m_attributes[entry->m_attribute];
    int score = entry->m_stepScore;
    BaseWorld *world = m_player->m_world;
    entry->m_lastAmount = (float)value;
    if (value >= entry->m_stepAmount) {
        int count = (int)m_player->m_world->m_players.size();
        for (int i = 0; i < count; i++) {
            if (i != m_player->m_index
                && (float)entry->m_stepAmount <= world->m_players[i].get()->m_attributes[entry->m_attribute]) {
                entry->m_isSettled = 1;
                return;
            }
        }
        m_score += score - entry->m_currentScore;
        entry->m_currentScore = score;
        entry->m_isSettled = 2;
    }
}

// 0x872430
// 0.959 with the score given as a one-element array (lever
// ag), in a frame slot of its own. Besides (two attempts): the same loads, test and stores; the
// compiler loads +0x14 and +0x18 into registers before the division
// (one more register saved) where this build reads them in the operands.
void RGE_Victory_Conditions::checkMostSteps(RGE_Victory_Entry *entry)
{
    if (entry->m_isSettled != 0)
        return;
    float most = entry->m_lastAmount;
    int value = (int)m_player->m_attributes[entry->m_attribute];
    if (most < (float)value) {
        most = (float)value;
        entry->m_lastAmount = most;
    }
    int score = entry->m_stepScore * (int)(most / (float)entry->m_stepAmount);
    int given[1] = {entry->m_currentScore};
    if (score != given[0]) {
        m_score += score - given[0];
        entry->m_currentScore = score;
    }
}

// 0x8724a0
// 0.932 with the world as a one-element array (lever ag).
// Same 0.924 (the last test in the executable's sense:
// a NaN best scores as below the others): the same reads, tests and stores in order; the executable
// tests the players' count as their vector's byte length masked against 8
// and keeps the attribute's amount in another frame slot.
void RGE_Victory_Conditions::checkMostAgainstOthers(RGE_Victory_Entry *entry)
{
    if (entry->m_isSettled != 0)
        return;
    float most = entry->m_lastAmount;
    int value = (int)m_player->m_attributes[entry->m_attribute];
    if (most < (float)value) {
        most = (float)value;
        entry->m_lastAmount = most;
    }
    BaseWorld *world[1] = {m_player->m_world};
    if (world[0]->m_players.size() > 1) {
        for (int i = 1; i < (int)m_player->m_world->m_players.size(); i++) {
            if (i != m_player->m_index) {
                float other = world[0]->m_players[i].get()->m_attributes[entry->m_attribute];
                if ((float)entry->m_stepAmount <= other)
                    entry->m_stepAmount = (int)other;
            }
        }
        most = entry->m_lastAmount;
    }
    int score;
    if (most >= (float)entry->m_stepAmount)
        score = entry->m_stepScore;
    else
        score = value == entry->m_stepAmount ? entry->m_currentScore : 0;
    if (score != entry->m_currentScore) {
        m_score += score - entry->m_currentScore;
        entry->m_currentScore = score;
    }
}

// 0x8725a0
void RGE_Victory_Conditions::checkHighest(RGE_Victory_Entry *entry)
{
    if (entry->m_isSettled != 0)
        return;
    int attribute = entry->m_attribute;
    int score = entry->m_stepScore;
    int value = (int)m_player->m_attributes[attribute];
    entry->m_lastAmount = (float)value;
    BaseWorld *world = m_player->m_world;
    if (value < entry->m_stepAmount) {
        score = 0;
    }
    else {
        int count = (int)world->m_players.size();
        for (int i = 1; i < count; i++) {
            if (i != m_player->m_index) {
                float other = world->m_players[i].get()->m_attributes[attribute];
                if ((float)value < other) {
                    score = 0;
                    break;
                }
                if (other == (float)value)
                    score = entry->m_currentScore;
            }
        }
    }
    if (score != entry->m_currentScore) {
        m_score += score - entry->m_currentScore;
        entry->m_currentScore = score;
    }
}

// 0x872690
void RGE_Victory_Conditions::checkLowest(RGE_Victory_Entry *entry)
{
    if (entry->m_isSettled != 0)
        return;
    int attribute = entry->m_attribute;
    int score = entry->m_stepScore;
    int value = (int)m_player->m_attributes[attribute];
    entry->m_lastAmount = (float)value;
    BaseWorld *world = m_player->m_world;
    if (value < entry->m_stepAmount) {
        score = 0;
    }
    else {
        int count = (int)world->m_players.size();
        for (int i = 1; i < count; i++) {
            if (i != m_player->m_index) {
                float other = world->m_players[i].get()->m_attributes[attribute];
                if (other < (float)value) {
                    score = 0;
                    break;
                }
                if (other == (float)value)
                    score = entry->m_currentScore;
            }
        }
    }
    if (score != entry->m_currentScore) {
        m_score += score - entry->m_currentScore;
        entry->m_currentScore = score;
    }
}

// 0x872780
// Kind 12: the score (+0x1c), averaged with its allies' sharing the victory
// when the point counts them, at least the amount (+0x20).
void RGE_Victory_Conditions::checkScorePoint(RGE_Victory_Point *point)
{
    WorldPlayerBase *player = m_player;
    if (player == NULL)
        return;
    int total = m_score;
    int count = 1;
    if (point->m_includesAllies != 0 && player->m_alliedVictory) {
        for (int i = (int)player->m_world->m_players.size() - 1; i >= 0; i--) {
            if (player->m_relations[i] == 0) {
                WorldPlayer *other = player->m_world->m_players[i].get();
                if (other->m_relations[player->m_index] == 0 && i != player->m_index && other->m_alliedVictory) {
                    total += other->m_victoryConditions->getScore();
                    count++;
                }
            }
        }
    }
    point->m_state = total / count < point->m_amount ? 0 : 2;
}

// 0x872840
// A check written success-if, failure-else
// (RESULT_CHECK_ELSE, tools/greedy/elsegreedy.py): 0.955.
// The conditions' part of a saved game (the player's save_info): their
// version (2.0), the count of points and the state, each point (its
// player as an index, -1 for none, or the target's owner's when it has a
// target; its object and target as their numbers, -1 for none), then the
// four numbers and each entry. An entry's +0x4 is written as one byte.
// 0.901: the writes, their order and sizes match; the rest is the frame's
// slots for the Results and the blocks' order of the three -1 tests.
// The two loops as while loops (lever cb) 0.725; ifflip
// keeps nothing; layout only.
Result RGE_Victory_Conditions::save(Stream *outfile)
{
    float version = 2.0f;
    RESULT_CHECK_ELSE(outfile->Write(&version, 4));
    RESULT_CHECK(outfile->Write(&m_pointCount, 4));
    RESULT_CHECK(outfile->Write(&m_state, 1));
    for (RGE_Victory_Point *point = m_points; point != NULL; point = point->m_next) {
        int player = point->m_objectId != 0 ? reinterpret_cast<WorldPlayerBase *>(point->m_objectId)->m_index : -1;
        int object = point->m_object != NULL ? point->m_object->m_id : -1;
        int target = -1;
        if (point->m_target != NULL) {
            target = point->m_target->m_id;
            player = point->m_target->m_owner->m_index;
        }
        RESULT_CHECK(outfile->Write(&point->m_type, 1));
        RESULT_CHECK(outfile->Write(&point->m_count, 4));
        RESULT_CHECK(outfile->Write(&player, 4));
        RESULT_CHECK(outfile->Write(&point->m_x1, 4));
        RESULT_CHECK(outfile->Write(&point->m_y1, 4));
        RESULT_CHECK(outfile->Write(&point->m_x2, 4));
        RESULT_CHECK(outfile->Write(&point->m_y2, 4));
        RESULT_CHECK(outfile->Write(&point->m_attribute, 4));
        RESULT_CHECK(outfile->Write(&point->m_amount, 4));
        RESULT_CHECK(outfile->Write(&object, 4));
        RESULT_CHECK(outfile->Write(&target, 4));
        RESULT_CHECK(outfile->Write(&point->m_group, 1));
        RESULT_CHECK(outfile->Write(&point->m_includesAllies, 1));
        RESULT_CHECK(outfile->Write(&point->m_state, 1));
    }
    RESULT_CHECK(outfile->Write(&m_score, 4));
    RESULT_CHECK(outfile->Write(&m_entryCount, 4));
    RESULT_CHECK(outfile->Write(&unk_0x20, 4));
    RESULT_CHECK(outfile->Write(&unk_0x24, 4));
    for (RGE_Victory_Entry *entry = m_entries; entry != NULL; entry = entry->m_next) {
        RESULT_CHECK(outfile->Write(&entry->m_type, 1));
        RESULT_CHECK(outfile->Write(&entry->m_isSettled, 1));
        RESULT_CHECK(outfile->Write(&entry->m_attribute, 4));
        RESULT_CHECK(outfile->Write(&entry->m_stepAmount, 4));
        RESULT_CHECK(outfile->Write(&entry->m_stepScore, 4));
        RESULT_CHECK(outfile->Write(&entry->m_currentScore, 4));
        RESULT_CHECK(outfile->Write(&entry->unk_0x2, 1));
        RESULT_CHECK(outfile->Write(&entry->m_group, 1));
        RESULT_CHECK(outfile->Write(&entry->m_lastAmount, 4));
        RESULT_CHECK(outfile->Write(&entry->m_attribute2, 4));
        RESULT_CHECK(outfile->Write(&entry->m_lastAmount2, 4));
    }
    return Result();
}

// 0x873710
void RGE_Victory_Conditions::removePoint(RGE_Victory_Point *point)
{
    RGE_Victory_Point **link = &m_points;
    for (RGE_Victory_Point *current = m_points; current != NULL; current = current->m_next) {
        if (current == point) {
            *link = current->m_next;
            free(current);
            m_pointCount--;
            return;
        }
        link = &current->m_next;
    }
}

// 0x873760
void RGE_Victory_Conditions::removeEntry(RGE_Victory_Entry *entry)
{
    RGE_Victory_Entry **link = &m_entries;
    for (RGE_Victory_Entry *current = m_entries; current != NULL; current = current->m_next) {
        if (current == entry) {
            *link = current->m_next;
            free(current);
            m_entryCount--;
            return;
        }
        link = &current->m_next;
    }
}

// 0x8737b0
unsigned char RGE_Victory_Conditions::update()
{
    for (RGE_Victory_Entry *entry = m_entries; entry != NULL; entry = entry->m_next) {
        if (entry->m_isSettled != 3 && entry->m_isSettled != 1)
            checkEntry(entry);
    }
    for (RGE_Victory_Point *point = m_points; point != NULL; point = point->m_next) {
        if (point->m_state != 3 && point->m_state != 1)
            checkPoint(point);
    }
    updateState();
    return m_state;
}

// 0x873850
bool RGE_Victory_Conditions::isMet()
{
    return m_state == 2;
}

// 0x873810
void RGE_Victory_Conditions::removeObject(RGE_Static_Object *object)
{
    RGE_Victory_Point *next = m_points;
    while (next != NULL) {
        RGE_Victory_Point *point = next;
        next = point->m_next;
        if (point->m_object == object || point->m_target == object)
            removePoint(point);
    }
}


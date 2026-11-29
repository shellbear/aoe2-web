// aibldmd.cpp: the build AI and its list's item (aibldmd.h). Partly
// reconstructed: the item of given values, the empty item and its
// destructor, the module's constructor of a new game and its destructor, the
// item's accessors that the build AIs call, an item's addition, removal and
// lookup by a building; slot 16, the list logged; slot
// 15, the save, with the item's three getters it calls.
// The load constructor. Not reconstructed yet: the rest.
//
// Original path: not known; game/ai/aibldmd.cpp is provisional. The
// instance of the copy of a text into 257 characters (0x4c9020,
// ucs2utf8.h's CopyText) is claimed here.

#include "game/ai/aibldmd.h"

#include "ucs2utf8.h"

#include <string.h>

#include "Decomp/Placeholders.h"
#include "game/baseworld.h"

#include "game/world/worldplayer.h"
#include "engine/serialize/stream.h"
#include "m_s_obj.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4c8bb0
BuildItem::BuildItem(int kind, int type, int uniqueBuildId, int unk0x78, int unk0x7c, int unk0x8c,
    char *name, float width, float height, float unk0x64, int unk0x90, int unk0x94,
    int unk0x98, int unk0x9c)
    : BaseItem(type, -1, uniqueBuildId, name, -1.0f, -1.0f, -1.0f, width, height, unk0x64),
      m_kind(kind), unk_0x78(unk0x78), unk_0x7c(unk0x7c), m_buildFrom(unk0x8c), unk_0x90(unk0x90),
      unk_0x9c(unk0x9c)
{
    m_next = NULL;
    m_previous = NULL;
    m_isPending = 0;
    m_isBuilt = 0;
    m_buildAttempts = 0;
    m_builtCount = 0;
    m_buildCap = -1;
    m_skipCycles = 0;
    m_permanentSkip = 0;
    unk_0xb4 = 0;
    unk_0x94 = unk0x94;
    unk_0x98 = unk0x98;
}

// 0x4c8cf0
BuildItem::BuildItem()
{
    m_next = NULL;
    m_previous = NULL;
    m_kind = -1;
    unk_0x78 = 0;
    unk_0x7c = 0;
    m_isPending = 0;
    m_isBuilt = 0;
    m_buildAttempts = 0;
    m_buildFrom = -1;
    unk_0x90 = -1;
    unk_0x9c = 0;
    m_builtCount = 0;
    m_buildCap = -1;
    m_skipCycles = 0;
    m_permanentSkip = 0;
    unk_0xb4 = 0;
    unk_0x94 = -1;
    unk_0x98 = -1;
}

// 0x4c8df0, 0x4c8e50 (deleting)
BuildItem::~BuildItem()
{
    m_next = NULL;
    m_previous = NULL;
}

// 0x4c8e80
int BuildItem::getBuildAttempts()
{
    return m_buildAttempts;
}

// 0x4c8e90
int BuildItem::getBuildCap()
{
    return m_buildCap;
}

// 0x4c8ea0
int BuildItem::getKind()
{
    return m_kind;
}

// 0x4c8eb0
int BuildItem::getBuildFrom()
{
    return m_buildFrom;
}

// 0x4c8ec0
int BuildItem::isBuilt()
{
    return m_isBuilt;
}

// 0x4c8ed0
void BuildItem::decrementBuildAttempts()
{
    if (--m_buildAttempts < 0)
        m_buildAttempts = 0;
}

// 0x4c8ef0
int BuildItem::isPending()
{
    return m_isPending;
}

// 0x4c8f00
void BuildItem::incrementBuildAttempts()
{
    m_buildAttempts++;
}

// 0x4c8f10
void BuildItem::addBuilt()
{
    m_builtCount++;
}

// 0x4c8f20
int BuildItem::getBuiltCount()
{
    return m_builtCount;
}

// 0x4c8f30
char BuildItem::getPermanentSkip()
{
    return m_permanentSkip;
}

// 0x4c8f40
int BuildItem::getUnk0x9c()
{
    return unk_0x9c;
}

// 0x4c8f50
int BuildItem::getUnk0xb4()
{
    return unk_0xb4;
}

// 0x4c8f60
void BuildItem::setBuildAttempts(int value)
{
    m_buildAttempts = value;
}

// 0x4c8f70
void BuildItem::setBuildCap(int value)
{
    m_buildCap = value;
}

// 0x4c8f80
void BuildItem::setBuilt(int built)
{
    m_isBuilt = built;
}

// 0x4c8f90
void BuildItem::setPending(int pending)
{
    m_isPending = pending;
}

// 0x4c8fa0
void BuildItem::setBuiltCount(int count)
{
    m_builtCount = count;
}

// 0x4c8fb0
void BuildItem::setPermanentSkip(char value)
{
    m_permanentSkip = value;
}

// 0x4c8fc0
void BuildItem::setUnk0xb4()
{
    unk_0xb4 = 1;
}

// 0x4c8fd0
void BuildItem::setSkipCycles(int value)
{
    m_skipCycles = value;
}

// 0x4c8fe0
int BuildItem::getSkipCycles()
{
    return m_skipCycles;
}

// 0x4c8ff0
int BuildItem::getUnk0x90Entry(int index)
{
    if (index >= 1 && index <= 2)
        return (&unk_0x90)[index];
    return -1;
}

// 0x4c9010
int BuildItem::getUnk0x90()
{
    return unk_0x90;
}

// 0x4c9020
template
void CopyText<257>(char (&buffer)[257], const char *text);

// 0x4c9320
// The load: what the save (slot 15) writes. Older saved games: to 11.02 the
// number of items is the list's count (not written); to 10.87 an item has
// no "forward", to 12.5 it is a word read as a flag (not 0).
// TODO(decomp): the four names are cut at their lengths without a bound
// (the executable's), an item's at most 256 characters (the /sdl check of
// the buffer); the "made" flag set on the new item is always 0.
BuildAIModule::BuildAIModule(int player, Result *result, Stream *stream)
    : AIModule("Build AI", 1001, player, 0), m_buildItemCount(0), m_lastUniqueBuildId(0)
{
    m_buildList.m_next = &m_buildList;
    m_buildList.m_previous = &m_buildList;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad308);
    if (result->failure)
        return;
    *result = stream->Read(&m_buildItemCount, 4);
    if (result->failure)
        return;
    unsigned int length;
    *result = stream->Read(&length, 4);
    if (result->failure)
        return;
    *result = stream->Read(m_buildListName, length);
    if (result->failure)
        return;
    m_buildListName[length] = 0;
    *result = stream->Read(&length, 4);
    if (result->failure)
        return;
    *result = stream->Read(m_lastBuiltName, length);
    if (result->failure)
        return;
    m_lastBuiltName[length] = 0;
    *result = stream->Read(&length, 4);
    if (result->failure)
        return;
    *result = stream->Read(m_currentBuildName, length);
    if (result->failure)
        return;
    m_currentBuildName[length] = 0;
    *result = stream->Read(&length, 4);
    if (result->failure)
        return;
    *result = stream->Read(m_nextBuildName, length);
    if (result->failure)
        return;
    m_nextBuildName[length] = 0;
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad304);
    if (result->failure)
        return;
    *result = stream->Read(&m_lastUniqueBuildId, 4);
    if (result->failure)
        return;
    int count;
    if (g_readVersion > 11.02) {
        *result = stream->Read(&count, 4);
        if (result->failure)
            return;
    } else {
        count = m_buildItemCount;
    }
    for (int i = 0; i < count; i++) {
        *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad304);
        if (result->failure)
            return;
        char name[0x101];
        *result = stream->Read(&length, 4);
        if (result->failure)
            return;
        *result = stream->Read(name, length);
        if (result->failure)
            return;
        name[length] = 0;
        int type, objectId, buildId, unk0x68, kind, pending, built, unk0x88, unk0x8c, unk0x90, unk0x94, unk0x98,
            unk0x9c, builtCount, unk0xa8;
        float x, y, z, width, height, unk0x64;
        char unk0xac;
        *result = stream->Read(&type, 4);
        if (result->failure)
            return;
        *result = stream->Read(&objectId, 4);
        if (result->failure)
            return;
        *result = stream->Read(&buildId, 4);
        if (result->failure)
            return;
        *result = stream->Read(&x, 4);
        if (result->failure)
            return;
        *result = stream->Read(&y, 4);
        if (result->failure)
            return;
        *result = stream->Read(&z, 4);
        if (result->failure)
            return;
        *result = stream->Read(&width, 4);
        if (result->failure)
            return;
        *result = stream->Read(&height, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0x64, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0x68, 4);
        if (result->failure)
            return;
        *result = stream->Read(&kind, 4);
        if (result->failure)
            return;
        *result = stream->Read(&pending, 4);
        if (result->failure)
            return;
        *result = stream->Read(&built, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0x88, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0x8c, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0x90, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0x94, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0x98, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0x9c, 4);
        if (result->failure)
            return;
        *result = stream->Read(&builtCount, 4);
        if (result->failure)
            return;
        int unk0xa4 = -1;
        *result = stream->Read(&unk0xa4, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0xa8, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk0xac, 1);
        if (result->failure)
            return;
        int forward;
        if (g_readVersion >= 12.5f) {
            *result = stream->Read(&forward, 4);
            if (result->failure)
                return;
        } else if (g_readVersion > 10.87f) {
            int value;
            *result = stream->Read(&value, 4);
            if (result->failure)
                return;
            forward = value != 0;
        } else {
            forward = 0;
        }
        if (built == 0) {
            BuildItem *item = new BuildItem(kind, type, buildId, 1, 0, unk0x8c, name, width, height, unk0x64, unk0x90,
                                            unk0x94, unk0x98, unk0x9c);
            item->setBuilt(built);
            item->setPending(pending);
            item->setBuildAttempts(unk0x88);
            item->setSkipped(unk0x68);
            item->setObjectId(objectId);
            item->setX(x);
            item->setY(y);
            item->setZ(z);
            item->setBuiltCount(builtCount);
            item->setBuildCap(unk0xa4);
            item->setSkipCycles(unk0xa8);
            item->setPermanentSkip(unk0xac);
            item->m_isForward = forward;
            item->m_next = &m_buildList;
            item->m_previous = m_buildList.m_previous;
            m_buildList.m_previous->m_next = item;
            m_buildList.m_previous = item;
        }
    }
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad30c);
}

// 0x4ca270
BuildAIModule::BuildAIModule(int unused, int player)
    : AIModule("Build AI", 1001, player, unused), m_buildItemCount(0), m_lastUniqueBuildId(0)
{
    m_buildList.m_next = &m_buildList;
    m_buildList.m_previous = &m_buildList;
    CopyText(m_buildListName, "");
    CopyText(m_lastBuiltName, "None");
    CopyText(m_currentBuildName, "None");
    CopyText(m_nextBuildName, "None");
}

// 0x4ca3a0, 0x4ca420 (deleting)
BuildAIModule::~BuildAIModule()
{
    clearBuildList();
}

// 0x4ca450
// Exact (one log call per format, lever u,
// where a ternary would pick the format with a cmov).
void BuildAIModule::logBuildList()
{
    log("Build list '%s':", m_buildListName);
    for (BuildItem *item = m_buildList.m_next; item != &m_buildList && item != NULL; item = item->m_next) {
        int built = item->isBuilt();
        int skipCycles = item->getSkipCycles();
        unsigned char permanentSkip = item->getPermanentSkip();
        int buildFrom = item->getBuildFrom();
        int cap = item->getBuildCap();
        int builtCount = item->getBuiltCount();
        int skip = item->isSkipped();
        int attempts = item->getBuildAttempts();
        int inProgress = item->isPending();
        int uniqueId = item->getUniqueBuildId();
        int category = item->getKind();
        int objectId = item->getObjectId();
        char *name = item->getName();
        int type = item->getTypeId();
        if (built == 1)
            log("BLT Type=%-4d %-20s gID=%-4d Cat=%d uID=%-3d inProg=%d bldAtt=%-2d skip=%d #blds=%d "
                "cap=%d bldFrom=%d permSkip=%d skipCy=%d.",
                type, name, objectId, category, uniqueId, inProgress, attempts, skip, builtCount, cap, buildFrom,
                permanentSkip, skipCycles);
        else
            log("    Type=%-4d %-20s gID=%-4d Cat=%d uID=%-3d inProg=%d bldAtt=%-2d skip=%d #blds=%d "
                "cap=%d bldFrom=%d permSkip=%d skipCy=%d.",
                type, name, objectId, category, uniqueId, inProgress, attempts, skip, builtCount, cap, buildFrom,
                permanentSkip, skipCycles);
    }
}

// 0x4ca580 (same 0.994: the executable tests the master the other way round)
int BuildAIModule::addItem(WorldPlayer *player, int type, int kind, int unk1, int unk2, int forward)
{
    char name[0x40];
    float width;
    float height;
    if (kind == 6) {
        CopyText(name, "SetGatherPercentage", 0x3f);
        height = 3.0f;
        width = 3.0f;
    } else if (player->m_masterObjects[type] != NULL) {
        CopyText(name, player->m_masterObjects[type]->m_name.cString(), 0x3f);
        width = player->m_masterObjects[type]->m_radiusX * 2.0f;
        height = player->m_masterObjects[type]->m_radiusY * 2.0f;
    } else {
        CopyText(name, "AddedBuildListItem", 0x3f);
        height = 3.0f;
        width = 3.0f;
    }
    BuildItem *item = new BuildItem(kind, type, m_buildItemCount, 1, 0, unk1, name, width, height,
        1.0f, -1, -1, -1, 0);
    if (item == NULL)
        return 0;
    item->setBuilt(0);
    item->setPending(0);
    item->setBuildAttempts(0);
    item->setSkipped(0);
    item->setObjectId(-1);
    item->setX(-1.0f);
    item->setY(-1.0f);
    item->setZ(-1.0f);
    item->setBuiltCount(0);
    item->setBuildCap(unk2);
    item->setSkipCycles(0);
    item->setPermanentSkip(0);
    item->m_isForward = forward;
    BuildItem *last = m_buildList.m_previous;
    item->m_previous = last;
    BuildItem *head = last->m_next;
    item->m_next = head;
    head->m_previous = item;
    last->m_next = item;
    m_buildItemCount++;
    return 1;
}

// 0x4ca790
void BuildAIModule::moveItemToEnd(BuildItem *item)
{
    if (item != NULL) {
        item->m_previous->m_next = item->m_next;
        item->m_next->m_previous = item->m_previous;
        BuildItem *last = m_buildList.m_previous;
        item->m_previous = last;
        BuildItem *head = last->m_next;
        item->m_next = head;
        head->m_previous = item;
        last->m_next = item;
    }
}

// 0x4ca7d0
// Slot 17: how many items of a type and kind are made or being made.
int BuildAIModule::countItemsBuiltOrPending(int type, int kind)
{
    int count = 0;
    for (BuildItem *item = m_buildList.m_next; item != &m_buildList && item != NULL; item = item->m_next) {
        if (item->getTypeId() == type && item->getKind() == kind && (item->isBuilt() == 1 || item->isPending() == 1))
            count++;
    }
    return count;
}

// 0x4ca830
void BuildAIModule::removeItem(BuildItem *item)
{
    if (item != NULL) {
        item->m_previous->m_next = item->m_next;
        item->m_next->m_previous = item->m_previous;
        delete item;
    }
}

// 0x4ca860
void BuildAIModule::clearBuildList()
{
    BuildItem *item = m_buildList.m_next;
    while (item != &m_buildList && item != NULL) {
        BuildItem *next = item->m_next;
        delete item;
        item = next;
    }
    m_buildList.m_next = &m_buildList;
    m_buildList.m_previous = &m_buildList;
}

// 0x4ca8a0
// Slot 15, the save: a marker, the count of items, the
// list's four names (each its length and its characters, copied first), a
// marker, +0x5b0, the number of items in the ring, then each item: a
// marker, its name, its type, object, building, place, size and +0x64,
// +0x68, its kind, being made, made, +0x88, +0x8c, +0x90 to +0x9c, how
// many were made, +0xa4, +0xa8, +0xac (a byte) and +0xb0; a marker.
// Same 0.76, understood: the calls, their arguments and the writes match in
// order; the rest is the frame's slots (every result's temporary has its
// own in the executable) and the success's constructor (0x4327c0) inlined
// here. The copies call CopyText<257> (0x4c9020) as the executable does.
// No gain: the length a one-element array (lever ag), the checks
// in `do { } while (0)` (0.736), the last check at function scope (0.747),
// the items' loop a `while`; the executable lays each failure path out of
// line where this build keeps it in line (layout only). The check
// written `if (!checked.failure) checked.inspected = true; else return
// checked;` lays the failures out of line as the executable does (order
// 0.668) but moves every result's slot: same 0.753, not kept (in
// taitacmd and taiinfmd it lowers three functions). The
// results' temporaries already take the executable's two slots in turn
// (-0x14c, -0x134); what differs is where `this` is kept (-0x3bc there,
// -0x11c here), the length's slot, the first check's clean-up expanded and
// the executable's jumps into an earlier identical failure path. The length
// declared first: no change.
// 0.981, order 0.937. The
// executable writes the names' lengths and the items' words through one
// variable (one slot, -0x118, right under the text), as this source does: a
// second (`value` in the loop) would move every slot.
// Left: (1) the first check's failure laid out in line here (written
// `if (!checked.failure) ... else return checked;` it goes out of line,
// order 0.959, but same falls to 0.971: not kept); (2) `this` kept at
// -0x11c (-0x3bc there) and the count's and +0xb0's slots swapped (the
// latter declared before the count: no change); (3) the success's
// constructor (0x4327c0) called there, expanded here (a second site in the
// file: no change). Layout only.
Result BuildAIModule::save(Stream *stream)
{
    char text[0x101];
    RESULT_CHECK(writeMarker(stream, "AiMarker2", DAT_00aad308));
    RESULT_CHECK(stream->Write(&m_buildItemCount, 4));
    CopyText(text, m_buildListName);
    int value = strlen(text);
    RESULT_CHECK(stream->Write(&value, 4));
    RESULT_CHECK(stream->Write(text, strlen(text)));
    CopyText(text, m_lastBuiltName);
    value = strlen(text);
    RESULT_CHECK(stream->Write(&value, 4));
    RESULT_CHECK(stream->Write(text, strlen(text)));
    CopyText(text, m_currentBuildName);
    value = strlen(text);
    RESULT_CHECK(stream->Write(&value, 4));
    RESULT_CHECK(stream->Write(text, strlen(text)));
    CopyText(text, m_nextBuildName);
    value = strlen(text);
    RESULT_CHECK(stream->Write(&value, 4));
    RESULT_CHECK(stream->Write(text, strlen(text)));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad304));
    RESULT_CHECK(stream->Write(&m_lastUniqueBuildId, 4));
    int count = 0;
    for (BuildItem *item = m_buildList.m_next; item != &m_buildList; item = item->m_next)
        count++;
    RESULT_CHECK(stream->Write(&count, 4));
    for (BuildItem *item = m_buildList.m_next; item != &m_buildList && item != NULL; item = item->m_next) {
        RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad304));
        CopyText(text, item->getName());
        value = strlen(text);
        RESULT_CHECK(stream->Write(&value, 4));
        RESULT_CHECK(stream->Write(text, strlen(text)));
        value = item->getTypeId();
        RESULT_CHECK(stream->Write(&value, 4));
        value = item->getObjectId();
        RESULT_CHECK(stream->Write(&value, 4));
        value = item->getUniqueBuildId();
        RESULT_CHECK(stream->Write(&value, 4));
        float place = item->getX();
        RESULT_CHECK(stream->Write(&place, 4));
        place = item->getY();
        RESULT_CHECK(stream->Write(&place, 4));
        place = item->getZ();
        RESULT_CHECK(stream->Write(&place, 4));
        place = item->getWidth();
        RESULT_CHECK(stream->Write(&place, 4));
        place = item->getHeight();
        RESULT_CHECK(stream->Write(&place, 4));
        place = item->getUnk0x64();
        RESULT_CHECK(stream->Write(&place, 4));
        int other = item->isSkipped();
        RESULT_CHECK(stream->Write(&other, 4));
        value = item->getKind();
        RESULT_CHECK(stream->Write(&value, 4));
        other = item->isPending();
        RESULT_CHECK(stream->Write(&other, 4));
        other = item->isBuilt();
        RESULT_CHECK(stream->Write(&other, 4));
        value = item->getBuildAttempts();
        RESULT_CHECK(stream->Write(&value, 4));
        value = item->getBuildFrom();
        RESULT_CHECK(stream->Write(&value, 4));
        value = item->getUnk0x90();
        RESULT_CHECK(stream->Write(&value, 4));
        value = item->getUnk0x90Entry(1);
        RESULT_CHECK(stream->Write(&value, 4));
        value = item->getUnk0x90Entry(2);
        RESULT_CHECK(stream->Write(&value, 4));
        other = item->getUnk0x9c();
        RESULT_CHECK(stream->Write(&other, 4));
        value = item->getBuiltCount();
        RESULT_CHECK(stream->Write(&value, 4));
        value = item->getBuildCap();
        RESULT_CHECK(stream->Write(&value, 4));
        value = item->getSkipCycles();
        RESULT_CHECK(stream->Write(&value, 4));
        char flag = item->getPermanentSkip();
        RESULT_CHECK(stream->Write(&flag, 1));
        int forward = item->m_isForward;
        RESULT_CHECK(stream->Write(&forward, 4));
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker3", DAT_00aad30c));
    return Result("", 0);
}

// 0x4cbf50
BuildItem *BuildAIModule::getItemOfBuilding(int uniqueBuildId)
{
    for (BuildItem *item = m_buildList.m_next; item != &m_buildList && item != NULL; item = item->m_next) {
        if (item->getUniqueBuildId() == uniqueBuildId)
            return item;
    }
    return NULL;
}

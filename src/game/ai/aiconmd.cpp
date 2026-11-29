// aiconmd.cpp: the construction AI and its lists' item (aiconmd.h). Partly
// reconstructed: the empty item and its destructor, the module's
// constructor of a new game and its destructor, the first list's clearing,
// the search of a place, the copy and the accessors, and the town's place
// (the build AI's buildingFinished); the second list's clearing, the
// items' places compared, and the slots 18 to 22 (the places freed and
// given out), the save (slot 15), the load constructor,
// the construction plan's load (slot 16; nothing in the
// executable calls it but the table).
//
// Original path: not known; game/ai/aiconmd.cpp is provisional.
//
// Not written here (the compiler's and the library's):
//   0x4cc210               ConstructionItem's deleting destructor
//   0x4cd4a0               the module's deleting destructor
//   0x4cf4d0               sscanf, the C runtime's inline, kept out of line

#include "game/ai/aiconmd.h"

#include "ucs2utf8.h"

#include <string.h>

#include "Decomp/Placeholders.h"

#include "engine/filesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// 0x4c8ea0 (the linker kept the build list item's getter, the same code)
int ConstructionItem::isReserved()
{
    return m_isReserved;
}

// 0x4cbfa0
ConstructionItem::ConstructionItem(float x, float y, float z, float width, float height, float unk0x64, int type,
                                   char *name)
    : BaseItem(type, -1, -1, name, x, y, z, width, height, unk0x64)
{
    m_next = NULL;
    m_previous = NULL;
    m_isReserved = 0;
    m_isPlaced = 0;
    m_useCount = 0;
}

// 0x4cc070
ConstructionItem::ConstructionItem(const ConstructionItem &other) : BaseItem(other)
{
    m_next = NULL;
    m_previous = NULL;
    m_isReserved = other.m_isReserved;
    m_isPlaced = other.m_isPlaced;
    m_useCount = other.m_useCount;
}

// 0x4cc0f0
ConstructionItem::ConstructionItem()
{
    m_next = NULL;
    m_previous = NULL;
    m_isReserved = 0;
    m_isPlaced = 0;
    m_useCount = 0;
}

// 0x4cc170, 0x4cc210 (deleting)
ConstructionItem::~ConstructionItem()
{
    m_next = NULL;
    m_previous = NULL;
}

// 0x4cc1d0
int isSamePlace(BaseItem *first, BaseItem *second)
{
    if (first->m_x == second->m_x && first->m_y == second->m_y)
        return 1;
    return 0;
}

// 0x4cc240
int ConstructionItem::getUseCount()
{
    return m_useCount;
}

// 0x4cc250 (the linker kept RGE_Static_Object::getUnitAI, the same code)
int ConstructionItem::isPlaced()
{
    return m_isPlaced;
}

// 0x4cc260
void ConstructionItem::decrementUseCount()
{
    m_useCount--;
    if (m_useCount < 0)
        m_useCount = 0;
}

// 0x4cc270
void ConstructionItem::incrementUseCount()
{
    m_useCount++;
}

// 0x4cc280
void ConstructionItem::setUseCount(int count)
{
    m_useCount = count;
}

// 0x4cc290
void ConstructionItem::setPlaced(int placed)
{
    m_isPlaced = placed;
}

// 0x4cc2a0
void ConstructionItem::setReserved(int value)
{
    m_isReserved = value;
}

// 0x4cc2b0
// The load: what the save (slot 15) writes. The rings are closed once the
// first marker is read; an item's name is cut at its length (at most 256
// characters: a longer one fails the /sdl check of the buffer). 0.926: the
// reads, tests, calls and stores are the executable's in its order; the
// gap is the frame's slots (layout only). Lever es
// checked: Result's assignment is called out of line (0x45bac0) at the
// executable's 39 reads and expanded at the others, as there.
ConstructionAIModule::ConstructionAIModule(int player, Result *result, Stream *stream)
    : AIModule("ConAI", 1002, player, 0), m_listCount(0), m_list2Count(0)
{
    m_townX = -1.0f;
    m_townY = -1.0f;
    m_townZ = -1.0f;
    m_mapWidth = -1;
    m_mapHeight = -1;
    unk_0x218 = 0;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad314);
    if (result->failure)
        return;
    m_list.m_next = &m_list;
    m_list.m_previous = &m_list;
    m_list2.m_next = &m_list2;
    m_list2.m_previous = &m_list2;
    *result = stream->Read(&m_listCount, 4);
    if (result->failure)
        return;
    unsigned int length;
    *result = stream->Read(&length, 4);
    if (result->failure)
        return;
    m_planName.SetLength(length, ' ');
    *result = stream->Read(m_planName.m_Data, length);
    if (result->failure)
        return;
    *result = stream->Read(&m_townX, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_townY, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_townZ, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_mapWidth, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_mapHeight, 4);
    if (result->failure)
        return;
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad310);
    if (result->failure)
        return;
    char name[0x101];
    int type, objectId, buildId, unk0x68, unk0x74, placed, useCount;
    float x, y, z, width, height, unk0x64;
    for (int i = 0; i < m_listCount; i++) {
        *result = stream->Read(&length, 4);
        if (result->failure)
            return;
        *result = stream->Read(name, length);
        if (result->failure)
            return;
        name[length] = 0;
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
        *result = stream->Read(&unk0x74, 4);
        if (result->failure)
            return;
        *result = stream->Read(&placed, 4);
        if (result->failure)
            return;
        *result = stream->Read(&useCount, 4);
        if (result->failure)
            return;
        ConstructionItem *item = new ConstructionItem(x, y, z, width, height, unk0x64, type, name);
        item->setReserved(unk0x74);
        item->setPlaced(placed);
        item->setUseCount(useCount);
        item->setObjectId(objectId);
        item->setUniqueBuildId(buildId);
        item->setSkipped(unk0x68);
        item->m_next = &m_list;
        item->m_previous = m_list.m_previous;
        m_list.m_previous->m_next = item;
        m_list.m_previous = item;
    }
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad310);
    if (result->failure)
        return;
    *result = stream->Read(&m_list2Count, 4);
    if (result->failure)
        return;
    for (int i = 0; i < m_list2Count; i++) {
        *result = stream->Read(&length, 4);
        if (result->failure)
            return;
        *result = stream->Read(name, length);
        if (result->failure)
            return;
        name[length] = 0;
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
        *result = stream->Read(&unk0x74, 4);
        if (result->failure)
            return;
        *result = stream->Read(&placed, 4);
        if (result->failure)
            return;
        *result = stream->Read(&useCount, 4);
        if (result->failure)
            return;
        ConstructionItem *item = new ConstructionItem(x, y, z, width, height, unk0x64, type, name);
        item->setReserved(unk0x74);
        item->setPlaced(placed);
        item->setUseCount(useCount);
        item->setObjectId(objectId);
        item->setUniqueBuildId(buildId);
        item->setSkipped(unk0x68);
        item->m_next = &m_list2;
        item->m_previous = m_list2.m_previous;
        m_list2.m_previous->m_next = item;
        m_list2.m_previous = item;
    }
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad318);
}

// 0x4cd2e0
ConstructionAIModule::ConstructionAIModule(int unused, int player)
    : AIModule("ConAI", 1002, player, unused), m_listCount(0), m_list2Count(0)
{
    m_townX = -1.0f;
    m_townY = -1.0f;
    m_townZ = -1.0f;
    m_mapWidth = -1;
    m_mapHeight = -1;
    unk_0x218 = 0;
    m_list.m_next = &m_list;
    m_list.m_previous = &m_list;
    m_list2.m_next = &m_list2;
    m_list2.m_previous = &m_list2;
    m_planName = "";
}

// 0x4cd400, 0x4cd4a0 (deleting)
ConstructionAIModule::~ConstructionAIModule()
{
    if (m_listCount > 0)
        clearList();
    clearList2();
}

// 0x4cd4d0
const char *ConstructionAIModule::getPlanName()
{
    return m_planName.cString();
}

// 0x4cd4e0
void ConstructionAIModule::decreaseUseCountAt(float x, float y, int count)
{
    ConstructionItem *item = findItem(x, y);
    if (item != NULL) {
        for (int i = 0; i < count; i++)
            item->decrementUseCount();
    }
}

// 0x4cd530
int ConstructionAIModule::isTownPlaceSet()
{
    if (m_townX <= 0.0 || m_townY <= 0.0 || m_townX >= (float)m_mapWidth || m_townY >= (float)m_mapHeight)
        return 0;
    return 1;
}

// 0x4cd580
void ConstructionAIModule::increaseUseCountAt(float x, float y, int count)
{
    ConstructionItem *item = findItem(x, y);
    if (item != NULL) {
        for (int i = 0; i < count; i++)
            item->incrementUseCount();
    }
}

// A text equal to a non-empty other without regard to case, in the
// locale's order (_strnicoll): the executable's tests of the length, 0
// then the other's, before the comparison.
static __forceinline bool sameNameNoCase(const String &text, const char *other)
{
    unsigned int length = (unsigned int)strlen(other);
    if (text.Length() == 0 || text.Length() != length)
        return false;
    return _strnicoll(text.cString(), other, length) == 0;
}

// Whether the file is read to its end (TFile::IsEOF, expanded here).
static __forceinline bool atEnd(TFile *file)
{
    return file->m_position >= file->m_size;
}

// 0x4cd5d0
// 0.967 (the file a one-element array, levers
// ag and cs, as the executable keeps it right under the cookie): the calls,
// tests and stores are the executable's in its order; the rest is the
// frame's slots (layout only).
// TODO(decomp): the name is scanned with an unbounded %s into 64 bytes.
// Lever dx: the file cleared twice as the executable does,
// 0.979.
Result ConstructionAIModule::loadPlan(const char *name, int mapWidth, int mapHeight, float x, float y, float z)
{
    setTownPlace(mapWidth, mapHeight, x, y, z);
    if (m_listCount > 0)
        clearList();
    clearList2();
    m_planName = name;
    if (m_planName.Length() == 0 || sameNameNoCase(m_planName, "NONE")) {
        if (m_planName.Length() == 0)
            m_planName = "NULL";
        log("There is no construction plan to load.");
        return Result();
    }
    log("Loading construction plan in file '%s'.", name);
    ref_ptr<TFile> file[1] = {NULL};
    file[0] = NULL;
    {
        Result opened = g_fileSystem->OpenFile(file, m_planName.cString(), 0x1204);
        if (opened.failure)
            return opened;
        opened.inspected = true;
    }
    String line;
    while (!atEnd(file[0].pointer)) {
        if (!file[0].pointer->Read(&line))
            continue;
        if (line.Length() == 0)
            continue;
        if (line.Length() >= 2 && line[0] == '/' && line[1] == '/')
            continue;
        float placeX, placeY, placeZ, width, height, unk0x64;
        int type;
        char itemName[64];
        sscanf(line.cString(), "%f %f %f %f %f %f %d %s ", &placeX, &placeY, &placeZ, &width, &height, &unk0x64, &type,
               itemName);
        placeX = m_townX + placeX;
        placeY = m_townY + placeY;
        placeZ = m_townZ + placeZ;
        if (findItem(placeX, placeY) == NULL) {
            ConstructionItem *item = new ConstructionItem(placeX, placeY, placeZ, width, height, unk0x64, type, itemName);
            ConstructionItem *last = m_list.m_previous;
            item->m_next = &m_list;
            item->m_previous = last;
            last->m_next = item;
            m_listCount++;
            m_list.m_previous = item;
        }
    }
    file[0].pointer->close();
    bool temporary = sameNameNoCase(GetExtension(m_planName), ".tmp");
    if (temporary)
        g_fileSystem->DeleteFile(m_planName.cString(), StoragePoint::NONE);
    return Result("", 0);
}

// 0x4cdb10
ConstructionItem *ConstructionAIModule::findItem(float x, float y)
{
    ConstructionItem *item;
    for (item = m_list.m_next; item != &m_list && item != NULL; item = item->m_next) {
        if (item->getX() == x && item->getY() == y)
            return item;
    }
    for (item = m_list2.m_next; item != &m_list2 && item != NULL; item = item->m_next) {
        if (item->getX() == x && item->getY() == y)
            return item;
    }
    return NULL;
}

// 0x4cdbe0
ConstructionItem *ConstructionAIModule::findItemInList2(float x, float y)
{
    for (ConstructionItem *item = m_list2.m_next; item != &m_list2 && item != NULL; item = item->m_next) {
        if (item->getX() == x && item->getY() == y)
            return item;
    }
    return NULL;
}

// 0x4cdc50
void ConstructionAIModule::clearList()
{
    ConstructionItem *item = m_list.m_next;
    while (item != &m_list && item != NULL) {
        ConstructionItem *next = item->m_next;
        delete item;
        item = next;
    }
    m_list.m_next = &m_list;
    m_list.m_previous = &m_list;
    m_listCount = 0;
}

// 0x4cdca0
void ConstructionAIModule::clearList2()
{
    if (m_list2Count == 0)
        return;
    ConstructionItem *item = m_list2.m_next;
    while (item != &m_list2 && item != NULL) {
        ConstructionItem *next = item->m_next;
        delete item;
        item = next;
    }
    m_list2.m_next = &m_list2;
    m_list2.m_previous = &m_list2;
    m_list2Count = 0;
}

// 0x4cdcf0
// 1.000 (order 0.989; the two later markers written
// so do not move it): the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// Slot 15, the save: a marker, the first list's count, the text at +0x1f8
// (its length and characters), the town's place and the map's size, a
// marker, the first list's items, a marker, the second list's count and
// items, a marker. An item: its name (copied first; its length, its
// characters), type, object, building, place, size, +0x64, +0x68, +0x74,
// whether placed and how often given out.
Result ConstructionAIModule::save(Stream *stream)
{
    char text[0x101];
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad314));
    RESULT_CHECK(stream->Write(&m_listCount, 4));
    int value = m_planName.m_Length;
    RESULT_CHECK(stream->Write(&value, 4));
    RESULT_CHECK(stream->Write(m_planName.m_Data, value));
    RESULT_CHECK(stream->Write(&m_townX, 4));
    RESULT_CHECK(stream->Write(&m_townY, 4));
    RESULT_CHECK(stream->Write(&m_townZ, 4));
    RESULT_CHECK(stream->Write(&m_mapWidth, 4));
    RESULT_CHECK(stream->Write(&m_mapHeight, 4));
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker1", DAT_00aad310));
    for (ConstructionItem *item = m_list.m_next; item != &m_list && item != NULL; item = item->m_next) {
        CopyText(text, item->getName());
        value = strlen(text);
        RESULT_CHECK(stream->Write(&value, 4));
        RESULT_CHECK(stream->Write(text, value));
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
        other = item->isReserved();
        RESULT_CHECK(stream->Write(&other, 4));
        other = item->isPlaced();
        RESULT_CHECK(stream->Write(&other, 4));
        value = item->getUseCount();
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad310));
    RESULT_CHECK(stream->Write(&m_list2Count, 4));
    for (ConstructionItem *item = m_list2.m_next; item != &m_list2 && item != NULL; item = item->m_next) {
        CopyText(text, item->getName());
        value = strlen(text);
        RESULT_CHECK(stream->Write(&value, 4));
        RESULT_CHECK(stream->Write(text, value));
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
        other = item->isReserved();
        RESULT_CHECK(stream->Write(&other, 4));
        other = item->isPlaced();
        RESULT_CHECK(stream->Write(&other, 4));
        value = item->getUseCount();
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker3", DAT_00aad318));
    return Result("", 0);
}

// 0x4cf1a0
void ConstructionAIModule::setItemPlaced(BaseItem *item, int placed)
{
    for (ConstructionItem *place = m_list.m_next; place != &m_list && place != NULL; place = place->m_next) {
        if (isSamePlace(place, item) != 0) {
            place->setPlaced(placed);
            return;
        }
    }
}

// 0x4cf200
void ConstructionAIModule::setTownPlace(int mapWidth, int mapHeight, float x, float y, float z)
{
    m_townX = x;
    m_townY = y;
    m_mapWidth = mapWidth;
    m_mapHeight = mapHeight;
    m_townZ = z;
    if (isTownPlaceSet() == 0) {
        clearList();
        return;
    }
    ConstructionItem *item = m_list.m_next;
    while (item != &m_list) {
        if (item == NULL)
            return;
        item->setX(item->getX() + x);
        item->setY(item->getY() + y);
        item->setZ(item->getZ() + z);
        float left = item->getX() - item->getWidth() / 2.0f;
        float top;
        float halfWidth;
        float halfHeight;
        if (left < 0.0f || (top = item->getY() - item->getHeight() / 2.0f) < 0.0f
            || (halfWidth = item->getWidth() / 2.0f, item->getX() + halfWidth > (float)(m_mapWidth - 1))
            || (halfHeight = item->getHeight() / 2.0f, item->getY() + halfHeight > (float)(m_mapHeight - 1))) {
            m_listCount--;
            ConstructionItem *next = item->m_next;
            item->m_previous->m_next = next;
            item->m_next->m_previous = item->m_previous;
            delete item;
            item = next;
        }
        else
            item = item->m_next;
    }
}

// 0x4cf3b0
int ConstructionAIModule::freePlaceAt(float x, float y, int used)
{
    for (ConstructionItem *item = m_list.m_next; item != &m_list && item != NULL; item = item->m_next) {
        if (item->getX() == x && item->getY() == y) {
            item->setReserved(0);
            item->setPlaced(0);
            int id = item->getUniqueBuildId();
            item->setUniqueBuildId(-1);
            if (used == 1)
                item->decrementUseCount();
            return id;
        }
    }
    return -1;
}

// 0x4cf450
int ConstructionAIModule::freeItemPlace(BaseItem *item, int used)
{
    for (ConstructionItem *place = m_list.m_next; place != &m_list && place != NULL; place = place->m_next) {
        if (isSamePlace(place, item) != 0) {
            place->setReserved(0);
            place->setPlaced(0);
            int id = place->getUniqueBuildId();
            place->setUniqueBuildId(-1);
            if (used == 1)
                place->decrementUseCount();
            return id;
        }
    }
    return -1;
}

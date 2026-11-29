// taiconmd.cpp: the game's construction AI (taiconmd.h). Partly
// reconstructed: the constructor of a new game, the destructor and the main
// AI's setter, placeBuilding, hasFreePlace, findPlace with its helpers and
// countLineTiles, the load constructor. Not reconstructed yet: the rest.
//
// Original path: not known; game/ai/taiconmd.cpp is provisional.
//
// Not written here (the compiler's and the library's):
//   0x4ebe10               the deleting destructor

#include "game/ai/taiconmd.h"

#include "game/ai/aibldmd.h"
#include "game/ai/taimdmd.h"
#include "Decomp/Placeholders.h"
#include "m_s_obj.h"
#include "stat_obj.h"

// 0x4ebce0
TribeConstructionAIModule::TribeConstructionAIModule(int player, Result *result, Stream *stream)
    : ConstructionAIModule(player, result, stream)
{
    m_mainAI = NULL;
}

// 0x4ebd50
TribeConstructionAIModule::TribeConstructionAIModule(int unused, int player) : ConstructionAIModule(unused, player)
{
    m_mainAI = NULL;
}

// 0x4ebdc0, 0x4ebe10 (deleting)
TribeConstructionAIModule::~TribeConstructionAIModule()
{
}

// 0x4ebe40
// TODO(decomp): the empty ring of items made and dropped unused is the
// executable's.
int TribeConstructionAIModule::hasFreePlace(BuildItem *item)
{
    if (m_townX <= 0.0 || m_townY <= 0.0 || m_townX >= (float)m_mapWidth || m_townY >= (float)m_mapHeight
        || item->getTypeId() == 45 || DAT_00aeefc8 == 1 || m_listCount == 0)
        return 1;
    ConstructionItem list;
    list.m_next = &list;
    list.m_previous = &list;
    for (ConstructionItem *place = m_list.m_next; place != &m_list && place != NULL; place = place->m_next) {
        if (item->getTypeId() == place->getTypeId()
            || (place->getWidth() == item->getWidth() && place->getHeight() == item->getHeight()
                && place->getTypeId() == -1)) {
            if (place->isPlaced() == 0 && place->isReserved() == 0)
                return 1;
        }
    }
    return 0;
}

// 0x4ec030
ConstructionItem *TribeConstructionAIModule::lessUsed(ConstructionItem *first, ConstructionItem *second)
{
    return first->getUseCount() > second->getUseCount() ? second : first;
}

// 0x4ec060
ConstructionItem *TribeConstructionAIModule::addDockPlace(BuildItem *item)
{
    ConstructionItem *place = m_mainAI->m_informationAI.findDockPlace(item, m_townX, m_townY);
    if (place != NULL) {
        ConstructionItem *last = m_list2.m_previous;
        place->m_next = &m_list2;
        place->m_previous = last;
        last->m_next = place;
        m_list2Count++;
        m_list2.m_previous = place;
        unk_0x218 = 0;
        return place;
    }
    unk_0x218 = 5;
    return NULL;
}

// 0x4ec0e0
// TODO(decomp): type 72 is sent to the information AI before the list is
// looked at, so its own choice among the list's places (each later place
// taken when the one held was given out over five more times than it) is
// never reached; kept as the executable has it.
BaseItem *TribeConstructionAIModule::findPlace(BuildItem *item, int villager, int *plan, unsigned int start,
                                               int unused)
{
    if (item == NULL)
        return NULL;
    if (m_townX <= 0.0 || m_townY <= 0.0 || m_townX >= (float)m_mapWidth || m_townY >= (float)m_mapHeight)
        return m_mainAI->m_informationAI.findBuildingPlace(item, villager, -1, 0, NULL, -1, -1, -1, -1, plan, start);
    if (item->getTypeId() == 45) {
        ConstructionItem *dock = addDockPlace(item);
        if (dock == NULL)
            return NULL;
        return new ConstructionItem(*dock);
    }
    if (item->getTypeId() == 562 || item->getTypeId() == 584 || item->getTypeId() == 68 || item->getTypeId() == 79
        || item->getTypeId() == 234 || item->getTypeId() == 235 || item->getTypeId() == 236
        || item->getTypeId() == 72 || item->getTypeId() == 117 || item->getTypeId() == 155 || DAT_00aeefc8 == 1
        || m_listCount == 0)
        return m_mainAI->m_informationAI.findBuildingPlace(item, villager, -1, 0, NULL, -1, -1, -1, -1, plan, start);

    RGE_Static_Object *walker = m_mainAI->findObject(-1, -1, 4, -1, -1, -1, -1, -1, -1, -1);
    if (walker == NULL)
        return NULL;
    RGE_Static_Object *builder = m_mainAI->getObject(villager);
    char zone = 0;
    if (builder != NULL)
        zone = (char)builder->getOwnZone();

    BaseItem *result;
    ConstructionItem list;
    list.m_next = &list;
    list.m_previous = &list;
    int count = 0;
    int leastUsed = -1;
    for (ConstructionItem *place = m_list.m_next; place != &m_list && place != NULL; place = place->m_next) {
        if (item->getTypeId() != place->getTypeId() && place->getTypeId() != -1)
            continue;
        if (place->getWidth() != item->getWidth() || place->getHeight() != item->getHeight()
            || place->isPlaced() == 1 || place->isReserved() == 1)
            continue;
        int left = (int)(place->getX() - place->getWidth());
        float top = place->getY() - place->getHeight();
        int right = (int)place->getWidth() + left;
        int bottom = (int)place->getHeight() + (int)top;
        if (left < 0 || (int)top < 0 || right >= m_mapWidth || bottom >= m_mapHeight)
            continue;
        for (int x = left; x < right; x++) {
            for (int y = (int)top; y < bottom; y++) {
                if ((builder != NULL && (char)builder->getZone(x, y) != zone)
                    || walker->vfunc_78((float)x + 0.5f, (float)y + 0.5f) == 0)
                    goto next;
            }
        }
        {
            ConstructionItem *copy = new ConstructionItem(*place);
            count++;
            copy->m_next = &list;
            copy->m_previous = list.m_previous;
            list.m_previous->m_next = copy;
            list.m_previous = copy;
            if (leastUsed == -1 || leastUsed > place->getUseCount())
                leastUsed = place->getUseCount();
        }
    next:;
    }

    if ((leastUsed >= 2 || leastUsed == -1)
        && (result = m_mainAI->m_informationAI.findBuildingPlace(item, villager, -1, 0, NULL, -1, -1, -1, -1, plan,
                                                                 start)) != NULL) {
    } else if (count == 0) {
        unk_0x218 = 5;
        result = NULL;
    } else {
        ConstructionItem *best = list.m_next;
        ConstructionItem *other = best->m_next;
        if (item->getTypeId() == 72) {
            for (; other != &list && other != NULL; other = other->m_next) {
                // Intcmpscan: the other is taken when the one
                // held was given out over five more times than it (the
                // executable: other's count + 5, then best's, cmp; cmovg);
                // the test was the other way round.
                int otherCount = other->getUseCount() + 5;
                if (best->getUseCount() > otherCount)
                    best = other;
            }
        } else {
            for (; other != &list && other != NULL; other = other->m_next)
                best = lessUsed(best, other);
        }
        ConstructionItem *place = findItem(best->getX(), best->getY());
        place->setReserved(1);
        place->incrementUseCount();
        place->setUniqueBuildId(item->getUniqueBuildId());
        unk_0x218 = 0;
        result = new ConstructionItem(*place);
        result->setTypeId(best->getTypeId());
        for (ConstructionItem *copy = list.m_next; copy != &list && copy != NULL;) {
            ConstructionItem *next = copy->m_next;
            delete copy;
            copy = next;
        }
    }
    return result;
}

// 0x4ec8a0
void TribeConstructionAIModule::placeBuilding(RGE_Static_Object *building, int placed)
{
    for (ConstructionItem *item = m_list.m_next; item != &m_list && item != NULL; item = item->m_next) {
        if (item->getTypeId() == building->m_master->m_id && item->getX() == building->m_x &&
            item->getY() == building->m_y) {
            item->setPlaced(placed);
            break;
        }
    }
    m_mainAI->m_informationAI.setBuildingPlace(building->m_master->m_id, (unsigned char)(int)building->m_x,
                                               (unsigned char)(int)building->m_y, 1);
}

// 0x4ec960
void TribeConstructionAIModule::setMainAI(TribeMainDecisionAIModule *mainAI)
{
    m_mainAI = mainAI;
}

// 0x4ec970
void TribeConstructionAIModule::countLineTiles(RGE_Master_Static_Object *master, int x, int y, int endX, int endY,
                                               int *counts)
{
    int stepX = x == endX ? 0 : (endX > x ? 1 : -1);
    int stepY = y == endY ? 0 : (endY > y ? 1 : -1);
    counts[0] = 0;
    counts[1] = 0;
    for (;;) {
        int result = (unsigned char)master->checkPlacement(m_mainAI->m_worldPlayer, (float)x + 0.5f, (float)y + 0.5f, NULL, 1,
                                                    master->m_hillMode, 0, 1, 1, 1, NULL, 0);
        if (result == 5)
            counts[0]++;
        else if (result == 0)
            counts[1]++;
        if ((x == endX && y == endY) || x < 0 || y < 0 || x > m_mapWidth || y > m_mapHeight)
            break;
        x += stepX;
        y += stepY;
    }
}

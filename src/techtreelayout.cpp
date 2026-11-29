// techtreelayout.cpp: the layout of the tech tree (techtreelayout.h). Partly
// reconstructed: the reading constructor, the reading and the destructor.
//
// Original path: not known; techtreelayout.cpp is provisional.

#include "techtreelayout.h"

#include <stdlib.h>

#include "effects.h"
#include "engine/serialize/stream.h"
#include "game/baseworld.h"
#include "game/dlc/civilization.h"
#include "game/dlc/gamedataset.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "masterplayer.h"
#include "techtree.h"
#include "keptoutofline.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// The copy of a table or list as bytes, a byte at a time (the executable's
// loops; nothing calls memcpy).
static inline void copyBytes(void *to, const void *from, int size)
{
    for (int i = 0; i < size; i++)
        ((unsigned char *)to)[i] = ((const unsigned char *)from)[i];
}

// A list's own copy of another's numbers, when it has any. A macro: the
// executable reads the entry again through the table at each step.
#define COPY_LIST(to, from)                                    \
    if ((to).count != 0) {                                     \
        (to).items = (int *)calloc((to).count, 4);             \
        copyBytes((to).items, (from).items, (to).count * 4);   \
    }

// 0x84e9c0
// A player's copy: the counts and the two numbers, then each table and each
// entry's lists copied whole (the entries' list pointers first, then
// replaced by the copies' own).
TechTreeLayout::TechTreeLayout(TechTreeLayout *world, int unk)
{
    m_ages = NULL;
    m_buildings = NULL;
    m_units = NULL;
    m_researches = NULL;
    m_ageCount = 0;
    m_buildingCount = 0;
    m_unitCount = 0;
    m_researchCount = 0;
    unk_0x24 = -1;
    m_totalUnitTechGroups = 0;
    unk_0x20 = unk;
    if (world == NULL)
        return;
    m_ageCount = world->m_ageCount;
    m_buildingCount = world->m_buildingCount;
    m_unitCount = world->m_unitCount;
    m_researchCount = world->m_researchCount;
    unk_0x24 = world->unk_0x24;
    m_totalUnitTechGroups = world->m_totalUnitTechGroups;
    m_ages = (TechTreeAge *)calloc(m_ageCount, sizeof(TechTreeAge));
    m_buildings = (TechTreeBuilding *)calloc(m_buildingCount, sizeof(TechTreeBuilding));
    m_units = (TechTreeUnit *)calloc(m_unitCount, sizeof(TechTreeUnit));
    m_researches = (TechTreeResearch *)calloc(m_researchCount, sizeof(TechTreeResearch));
    copyBytes(m_ages, world->m_ages, m_ageCount * sizeof(TechTreeAge));
    for (int i = 0; i < m_ageCount; i++) {
        COPY_LIST(m_ages[i].buildings, world->m_ages[i].buildings)
        COPY_LIST(m_ages[i].units, world->m_ages[i].units)
        COPY_LIST(m_ages[i].researches, world->m_ages[i].researches)
    }
    copyBytes(m_buildings, world->m_buildings, m_buildingCount * sizeof(TechTreeBuilding));
    for (int i = 0; i < m_buildingCount; i++) {
        COPY_LIST(m_buildings[i].buildings, world->m_buildings[i].buildings)
        COPY_LIST(m_buildings[i].units, world->m_buildings[i].units)
        COPY_LIST(m_buildings[i].researches, world->m_buildings[i].researches)
    }
    copyBytes(m_units, world->m_units, m_unitCount * sizeof(TechTreeUnit));
    for (int i = 0; i < m_unitCount; i++)
        COPY_LIST(m_units[i].units, world->m_units[i].units)
    copyBytes(m_researches, world->m_researches, m_researchCount * sizeof(TechTreeResearch));
    for (int i = 0; i < m_researchCount; i++) {
        COPY_LIST(m_researches[i].buildings, world->m_researches[i].buildings)
        COPY_LIST(m_researches[i].units, world->m_researches[i].units)
        COPY_LIST(m_researches[i].researches, world->m_researches[i].researches)
    }
}

// 0x84ef50
// 0.728: the stores match; the executable expands Result's assignment of the
// reading (with its test that the result is not assigned to itself), this
// build calls it.
TechTreeLayout::TechTreeLayout(Result *result, Stream *stream, int unk)
{
    m_ages = NULL;
    m_buildings = NULL;
    m_units = NULL;
    m_researches = NULL;
    m_ageCount = 0;
    m_buildingCount = 0;
    m_unitCount = 0;
    m_researchCount = 0;
    unk_0x24 = -1;
    m_totalUnitTechGroups = 0;
    unk_0x20 = unk;
    if (stream != NULL)
        *result = read(stream);
}

// 0x84f060
// Exact as decomp/starts.tsv ends it at 0x84f220 (a
// compiler's destructor of a local's String, reached from an unwinding
// funclet; unwritten), which functions.tsv ran it on into (0.93 so).
TechTreeLayout::~TechTreeLayout()
{
    if (m_ages != NULL) {
        for (int i = 0; i < m_ageCount; i++) {
            if (m_ages[i].buildings.items != NULL)
                free(m_ages[i].buildings.items);
            if (m_ages[i].units.items != NULL)
                free(m_ages[i].units.items);
            if (m_ages[i].researches.items != NULL)
                free(m_ages[i].researches.items);
        }
        free(m_ages);
    }
    if (m_buildings != NULL) {
        for (int i = 0; i < m_buildingCount; i++) {
            if (m_buildings[i].buildings.items != NULL)
                free(m_buildings[i].buildings.items);
            if (m_buildings[i].units.items != NULL)
                free(m_buildings[i].units.items);
            if (m_buildings[i].researches.items != NULL)
                free(m_buildings[i].researches.items);
        }
        free(m_buildings);
    }
    if (m_units != NULL) {
        for (int i = 0; i < m_unitCount; i++) {
            if (m_units[i].units.items != NULL)
                free(m_units[i].units.items);
        }
        free(m_units);
    }
    if (m_researches != NULL) {
        for (int i = 0; i < m_researchCount; i++) {
            if (m_researches[i].buildings.items != NULL)
                free(m_researches[i].buildings.items);
            if (m_researches[i].units.items != NULL)
                free(m_researches[i].units.items);
            if (m_researches[i].researches.items != NULL)
                free(m_researches[i].researches.items);
        }
        free(m_researches);
    }
}

// 0x84f220
// A technology's implicit destructor (its help text's String), kept out of
// line for an unwinding funclet.
KEPT_OUT_OF_LINE_CALLED(Tech::~Tech);

// 0x84f280
// A technology's implicit copy assignment, kept out of line
// (setCivilization calls it for one of its two copies).
KEPT_OUT_OF_LINE_CALLED(Tech::operator=);

// 0x84f390
int TechTreeLayout::updateStatuses()
{
    for (int i = 0; i < m_buildingCount; i++) {
        TechTreeBuilding *building = &m_buildings[i];
        if (building != NULL) {
            unsigned char slots = building->common.slotsUsed;
            for (int slot = 0; slot < slots; slot++) {
                switch (building->common.mode[slot]) {
                case 0: {
                    TechTreeAge *age = findAge(building->common.unitResearch[slot]);
                    if (age != NULL && age->status == 3) {
                        building->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 1: {
                    TechTreeBuilding *other = findBuilding(building->common.unitResearch[slot]);
                    if (other != NULL && other->status == 3) {
                        building->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 2: {
                    TechTreeUnit *unit = findUnit(building->common.unitResearch[slot]);
                    if (unit != NULL && unit->status == 3) {
                        building->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 3: {
                    TechTreeResearch *research = findResearch(building->common.unitResearch[slot]);
                    if (research != NULL && research->status == 3) {
                        building->status = 3;
                        slot = slots;
                    }
                    break;
                }
                }
            }
        }
    }
    for (int i = 0; i < m_unitCount; i++) {
        TechTreeUnit *unit = &m_units[i];
        if (unit != NULL) {
            unsigned char slots = unit->common.slotsUsed;
            for (int slot = 0; slot < slots; slot++) {
                switch (unit->common.mode[slot]) {
                case 0: {
                    TechTreeAge *age = findAge(unit->common.unitResearch[slot]);
                    if (age != NULL && age->status == 3) {
                        unit->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 1: {
                    TechTreeBuilding *building = findBuilding(unit->common.unitResearch[slot]);
                    if (building != NULL && building->status == 3) {
                        unit->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 2: {
                    TechTreeUnit *other = findUnit(unit->common.unitResearch[slot]);
                    if (other != NULL && other->status == 3) {
                        unit->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 3: {
                    TechTreeResearch *research = findResearch(unit->common.unitResearch[slot]);
                    if (research != NULL && research->status == 3) {
                        unit->status = 3;
                        slot = slots;
                    }
                    break;
                }
                }
            }
        }
    }
    for (int i = 0; i < m_researchCount; i++) {
        TechTreeResearch *research = &m_researches[i];
        if (research != NULL) {
            unsigned char slots = research->common.slotsUsed;
            for (int slot = 0; slot < slots; slot++) {
                switch (research->common.mode[slot]) {
                case 0: {
                    TechTreeAge *age = findAge(research->common.unitResearch[slot]);
                    if (age != NULL && age->status == 3) {
                        research->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 1: {
                    TechTreeBuilding *building = findBuilding(research->common.unitResearch[slot]);
                    if (building != NULL && building->status == 3) {
                        research->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 2: {
                    TechTreeUnit *unit = findUnit(research->common.unitResearch[slot]);
                    if (unit != NULL && unit->status == 3) {
                        research->status = 3;
                        slot = slots;
                    }
                    break;
                }
                case 3: {
                    TechTreeResearch *other = findResearch(research->common.unitResearch[slot]);
                    if (other != NULL && other->status == 3) {
                        research->status = 3;
                        slot = slots;
                    }
                    break;
                }
                }
            }
        }
    }
    return 1;
}

// The game's world, read again at each use.
#define WORLD (static_cast<World *>(g_game->world.get()))

// 0x84f860
// 0.866: the calls, tests and their order follow the executable's; the
// frame's slots differ, and the executable keeps one of the two copies of a
// technology out of line (0x84f280, Tech's implicit assignment) where this
// build expands both. 2 or 3 picked by a branch with a call on
// each side, as the executable has it, and the result an int (its caller
// in the world compares eax with 1): 0.866. The copy
// through a member of a derived struct of this file at 0x84f280 (a
// __thiscall) leaves setCivilization at 0.866 and the helper calls Tech's
// operator= rather than expanding it (0.207): not kept.
// The commands of an effect: 2 enables (b = 1) or disables a master object,
// 3 upgrades one (b the new one), 102 (`f`, TRIBE_Effects') disables a
// technology (d its number).
// TODO(decomp): the other civilizations' technologies' enabled units take
// the status of the last enabling command of the civilization's own effect
// (`mode` is not set again in that loop), as the executable does.
int TechTreeLayout::setCivilization(int civilization)
{
    short mode = 0;
    Tech tech;
    int civilizationCount =
        const_cast<GameDataSet *>(g_game->getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer)
            ->GetCivilizationCount();
    for (int number = 0; number <= civilizationCount; number++) {
        if (number != civilization)
            continue;
        RGE_Effect *effect = WORLD->m_effects->getEffect(WORLD->m_masterPlayers[number]->m_techTreeEffectId);
        if (effect == NULL)
            break;
        RGE_Effect_Command *command = effect->m_commands;
        for (int i = 0; i < effect->m_commandCount; i++, command++) {
            switch (command->m_type) {
            case 2: {
                int id = command->m_a;
                mode = command->m_b;
                if (findBuilding(id) != NULL) {
                    if (mode == 1)
                        setStatus(2, id, 2);
                    else
                        setStatus(2, id, 3);
                }
                if (findUnit(id) != NULL) {
                    if (mode == 1)
                        setStatus(3, id, 2);
                    else
                        setStatus(3, id, 3);
                }
                break;
            }
            case 102: {
                int disabled = (int)command->m_d;
                if (disabled != -1 && !setStatus(4, disabled, 3)) {
                    tech = WORLD->m_techTree->m_techs[disabled];
                    RGE_Effect *techEffect = WORLD->m_effects->getEffect(tech.m_effectId);
                    if (techEffect != NULL) {
                        for (int j = 0; j < techEffect->m_commandCount; j++) {
                            switch (techEffect->m_commands[j].m_type) {
                            case 2:
                                setStatus(3, techEffect->m_commands[j].m_a, 3);
                                break;
                            case 3: {
                                int upgraded = techEffect->m_commands[j].m_b;
                                if (findUnit(upgraded) != NULL)
                                    setStatus(3, upgraded, 3);
                                break;
                            }
                            }
                        }
                    }
                }
                break;
            }
            }
        }
        for (int i = 0; i < WORLD->m_techTree->m_count; i++) {
            tech = WORLD->m_techTree->m_techs[i];
            if (tech.m_civilization > 0 && tech.m_civilization != number) {
                RGE_Effect *techEffect = WORLD->m_effects->getEffect(tech.m_effectId);
                if (techEffect != NULL) {
                    for (int j = 0; j < techEffect->m_commandCount; j++) {
                        switch (techEffect->m_commands[j].m_type) {
                        case 2:
                            if (mode == 1)
                                setStatus(3, techEffect->m_commands[j].m_a, 2);
                            else
                                setStatus(3, techEffect->m_commands[j].m_a, 3);
                            break;
                        case 3: {
                            int upgraded = techEffect->m_commands[j].m_b;
                            if (findUnit(upgraded) != NULL)
                                setStatus(3, upgraded, 3);
                            break;
                        }
                        }
                    }
                }
            }
        }
        updateStatuses();
        if (civilization == 3) {
            setStatus(2, 0x75, 3);
            setStatus(2, 0x1e7, 3);
        }
        return 1;
    }
    return 0;
}

// 0x84fd40
// 0.818: the executable gives the test's two ends a return each; this build
// shares one. Either form of the test gives the same.
void TechTreeLayout::setPlayer(WorldPlayer *player)
{
    if (player != NULL)
        setCivilization(player->m_civilization.pointer->m_id);
}

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline clear.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x84f610
void TechTreeLayout::clearPlaces()
{
    for (int i = 0; i < m_ageCount; i++) {
        TechTreeAge *age = &m_ages[i];
        age->numBuildingLevels = 0;
        clearBytes(age->buildingsPerZone, sizeof(age->buildingsPerZone));
        clearBytes(age->groupLengthPerZone, sizeof(age->groupLengthPerZone));
        age->maxAgeLength = 0;
    }
    for (int i = 0; i < m_buildingCount; i++) {
        TechTreeBuilding *building = &m_buildings[i];
        building->locationInAge = 0;
        clearBytes(building->unitsTechsTotal, sizeof(building->unitsTechsTotal));
        clearBytes(building->unitsTechsFirst, sizeof(building->unitsTechsFirst));
    }
    for (int i = 0; i < m_unitCount; i++) {
        TechTreeUnit *unit = &m_units[i];
        unit->verticalLine = 0;
        unit->locationInAge = 0;
    }
    for (int i = 0; i < m_researchCount; i++) {
        TechTreeResearch *research = &m_researches[i];
        research->verticalLine = 0;
        research->locationInAge = 0;
    }
}

// 0x84f710
int TechTreeLayout::countBuildingItems(TechTreeBuilding *building)
{
    if (building == NULL)
        return 0;
    for (int i = 0; i < m_ageCount; i++) {
        TechTreeAge *age = &m_ages[i];
        int units = 0;
        int researches = 0;
        for (int u = 0; u < building->units.count; u++) {
            TechTreeUnit *unit = findUnit(building->units.items[u]);
            if (unit != NULL && getAge(unit) == age->id)
                units++;
        }
        for (int r = 0; r < building->researches.count; r++) {
            TechTreeResearch *research = findResearch(building->researches.items[r]);
            if (research != NULL && getAge(research) == age->id)
                researches++;
        }
        building->unitsTechsTotal[i] = (char)units + (char)researches;
    }
    return 1;
}

// 0x84f800
int TechTreeLayout::computePlaces()
{
    for (int i = 0; i < m_ageCount; i++) {
        TechTreeAge *age = &m_ages[i];
        placeAgeResearches(age);
        placeAgeUnits(age);
        setAgeStatus(age);
        placeAgeBuildings(age);
    }
    return 1;
}

// 0x84fd60
int TechTreeLayout::setPlayerStatuses(WorldPlayer *player)
{
    if (player == NULL)
        return 0;
    for (int i = 0; i < m_buildingCount; i++) {
        TechTreeBuilding *entry = &m_buildings[i];
        int id = entry->id;
        if (id < 0)
            continue;
        RGE_Master_Player *master = static_cast<World *>(g_game->world.get())->m_masterPlayers[player->m_civilization.pointer->m_id];
        if (id >= master->m_masterObjectCount || master->m_masterObjects[id] == NULL)
            continue;
        if (id == 0x6d) {
            entry->status = 5;
        } else {
            RGE_Master_Static_Object *object = player->m_masterObjects[id];
            if (object == NULL || object->m_available != 1) {
                if (entry->status == 2 || entry->status != 3)
                    entry->status = 2;
                else
                    entry->status = 3;
            } else {
                if (entry->status == 2 || entry->status != 3)
                    entry->status = 5;
                else
                    entry->status = 3;
            }
        }
    }
    for (int i = 0; i < m_unitCount; i++) {
        TechTreeUnit *entry = &m_units[i];
        int id = entry->id;
        if (id < 0)
            continue;
        RGE_Master_Player *master = static_cast<World *>(g_game->world.get())->m_masterPlayers[player->m_civilization.pointer->m_id];
        if (id >= master->m_masterObjectCount || master->m_masterObjects[id] == NULL)
            continue;
        if (entry->requiredResearch >= 0) {
            short state = player->m_techTree->getTechState(static_cast<short>(entry->requiredResearch));
            if (state == 2)
                entry->status = 4;
            else if (state == 3)
                entry->status = 5;
        } else {
            RGE_Master_Static_Object *object = player->m_masterObjects[id];
            if (object != NULL && object->m_available == 1 && entry->status == 2) {
                TechTreeBuilding *building = findBuilding(entry->upperBuilding);
                if (building != NULL && building->status == 5)
                    entry->status = 5;
            }
        }
    }
    PlayerTechTree *techTree = player->m_techTree;
    for (int i = 0; i < m_researchCount; i++) {
        TechTreeResearch *entry = &m_researches[i];
        int id = entry->id;
        if (id >= 0 && id < techTree->m_count) {
            short state = player->m_techTree->getTechState(static_cast<short>(id));
            if (state == 2)
                entry->status = 4;
            else if (state == 3)
                entry->status = 5;
        }
    }
    updateStatuses();
    return 1;
}

// 0x84ff90
TechTreeAge *TechTreeLayout::findAge(int id)
{
    for (int i = 0; i < m_ageCount; i++) {
        if (m_ages[i].id == id)
            return &m_ages[i];
    }
    return NULL;
}

// 0x84ffc0
int TechTreeLayout::getAge(TechTreeBuilding *building)
{
    if (building != NULL) {
        for (int i = 0; i < building->common.slotsUsed; i++) {
            if (building->common.mode[i] == 0)
                return building->common.unitResearch[i];
        }
    }
    return -1;
}

// The same code as the one above, which the linker folded.
int TechTreeLayout::getAge(TechTreeResearch *research)
{
    if (research != NULL) {
        for (int i = 0; i < research->common.slotsUsed; i++) {
            if (research->common.mode[i] == 0)
                return research->common.unitResearch[i];
        }
    }
    return -1;
}

// 0x850000
int TechTreeLayout::getAge(TechTreeUnit *unit)
{
    if (unit != NULL) {
        for (int i = 0; i < unit->common.slotsUsed; i++) {
            if (unit->common.mode[i] == 0)
                return unit->common.unitResearch[i];
        }
    }
    return -1;
}

// 0x850040
// Exact with the first count tested `> 0`, the executable's
// cmp/sbb (lever ap; 0.910 with `!= 0`).
int TechTreeLayout::getColumnItems(TechTreeBuilding *building)
{
    if (building == NULL)
        return -1;
    int id = building->id;
    if (id == 0x52)
        return 7;
    if (id == 0x2d) {
        if (unk_0x24 != 0xb && unk_0x24 != 0x12 && unk_0x24 != 0x18)
            return 6;
        return 7;
    }
    if (id == 0x68) {
        if (unk_0x24 == 0xe)
            return 8;
        return 7;
    }
    if (id == 0x57) {
        if (unk_0x24 != 0x15 && unk_0x24 != 0x1b && unk_0x24 != 0x1f)
            return 4;
        return 5;
    }
    unsigned int most = building->unitsTechsTotal[0] != 0 ? building->unitsTechsTotal[0] : 0;
    most = building->unitsTechsFirst[0] > 0 ? building->unitsTechsFirst[0] : 0;
    if (building->unitsTechsFirst[1] > most)
        most = building->unitsTechsFirst[1];
    if (building->unitsTechsFirst[2] > most)
        most = building->unitsTechsFirst[2];
    if (building->unitsTechsFirst[3] > most)
        most = building->unitsTechsFirst[3];
    if (building->unitsTechsFirst[4] > most)
        most = building->unitsTechsFirst[4];
    return most;
}

// 0x850120
TechTreeBuilding *TechTreeLayout::findBuilding(int id)
{
    for (int i = 0; i < m_buildingCount; i++) {
        if (m_buildings[i].id == id)
            return &m_buildings[i];
    }
    return NULL;
}

// 0x850150
int TechTreeLayout::getUpperBuilding(TechTreeBuilding *building)
{
    int upper = -1;
    if (building == NULL)
        return upper;
    for (int i = 0; i < building->common.slotsUsed; i++) {
        if (building->common.mode[i] == 1) {
            upper = building->common.unitResearch[i];
            break;
        }
    }
    return upper;
}

// 0x8501a0
int TechTreeLayout::getBuilding(TechTreeResearch *research)
{
    if (research == NULL)
        return -1;
    return research->upperBuilding;
}

// 0x8501c0
int TechTreeLayout::getBuilding(TechTreeUnit *unit)
{
    if (unit == NULL)
        return -1;
    return unit->upperBuilding;
}

// 0x8501e0
int TechTreeLayout::getBuildingLinks(TechTreeCommon *links, TechTreeBuilding *building)
{
    int found = 0;
    int count = 0;
    links->slotsUsed = 0;
    if (building == NULL)
        return 0;
    int upper = getUpperBuilding(building);
    for (int i = 0; i < building->common.slotsUsed; i++) {
        if (i >= 10)
            return found;
        switch (building->common.mode[i]) {
        case 2: {
            TechTreeUnit *unit = findUnit(building->common.unitResearch[i]);
            if (unit != NULL) {
                int other = getBuilding(unit);
                if (other >= 0 && other != upper) {
                    links->mode[count] = 2;
                    found = 1;
                    links->unitResearch[count] = unit->id;
                    count++;
                    links->slotsUsed = static_cast<unsigned char>(count);
                }
            }
            break;
        }
        case 3: {
            TechTreeResearch *research = findResearch(building->common.unitResearch[i]);
            if (research != NULL) {
                int other = getBuilding(research);
                if (other >= 0 && other != upper) {
                    links->mode[count] = 3;
                    found = 1;
                    links->unitResearch[count] = research->id;
                    count++;
                    links->slotsUsed = static_cast<unsigned char>(count);
                }
            }
            break;
        }
        }
    }
    return found;
}

// 0x8502f0
int TechTreeLayout::getResearchLinks(TechTreeCommon *links, TechTreeResearch *research)
{
    int found = 0;
    int count = 0;
    links->slotsUsed = 0;
    if (research == NULL)
        return 0;
    int own = getBuilding(research);
    for (int i = 0; i < research->common.slotsUsed; i++) {
        if (i >= 10)
            return found;
        switch (research->common.mode[i]) {
        case 1: {
            TechTreeBuilding *building = findBuilding(research->common.unitResearch[i]);
            if (building != NULL && building->id != research->upperBuilding) {
                links->mode[count] = 1;
                links->unitResearch[count] = building->id;
                count++;
                links->slotsUsed = static_cast<unsigned char>(count);
                found = 1;
            }
            break;
        }
        case 2: {
            TechTreeUnit *unit = findUnit(research->common.unitResearch[i]);
            if (unit != NULL) {
                int other = getBuilding(unit);
                if (other >= 0 && other != own) {
                    links->mode[count] = 2;
                    links->unitResearch[count] = unit->id;
                    count++;
                    links->slotsUsed = static_cast<unsigned char>(count);
                    found = 1;
                }
            }
            break;
        }
        case 3: {
            TechTreeResearch *other = findResearch(research->common.unitResearch[i]);
            if (other != NULL) {
                int building = getBuilding(other);
                if (building >= 0 && building != own) {
                    links->mode[count] = 3;
                    links->unitResearch[count] = other->id;
                    count++;
                    links->slotsUsed = static_cast<unsigned char>(count);
                    found = 1;
                }
            }
            break;
        }
        }
    }
    return found;
}

// 0x850440
int TechTreeLayout::getUnitLinks(TechTreeCommon *links, TechTreeUnit *unit)
{
    int found = 0;
    int count = 0;
    links->slotsUsed = 0;
    links->mode[0] = -1;
    links->unitResearch[0] = -1;
    if (unit == NULL)
        return 0;
    int own = getBuilding(unit);
    for (int i = 0; i < unit->common.slotsUsed; i++) {
        if (i >= 10)
            return found;
        switch (unit->common.mode[i]) {
        case 1: {
            TechTreeBuilding *building = findBuilding(unit->common.unitResearch[i]);
            if (building != NULL && building->id != unit->upperBuilding) {
                links->mode[count] = 1;
                links->unitResearch[count] = building->id;
                count++;
                links->slotsUsed = static_cast<unsigned char>(count);
                found = 1;
            }
            break;
        }
        case 2: {
            TechTreeUnit *other = findUnit(unit->common.unitResearch[i]);
            if (other != NULL) {
                int building = getBuilding(other);
                if (building >= 0 && building != own) {
                    links->mode[count] = 2;
                    links->unitResearch[count] = other->id;
                    count++;
                    links->slotsUsed = static_cast<unsigned char>(count);
                    found = 1;
                }
            }
            break;
        }
        case 3: {
            TechTreeResearch *research = findResearch(unit->common.unitResearch[i]);
            if (research != NULL) {
                int building = getBuilding(research);
                if (building >= 0 && building != own) {
                    links->mode[count] = 3;
                    links->unitResearch[count] = research->id;
                    count++;
                    links->slotsUsed = static_cast<unsigned char>(count);
                    found = 1;
                }
            }
            break;
        }
        }
    }
    return found;
}

// 0x8505a0
int TechTreeLayout::getFirstResearch(TechTreeResearch *research)
{
    int first = -1;
    if (research == NULL)
        return -1;
    if (research->researches.count > 0)
        first = research->researches.items[0];
    return first;
}

// 0x8505d0
TechTreeResearch *TechTreeLayout::findResearch(int id)
{
    for (int i = 0; i < m_researchCount; i++) {
        if (m_researches[i].id == id)
            return &m_researches[i];
    }
    return NULL;
}

// 0x850600
int TechTreeLayout::getFirstUnit(TechTreeUnit *unit)
{
    int first = -1;
    if (unit == NULL)
        return -1;
    if (unit->units.count > 0)
        first = unit->units.items[0];
    return first;
}

// 0x850630
TechTreeUnit *TechTreeLayout::findUnit(int id)
{
    for (int i = 0; i < m_unitCount; i++) {
        if (m_units[i].id == id)
            return &m_units[i];
    }
    return NULL;
}

// 0x850660
// Each list is read whole in the old form (a fixed size, all of it, the
// count saying how much is used) or, from version 10.84, as its count and
// that many numbers.
// 1.000: the version tests in the executable's sense and
// branch order (lever bk): the new form under `>= 10.84`, the old list's size
// (0 when unused, as the executable's register) chosen by `< 10.38` then
// `< 10.84`; a NaN version now takes the executable's branches.
Result TechTreeLayout::read(Stream *stream)
{
    RESULT_CHECK(stream->Read(&m_ageCount, 1));
    RESULT_CHECK(stream->Read(&m_buildingCount, 1));
    RESULT_CHECK(stream->Read(&m_unitCount, 1));
    RESULT_CHECK(stream->Read(&m_researchCount, 1));
    if (g_readVersion >= 9.39f)
        RESULT_CHECK(stream->Read(&m_totalUnitTechGroups, 4));
    int zoneCount = 10;
    int oldListSize = 0;
    if (g_readVersion < 10.38f) {
        oldListSize = 40;
        zoneCount = 3;
    } else if (g_readVersion < 10.84f) {
        oldListSize = 100;
    }
    m_ages = (TechTreeAge *)calloc(m_ageCount, sizeof(TechTreeAge));
    for (int i = 0; i < m_ageCount; i++) {
        RESULT_CHECK(stream->Read(&m_ages[i].id, 4));
        RESULT_CHECK(stream->Read(&m_ages[i].status, 1));
        if (g_readVersion >= 10.84f) {
            RESULT_CHECK(stream->Read(&m_ages[i].buildings.count, 1));
            if (m_ages[i].buildings.count != 0) {
                m_ages[i].buildings.items = (int *)calloc(m_ages[i].buildings.count, 4);
                RESULT_CHECK(stream->Read(m_ages[i].buildings.items, m_ages[i].buildings.count * 4));
            }
            RESULT_CHECK(stream->Read(&m_ages[i].units.count, 1));
            if (m_ages[i].units.count != 0) {
                m_ages[i].units.items = (int *)calloc(m_ages[i].units.count, 4);
                RESULT_CHECK(stream->Read(m_ages[i].units.items, m_ages[i].units.count * 4));
            }
            RESULT_CHECK(stream->Read(&m_ages[i].researches.count, 1));
            if (m_ages[i].researches.count != 0) {
                m_ages[i].researches.items = (int *)calloc(m_ages[i].researches.count, 4);
                RESULT_CHECK(stream->Read(m_ages[i].researches.items, m_ages[i].researches.count * 4));
            }
        } else {
            m_ages[i].buildings.items = (int *)calloc(oldListSize, 4);
            m_ages[i].units.items = (int *)calloc(oldListSize, 4);
            m_ages[i].researches.items = (int *)calloc(oldListSize, 4);
            RESULT_CHECK(stream->Read(&m_ages[i].buildings.count, 1));
            RESULT_CHECK(stream->Read(m_ages[i].buildings.items, oldListSize * 4));
            RESULT_CHECK(stream->Read(&m_ages[i].units.count, 1));
            RESULT_CHECK(stream->Read(m_ages[i].units.items, oldListSize * 4));
            RESULT_CHECK(stream->Read(&m_ages[i].researches.count, 1));
            RESULT_CHECK(stream->Read(m_ages[i].researches.items, oldListSize * 4));
        }
        RESULT_CHECK(stream->Read(&m_ages[i].common, 0x54));
        if (g_readVersion >= 9.39f) {
            RESULT_CHECK(stream->Read(&m_ages[i].numBuildingLevels, 1));
            RESULT_CHECK(stream->Read(m_ages[i].buildingsPerZone, zoneCount));
            RESULT_CHECK(stream->Read(m_ages[i].groupLengthPerZone, zoneCount));
            RESULT_CHECK(stream->Read(&m_ages[i].maxAgeLength, 1));
        }
        if (g_readVersion >= 9.51f)
            RESULT_CHECK(stream->Read(&m_ages[i].lineMode, 4));
    }
    m_buildings = (TechTreeBuilding *)calloc(m_buildingCount, sizeof(TechTreeBuilding));
    for (int i = 0; i < m_buildingCount; i++) {
        RESULT_CHECK(stream->Read(&m_buildings[i].id, 4));
        RESULT_CHECK(stream->Read(&m_buildings[i].status, 1));
        if (g_readVersion >= 10.84f) {
            RESULT_CHECK(stream->Read(&m_buildings[i].buildings.count, 1));
            if (m_buildings[i].buildings.count != 0) {
                m_buildings[i].buildings.items = (int *)calloc(m_buildings[i].buildings.count, 4);
                RESULT_CHECK(stream->Read(m_buildings[i].buildings.items, m_buildings[i].buildings.count * 4));
            }
            RESULT_CHECK(stream->Read(&m_buildings[i].units.count, 1));
            if (m_buildings[i].units.count != 0) {
                m_buildings[i].units.items = (int *)calloc(m_buildings[i].units.count, 4);
                RESULT_CHECK(stream->Read(m_buildings[i].units.items, m_buildings[i].units.count * 4));
            }
            RESULT_CHECK(stream->Read(&m_buildings[i].researches.count, 1));
            if (m_buildings[i].researches.count != 0) {
                m_buildings[i].researches.items = (int *)calloc(m_buildings[i].researches.count, 4);
                RESULT_CHECK(stream->Read(m_buildings[i].researches.items, m_buildings[i].researches.count * 4));
            }
        } else {
            m_buildings[i].buildings.items = (int *)calloc(oldListSize, 4);
            m_buildings[i].units.items = (int *)calloc(oldListSize, 4);
            m_buildings[i].researches.items = (int *)calloc(oldListSize, 4);
            RESULT_CHECK(stream->Read(&m_buildings[i].buildings.count, 1));
            RESULT_CHECK(stream->Read(m_buildings[i].buildings.items, oldListSize * 4));
            RESULT_CHECK(stream->Read(&m_buildings[i].units.count, 1));
            RESULT_CHECK(stream->Read(m_buildings[i].units.items, oldListSize * 4));
            RESULT_CHECK(stream->Read(&m_buildings[i].researches.count, 1));
            RESULT_CHECK(stream->Read(m_buildings[i].researches.items, oldListSize * 4));
        }
        RESULT_CHECK(stream->Read(&m_buildings[i].common, 0x54));
        if (g_readVersion >= 9.39f) {
            RESULT_CHECK(stream->Read(&m_buildings[i].locationInAge, 1));
            RESULT_CHECK(stream->Read(m_buildings[i].unitsTechsTotal, 5));
        }
        if (g_readVersion >= 9.42f)
            RESULT_CHECK(stream->Read(m_buildings[i].unitsTechsFirst, 5));
        if (g_readVersion >= 9.51f)
            RESULT_CHECK(stream->Read(&m_buildings[i].lineMode, 4));
        if (g_readVersion >= 9.91f)
            RESULT_CHECK(stream->Read(&m_buildings[i].enablingResearch, 4));
    }
    m_units = (TechTreeUnit *)calloc(m_unitCount, sizeof(TechTreeUnit));
    for (int i = 0; i < m_unitCount; i++) {
        RESULT_CHECK(stream->Read(&m_units[i].id, 4));
        RESULT_CHECK(stream->Read(&m_units[i].status, 1));
        RESULT_CHECK(stream->Read(&m_units[i].upperBuilding, 4));
        RESULT_CHECK(stream->Read(&m_units[i].common, 0x54));
        if (g_readVersion >= 9.39f) {
            RESULT_CHECK(stream->Read(&m_units[i].verticalLine, 4));
            if (g_readVersion >= 10.84f) {
                RESULT_CHECK(stream->Read(&m_units[i].units.count, 1));
                if (m_units[i].units.count != 0) {
                    m_units[i].units.items = (int *)calloc(m_units[i].units.count, 4);
                    RESULT_CHECK(stream->Read(m_units[i].units.items, m_units[i].units.count * 4));
                }
            } else {
                m_units[i].units.items = (int *)calloc(oldListSize, 4);
                RESULT_CHECK(stream->Read(&m_units[i].units.count, 1));
                RESULT_CHECK(stream->Read(m_units[i].units.items, oldListSize * 4));
            }
        }
        if (g_readVersion >= 9.46f)
            RESULT_CHECK(stream->Read(&m_units[i].locationInAge, 4));
        if (g_readVersion >= 9.5f)
            RESULT_CHECK(stream->Read(&m_units[i].requiredResearch, 4));
        if (g_readVersion >= 9.51f)
            RESULT_CHECK(stream->Read(&m_units[i].lineMode, 4));
        if (g_readVersion >= 9.91f)
            RESULT_CHECK(stream->Read(&m_units[i].enablingResearch, 4));
    }
    m_researches = (TechTreeResearch *)calloc(m_researchCount, sizeof(TechTreeResearch));
    for (int i = 0; i < m_researchCount; i++) {
        RESULT_CHECK(stream->Read(&m_researches[i].id, 4));
        RESULT_CHECK(stream->Read(&m_researches[i].status, 1));
        RESULT_CHECK(stream->Read(&m_researches[i].upperBuilding, 4));
        if (g_readVersion >= 10.84f) {
            RESULT_CHECK(stream->Read(&m_researches[i].buildings.count, 1));
            if (m_researches[i].buildings.count != 0) {
                m_researches[i].buildings.items = (int *)calloc(m_researches[i].buildings.count, 4);
                RESULT_CHECK(stream->Read(m_researches[i].buildings.items, m_researches[i].buildings.count * 4));
            }
            RESULT_CHECK(stream->Read(&m_researches[i].units.count, 1));
            if (m_researches[i].units.count != 0) {
                m_researches[i].units.items = (int *)calloc(m_researches[i].units.count, 4);
                RESULT_CHECK(stream->Read(m_researches[i].units.items, m_researches[i].units.count * 4));
            }
            RESULT_CHECK(stream->Read(&m_researches[i].researches.count, 1));
            if (m_researches[i].researches.count != 0) {
                m_researches[i].researches.items = (int *)calloc(m_researches[i].researches.count, 4);
                RESULT_CHECK(stream->Read(m_researches[i].researches.items, m_researches[i].researches.count * 4));
            }
        } else {
            m_researches[i].buildings.items = (int *)calloc(oldListSize, 4);
            m_researches[i].units.items = (int *)calloc(oldListSize, 4);
            m_researches[i].researches.items = (int *)calloc(oldListSize, 4);
            RESULT_CHECK(stream->Read(&m_researches[i].buildings.count, 1));
            RESULT_CHECK(stream->Read(m_researches[i].buildings.items, oldListSize * 4));
            RESULT_CHECK(stream->Read(&m_researches[i].units.count, 1));
            RESULT_CHECK(stream->Read(m_researches[i].units.items, oldListSize * 4));
            RESULT_CHECK(stream->Read(&m_researches[i].researches.count, 1));
            RESULT_CHECK(stream->Read(m_researches[i].researches.items, oldListSize * 4));
        }
        RESULT_CHECK(stream->Read(&m_researches[i].common, 0x54));
        if (g_readVersion >= 9.39f)
            RESULT_CHECK(stream->Read(&m_researches[i].verticalLine, 4));
        if (g_readVersion >= 9.46f)
            RESULT_CHECK(stream->Read(&m_researches[i].locationInAge, 4));
        if (g_readVersion >= 9.51f)
            RESULT_CHECK(stream->Read(&m_researches[i].lineMode, 4));
    }
    return Result("", 0);
}

// 0x853580
// The layout into a saved game (what read reads, its lists always in the
// form of version 10.84: the count and that many numbers): the counts, then
// the ages, buildings, units and researches, the version tests the
// reading's.
Result TechTreeLayout::save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_ageCount, 1));
    RESULT_CHECK(outfile->Write(&m_buildingCount, 1));
    RESULT_CHECK(outfile->Write(&m_unitCount, 1));
    RESULT_CHECK(outfile->Write(&m_researchCount, 1));
    RESULT_CHECK(outfile->Write(&m_totalUnitTechGroups, 4));
    for (int i = 0; i < m_ageCount; i++) {
        RESULT_CHECK(outfile->Write(&m_ages[i].id, 4));
        RESULT_CHECK(outfile->Write(&m_ages[i].status, 1));
        RESULT_CHECK(outfile->Write(&m_ages[i].buildings.count, 1));
        if (m_ages[i].buildings.count != 0)
            RESULT_CHECK(outfile->Write(m_ages[i].buildings.items, m_ages[i].buildings.count * 4));
        RESULT_CHECK(outfile->Write(&m_ages[i].units.count, 1));
        if (m_ages[i].units.count != 0)
            RESULT_CHECK(outfile->Write(m_ages[i].units.items, m_ages[i].units.count * 4));
        RESULT_CHECK(outfile->Write(&m_ages[i].researches.count, 1));
        if (m_ages[i].researches.count != 0)
            RESULT_CHECK(outfile->Write(m_ages[i].researches.items, m_ages[i].researches.count * 4));
        RESULT_CHECK(outfile->Write(&m_ages[i].common, 0x54));
        if (g_readVersion >= 9.39f) {
            RESULT_CHECK(outfile->Write(&m_ages[i].numBuildingLevels, 1));
            RESULT_CHECK(outfile->Write(m_ages[i].buildingsPerZone, 10));
            RESULT_CHECK(outfile->Write(m_ages[i].groupLengthPerZone, 10));
            RESULT_CHECK(outfile->Write(&m_ages[i].maxAgeLength, 1));
        }
        if (g_readVersion >= 9.51f)
            RESULT_CHECK(outfile->Write(&m_ages[i].lineMode, 4));
    }
    for (int i = 0; i < m_buildingCount; i++) {
        RESULT_CHECK(outfile->Write(&m_buildings[i].id, 4));
        RESULT_CHECK(outfile->Write(&m_buildings[i].status, 1));
        RESULT_CHECK(outfile->Write(&m_buildings[i].buildings.count, 1));
        if (m_buildings[i].buildings.count != 0)
            RESULT_CHECK(outfile->Write(m_buildings[i].buildings.items, m_buildings[i].buildings.count * 4));
        RESULT_CHECK(outfile->Write(&m_buildings[i].units.count, 1));
        if (m_buildings[i].units.count != 0)
            RESULT_CHECK(outfile->Write(m_buildings[i].units.items, m_buildings[i].units.count * 4));
        RESULT_CHECK(outfile->Write(&m_buildings[i].researches.count, 1));
        if (m_buildings[i].researches.count != 0)
            RESULT_CHECK(outfile->Write(m_buildings[i].researches.items, m_buildings[i].researches.count * 4));
        RESULT_CHECK(outfile->Write(&m_buildings[i].common, 0x54));
        if (g_readVersion >= 9.39f) {
            RESULT_CHECK(outfile->Write(&m_buildings[i].locationInAge, 1));
            RESULT_CHECK(outfile->Write(m_buildings[i].unitsTechsTotal, 5));
        }
        if (g_readVersion >= 9.42f)
            RESULT_CHECK(outfile->Write(m_buildings[i].unitsTechsFirst, 5));
        if (g_readVersion >= 9.51f)
            RESULT_CHECK(outfile->Write(&m_buildings[i].lineMode, 4));
        if (g_readVersion >= 9.91f)
            RESULT_CHECK(outfile->Write(&m_buildings[i].enablingResearch, 4));
    }
    for (int i = 0; i < m_unitCount; i++) {
        RESULT_CHECK(outfile->Write(&m_units[i].id, 4));
        RESULT_CHECK(outfile->Write(&m_units[i].status, 1));
        RESULT_CHECK(outfile->Write(&m_units[i].upperBuilding, 4));
        RESULT_CHECK(outfile->Write(&m_units[i].common, 0x54));
        if (g_readVersion >= 9.39f) {
            RESULT_CHECK(outfile->Write(&m_units[i].verticalLine, 4));
            RESULT_CHECK(outfile->Write(&m_units[i].units.count, 1));
            if (m_units[i].units.count != 0)
                RESULT_CHECK(outfile->Write(m_units[i].units.items, m_units[i].units.count * 4));
        }
        if (g_readVersion >= 9.46f)
            RESULT_CHECK(outfile->Write(&m_units[i].locationInAge, 4));
        if (g_readVersion >= 9.5f)
            RESULT_CHECK(outfile->Write(&m_units[i].requiredResearch, 4));
        if (g_readVersion >= 9.51f)
            RESULT_CHECK(outfile->Write(&m_units[i].lineMode, 4));
        if (g_readVersion >= 9.91f)
            RESULT_CHECK(outfile->Write(&m_units[i].enablingResearch, 4));
    }
    for (int i = 0; i < m_researchCount; i++) {
        RESULT_CHECK(outfile->Write(&m_researches[i].id, 4));
        RESULT_CHECK(outfile->Write(&m_researches[i].status, 1));
        RESULT_CHECK(outfile->Write(&m_researches[i].upperBuilding, 4));
        RESULT_CHECK(outfile->Write(&m_researches[i].buildings.count, 1));
        if (m_researches[i].buildings.count != 0)
            RESULT_CHECK(outfile->Write(m_researches[i].buildings.items, m_researches[i].buildings.count * 4));
        RESULT_CHECK(outfile->Write(&m_researches[i].units.count, 1));
        if (m_researches[i].units.count != 0)
            RESULT_CHECK(outfile->Write(m_researches[i].units.items, m_researches[i].units.count * 4));
        RESULT_CHECK(outfile->Write(&m_researches[i].researches.count, 1));
        if (m_researches[i].researches.count != 0)
            RESULT_CHECK(outfile->Write(m_researches[i].researches.items, m_researches[i].researches.count * 4));
        RESULT_CHECK(outfile->Write(&m_researches[i].common, 0x54));
        if (g_readVersion >= 9.39f)
            RESULT_CHECK(outfile->Write(&m_researches[i].verticalLine, 4));
        if (g_readVersion >= 9.46f)
            RESULT_CHECK(outfile->Write(&m_researches[i].locationInAge, 4));
        if (g_readVersion >= 9.51f)
            RESULT_CHECK(outfile->Write(&m_researches[i].lineMode, 4));
    }
    return Result();
}

// 0x855560
// The table is unsigned char (the executable reads it with movzx). The
// rest is register choice: the executable keeps the result in ebx and reads
// status again at each store; a result local was tried, no change.
int TechTreeLayout::setStatus(unsigned char table, int id, int status)
{
    if ((unsigned int)(status - 1) > 4)
        return 0;
    switch (table) {
    case 1:
        for (int i = 0; i < m_ageCount; i++) {
            if (id == m_ages[i].id) {
                m_ages[i].status = status;
                return 1;
            }
        }
        return 0;
    case 2:
        for (int i = 0; i < m_buildingCount; i++) {
            if (id == m_buildings[i].id) {
                m_buildings[i].status = status;
                return 1;
            }
        }
        return 0;
    case 3:
        for (int i = 0; i < m_unitCount; i++) {
            if (id == m_units[i].id) {
                m_units[i].status = status;
                return 1;
            }
        }
        return 0;
    case 4:
        for (int i = 0; i < m_researchCount; i++) {
            if (id == m_researches[i].id) {
                m_researches[i].status = status;
                return 1;
            }
        }
        return 0;
    }
    return 0;
}

// 0x853380
int TechTreeLayout::setBuildingRow(TechTreeBuilding *building, int age, int row)
{
    if (building != NULL && building->locationInAge == 0 && getAge(building) == age) {
        building->locationInAge = static_cast<unsigned char>(row) + 1;
        for (int i = 0; i < building->buildings.count; i++) {
            TechTreeBuilding *next = findBuilding(building->buildings.items[i]);
            if (next != NULL)
                setBuildingRow(next, age, row + 1);
        }
        return 1;
    }
    return 0;
}

// 0x8533f0
int TechTreeLayout::setResearchLine(TechTreeResearch *research, int line)
{
    if (research != NULL && research->verticalLine <= 0) {
        research->verticalLine = line;
        if (research->researches.count == 1) {
            TechTreeResearch *next = findResearch(research->researches.items[0]);
            setResearchLine(next, line);
        }
        return 1;
    }
    return 0;
}

// 0x853440
int TechTreeLayout::setResearchRow(TechTreeResearch *research, int age, int row)
{
    if (research != NULL && research->locationInAge < 1 && getAge(research) == age) {
        research->locationInAge = row + 1;
        for (int i = 0; i < research->researches.count; i++) {
            TechTreeResearch *next = findResearch(research->researches.items[i]);
            if (next != NULL)
                setResearchRow(next, age, row + 1);
        }
        return 1;
    }
    return 0;
}

// 0x8534c0
int TechTreeLayout::setUnitLine(TechTreeUnit *unit, int line)
{
    if (unit != NULL && unit->verticalLine <= 0) {
        unit->verticalLine = line;
        if (unit->units.count == 1) {
            TechTreeUnit *next = findUnit(unit->units.items[0]);
            setUnitLine(next, line);
        }
        return 1;
    }
    return 0;
}

// 0x853510
// TODO(decomp): the executable's loop reads the next unit's list through the
// one it just found (its `unit` is overwritten), and does not test it for
// null; kept.
int TechTreeLayout::setUnitRow(TechTreeUnit *unit, int age, int row)
{
    if (unit != NULL && unit->locationInAge < 1 && getAge(unit) == age) {
        unit->locationInAge = row + 1;
        if (unit->units.count > 0) {
            int offset = 0;
            do {
                unit = findUnit(*reinterpret_cast<int *>(reinterpret_cast<char *>(unit->units.items) + offset));
                setUnitRow(unit, age, row + 1);
                offset += 4;
            } while (unit->units.count != 0);
        }
        return 1;
    }
    return 0;
}

// 0x8556c0
// The status's range tested `<= 5`, the executable's constant
// (`< 6` gives the same value at 0.970): 1.0.
void TechTreeLayout::setAllStatuses(int status, int except)
{
    if (static_cast<unsigned int>(status - 1) <= 5) {
        for (int i = 0; i < m_ageCount; i++) {
            if (m_ages[i].status != except)
                m_ages[i].status = status;
        }
        for (int i = 0; i < m_buildingCount; i++) {
            if (m_buildings[i].status != except)
                m_buildings[i].status = status;
        }
        for (int i = 0; i < m_unitCount; i++) {
            if (m_units[i].status != except)
                m_units[i].status = status;
        }
        for (int i = 0; i < m_researchCount; i++) {
            if (m_researches[i].status != except)
                m_researches[i].status = status;
        }
    }
}

// 0x855780
int TechTreeLayout::placeResearchLine(TechTreeResearch *research)
{
    if (research != NULL && research->verticalLine <= 0) {
        setResearchLine(research, m_totalUnitTechGroups + 1);
        m_totalUnitTechGroups++;
        return 1;
    }
    return 0;
}

// 0x8557c0
int TechTreeLayout::placeUnitLine(TechTreeUnit *unit)
{
    if (unit != NULL && unit->verticalLine <= 0) {
        setUnitLine(unit, m_totalUnitTechGroups + 1);
        m_totalUnitTechGroups++;
        return 1;
    }
    return 0;
}

// 0x855800
int TechTreeLayout::setAgeStatus(TechTreeAge *age)
{
    if (age == NULL)
        return 0;
    age->lineMode = 1;
    return 1;
}

// 0x855820
int TechTreeLayout::placeAgeBuildings(TechTreeAge *age)
{
    if (age == NULL)
        return 0;
    for (int i = 0; i < age->buildings.count; i++) {
        TechTreeBuilding *building = findBuilding(age->buildings.items[i]);
        if (building != NULL) {
            building->lineMode = building->units.count > 0 || building->researches.count > 0
                    || building->buildings.count > 0
                ? 5
                : 6;
            countBuildingItems(building);
            placeBuildingRow(building, age);
            countBuildingRows(building);
        }
    }
    return 1;
}

// 0x8558b0
int TechTreeLayout::placeBuildingRow(TechTreeBuilding *building, TechTreeAge *age)
{
    if (building == NULL)
        return 0;
    if (building->locationInAge < 1) {
        for (int i = 0; i < building->common.slotsUsed; i++) {
            if (building->common.mode[i] == 1) {
                TechTreeBuilding *upper = findBuilding(building->common.unitResearch[i]);
                if (upper != NULL && getAge(upper) == age->id)
                    return 0;
            }
        }
        building->locationInAge = 1;
        if (building->buildings.count != 0) {
            for (int i = 0; i < building->buildings.count; i++) {
                TechTreeBuilding *next = findBuilding(building->buildings.items[i]);
                setBuildingRow(next, age->id, 1);
            }
        }
    }
    return 1;
}

// 0x855970
// 0.894 (with the age pointer, int counters and jumps out of
// the inner loops): the calls, tests and their order follow the
// executable's; the blocks of the inner loops and the frame's slots are laid
// out otherwise (layout only; three forms tried, a flag 0.895).
// 0.928 with the researches' count declared at the top of the
// age's block (declup.py, block): its frame slot follows.
int TechTreeLayout::countBuildingRows(TechTreeBuilding *building)
{
    if (building == NULL)
        return 0;
    for (int a = 0; a < m_ageCount; a++) {
        int researches = 0;
        TechTreeAge *age = &m_ages[a];
        int units = 0;
        for (int u = 0; u < building->units.count; u++) {
            TechTreeUnit *unit = findUnit(building->units.items[u]);
            if (unit != NULL && getAge(unit) == age->id) {
                for (int l = 0; l < 10; l++) {
                    if (unit->common.mode[l] == 2) {
                        TechTreeUnit *other = findUnit(unit->common.unitResearch[l]);
                        if (other != NULL && getAge(other) == age->id && other->upperBuilding == building->id)
                            goto nextUnit;
                    }
                }
                units++;
            }
        nextUnit:;
        }
        for (int r = 0; r < building->researches.count; r++) {
            TechTreeResearch *research = findResearch(building->researches.items[r]);
            if (research != NULL && getAge(research) == age->id) {
                for (int l = 0; l < 10; l++) {
                    if (research->common.mode[l] == 3) {
                        TechTreeResearch *other = findResearch(research->common.unitResearch[l]);
                        if (other != NULL && getAge(other) == age->id && other->upperBuilding == building->id)
                            goto nextResearch;
                    }
                }
                researches++;
            }
        nextResearch:;
        }
        building->unitsTechsFirst[a] = (char)researches + (char)units;
    }
    for (int a = 0; a < m_ageCount; a++) {
        int age = m_ages[a].id;
        for (int u = 0; u < building->units.count; u++) {
            TechTreeUnit *unit = findUnit(building->units.items[u]);
            if (unit != NULL && getAge(unit) == age) {
                TechTreeUnit *next = findUnit(getFirstUnit(unit));
                if (next != NULL) {
                    int nextAge = getAge(next);
                    for (int i = getAge(unit); i + 1 < nextAge; i++)
                        building->unitsTechsFirst[i]++;
                }
            }
        }
        for (int r = 0; r < building->researches.count; r++) {
            TechTreeResearch *research = findResearch(building->researches.items[r]);
            if (research != NULL && getAge(research) == age) {
                TechTreeResearch *next = findResearch(getFirstResearch(research));
                if (next != NULL) {
                    int nextAge = getAge(next);
                    for (int i = getAge(research); i + 1 < nextAge; i++)
                        building->unitsTechsFirst[i]++;
                }
            }
        }
    }
    return 1;
}

// 0x855c60
// Each research's line mode (+0x8) set to 4, as the executable
// does (not its status, +0x4: a behaviour fix).
int TechTreeLayout::placeAgeResearches(TechTreeAge *age)
{
    if (age == NULL)
        return 0;
    for (int i = 0; i < age->researches.count; i++) {
        TechTreeResearch *research = findResearch(age->researches.items[i]);
        if (research != NULL) {
            research->lineMode = 4;
            placeResearchLine(research);
        }
    }
    for (int i = 0; i < age->researches.count; i++) {
        TechTreeResearch *research = findResearch(age->researches.items[i]);
        if (research != NULL)
            placeResearchRow(research, age);
    }
    return 1;
}

// 0x855ce0
// Exact: the researches compared by their upper
// building (+0xc), as the executable does (not their line
// mode, +0x8: a behaviour fix), and the count tested before the loop.
int TechTreeLayout::placeResearchRow(TechTreeResearch *research, TechTreeAge *age)
{
    if (research == NULL)
        return 0;
    if (research->locationInAge < 1) {
        for (int i = 0; i < research->common.slotsUsed; i++) {
            if (research->common.mode[i] == 3) {
                TechTreeResearch *other = findResearch(research->common.unitResearch[i]);
                if (other != NULL && getAge(other) == age->id && getBuilding(other) == getBuilding(research)
                    && other->upperBuilding == research->upperBuilding)
                    return 0;
            }
        }
        research->locationInAge = 1;
        if (research->researches.count != 0) {
            for (int i = 0; i < research->researches.count; i++) {
                TechTreeResearch *next = findResearch(research->researches.items[i]);
                if (next != NULL && next->upperBuilding == research->upperBuilding)
                    setResearchRow(next, age->id, 1);
            }
        }
    }
    return 1;
}

// 0x855df0
int TechTreeLayout::placeAgeUnits(TechTreeAge *age)
{
    if (age == NULL)
        return 0;
    for (int i = 0; i < age->units.count; i++) {
        TechTreeUnit *unit = findUnit(age->units.items[i]);
        if (unit != NULL) {
            unit->lineMode = (unit->requiredResearch >> 31) + 3;
            placeUnitLine(unit);
        }
    }
    for (int i = 0; i < age->units.count; i++) {
        TechTreeUnit *unit = findUnit(age->units.items[i]);
        if (unit != NULL)
            placeUnitRow(unit, age);
    }
    return 1;
}

// 0x855e80
int TechTreeLayout::placeUnitRow(TechTreeUnit *unit, TechTreeAge *age)
{
    if (unit == NULL)
        return 0;
    if (unit->locationInAge < 1) {
        for (int i = 0; i < unit->common.slotsUsed; i++) {
            if (unit->common.mode[i] == 2) {
                TechTreeUnit *other = findUnit(unit->common.unitResearch[i]);
                if (other != NULL && getAge(other) == age->id && getBuilding(other) == getBuilding(unit)
                    && other->upperBuilding == unit->upperBuilding)
                    return 0;
            }
        }
        unit->locationInAge = 1;
        if (unit->units.count != 0) {
            for (int i = 0; i < unit->units.count; i++) {
                TechTreeUnit *next = findUnit(unit->units.items[i]);
                if (next->upperBuilding == unit->upperBuilding)
                    setUnitRow(next, age->id, 1);
            }
        }
    }
    return 1;
}

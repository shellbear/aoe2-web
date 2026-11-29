// terraintables.cpp: see terraintables.h.

#include "terraintables.h"

#include "Decomp/Placeholders.h"
#include "ani_obj.h"
#include "command.h"
#include "engine/filesystem/filepath.h"
#include "engine/resource/resourcename.h"
#include "engine/serialize/stream.h"
#include "engine/sound/soundmanager.h"
#include "game/ai/taiscript.h"
#include "game/game.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/gamescreen.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"
#include "map.h"
#include "masterobject.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
#include "tchat.h"
#include "view.h"

#include <stdlib.h>
#include <string.h>

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x8628e0
Trigger::Trigger(Result *result, Stream *stream, TriggerSystem *owner)
{
    m_state = 1;
    m_repeats = false;
    m_isObjective = false;
    m_order = 0;
    m_descriptionId = -1;
    m_conditions = NULL;
    m_conditionOrder = NULL;
    m_conditionCount = 0;
    m_effects = NULL;
    m_effectOrder = NULL;
    m_effectCount = 0;
    m_turns = 0;
    m_owner = owner;
    *result = stream->Read(&m_state, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_repeats, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_descriptionId, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_isObjective, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_order, 4);
    if (result->failure)
        return;
    if (g_triggerVersion >= 1.6) {
        *result = stream->Read(&m_turns, 4);
        if (result->failure)
            return;
    }
    *result = m_description.ReadIntSizeIncludesNullTerminator(stream);
    if (result->failure)
        return;
    *result = m_name.ReadIntSizeIncludesNullTerminator(stream);
    if (result->failure)
        return;
    *result = stream->Read(&m_effectCount, 4);
    if (result->failure)
        return;
    if (m_effectCount > 0) {
        m_effects = new TriggerEffect *[m_effectCount];
        m_effectOrder = new int[m_effectCount];
    }
    m_effectCapacity = m_effectCount;
    for (int i = 0; i < m_effectCount; i++) {
        m_effects[i] = new TriggerEffect(result, stream, m_owner->getEffectTable(), i);
        *result = (Result() = *result);
        if (result->failure)
            return;
    }
    if (g_triggerVersion >= 1.3) {
        for (int i = 0; i < m_effectCount; i++) {
            *result = stream->Read(&m_effectOrder[i], 4);
            if (result->failure)
                return;
        }
    } else {
        for (int i = 0; i < m_effectCount; i++)
            m_effectOrder[i] = i;
    }
    *result = stream->Read(&m_conditionCount, 4);
    if (result->failure)
        return;
    if (m_conditionCount > 0) {
        m_conditions = new TriggerCondition *[m_conditionCount];
        m_conditionOrder = new int[m_conditionCount];
    }
    m_conditionCapacity = m_conditionCount;
    for (int i = 0; i < m_conditionCount; i++) {
        m_conditions[i] = new TriggerCondition(result, stream, m_owner->getConditionTable(), i);
        *result = Result(*result);
        if (result->failure)
            return;
    }
    if (g_triggerVersion >= 1.3) {
        for (int i = 0; i < m_conditionCount; i++) {
            *result = stream->Read(&m_conditionOrder[i], 4);
            if (result->failure)
                return;
        }
    } else {
        for (int i = 0; i < m_conditionCount; i++)
            m_conditionOrder[i] = i;
    }
}

// 0x862fe0
Trigger::Trigger(TriggerSystem *owner)
{
    m_state = 1;
    m_repeats = false;
    m_isObjective = false;
    m_order = 0;
    m_descriptionId = -1;
    m_conditions = NULL;
    m_conditionOrder = NULL;
    m_conditionCount = 0;
    m_conditionCapacity = 0;
    m_effects = NULL;
    m_effectOrder = NULL;
    m_effectCount = 0;
    m_effectCapacity = 0;
    m_turns = 0;
    m_owner = owner;
}

// 0x8630c0
TriggerCondition::TriggerCondition(unsigned char **table, int index)
{
    m_table = table;
    m_index = index;
    m_type = 0;
    for (int i = 0; i < 18; i++)
        m_settings[i] = -1;
}

// 0x863100
TriggerCondition::TriggerCondition(Result *result, Stream *stream, unsigned char **table, int index)
{
    m_table = table;
    m_type = 0;
    m_index = index;
    for (int i = 0; i < 18; i++)
        m_settings[i] = -1;
    *result = stream->Read(&m_type, 4);
    if (result->failure)
        return;
    if (g_triggerVersion <= 1.0) {
        *result = stream->Read(m_settings, 0x34);
    } else {
        int size;
        *result = stream->Read(&size, 4);
        if (result->failure)
            return;
        *result = stream->Read(m_settings, size << 2);
        if (result->failure)
            return;
        for (; size < 18; size++)
            m_settings[size] = -1;
    }
}

// 0x863410
// The entries are made in turn, each read by its own constructor (with
// the same result); an entry's order numbers follow, or before 1.4 each
// entry's own index. TODO(decomp): the result is copied out and back after
// each entry, as the executable does.
TriggerSystem::TriggerSystem(Result *result, Stream *stream, World *world)
{
    m_entryCapacity = 0;
    m_entries = 0;
    m_entryNumbers = 0;
    m_entryCount = 0;
    m_world = world;
    m_tableA = NULL;
    m_tableB = NULL;
    m_elapsedTime = 0;
    m_objectivesChanged = false;
    makeTables();
    *result = stream->Read(&g_triggerVersion, 8);
    if (result->failure)
        return;
    if (g_triggerVersion >= 1.5) {
        *result = stream->Read(&m_objectivesChanged, 1);
        if (result->failure)
            return;
    }
    *result = stream->Read(&m_entryCount, 4);
    if (result->failure)
        return;
    if (m_entryCount > 0) {
        m_entries = new Trigger *[m_entryCount];
        m_entryNumbers = new int[m_entryCount];
    }
    m_entryCapacity = m_entryCount;
    for (int i = 0; i < m_entryCount; i++)
        m_entries[i] = NULL;
    for (int i = 0; i < m_entryCount; i++) {
        m_entries[i] = new Trigger(result, stream, this);
        *result = (Result() = *result);
        if (result->failure)
            return;
    }
    if (g_triggerVersion >= 1.4) {
        for (int i = 0; i < m_entryCount; i++) {
            *result = stream->Read(&m_entryNumbers[i], 4);
            if (result->failure)
                return;
        }
    } else {
        for (int i = 0; i < m_entryCount; i++)
            m_entryNumbers[i] = i;
    }
}

// 0x8638b0
TriggerSystem::TriggerSystem(World *world)
{
    m_entries = 0;
    m_entryNumbers = 0;
    m_entryCount = 0;
    m_entryCapacity = 0;
    m_world = world;
    m_tableA = NULL;
    m_tableB = NULL;
    m_elapsedTime = 0;
    m_objectivesChanged = false;
    makeTables();
    g_triggerVersion = 1.6;
}

// 0x863910
TriggerEffect::TriggerEffect(unsigned char **table, int index)
{
    m_table = table;
    m_index = index;
    m_type = 0;
    m_text = NULL;
    m_soundName = NULL;
    m_objects = NULL;
    for (int i = 0; i < 24; i++)
        m_settings[i] = -1;
}

// 0x863960
TriggerEffect::TriggerEffect(Result *result, Stream *stream, unsigned char **table, int index)
{
    m_table = table;
    m_index = index;
    m_type = 0;
    m_text = NULL;
    m_soundName = NULL;
    for (int i = 0; i < 24; i++)
        m_settings[i] = -1;
    *result = stream->Read(&m_type, 4);
    if (result->failure)
        return;
    if (g_triggerVersion <= 1.0) {
        *result = stream->Read(m_settings, 0x40);
        if (result->failure)
            return;
    } else {
        int size;
        *result = stream->Read(&size, 4);
        if (result->failure)
            return;
        *result = stream->Read(m_settings, size << 2);
        if (result->failure)
            return;
        for (; size < 24; size++)
            m_settings[size] = -1;
    }
    m_objects = NULL;
    int length;
    *result = stream->Read(&length, 4);
    if (result->failure)
        return;
    if (length > 0) {
        m_text = (char *)calloc(1, length);
        *result = stream->Read(m_text, length);
        if (result->failure)
            return;
    }
    *result = stream->Read(&length, 4);
    if (result->failure)
        return;
    if (length > 0) {
        m_soundName = (char *)calloc(1, length);
        *result = stream->Read(m_soundName, length);
        if (result->failure)
            return;
    }
    if (g_triggerVersion <= 1.1) {
        if (m_settings[kObjectCount] > -1) {
            addObject(m_settings[kObjectCount]);
            m_settings[kObjectCount] = 1;
        }
    } else if (m_settings[kObjectCount] > 0) {
        m_objects = new int[m_settings[kObjectCount]];
        *result = stream->Read(m_objects, m_settings[kObjectCount] << 2);
    }
}

// 0x863f50
Trigger::~Trigger()
{
    while (m_effectCount > 0)
        removeEffect(0);
    if (m_effectCapacity > 0) {
        delete[] m_effects;
        delete[] m_effectOrder;
    }
    while (m_conditionCount > 0)
        removeCondition(0);
    if (m_conditionCapacity > 0) {
        delete[] m_conditions;
        delete[] m_conditionOrder;
    }
}

// 0x864010
// TODO(decomp): each row is let go of with the scalar delete (of one
// byte), though makeTables makes it with new[], as the executable does.
TriggerSystem::~TriggerSystem()
{
    for (int i = 0; i < 21; i++)
        delete m_tableA[i];
    delete[] m_tableA;
    for (int i = 0; i < 37; i++)
        delete m_tableB[i];
    delete[] m_tableB;
    clearEntries();
    if (m_entryCapacity > 0) {
        delete[] m_entries;
        delete[] m_entryNumbers;
    }
}

// 0x864090
TriggerEffect::~TriggerEffect()
{
    if (m_soundName != NULL)
        free(m_soundName);
    m_soundName = NULL;
    if (m_text != NULL)
        free(m_text);
    m_text = NULL;
    if (m_objects != NULL)
        delete[] m_objects;
    m_objects = NULL;
}

// 0x864110
bool TriggerEffect::addObject(int id)
{
    if (m_table[m_type][kObjectCount] != 0 && g_game->world.get()->getObject(id) != NULL) {
        int count = 1;
        if (m_settings[kObjectCount] > 0)
            count = m_settings[kObjectCount] + 1;
        int *objects = new int[count];
        if (m_objects != NULL) {
            memcpy(objects, m_objects, m_settings[kObjectCount] << 2);
            delete[] m_objects;
        }
        objects[count - 1] = id;
        m_objects = objects;
        m_settings[kObjectCount] = count;
        return true;
    }
    return false;
}

// 0x8641b0
// 0.852 with the unused setting's branch first (ifflip).
// The unused setting's branch ending in `continue` gives the
// same code.
// 0.85 (two attempts): the calls, their arguments, the tests and the stores
// match in order; the executable keeps `valid` apart from `given` in a byte
// register and `alternative` in the frame, a register and frame layout this
// build allocates otherwise.
bool TriggerCondition::resolve(World *world, RGE_Static_Object **unitObject, RGE_Static_Object **nextObject,
                          WorldPlayer **player)
{
    bool alternative = false;
    RGE_Static_Object *first = NULL;
    RGE_Static_Object *second = NULL;
    WorldPlayer *owner = NULL;
    int alternatives = 0;
    if (m_type == 0)
        return false;
    for (int i = 0; i < 18; i++) {
        unsigned char use = m_table[m_type][i];
        if (use == 0) {
            m_settings[i] = -1;
        } else {
            int value = m_settings[i];
            bool given = value != -1;
            bool valid = given;
            if (given) {
                if (use == 2) {
                    alternative = true;
                    alternatives++;
                }
                if (world != NULL) {
                    switch (i) {
                    case kUnitObject:
                        first = world->getObject(value);
                        if (m_type != 6 && first == NULL)
                            valid = false;
                        break;
                    case kNextObject:
                        second = world->getObject(value);
                        if (m_type != 6 && second == NULL)
                            valid = false;
                        break;
                    case kPlayer:
                        if (value < (int)world->m_players.size()) {
                            owner = world->getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(value));
                            if (owner == NULL)
                                valid = false;
                        } else {
                            valid = false;
                        }
                        break;
                    case kAreaX1:
                    case kAreaX2:
                        if (value >= world->m_map->m_width)
                            valid = false;
                        break;
                    case kAreaY1:
                    case kAreaY2:
                        if (value >= world->m_map->m_height)
                            valid = false;
                        break;
                    }
                }
            } else if (use == 2) {
                continue;
            }
            if (!valid)
                return false;
        }
    }
    if (alternative && alternatives == 0)
        return false;
    if (unitObject != NULL)
        *unitObject = first;
    if (nextObject != NULL)
        *nextObject = second;
    if (player != NULL)
        *player = owner;
    return true;
}

// 0x864360
// 0.883 with the unused setting's branch first and the text and validity tests in the other sense (ifflip, ifflip2).
// An object list empty when it should be taken from the area: the source
// player's two lists are searched. When the source player is not given it
// is the first object's owner, stored in the setting, and looked up by its
// place in the world.
// 0.85 (two attempts): the calls, their arguments, the tests and the stores
// match in order; the rest is register and frame allocation, as 0x8641b0's,
// and the -1 test's tail, which the executable shares between its branches.
bool TriggerEffect::resolve(World *world, RGE_Static_Object **objects, int *count, RGE_Static_Object **location,
                          WorldPlayer **source, WorldPlayer **target)
{
    RGE_Static_Object *locationObject = NULL;
    WorldPlayer *sourcePlayer = NULL;
    WorldPlayer *targetPlayer = NULL;
    int alternatives = 0;
    int found = 0;
    bool alternative = false;
    String soundName(m_soundName);
    if (m_type == 0)
        return false;
    for (int i = 0; i < 24; i++) {
        unsigned char use = m_table[m_type][i];
        if (use == 0) {
            m_settings[i] = -1;
            if (i == kTextId) {
                if (m_text != NULL) {
                    free(m_text);
                    m_text = NULL;
                }
            } else if (i == kSound && m_soundName != NULL) {
                free(m_soundName);
                m_soundName = NULL;
            }
        } else {
            int &setting = m_settings[i];
            int value = setting;
            bool valid = true;
            if (value == -1) {
                if (i != kTextId) {
                    if (i == kSound) {
                        if (soundName.Length() <= 0)
                            valid = false;
                    } else if (i != kSourcePlayer) {
                        valid = false;
                    }
                } else {
                    if (m_text == NULL)
                        valid = false;
                }
            }
            if (!valid) {
                if (use != 2)
                    return false;
            } else {
                if (use == 2) {
                    alternative = true;
                    alternatives++;
                }
                if (world != NULL) {
                    switch (i) {
                    case kObjectCount:
                        for (int j = 0; j < setting; j++) {
                            valid = false;
                            RGE_Static_Object *object = world->getObject(m_objects[j]);
                            if (object != NULL) {
                                if (objects != NULL)
                                    objects[found] = object;
                                found++;
                                valid = true;
                            }
                        }
                        break;
                    case kLocationObject:
                        locationObject = world->getObject(value);
                        if (locationObject == NULL)
                            valid = false;
                        break;
                    case kSourcePlayer:
                        if (value == -1) {
                            if (objects == NULL) {
                                valid = false;
                            } else {
                                setting = objects[*count]->m_owner->m_index;
                                if ((unsigned int)setting < world->m_players.size())
                                    sourcePlayer = world->m_players[setting].get();
                                else {
                                    sourcePlayer = NULL;
                                    valid = false;
                                }
                            }
                        } else {
                            sourcePlayer = world->getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(value));
                            if (sourcePlayer == NULL)
                                valid = false;
                        }
                        break;
                    case kTargetPlayer:
                        targetPlayer = world->getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(value));
                        if (targetPlayer == NULL)
                            valid = false;
                        break;
                    case kLocationX:
                        if (value >= world->m_map->m_width)
                            valid = false;
                        break;
                    case kLocationY:
                        if (value >= world->m_map->m_height)
                            valid = false;
                        break;
                    }
                }
                if (!valid)
                    return false;
            }
        }
    }
    if (alternative && alternatives == 0)
        return false;
    if (location != NULL)
        *location = locationObject;
    if (source != NULL)
        *source = sourcePlayer;
    if (target != NULL)
        *target = targetPlayer;
    if (m_table[m_type][kObjectCount] != 0 && found == 0 && objects != NULL && source != NULL && sourcePlayer != NULL) {
        found = sourcePlayer->m_objects->count(m_settings[kUnitObject], m_settings[kObjectGroup], 2,
                                               m_settings[kAreaX1], m_settings[kAreaY1], m_settings[kAreaX2],
                                               m_settings[kAreaY2], m_settings[kObjectType], objects);
        found += sourcePlayer->m_sleepingObjects->count(m_settings[kUnitObject], m_settings[kObjectGroup], 2,
                                                        m_settings[kAreaX1], m_settings[kAreaY1], m_settings[kAreaX2],
                                                        m_settings[kAreaY2], m_settings[kObjectType],
                                                        objects + found);
    }
    if (count != NULL)
        *count = found;
    return true;
}

// 0x864740
bool Trigger::isValid()
{
    if (m_effectCount == 0 && m_conditionCount == 0)
        return false;
    for (int i = 0; i < m_effectCount; i++) {
        if (!m_effects[i]->resolve(m_owner->m_world, NULL, NULL, NULL, NULL, NULL))
            return false;
    }
    for (int i = 0; i < m_conditionCount; i++) {
        if (!m_conditions[i]->resolve(m_owner->m_world, NULL, NULL, NULL))
            return false;
    }
    return true;
}

// 0x8647b0
void TriggerCondition::reset()
{
    m_type = 0;
    for (int i = 0; i < 18; i++)
        m_settings[i] = -1;
}

// 0x8647e0
void TriggerEffect::reset()
{
    m_type = 0;
    for (int i = 0; i < 24; i++)
        m_settings[i] = -1;
    if (m_text != NULL) {
        free(m_text);
        m_text = NULL;
    }
    if (m_soundName != NULL) {
        free(m_soundName);
        m_soundName = NULL;
    }
    clearObjects();
}

// 0x864840
void TriggerEffect::clearObjects()
{
    if (m_objects != NULL)
        delete[] m_objects;
    m_objects = NULL;
    m_settings[kObjectCount] = -1;
}

// 0x864870
bool Trigger::removeCondition(int index)
{
    if (index >= m_conditionCount || index < 0)
        return false;
    if (m_conditions[index] != NULL)
        delete m_conditions[index];
    for (int i = index; i < m_conditionCount - 1; i++)
        m_conditions[i] = m_conditions[i + 1];
    int place = m_conditionCount;
    for (int i = 0; i < m_conditionCount; i++) {
        if (m_conditionOrder[i] == index) {
            place = i;
            break;
        }
    }
    for (; place < m_conditionCount - 1; place++)
        m_conditionOrder[place] = m_conditionOrder[place + 1];
    m_conditionCount--;
    for (int i = 0; i < m_conditionCount; i++) {
        if (m_conditionOrder[i] >= index)
            m_conditionOrder[i]--;
    }
    return true;
}

// 0x864940
bool Trigger::removeEffect(int index)
{
    if (index >= m_effectCount || index < 0)
        return false;
    if (m_effects[index] != NULL)
        delete m_effects[index];
    if (m_effectCount == 1) {
        m_effects[0] = NULL;
        m_effectCount = 0;
        return true;
    }
    int i = index;
    for (; i < m_effectCount - 1; i++)
        m_effects[i] = m_effects[i + 1];
    m_effects[i] = NULL;
    int place = m_effectCount;
    for (int j = 0; j < m_effectCount; j++) {
        if (m_effectOrder[j] == index) {
            place = j;
            break;
        }
    }
    for (; place < m_effectCount - 1; place++)
        m_effectOrder[place] = m_effectOrder[place + 1];
    m_effectOrder[place] = 0;
    m_effectCount--;
    for (int j = 0; j < m_effectCount; j++) {
        if (m_effectOrder[j] >= index)
            m_effectOrder[j]--;
    }
    return true;
}

// 0x864a40
void TriggerSystem::removeEntry(int index)
{
    if (index >= m_entryCount || index < 0)
        return;
    if (m_entries[index] != NULL)
        delete m_entries[index];
    for (int i = index; i < m_entryCount - 1; i++)
        m_entries[i] = m_entries[i + 1];
    int place = m_entryCount;
    for (int i = 0; i < m_entryCount; i++) {
        if (m_entryNumbers[i] == index) {
            place = i;
            break;
        }
    }
    for (; place < m_entryCount - 1; place++)
        m_entryNumbers[place] = m_entryNumbers[place + 1];
    m_entryCount--;
    for (int i = 0; i < m_entryCount; i++) {
        if (m_entryNumbers[i] >= index)
            m_entryNumbers[i]--;
    }
    for (int i = 0; i < m_entryCount; i++) {
        if (m_entries[i] != NULL)
            m_entries[i]->triggerRemoved(index);
    }
}

// 0x864b20
void TriggerSystem::clearEntries()
{
    for (int i = 0; i < m_entryCount; i++) {
        if (m_entries[i] != NULL)
            delete m_entries[i];
    }
    m_entryCount = 0;
}

// 0x864b70
bool TriggerEffect::getArea(int *x1, int *y1, int *x2, int *y2)
{
    if (m_table[m_type][kAreaX1] == 0)
        return false;
    *x1 = m_settings[kAreaX1];
    *y1 = m_settings[kAreaY1];
    *x2 = m_settings[kAreaX2];
    *y2 = m_settings[kAreaY2];
    return true;
}

// 0x864bc0
TriggerCondition *Trigger::getCondition(int index)
{
    if (index < m_conditionCount && index >= 0)
        return m_conditions[index];
    return NULL;
}

// 0x864be0
void Trigger::getDescription(const char **text, int *textId)
{
    *text = m_description.m_Data;
    *textId = m_descriptionId;
}

// 0x864c00
bool Trigger::isObjective()
{
    return m_isObjective;
}

// 0x864c10
TriggerEffect *Trigger::getEffect(int index)
{
    if (index < m_effectCount && index >= 0)
        return m_effects[index];
    return NULL;
}

// 0x864c30
int Trigger::getEffectCount()
{
    return m_effectCount;
}

// 0x864c40
int *Trigger::getEffectOrder()
{
    return m_effectOrder;
}

// 0x864c50
bool TriggerCondition::getSetting(int setting, int *value)
{
    if (m_table[m_type][setting] == 0)
        return false;
    *value = m_settings[setting];
    return true;
}

// 0x864c80
int TriggerEffect::getSetting(int setting, int *value)
{
    if (m_table[m_type][setting] == 0)
        return 0;
    *value = m_settings[setting];
    return 1;
}

// 0x864cb0
bool TriggerEffect::getLocation(int *x, int *y)
{
    if (m_table[m_type][kLocationX] == 0)
        return false;
    *x = m_settings[kLocationX];
    *y = m_settings[kLocationY];
    return true;
}

// 0x864cf0
void Trigger::getName(const char **name)
{
    *name = m_name.m_Data;
}

// 0x864d00
const char *TriggerSystem::nextObjective(bool *done)
{
    const char *text;
    int textId;
    int index = m_listedIndex;
    for (;;) {
        for (; index < m_entryCount; m_listedIndex = ++index) {
            Trigger *entry = getEntry(index);
            if (entry->isObjective() && (entry->getState() == 1 || entry->getState() == 2)) {
                if (entry->getOrder() == m_listedOrder) {
                    *done = entry->getState() == 2;
                    entry->getDescription(&text, &textId);
                    const char *localized = g_game->getStringText(textId);
                    m_listedIndex++;
                    if (localized != NULL && *localized != '\0')
                        return localized;
                    return text;
                }
                if (entry->getOrder() > m_listedOrder && entry->getOrder() < m_nextOrder)
                    m_nextOrder = entry->getOrder();
            }
        }
        if (m_nextOrder == 999999)
            return NULL;
        m_listedOrder = m_nextOrder;
        index = 0;
        m_nextOrder = 999999;
        m_listedIndex = 0;
    }
}

// 0x864df0
bool TriggerEffect::getObjects(int **objects, int *count)
{
    if (m_table[m_type][kObjectCount] == 0)
        return false;
    *objects = m_objects;
    *count = m_settings[kObjectCount];
    return true;
}

// 0x864e30
bool TriggerEffect::getSound(char **soundName, int *sound)
{
    if (m_table[m_type][kSound] == 0)
        return false;
    *soundName = m_soundName;
    *sound = m_settings[kSound];
    return true;
}

// 0x864e70
bool TriggerEffect::getText(char **text, int *textId)
{
    if (m_table[m_type][kTextId] == 0)
        return false;
    *text = m_text;
    *textId = m_settings[kTextId];
    return true;
}

// 0x864eb0
Trigger *TriggerSystem::getEntry(int index)
{
    if (index < m_entryCount && index >= 0)
        return m_entries[index];
    return NULL;
}

// copyBytes (engine/strings/strings.h) as the executable expands it at the
// first copy of the three lists' growth below (lever at: the
// wrapper forced inline, copyBytes plain inline inside it: all three exact).
static __forceinline void copyBytesExpanded(char *destination, const char *source, unsigned int count)
{
    copyBytes(destination, source, count);
}

// 0x864ee0
// The executable inlines copyBytes at the first copy (the lists) and calls
// its out-of-line copy (0x42ca30, as memcpy here) at the second.
TriggerCondition *Trigger::addCondition(int unused)
{
    TriggerCondition *condition = new TriggerCondition(m_owner->getConditionTable(), m_conditionCount);
    if (condition != NULL) {
        if (m_conditionCount >= m_conditionCapacity) {
            TriggerCondition **conditions = new TriggerCondition *[m_conditionCount + 10];
            int *order = new int[m_conditionCount + 10];
            if (m_conditionCapacity > 0) {
                copyBytesExpanded((char *)conditions, (const char *)m_conditions, m_conditionCapacity * 4);
                memcpy(order, m_conditionOrder, m_conditionCapacity << 2);
                delete[] m_conditions;
                delete[] m_conditionOrder;
            }
            m_conditionOrder = order;
            m_conditions = conditions;
            m_conditionCapacity = m_conditionCount + 10;
        }
        m_conditions[m_conditionCount] = condition;
        m_conditionOrder[m_conditionCount] = m_conditionCount;
        m_conditionCount++;
    }
    return condition;
}

// 0x865040
// The executable inlines copyBytes at the first copy (the lists) and calls
// its out-of-line copy (0x42ca30, as memcpy here) at the second.
TriggerEffect *Trigger::addEffect(int unused)
{
    TriggerEffect *effect = new TriggerEffect(m_owner->getEffectTable(), m_effectCount);
    if (effect != NULL) {
        if (m_effectCount >= m_effectCapacity) {
            TriggerEffect **effects = new TriggerEffect *[m_effectCount + 10];
            int *order = new int[m_effectCount + 10];
            if (m_effectCapacity > 0) {
                copyBytesExpanded((char *)effects, (const char *)m_effects, m_effectCapacity * 4);
                memcpy(order, m_effectOrder, m_effectCapacity << 2);
                delete[] m_effects;
                delete[] m_effectOrder;
            }
            m_effectOrder = order;
            m_effects = effects;
            m_effectCapacity = m_effectCount + 10;
        }
        m_effects[m_effectCount] = effect;
        m_effectOrder[m_effectCount] = m_effectCount;
        m_effectCount++;
    }
    return effect;
}

// 0x8651a0
// The executable inlines copyBytes at the first copy (the lists) and calls
// its out-of-line copy (0x42ca30, as memcpy here) at the second.
Trigger *TriggerSystem::addEntry()
{
    Trigger *entry = new Trigger(this);
    if (entry != NULL) {
        if (m_entryCount >= m_entryCapacity) {
            Trigger **entries = new Trigger *[m_entryCount + 10];
            int *numbers = new int[m_entryCount + 10];
            if (m_entryCapacity > 0) {
                copyBytesExpanded((char *)entries, (const char *)m_entries, m_entryCapacity * 4);
                memcpy(numbers, m_entryNumbers, m_entryCapacity << 2);
                delete[] m_entries;
                delete[] m_entryNumbers;
            }
            m_entryNumbers = numbers;
            m_entries = entries;
            m_entryCapacity = m_entryCount + 10;
        }
        m_entries[m_entryCount] = entry;
        m_entryNumbers[m_entryCount] = m_entryCount;
        m_entryCount++;
    }
    return entry;
}

// 0x8652f0
int Trigger::moveCondition(int from, int to)
{
    if (from >= 0 && from < m_conditionCount && to >= 0 && to < m_conditionCount) {
        if (to < from) {
            int moved = m_conditionOrder[from];
            for (; to < from; from--)
                m_conditionOrder[from] = m_conditionOrder[from - 1];
            m_conditionOrder[to] = moved;
            return 1;
        }
        if (from < to) {
            int moved = m_conditionOrder[from];
            for (; from < to; from++)
                m_conditionOrder[from] = m_conditionOrder[from + 1];
            m_conditionOrder[to] = moved;
            return 1;
        }
    }
    return 0;
}

// 0x865380
int Trigger::moveEffect(int from, int to)
{
    if (from >= 0 && from < m_effectCount && to >= 0 && to < m_effectCount) {
        if (to < from) {
            int moved = m_effectOrder[from];
            for (; to < from; from--)
                m_effectOrder[from] = m_effectOrder[from - 1];
            m_effectOrder[to] = moved;
            return 1;
        }
        if (from < to) {
            int moved = m_effectOrder[from];
            for (; from < to; from++)
                m_effectOrder[from] = m_effectOrder[from + 1];
            m_effectOrder[to] = moved;
            return 1;
        }
    }
    return 0;
}

// 0x865410
void TriggerSystem::startObjectives()
{
    m_listedOrder = 0;
    m_listedIndex = 0;
    m_nextOrder = 999999;
}

// 0x865430
int TriggerSystem::moveEntry(int from, int to)
{
    if (from >= 0 && from < m_entryCount && to >= 0 && to < m_entryCount) {
        if (to < from) {
            int moved = m_entryNumbers[from];
            for (; to < from; from--)
                m_entryNumbers[from] = m_entryNumbers[from - 1];
            m_entryNumbers[to] = moved;
            return 1;
        }
        if (from < to) {
            int moved = m_entryNumbers[from];
            for (; from < to; from++)
                m_entryNumbers[from] = m_entryNumbers[from + 1];
            m_entryNumbers[to] = moved;
            return 1;
        }
    }
    return 0;
}

// 0x8654c0
Result Trigger::save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_state, 4));
    RESULT_CHECK(outfile->Write(&m_repeats, 1));
    RESULT_CHECK(outfile->Write(&m_descriptionId, 4));
    RESULT_CHECK(outfile->Write(&m_isObjective, 1));
    RESULT_CHECK(outfile->Write(&m_order, 4));
    RESULT_CHECK(outfile->Write(&m_turns, 4));
    RESULT_CHECK(m_description.WriteIntSizeIncludesNullTerminator(outfile));
    RESULT_CHECK(m_name.WriteIntSizeIncludesNullTerminator(outfile));
    RESULT_CHECK(outfile->Write(&m_effectCount, 4));
    for (int i = 0; i < m_effectCount; i++)
        RESULT_CHECK(m_effects[i]->save(outfile));
    for (int i = 0; i < m_effectCount; i++)
        RESULT_CHECK(outfile->Write(&m_effectOrder[i], 4));
    RESULT_CHECK(outfile->Write(&m_conditionCount, 4));
    for (int i = 0; i < m_conditionCount; i++)
        RESULT_CHECK(m_conditions[i]->save(outfile));
    for (int i = 0; i < m_conditionCount; i++)
        RESULT_CHECK(outfile->Write(&m_conditionOrder[i], 4));
    return Result();
}

// 0x865ab0
Result TriggerCondition::save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_type, 4));
    int size = 0x12;
    RESULT_CHECK(outfile->Write(&size, 4));
    RESULT_CHECK(outfile->Write(m_settings, 0x48));
    return Result("", 0);
}

// 0x865ce0
Result TriggerSystem::save(Stream *outfile)
{
    g_triggerVersion = 1.6;
    RESULT_CHECK(outfile->Write(&g_triggerVersion, 8));
    RESULT_CHECK(outfile->Write(&m_objectivesChanged, 1));
    RESULT_CHECK(outfile->Write(&m_entryCount, 4));
    for (int i = 0; i < m_entryCount; i++)
        RESULT_CHECK(m_entries[i]->save(outfile));
    for (int i = 0; i < m_entryCount; i++)
        RESULT_CHECK(outfile->Write(&m_entryNumbers[i], 4));
    return Result();
}

// 0x8660b0
Result TriggerEffect::save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_type, 4));
    int size = 0x18;
    RESULT_CHECK(outfile->Write(&size, 4));
    RESULT_CHECK(outfile->Write(m_settings, 0x60));
    int length = m_text != NULL ? (int)strlen(m_text) + 1 : 0;
    RESULT_CHECK(outfile->Write(&length, 4));
    if (length > 0)
        RESULT_CHECK(outfile->Write(m_text, length));
    length = m_soundName != NULL ? (int)strlen(m_soundName) + 1 : 0;
    RESULT_CHECK(outfile->Write(&length, 4));
    if (length > 0)
        RESULT_CHECK(outfile->Write(m_soundName, length));
    if (m_objects != NULL)
        RESULT_CHECK(outfile->Write(m_objects, m_settings[kObjectCount] * 4));
    return Result("", 0);
}

// 0x866460
bool TriggerEffect::setArea(int x1, int y1, int x2, int y2)
{
    if (m_table[m_type][kAreaX1] == 0)
        return false;
    m_settings[kAreaX1] = x1;
    m_settings[kAreaY1] = y1;
    m_settings[kAreaX2] = x2;
    m_settings[kAreaY2] = y2;
    return true;
}

// 0x8664a0
void Trigger::setDescription(const char *text, int textId)
{
    m_description = text;
    m_descriptionId = textId;
}

// 0x8664c0
bool TriggerCondition::setSetting(int setting, int value)
{
    if (m_table[m_type][setting] == 0)
        return false;
    m_settings[setting] = value;
    return true;
}

// 0x8664f0
bool TriggerEffect::setSetting(int setting, int value)
{
    if (m_table[m_type][setting] != 0 && setting != kObjectCount && setting != kLocationX &&
        setting != kLocationY && setting != kAreaX1 && setting != kAreaY1 && setting != kAreaX2 &&
        setting != kAreaY2 && setting != kSound && setting != kTextId) {
        m_settings[setting] = value;
        return true;
    }
    return false;
}

// 0x866550
bool TriggerEffect::setLocation(int x, int y)
{
    if (m_table[m_type][kLocationX] == 0)
        return false;
    m_settings[kLocationX] = x;
    m_settings[kLocationY] = y;
    return true;
}

// 0x866580
void Trigger::setName(const char *name)
{
    m_name = name;
}

// 0x866590
bool TriggerEffect::setSound(const char *soundName, int sound)
{
    if (m_table[m_type][kSound] == 0)
        return false;
    assignText(&m_soundName, soundName);
    m_settings[kSound] = sound;
    return true;
}

// 0x8665d0
void Trigger::setState(int state)
{
    if (m_state != state) {
        m_state = state;
        if (m_isObjective && !m_owner->m_objectivesChanged) {
            g_game->notify(0x8a, -1, -1, -1, 0);
            m_owner->m_objectivesChanged = true;
        }
    }
}

// 0x866620
bool TriggerEffect::setText(const char *text, int textId)
{
    if (m_table[m_type][kTextId] == 0)
        return false;
    assignText(&m_text, text);
    m_settings[kTextId] = textId;
    return true;
}

// 0x866660
// The entries set after the tables are cleared, in the executable's order.
void TriggerSystem::makeTables()
{
    m_tableA = new unsigned char *[21];
    m_tableB = new unsigned char *[37];
    for (int i = 0; i < 21; i++) {
        m_tableA[i] = new unsigned char[18];
        for (int j = 0; j < 18; j++)
            m_tableA[i][j] = 0;
    }
    for (int i = 0; i < 37; i++) {
        m_tableB[i] = new unsigned char[24];
        for (int j = 0; j < 24; j++)
            m_tableB[i][j] = 0;
    }
    m_tableA[1][2] = 1;
    m_tableA[1][9] = 1;
    m_tableA[1][10] = 1;
    m_tableA[1][11] = 1;
    m_tableA[1][12] = 1;
    m_tableA[1][16] = 2;
    m_tableA[2][2] = 1;
    m_tableA[2][3] = 1;
    m_tableA[2][16] = 2;
    m_tableA[3][4] = 2;
    m_tableA[3][13] = 2;
    m_tableA[3][14] = 2;
    m_tableA[3][0] = 1;
    m_tableA[3][5] = 1;
    m_tableA[4][4] = 2;
    m_tableA[4][13] = 2;
    m_tableA[4][14] = 2;
    m_tableA[4][0] = 1;
    m_tableA[4][5] = 1;
    m_tableA[4][9] = 2;
    m_tableA[4][10] = 2;
    m_tableA[4][11] = 2;
    m_tableA[4][12] = 2;
    m_tableA[5][5] = 1;
    m_tableA[5][4] = 2;
    m_tableA[5][13] = 2;
    m_tableA[5][14] = 2;
    m_tableA[5][0] = 1;
    m_tableA[5][9] = 1;
    m_tableA[5][10] = 1;
    m_tableA[5][11] = 1;
    m_tableA[5][12] = 1;
    m_tableA[5][16] = 2;
    m_tableA[6][2] = 1;
    m_tableA[6][16] = 2;
    m_tableA[7][2] = 1;
    m_tableA[7][5] = 1;
    m_tableA[7][16] = 2;
    m_tableA[8][1] = 1;
    m_tableA[8][0] = 1;
    m_tableA[8][5] = 1;
    m_tableA[8][16] = 2;
    m_tableA[9][6] = 1;
    m_tableA[9][5] = 1;
    m_tableA[9][16] = 2;
    m_tableA[10][7] = 1;
    m_tableA[10][16] = 2;
    m_tableA[11][2] = 1;
    m_tableA[11][16] = 2;
    m_tableA[12][15] = 1;
    m_tableA[12][16] = 2;
    m_tableA[13][5] = 1;
    m_tableA[13][16] = 2;
    m_tableA[14][2] = 1;
    m_tableA[14][3] = 2;
    m_tableA[14][4] = 2;
    m_tableA[14][13] = 2;
    m_tableA[14][14] = 2;
    m_tableA[14][16] = 2;
    m_tableA[15][2] = 1;
    m_tableA[16][2] = 1;
    m_tableA[17][6] = 1;
    m_tableA[17][5] = 1;
    m_tableA[17][16] = 2;
    m_tableA[18][2] = 1;
    m_tableA[18][16] = 2;
    m_tableA[18][0] = 1;
    m_tableA[19][0] = 1;
    m_tableA[19][16] = 2;
    m_tableA[20][0] = 1;
    m_tableB[1][7] = 1;
    m_tableB[1][8] = 1;
    m_tableB[1][3] = 1;
    m_tableB[2][7] = 1;
    m_tableB[2][9] = 1;
    m_tableB[3][7] = 1;
    m_tableB[3][10] = 2;
    m_tableB[3][11] = 2;
    m_tableB[20][10] = 2;
    m_tableB[20][11] = 2;
    m_tableB[20][12] = 1;
    m_tableB[20][22] = 2;
    m_tableB[21][22] = 2;
    m_tableB[4][7] = 1;
    m_tableB[4][11] = 1;
    m_tableB[5][7] = 1;
    m_tableB[5][8] = 1;
    m_tableB[5][2] = 1;
    m_tableB[5][1] = 1;
    m_tableB[6][4] = 1;
    m_tableB[7][4] = 1;
    m_tableB[8][13] = 1;
    m_tableB[9][13] = 1;
    m_tableB[10][7] = 1;
    m_tableB[10][0] = 1;
    m_tableB[11][7] = 1;
    m_tableB[11][6] = 1;
    m_tableB[11][14] = 1;
    m_tableB[11][15] = 1;
    m_tableB[12][4] = 2;
    m_tableB[12][7] = 2;
    m_tableB[12][16] = 2;
    m_tableB[12][17] = 2;
    m_tableB[12][18] = 2;
    m_tableB[12][19] = 2;
    m_tableB[12][6] = 2;
    m_tableB[12][20] = 2;
    m_tableB[12][21] = 2;
    m_tableB[12][5] = 2;
    m_tableB[12][14] = 2;
    m_tableB[12][15] = 2;
    m_tableB[13][7] = 1;
    m_tableB[14][4] = 2;
    m_tableB[14][7] = 2;
    m_tableB[14][16] = 2;
    m_tableB[14][17] = 2;
    m_tableB[14][18] = 2;
    m_tableB[14][19] = 2;
    m_tableB[14][6] = 2;
    m_tableB[14][20] = 2;
    m_tableB[14][21] = 2;
    m_tableB[15][4] = 2;
    m_tableB[15][7] = 2;
    m_tableB[15][16] = 2;
    m_tableB[15][17] = 2;
    m_tableB[15][18] = 2;
    m_tableB[15][19] = 2;
    m_tableB[15][6] = 2;
    m_tableB[15][20] = 2;
    m_tableB[15][21] = 2;
    m_tableB[16][14] = 1;
    m_tableB[16][15] = 1;
    m_tableB[16][7] = 1;
    m_tableB[17][4] = 2;
    m_tableB[17][14] = 1;
    m_tableB[17][15] = 1;
    m_tableB[17][7] = 2;
    m_tableB[17][16] = 2;
    m_tableB[17][17] = 2;
    m_tableB[17][18] = 2;
    m_tableB[17][19] = 2;
    m_tableB[17][6] = 2;
    m_tableB[17][20] = 2;
    m_tableB[17][21] = 2;
    m_tableB[18][4] = 2;
    m_tableB[18][8] = 1;
    m_tableB[18][7] = 2;
    m_tableB[18][16] = 2;
    m_tableB[18][17] = 2;
    m_tableB[18][18] = 2;
    m_tableB[18][19] = 2;
    m_tableB[18][6] = 2;
    m_tableB[18][20] = 2;
    m_tableB[18][21] = 2;
    m_tableB[19][7] = 1;
    m_tableB[19][4] = 2;
    m_tableB[19][14] = 2;
    m_tableB[19][15] = 2;
    m_tableB[19][16] = 2;
    m_tableB[19][17] = 2;
    m_tableB[19][18] = 2;
    m_tableB[19][19] = 2;
    m_tableB[19][6] = 2;
    m_tableB[19][20] = 2;
    m_tableB[19][21] = 2;
    m_tableB[30][7] = 1;
    m_tableB[30][4] = 2;
    m_tableB[30][14] = 2;
    m_tableB[30][15] = 2;
    m_tableB[30][16] = 2;
    m_tableB[30][17] = 2;
    m_tableB[30][18] = 2;
    m_tableB[30][19] = 2;
    m_tableB[30][6] = 2;
    m_tableB[30][20] = 2;
    m_tableB[30][21] = 2;
    m_tableB[22][4] = 2;
    m_tableB[22][7] = 2;
    m_tableB[22][16] = 2;
    m_tableB[22][17] = 2;
    m_tableB[22][18] = 2;
    m_tableB[22][19] = 2;
    m_tableB[22][6] = 2;
    m_tableB[22][20] = 2;
    m_tableB[22][21] = 2;
    m_tableB[24][4] = 2;
    m_tableB[24][7] = 2;
    m_tableB[24][16] = 2;
    m_tableB[24][17] = 2;
    m_tableB[24][18] = 2;
    m_tableB[24][19] = 2;
    m_tableB[24][6] = 2;
    m_tableB[24][20] = 2;
    m_tableB[24][21] = 2;
    m_tableB[24][1] = 2;
    m_tableB[25][7] = 1;
    m_tableB[25][6] = 1;
    m_tableB[25][14] = 1;
    m_tableB[25][15] = 1;
    m_tableB[26][6] = 2;
    m_tableB[26][7] = 2;
    m_tableB[26][4] = 2;
    m_tableB[26][10] = 1;
    m_tableB[26][16] = 2;
    m_tableB[26][17] = 2;
    m_tableB[26][18] = 2;
    m_tableB[26][19] = 2;
    m_tableB[27][4] = 2;
    m_tableB[27][7] = 2;
    m_tableB[27][16] = 2;
    m_tableB[27][17] = 2;
    m_tableB[27][18] = 2;
    m_tableB[27][19] = 2;
    m_tableB[27][6] = 2;
    m_tableB[27][20] = 2;
    m_tableB[27][21] = 2;
    m_tableB[27][1] = 1;
    m_tableB[28][4] = 2;
    m_tableB[28][7] = 2;
    m_tableB[28][16] = 2;
    m_tableB[28][17] = 2;
    m_tableB[28][18] = 2;
    m_tableB[28][19] = 2;
    m_tableB[28][6] = 2;
    m_tableB[28][20] = 2;
    m_tableB[28][21] = 2;
    m_tableB[28][1] = 1;
    m_tableB[29][4] = 2;
    m_tableB[29][7] = 2;
    m_tableB[29][16] = 2;
    m_tableB[29][17] = 2;
    m_tableB[29][18] = 2;
    m_tableB[29][19] = 2;
    m_tableB[29][6] = 2;
    m_tableB[29][20] = 2;
    m_tableB[29][21] = 2;
    m_tableB[31][4] = 2;
    m_tableB[31][7] = 2;
    m_tableB[31][16] = 2;
    m_tableB[31][17] = 2;
    m_tableB[31][18] = 2;
    m_tableB[31][19] = 2;
    m_tableB[31][6] = 2;
    m_tableB[31][20] = 2;
    m_tableB[31][21] = 2;
    m_tableB[31][1] = 1;
    m_tableB[32][4] = 2;
    m_tableB[32][7] = 2;
    m_tableB[32][16] = 2;
    m_tableB[32][17] = 2;
    m_tableB[32][18] = 2;
    m_tableB[32][19] = 2;
    m_tableB[32][6] = 2;
    m_tableB[32][20] = 2;
    m_tableB[32][21] = 2;
    m_tableB[32][1] = 1;
    m_tableB[33][4] = 2;
    m_tableB[33][7] = 2;
    m_tableB[33][16] = 2;
    m_tableB[33][17] = 2;
    m_tableB[33][18] = 2;
    m_tableB[33][19] = 2;
    m_tableB[33][6] = 2;
    m_tableB[33][20] = 2;
    m_tableB[33][21] = 2;
    m_tableB[33][1] = 1;
    m_tableB[34][4] = 2;
    m_tableB[34][7] = 2;
    m_tableB[34][16] = 2;
    m_tableB[34][17] = 2;
    m_tableB[34][18] = 2;
    m_tableB[34][19] = 2;
    m_tableB[34][6] = 2;
    m_tableB[34][20] = 2;
    m_tableB[34][21] = 2;
    m_tableB[34][1] = 1;
    m_tableB[35][4] = 2;
    m_tableB[35][7] = 2;
    m_tableB[35][16] = 2;
    m_tableB[35][17] = 2;
    m_tableB[35][18] = 2;
    m_tableB[35][19] = 2;
    m_tableB[35][6] = 2;
    m_tableB[35][20] = 2;
    m_tableB[35][21] = 2;
    m_tableB[35][5] = 2;
    m_tableB[35][14] = 2;
    m_tableB[35][15] = 2;
    m_tableB[36][4] = 2;
    m_tableB[36][7] = 2;
    m_tableB[36][16] = 2;
    m_tableB[36][17] = 2;
    m_tableB[36][18] = 2;
    m_tableB[36][19] = 2;
    m_tableB[36][6] = 2;
    m_tableB[36][20] = 2;
    m_tableB[36][21] = 2;
    m_tableB[36][23] = 2;
}

// 0x867390
void Trigger::triggerRemoved(int index)
{
    for (int i = 0; i < m_effectCount; i++)
        m_effects[i]->triggerRemoved(index);
}

// 0x8673c0
void TriggerEffect::triggerRemoved(int index)
{
    if (m_type == 8 || m_type == 9) {
        if (m_settings[kTrigger] == index)
            m_settings[kTrigger] = -1;
        if (m_settings[kTrigger] > index)
            m_settings[kTrigger]--;
    }
}

// 0x8673f0
void Trigger::update(int steps)
{
    if (m_state != 1)
        return;
    m_turns += steps;
    int i = 0;
    for (; i < m_conditionCount; i++) {
        int met = m_conditions[i]->evaluate(m_turns, m_owner->m_world);
        if (met == 0)
            break;
        if (met == 2) {
            m_state = 3;
            if (m_isObjective && !m_owner->m_objectivesChanged) {
                g_game->notify(0x8a, -1, -1, -1, 0);
                m_owner->m_objectivesChanged = true;
            }
            break;
        }
    }
    if (i != m_conditionCount)
        return;
    for (int j = 0; j < m_effectCount; j++)
        m_effects[j]->execute(m_owner->m_world);
    m_turns = 0;
    if (!m_repeats) {
        m_state = 2;
        if (m_isObjective && !m_owner->m_objectivesChanged) {
            g_game->notify(0x8a, -1, -1, -1, 0);
            m_owner->m_objectivesChanged = true;
        }
    }
}

// 0x8674e0
// Trigger.cpp's one random draw: the chance condition (line 0x112).
// TODO(decomp): a condition that cannot be used gives 2, which the setting
// kInverted turns into 1; the case of an object's target ends as met even when
// none of the three numbers is its master's.
unsigned char TriggerCondition::evaluate(int turns, World *world)
{
    RGE_Static_Object *unitObject;
    RGE_Static_Object *nextObject;
    WorldPlayer *player;
    unsigned char met = 0;
    if (!resolve(world, &unitObject, &nextObject, &player)) {
        met = 2;
    } else {
        switch (m_type) {
        case 1: {
            int x = (int)unitObject->m_x;
            int y = (int)unitObject->m_y;
            if (x >= m_settings[kAreaX1] && y >= m_settings[kAreaY1] && x <= m_settings[kAreaX2]
                && y <= m_settings[kAreaY2])
                met = 1;
            break;
        }
        case 2: {
            int dx = (int)(unitObject->m_x - nextObject->m_x);
            int dy = (int)(unitObject->m_y - nextObject->m_y);
            int reach = (int)(unitObject->m_master->m_radiusX + nextObject->m_master->m_radiusX) + 2;
            if (dx >= -reach && dy >= -reach && dx <= reach && dy <= reach)
                met = 1;
            break;
        }
        case 3: {
            int alive = player->m_objects->count(m_settings[kObjectList], m_settings[kObjectGroup], 2, -1, -1, -1, -1,
                                                 m_settings[kObjectType], NULL);
            alive += player->m_sleepingObjects->count(m_settings[kObjectList], m_settings[kObjectGroup], 2, -1, -1, -1,
                                                      -1, m_settings[kObjectType], NULL);
            met = alive >= m_settings[kQuantity];
            break;
        }
        case 4: {
            int alive = player->m_objects->count(m_settings[kObjectList], m_settings[kObjectGroup], 2,
                                                 m_settings[kAreaX1], m_settings[kAreaY1], m_settings[kAreaX2],
                                                 m_settings[kAreaY2], m_settings[kObjectType], NULL);
            alive += player->m_sleepingObjects->count(m_settings[kObjectList], m_settings[kObjectGroup], 2,
                                                      m_settings[kAreaX1], m_settings[kAreaY1], m_settings[kAreaX2],
                                                      m_settings[kAreaY2], m_settings[kObjectType], NULL);
            met = alive <= m_settings[kQuantity];
            break;
        }
        case 5: {
            int alive = player->m_objects->count(m_settings[kObjectList], m_settings[kObjectGroup], 2,
                                                 m_settings[kAreaX1], m_settings[kAreaY1], m_settings[kAreaX2],
                                                 m_settings[kAreaY2], m_settings[kObjectType], NULL);
            alive += player->m_sleepingObjects->count(m_settings[kObjectList], m_settings[kObjectGroup], 2,
                                                      m_settings[kAreaX1], m_settings[kAreaY1], m_settings[kAreaX2],
                                                      m_settings[kAreaY2], m_settings[kObjectType], NULL);
            met = alive >= m_settings[kQuantity];
            break;
        }
        case 6:
            if (unitObject == NULL)
                met = 1;
            break;
        case 7:
            if (unitObject->m_owner == player)
                met = 1;
            break;
        case 8:
            if (player->m_attributes[m_settings[kAttribute]] >= (float)m_settings[kQuantity])
                met = 1;
            break;
        case 9:
            if (player->m_techTree->getTechState((short)m_settings[kTechnology]) == 3)
                met = 1;
            break;
        case 10:
            met = turns >= m_settings[kTimer];
            break;
        case 11: {
            int kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
            if (kind != 1 && g_game->getViewedPlayer()->isSelected(unitObject))
                met = 1;
            break;
        }
        case 12: {
            int kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
            if (kind != 1 && getAISignal(m_settings[kAiSignal]))
                met = 1;
            break;
        }
        case 13:
            met = player->m_gameStatus == 2;
            break;
        case 14: {
            RGE_Static_Object *target = unitObject->getActionTarget();
            if (target == NULL)
                break;
            if (nextObject != NULL && nextObject == target) {
                met = 1;
                break;
            }
            if (m_settings[kObjectList] >= 0 && target->m_master->m_id == m_settings[kObjectList]) {
                met = 1;
                break;
            }
            if (m_settings[kObjectGroup] >= 0 && target->m_master->m_id == m_settings[kObjectGroup]) {
                met = 1;
                break;
            }
            if (m_settings[kObjectType] >= 0 && target->m_master->m_id == m_settings[kObjectType]) {
                met = 1;
                break;
            }
            met = 1;
            break;
        }
        case 15: {
            int kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
            if (kind != 1 && g_game->getMainView() != 0 && unitObject != NULL
                && reinterpret_cast<RGE_View *>(g_game->getMainView())->isDrawn(unitObject->m_id, false))
                met = 1;
            break;
        }
        case 16: {
            int kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
            if (kind != 1 && g_game->getMainView() != 0 && unitObject != NULL
                && !reinterpret_cast<RGE_View *>(g_game->getMainView())->isDrawn(unitObject->m_id, false))
                met = 1;
            break;
        }
        case 17:
            if (player->m_techTree->getTechState((short)m_settings[kTechnology]) == 2)
                met = 1;
            break;
        case 18:
            if (unitObject->m_carried != NULL && unitObject->m_carried->m_count >= m_settings[kQuantity])
                met = 1;
            break;
        case 19:
        {
            int level = g_game->getGameOptions().pointer->getDifficulty().pointer->m_id;
            met = level >= m_settings[kQuantity];
            break;
        }
        case 20:
            met = debug_rand(__FILE__, __LINE__) % 100 < m_settings[kQuantity]; // :274
            break;
        default:
            met = 2;
            break;
        }
    }
    if (m_settings[kInverted] == 1)
        return met != 1;
    return met;
}

// 0x867b00
void TriggerSystem::update()
{
    m_elapsedTime = m_world->m_worldTimeDeltaSeconds + m_elapsedTime;
    if (m_elapsedTime > 1.0f) {
        int steps = (int)m_elapsedTime;
        m_elapsedTime = m_elapsedTime - (float)steps;
        for (int i = 0; i < m_entryCount; i++)
            m_entries[i]->update(steps);
    }
}

// 0x867b60
// 0.942 with case 3's text call made in each branch (lever u).
// Two ternaries in the other sense (ifflip).
// TODO(decomp): the case of showing a text (3) goes on into the case of a
// sound (4), as the executable does; a sound that is not there is called
// without a test; the case 36's stance goes through a float. The cases stand
// in the executable's order of their code (19, 30, then 20 on; 32, 31, 33, 29).
// 0.94: the calls, arguments, tests and stores match in order; the frame's
// slots differ (the executable shares its temporaries' slots with the
// players') and case 3's text is evaluated before the pushes.
bool TriggerEffect::execute(World *world)
{
    RGE_Static_Object *location = NULL;
    WorldPlayer *source = NULL;
    int locked = world->m_allianceLocked;
    WorldPlayer *target = NULL;
    int count = 0;
    world->m_allianceLocked = 0;
    RGE_Static_Object *objects[10000];
    if (resolve(world, objects, &count, &location, &source, &target)) {
        switch (m_type) {
        case 1:
            source->setDiplomacy(target->m_index, m_settings[kDiplomacy]);
            break;
        case 2:
            source->m_techTree->research((short)m_settings[kTechnology]);
            break;
        case 3:
            if (source == g_game->getViewedPlayer()) {
                if (m_settings[kTextId] >= 0)
                    g_chat->addMessage(NULL, g_game->getStringText(m_settings[kTextId]), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
                else
                    g_chat->addMessage(NULL, m_text, g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
            }
        // fall through
        case 4:
            if (source == g_game->getViewedPlayer() && g_soundManager != NULL) {
                ref_ptr<Sound> sound;
                if (m_soundName != NULL) {
                    {
                        String fileName("%s.wav", m_soundName);
                        sound = g_soundManager->createStreamingSound(
                            ResourceName(FilePath(StoragePoint::LOC_SCENARIO_SOUNDS, fileName)), 1, 1);
                        if (!sound.pointer->isBufferLoaded()) {
                            fileName = String("%s.mp3", m_soundName);
                            sound = g_soundManager->createStreamingSound(
                                ResourceName(FilePath(StoragePoint::LOC_SCENARIO_SOUNDS, fileName)), 1, 1);
                        }
                    }
                    if (sound.pointer != NULL)
                        sound.pointer->start();
                }
            }
            break;
        case 5:
            source->tributeResource(target->m_index, m_settings[kResource], (float)m_settings[kQuantity], 0, 0.0f);
            break;
        case 6:
            for (int i = 0; i < count; i++)
                objects[i]->setGateLocked(0);
            break;
        case 7:
            for (int i = 0; i < count; i++)
                objects[i]->setGateLocked(1);
            break;
        case 8:
            world->m_triggerSystem->getEntry(m_settings[kTrigger])->setState(1);
            break;
        case 9:
            world->m_triggerSystem->getEntry(m_settings[kTrigger])->setState(0);
            break;
        case 10:
            source->signalAIEvent(m_settings[kAiGoal]);
            break;
        case 11: {
            RGE_Master_Static_Object *master = source->m_masterObjects[m_settings[kUnitObject]];
            if (master == NULL)
                break;
            float x = (float)m_settings[kLocationX];
            float y = (float)m_settings[kLocationY];
            if (master->m_radiusX != 1.0f && master->m_radiusX != 2.0f)
                x += 0.5f;
            if (master->m_radiusY != 1.0f && master->m_radiusY != 2.0f)
                y += 0.5f;
            if (master->checkPlacement(source, x, y, NULL, 0, 1, 0, 0, 1, 1, NULL, 0) == 0)
                source->createObject(m_settings[kUnitObject], x, y, 0.0f, 1);
            break;
        }
        case 12:
            for (int i = 0; i < count; i++) {
                if (objects[i]->m_master->m_masterType != 60)
                    objects[i]->interactWith(location, (float)m_settings[kLocationX], (float)m_settings[kLocationY], 0.0f);
            }
            break;
        case 13:
            source->win();
            break;
        case 14:
            for (int i = 0; i < count; i++)
                objects[i]->kill();
            break;
        case 15:
            for (int i = 0; i < count; i++)
                objects[i]->flagForDeletion();
            break;
        case 16:
            source->scrollViewTo((float)m_settings[kLocationX], (float)m_settings[kLocationY]);
            break;
        case 17:
            for (int i = 0; i < count; i++) {
                float x = (float)m_settings[kLocationX];
                float y = (float)m_settings[kLocationY];
                RGE_Static_Object *object = objects[i];
                unsigned char type = object->m_master->m_masterType;
                if (type == 80) {
                    if (object->m_carried != NULL) {
                        for (int j = object->m_carried->m_count - 1; j >= 0; j--)
                            static_cast<TRIBE_Building_Object *>(object)->ejectObject(object->m_carried->m_objects[j],
                                                                                      x, y);
                    }
                } else if (type == 70) {
                    object->unloadAt(1, x, y, 0.0f);
                }
            }
            break;
        case 18:
            for (int i = 0; i < count; i++) {
                objects[i]->changeOwner(target);
                if (target == g_baseGame->getViewedPlayer()
                    && (objects[i]->m_master->m_masterType != 80
                        || static_cast<TRIBE_Building_Object *>(objects[i])->m_headBuilding == NULL)) {
                    g_gameSoundEffectsManager->cueSound(0x26, 0, 0);
                    RGE_View *view = reinterpret_cast<RGE_View *>(g_game->getMainView());
                    if (view != NULL)
                        view->flashObject(objects[i]->m_id, 0x5dc, 2, 4);
                }
            }
            break;
        case 19: {
            float x = (float)m_settings[kLocationX];
            float y = (float)m_settings[kLocationY];
            world->m_commands->sendPatrol(objects, (short)count, 1, &x, &y);
            break;
        }
        case 30: {
            float x = (float)m_settings[kLocationX];
            float y = (float)m_settings[kLocationY];
            world->m_commands->sendAttackMove(objects, (short)count, 1, &x, &y);
            break;
        }
        case 20:
            if (g_gameScreen != NULL) {
                const char *text = m_settings[kTextId] >= 0 ? g_game->getStringText(m_settings[kTextId]) : m_text;
                unsigned int line = (unsigned int)m_settings[kLine] <= 2 ? m_settings[kLine] : 0;
                g_gameScreen->showInstructions(text, m_soundName, m_settings[kDisplayTime], line);
            }
            break;
        case 21:
            if (g_gameScreen != NULL)
                g_gameScreen->clearInstructions((unsigned int)m_settings[kLine] > 2 ? 0 : m_settings[kLine]);
            break;
        case 22:
            for (int i = 0; i < count; i++) {
                if (objects[i]->m_master->m_masterType != 60 && objects[i]->getUnitAI() != NULL) {
                    objects[i]->getUnitAI()->stopActing(1);
                    objects[i]->getUnitAI()->setState(3);
                }
            }
            break;
        case 23:
            g_registryOptions->setNumberOption(2, 1);
            if (g_gameScreen != NULL)
                g_gameScreen->showAdvancedButtons();
            break;
        case 24:
            for (int i = 0; i < count; i++) {
                objects[i]->m_hitPoints -= (float)m_settings[kQuantity];
                if (objects[i]->m_hitPoints < 1.0f)
                    objects[i]->m_hitPoints = 0.0f;
                if (objects[i]->m_master->m_masterType == 80
                    && static_cast<TRIBE_Building_Object *>(objects[i])->m_isVisibilityFollowed != 0)
                    static_cast<TRIBE_Building_Object *>(objects[i])->setVisibilityFollowed(0);
            }
            break;
        case 25: {
            RGE_Master_Static_Object *master = source->m_masterObjects[m_settings[kUnitObject]];
            if (master == NULL)
                break;
            float x = (float)m_settings[kLocationX];
            float y = (float)m_settings[kLocationY];
            if (master->m_radiusX != 1.0f && master->m_radiusX != 2.0f)
                x += 0.5f;
            if (master->m_radiusY != 1.0f && master->m_radiusY != 2.0f)
                y += 0.5f;
            if (master->checkPlacement(source, x, y, NULL, 0, 1, 0, 0, 1, 1, NULL, 0) == 0)
                source->createObject(m_settings[kUnitObject], x, y, 0.0f, 0);
            break;
        }
        case 26:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                unsigned char type = object->m_master->m_masterType;
                if (type == 70 || type == 80) {
                    static_cast<TRIBE_Combat_Object *>(object)->useOwnMaster();
                    RGE_Master_Static_Object *master = object->m_master;
                    master->m_nameStringId = m_settings[kTextId];
                    master->setName(String(m_text));
                }
            }
            break;
        case 27:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                unsigned char type = object->m_master->m_masterType;
                if (type == 70 || type == 80) {
                    static_cast<TRIBE_Combat_Object *>(object)->useOwnMaster();
                    RGE_Master_Static_Object *master = object->m_master;
                    short before = master->m_hitPoints;
                    short after = before + (short)m_settings[kQuantity];
                    master->m_hitPoints = after;
                    object->m_hitPoints = (float)after * object->m_hitPoints / (float)before;
                }
            }
            break;
        case 28:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                unsigned char type = object->m_master->m_masterType;
                if (type == 70 || type == 80) {
                    static_cast<TRIBE_Combat_Object *>(object)->useOwnMaster();
                    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(object->m_master);
                    RGE_Armor_Attack *attacks = master->m_attacks;
                    for (int j = 0; j < master->m_attackCount; j++) {
                        if (attacks[j].type == 3 || attacks[j].type == 4)
                            attacks[j].amount += (short)m_settings[kQuantity];
                    }
                }
            }
            break;
        case 32:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                unsigned char type = object->m_master->m_masterType;
                if (type == 70 || type == 80) {
                    object->unexploreTerrain(object->m_owner, 0, -1, 0);
                    static_cast<TRIBE_Combat_Object *>(object)->useOwnMaster();
                    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(object->m_master);
                    float maxRange = (float)m_settings[kQuantity] + master->m_maxRange;
                    master->m_maxRange = maxRange;
                    float searchRadius = (float)m_settings[kQuantity] + master->m_searchRadius;
                    master->m_searchRadius = searchRadius;
                    float lineOfSight = (float)m_settings[kQuantity] + master->m_lineOfSight;
                    master->m_lineOfSight = lineOfSight;
                    if (maxRange < 1.0f)
                        master->m_maxRange = 1.0f;
                    else if (maxRange > 21.0f)
                        master->m_maxRange = 21.0f;
                    if (searchRadius < 1.0f)
                        master->m_searchRadius = 1.0f;
                    else if (searchRadius > 21.0f)
                        master->m_searchRadius = 21.0f;
                    if (lineOfSight < 1.0f)
                        master->m_lineOfSight = 1.0f;
                    else if (lineOfSight > 21.0f)
                        master->m_lineOfSight = 21.0f;
                    object->exploreTerrain(object->m_owner, 0, -1, 0);
                }
            }
            break;
        case 31:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                unsigned char type = object->m_master->m_masterType;
                if (type == 70 || type == 80) {
                    static_cast<TRIBE_Combat_Object *>(object)->useOwnMaster();
                    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(object->m_master);
                    RGE_Armor_Attack *armors = master->m_armors;
                    for (int j = 0; j < master->m_armorCount; j++) {
                        if (armors[j].type == 3 || armors[j].type == 4) {
                            int amount = armors[j].amount + m_settings[kQuantity];
                            if (amount < -0x8000)
                                amount = -0x8000;
                            else if (amount > 0x7fff)
                                amount = 0x7fff;
                            armors[j].amount = (short)amount;
                        }
                    }
                }
            }
            break;
        case 33:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                if (object->m_master->m_masterType == 70) {
                    static_cast<TRIBE_Combat_Object *>(object)->useOwnMaster();
                    RGE_Master_Animated_Object *master = static_cast<RGE_Master_Animated_Object *>(object->m_master);
                    float before = master->m_speed;
                    float speed = ((float)m_settings[kQuantity] / 10.0f + 1.0f) * before;
                    master->m_speed = speed;
                    if (speed < 0.5f) {
                        master->m_speed = 0.5f;
                        speed = 0.5f;
                    } else if (speed > 4.5f) {
                        master->m_speed = 4.5f;
                        speed = 4.5f;
                    }
                    RGE_Animated_Object *animated = static_cast<RGE_Animated_Object *>(object);
                    animated->m_currentSpeed = speed * animated->m_currentSpeed / before;
                }
            }
            break;
        case 29:
            for (int i = 0; i < count; i++) {
                if (objects[i]->m_master->m_masterType != 60 && objects[i]->getUnitAI() != NULL)
                    objects[i]->getUnitAI()->stopActing(1);
            }
            break;
        case 34:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                unsigned char type = object->m_master->m_masterType;
                if (type == 70 || type == 80) {
                    static_cast<TRIBE_Combat_Object *>(object)->useOwnMaster();
                    float most = (float)object->m_master->m_hitPoints;
                    float points = (float)m_settings[kQuantity] + object->m_hitPoints;
                    object->m_hitPoints = most < points ? most : points;
                }
            }
            break;
        case 35:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                RGE_Master_Static_Object *master = object->m_master;
                if (master->m_masterType != 60) {
                    float x = (float)m_settings[kLocationX];
                    float y = (float)m_settings[kLocationY];
                    if (master->checkPlacement(source, x, y, NULL, 0, 1, 0, 0, 1, 1, NULL, 0) == 0) {
                        object->new_location(x, y, 0.0f);
                        object->getUnitAI()->m_stateX = x;
                        object->getUnitAI()->m_stateY = y;
                    }
                }
            }
            break;
        case 36:
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                float stance = (float)m_settings[kStance];
                if (object->getUnitAI() != NULL)
                    object->getUnitAI()->setState((unsigned char)(int)stance);
            }
            break;
        }
    }
    world->m_allianceLocked = locked;
    return true;
}

// See terraintables.h (at 0x4c8a90, folded).
unsigned char **TriggerSystem::getConditionTable()
{
    return m_tableA;
}

// See terraintables.h (at 0x477430, folded).
unsigned char **TriggerSystem::getEffectTable()
{
    return m_tableB;
}

// See terraintables.h (at 0x43eaf0, folded).
int TriggerSystem::getEntryCount()
{
    return m_entryCount;
}

// See terraintables.h (at 0x43e990, folded).
int *TriggerSystem::getEntryNumbers()
{
    return m_entryNumbers;
}

// See terraintables.h (at 0x43c0d0, folded).
int Trigger::getState()
{
    return m_state;
}

// See terraintables.h (at 0x4c8a90, folded).
int Trigger::getOrder()
{
    return m_order;
}

// 0x864ed0 (folded with charNode's slot 1, the same getter)
bool Trigger::getRepeats()
{
    return m_repeats;
}

// See terraintables.h (at 0x4c8aa0, folded).
void Trigger::setOrder(int order)
{
    m_order = order;
}

// See terraintables.h (at 0x46b500, folded).
void Trigger::setRepeats(bool repeats)
{
    m_repeats = repeats;
}

// See terraintables.h (at 0x802ff0, folded).
void Trigger::setObjective(bool objective)
{
    m_isObjective = objective;
}

// See terraintables.h (at 0x46af60, folded).
int Trigger::getConditionCount()
{
    return m_conditionCount;
}

// See terraintables.h (at 0x42c680, folded).
int *Trigger::getConditionOrder()
{
    return m_conditionOrder;
}

// See terraintables.h (at 0x4833c0, folded).
int TriggerCondition::getType()
{
    return m_type;
}

// See terraintables.h (at 0x4c8ac0, folded).
void TriggerCondition::setType(int type)
{
    m_type = type;
}

// See terraintables.h (at 0x4c8a90, folded).
int TriggerCondition::getIndex()
{
    return m_index;
}

// See terraintables.h (at 0x4833c0, folded).
int TriggerEffect::getType()
{
    return m_type;
}

// See terraintables.h (at 0x4c8ac0, folded).
void TriggerEffect::setType(int type)
{
    m_type = type;
}

// See terraintables.h (at 0x4c8a90, folded).
int TriggerEffect::getIndex()
{
    return m_index;
}

// tact_art.cpp: TRIBE_Action_Artifact (tribeactions.h; the file's name is provisional). Partly reconstructed: the constructors, the destructor out of line,
// slots 7, 10 to 13 and 23, the taker found and the artifact given; not
// yet slot 5 (the save).

#include "game/ai/actions/tribeactions.h"

#include "Decomp/Placeholders.h"

#include "game/ai/actions/rgeactions.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/taimdmd.h"
#include "game/basegame.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "engine/reflect/pending.h"
#include "obj_list.h"
#include "tchat.h"
#include "tvw_dmap.h"
#include "view.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "map.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "task.h"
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

// 0x4b2210
TRIBE_Action_Artifact::TRIBE_Action_Artifact(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0x6b;
    m_task = task;
    m_targetZ = z;
}

// 0x4b22a0
TRIBE_Action_Artifact::TRIBE_Action_Artifact(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x6b;
    m_task = task;
    setTarget(target);
}

// The compiler's in the executable (0x4a5a70 deleting, folded); written out
// of line for the browser's virtual table.
TRIBE_Action_Artifact::~TRIBE_Action_Artifact()
{
}

// 0x4b2320
TRIBE_Action_Artifact::TRIBE_Action_Artifact(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (*result)
        m_actionType = 0x6b;
}

// 0x4b23a0
void TRIBE_Action_Artifact::giveTo(WorldPlayer *player)
{
    giveArtifact(m_object, player, 1);
}

// 0x4b23c0
// 0.962 (the frame's clamps written as the value
// then capped, the low one as `left < 0 ? 0 : left`): the calls, their arguments and the tests follow the executable's
// (its call to itself is not matched by name); slot 43's z goes as an int
// here (see below), and the clamps of the tiles' frame are laid out apart.
void TRIBE_Action_Artifact::giveArtifact(RGE_Static_Object *artifact, WorldPlayer *player, int taken)
{
    artifact->stop();
    artifact->changeOwner(player);
    if (player->isComputer() && player->m_ai != NULL)
        player->m_ai->m_informationAI.seeObject(artifact, 0);
    if (player == g_game->getViewedPlayer()) {
        RGE_View *view = reinterpret_cast<RGE_View *>(g_game->getMainView());
        if (view != NULL)
            view->flashObject(artifact->m_id, 1500, 2, 4);
        if (taken && artifact->m_master->m_objectClass == 0x3a) {
            g_gameSoundEffectsManager->cueSound(0x25, 0, 0);
            TRIBE_Diamond_Map_View *map = reinterpret_cast<TRIBE_Diamond_Map_View *>(g_game->getMapView());
            if (map != NULL)
                map->markFlare(artifact, 1);
            if (g_registryOptions->getNumberOption(11) && g_chat != NULL) {
                short master = artifact->m_master->m_id;
                int text;
                if (master == 0x252)
                    text = 0x9129;
                else if (master == 0x2c1)
                    text = 0x9123;
                else if (master == 0x131)
                    text = 0x9124;
                else if (master == 0x424)
                    text = 0x9130;
                else
                    text = (master == 0x476) * 2 + 0x912f;
                g_chat->addMessage(NULL, g_game->getStringText(text), g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
            }
        }
    }
    if (artifact->m_master->m_objectClass == 0x3a && artifact->m_owner->isComputer()) {
        RGE_Static_Object *centre = artifact->m_owner->m_objects->findObject(
            0x6d, artifact->m_owner->m_livestockOnlyToTC ? -1 : 0x44, artifact->m_x, artifact->m_y, 1, 2, NULL);
        if (centre != NULL
            || (centre = artifact->m_owner->m_objects->findObject(0x26d, -1, artifact->m_x, artifact->m_y, 1, 0, NULL))
                   != NULL)
            artifact->moveTo(NULL, centre->m_x, centre->m_y, centre->m_z);
    }
    if (artifact->m_master->m_objectClass == 0x3a) {
        int left = (int)artifact->m_x - 3;
        int right = (int)artifact->m_x + 3;
        int top = (int)artifact->m_y + 3;
        int bottom = (int)artifact->m_y - 3;
        RGE_Map *map = artifact->m_owner->m_world->m_map;
        int minY = bottom >= 0 ? bottom : 0;
        int maxX = right;
        if (maxX >= map->m_width)
            maxX = map->m_width - 1;
        int maxY = top;
        if (maxY >= map->m_height)
            maxY = map->m_height - 1;
        for (int x = left < 0 ? 0 : left; x <= maxX; x++) {
            for (int y = minY; y <= maxY; y++) {
                if (artifact->m_owner->m_visibleMap->get_visible(x, y) == 0xf) {
                    RGE_Tile *tile = &map->m_tileRows[y][x];
                    for (int i = 0; i < tile->m_objectCount; i++) {
                        RGE_Static_Object *object = tile->m_objectArray[i];
                        if (object->m_master->m_objectClass == 0x3a && object->m_owner->m_index == 0
                            && object->m_state == 2)
                            giveArtifact(object, player, 0);
                    }
                }
            }
        }
    }
}

// 0x4b2720
// 0.937: the calls, tests and stores match in order; the rest is frame
// slots (the executable keeps the shorts of the place in the low halves of
// reused slots) (layout only).
// The tiles within its master's radius and 3 more: each object on them of a
// combat master (class 70) alive (state 2), of a player not Gaia and not
// out of the game, and of none of the classes that do not take one (1,
// 0x3c, 0x2a, 0xb, 0xe, 0x1e, 0x3a, 3, 0x34, 0x1b, 0x27, 0x31, 0x25),
// counted for its player, with the nearest distance of each player's. For
// a relic (class 0x3a), a player that can carry one (attribute 0x61) counts
// 100 more for each; its holder's own such unit keeps it (none), and a
// holder's unit with no carrier near keeps it too.
WorldPlayer *TRIBE_Action_Artifact::findTaker()
{
    RGE_Static_Object *object = m_object;
    short range = (short)object->m_master->m_radiusX + 3;
    short x = (short)object->m_x;
    short xFrom = x - range;
    short y = (short)object->m_y;
    short yFrom = y - range;
    short yTo = y + range;
    short xTo = x + range;
    int holder = object->m_owner->m_index;
    RGE_Map *map = object->m_owner->m_world->m_map;
    int playerCount = (short)object->m_owner->m_world->m_players.size();
    int counts[9];
    float nearest[9];
    if (playerCount > 0) {
        for (int i = 0; i < playerCount; i++)
            counts[i] = 0;
        for (int i = 0; i < playerCount; i++)
            nearest[i] = 999.0f;
    }
    short xStart = xFrom >= 0 ? xFrom : 0;
    short xEnd = xTo < map->m_width ? xTo : (short)(map->m_width - 1);
    short yEnd = yTo < map->m_height ? yTo : (short)(map->m_height - 1);
    int holderNear = 0;
    int carrierNear = 0;
    for (short row = yFrom >= 0 ? yFrom : 0; row <= yEnd; row++) {
        for (short column = xStart; column <= xEnd; column++) {
            for (int i = 0; i < map->m_tileRows[row][column].m_objectCount; i++) {
                RGE_Static_Object *unit = map->m_tileRows[row][column].m_objectArray[i];
                WorldPlayerBase *owner = unit->m_owner;
                int player = owner->m_index;
                if (player < 0 || unit->m_master->m_masterType != 70 || player == 0 || owner->m_gameStatus != 0)
                    continue;
                short unitClass = unit->m_master->m_objectClass;
                if (unitClass == 1 || unitClass == 0x3c || unitClass == 0x2a || unitClass == 0xb ||
                    unitClass == 0xe || unitClass == 0x1e || unitClass == 0x3a || unitClass == 3 ||
                    unitClass == 0x34 || unitClass == 0x1b || unitClass == 0x27 || unitClass == 0x31 ||
                    unitClass == 0x25 || unit->m_state != 2)
                    continue;
                int carrier = 0;
                if (m_object->m_master->m_objectClass == 0x3a && owner->m_attributes[0x61] > 0.0f)
                    carrier = 1;
                if (player == holder) {
                    if (carrier)
                        return NULL;
                    holderNear = 1;
                }
                counts[player]++;
                if (carrier) {
                    carrierNear = 1;
                    counts[player] += 100;
                }
                float distance = unit->distance_to(m_object);
                if (distance < nearest[player])
                    nearest[player] = distance;
            }
        }
    }
    if (holderNear && !carrierNear)
        return NULL;
    int found = -1;
    short players = 0;
    for (int i = 1; i < playerCount; i++) {
        if (counts[i] > 0 && g_game->getPlayer(i)->m_gameStatus == 0) {
            players++;
            found = i;
        }
    }
    if (players == 0)
        return NULL;
    if (players == 1) {
        if (found > 0)
            return m_object->m_owner->m_world->m_players[found].get();
    }
    else if (players > 1) {
        if (!carrierNear) {
            float best = 999.0f;
            found = -1;
            for (int i = 1; i < playerCount; i++) {
                if (nearest[i] < best && g_game->getPlayer(i)->m_gameStatus == 0) {
                    best = nearest[i];
                    found = i;
                }
            }
            if (found > 0)
                return m_object->m_owner->m_world->m_players[found].get();
        }
        else {
            found = -1;
            int most = 0;
            for (int i = 1; i < playerCount; i++) {
                if (counts[i] > most && g_game->getPlayer(i)->m_gameStatus == 0) {
                    found = i;
                    most = counts[i];
                }
            }
            if (found > 0)
                return m_object->m_owner->m_world->m_players[found].get();
        }
    }
    return NULL;
}

// 0x4b2ba0
// Made first: to the target (5), else to the place (4) when it has one, at
// work (6) otherwise.
void TRIBE_Action_Artifact::onMadeFirst(unsigned char first)
{
    if (!first)
        return;
    if (m_target != NULL)
        setState(5);
    else if (m_targetX != -1.0f && m_targetY != -1.0f)
        setState(4);
    else
        setState(6);
}

// 0x4b2c00
// To the target (5), the old one let go first, or else to the place (4).
int TRIBE_Action_Artifact::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        setTarget(NULL);
        setTarget(target);
        setState(5);
        return 1;
    }
    m_targetX = x;
    m_targetY = y;
    m_targetZ = z;
    setState(4);
    return 1;
}

// 0x4b2c60
// The action's only (TRIBE_Action_Charge's slot 5 is this body).
Result TRIBE_Action_Artifact::save(Stream *stream)
{
    Result result = RGE_Action::save(stream);
    if (result.failure)
        return result;
    result.inspected = true;
    return Result();
}

// 0x4b2e60
// Going to the place (4) or to the target (5: its place; a unit of the
// class 0x3a goes within 1 of a building) is a move (RGE_Action_Move_To)
// carried out as the only sub-action, the state then 6; with none made,
// the target and the place given up. Waiting (10): half a second for
// Gaia, a second for the others.
void TRIBE_Action_Artifact::setState(unsigned char state)
{
    m_state = state;
    RGE_Action *move;
    if (state == 4) {
        m_subActions->removeAll();
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, m_task->m_movingSprite);
    }
    else if (state == 5) {
        m_subActions->removeAll();
        RGE_Static_Object *target = m_target;
        float range = 0.0f;
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        if (m_object->m_master->m_objectClass == 0x3a && target->m_master->m_masterType == 80)
            range = 1.0f;
        move = new RGE_Action_Move_To(m_object, m_target, range, m_task->m_movingSprite);
    }
    else {
        if (state == 10) {
            if (m_object != NULL && m_object->m_owner->m_index == 0)
                m_timer = 0.5f;
            else
                m_timer = 1.0f;
        }
        return;
    }
    if (move != NULL) {
        m_subActions->addAction(move);
        setState(6);
        return;
    }
    setTarget(NULL);
    m_targetZ = -1.0f;
    m_targetY = -1.0f;
    m_targetX = -1.0f;
}

// 0x4b3050
// Stopped: a move under way given up with the target and the place, then
// at work (6).
int TRIBE_Action_Artifact::stop()
{
    if (m_subActions->hasActions()) {
        m_subActions->removeAll();
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        setTarget(NULL);
    }
    setState(6);
    return 1;
}

// 0x4b30a0
// A move that is over (its update from 1 to 5) given up with the target and
// the place. At work (6): a player taking it gets it, else it waits (10)
// its timer out (then at work again). State 100: let go (slot 45) and
// given to Gaia, then at work.
char TRIBE_Action_Artifact::update()
{
    if (m_subActions->hasActions()) {
        unsigned char result = m_subActions->update();
        if (result >= 1 && result <= 5) {
            m_subActions->removeAll();
            m_targetX = -1.0f;
            m_targetY = -1.0f;
            m_targetZ = -1.0f;
            setTarget(NULL);
        }
    }
    switch (m_state) {
    case 1:
        return 1;
    case 6: {
        WorldPlayer *taker = findTaker();
        if (taker != NULL) {
            m_subActions->removeAll();
            giveTo(taker);
            return 0;
        }
        setState(10);
        return 0;
    }
    case 10:
        m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        if (m_timer <= 0.0)
            setState(6);
        return 0;
    case 100:
        m_object->stop();
        m_object->changeOwner(m_object->m_owner->m_world->m_players[0].get());
        setState(6);
        return 0;
    }
    return 0;
}

// 0x4b3210
// To the target (5), or else to the place (4) with the target let go.
int TRIBE_Action_Artifact::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        setTarget(target);
        setState(5);
        return 1;
    }
    setTarget(NULL);
    m_targetX = x;
    m_targetY = y;
    m_targetZ = z;
    setState(4);
    return 1;
}

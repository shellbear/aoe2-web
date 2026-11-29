// taitacmd2.cpp: the second part of the game's tactical AI (taitacmd.h).
// Partly reconstructed: the strategic numbers' setter and getter, the
// villagers' work of step 2 (the gatherers and hunters sent, the explorers'
// tiles), step 6 (the groups filled with free soldiers), step 9 (the town's
// defence against intruding buildings), what steps 11 to 13 ask (the
// repairers and builders), step 15 (the units checked, the boats'
// resources, the garrisons let out), a unit's move order, the count of
// the target player's objects; step 0 (the groups planned) and step 17
// (the free soldiers called back to the town), the boats' steps 3 and 4
// (their groups planned and filled), the free units of each kind
// gathered, the monks' targets, the counts the facts ask (0x52e190
// to 0x52e210); the scripts' up-request-hunters, up-retask-gatherers and
// up-send-scout and up-retreat-now; step 5 (the fishing, trade and
// transport groups). Not reconstructed yet: a test nothing calls
// (0x52f160).
//
// Original path: game/ai/taitacmd2.cpp (source anchors at 0x52bc70,
// at 0x52c640 and at 0x5335b0); it follows taitacmd.cpp from about 0x52bc70
// to the end at 0x5361d0.
//
// GameOptions::isScenarioMode, inline in game/settings/gameoptions.h, is
// claimed where its copy kept out of line lies (0x52f180).

#include "game/ai/taitacmd.h"

#include <float.h>
#include <math.h>

#include <vector>

#include "command.h"
#include "keptoutofline.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/action.h"
#include "game/ai/aibaseitem.h"
#include "game/ai/taimdmd.h"
#include "game/ai/unitaimodule.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "group.h"
#include "influencemap.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_c_obj.h"
#include "tcommand.h"

// A bit of a group's flags (+0x1f0) by its number: the executable shifts
// the word and tests its low bit, which an inline taking the number gives
// (lever cf).
static inline bool groupFlag(unsigned int flags, int bit)
{
    return (flags >> bit & 1) != 0;
}

// 0x44a090 (the one empty body the linker kept)
// What step 1 calls once the villagers' shares are set, empty in this build. Out of the step's file:
// the call stays (the compiler drops a call to an empty body it sees).
void TribeTacticalAIModule::FUN_0044a090()
{
}

// 0x52bc70
void TribeTacticalAIModule::askAlliesForHelp(int player, int x, int y)
{
    if (m_strategicNumbers[196] != 1)
        return;
    unsigned long now = m_mainAI->m_worldPlayer->m_world->m_worldTime;
    if ((int)(now - m_lastHelpRequestTime) / 1000 < m_strategicNumbers[197])
        return;
    m_lastHelpRequestTime = now;
    World *world = (World *)m_mainAI->m_worldPlayer->m_world;
    if (world->m_controllingComputerPlayer == -1) {
        // The computer player that answers first: the only one, else one
        // of them at random.
        int computers = 0;
        for (int i = 1; i < (int)world->m_players.size(); i++) {
            if (world->m_players[i]->isComputer() == 1)
                computers++;
        }
        if (computers == 1) {
            world->m_controllingComputerPlayer = (char)m_mainAI->m_worldPlayer->m_index;
        } else {
            int pick = debug_rand(__FILE__, 0x1777) % computers + 1;
            for (int i = 1; i < (int)world->m_players.size(); i++) {
                WorldPlayer *other = world->m_players[i].get();
                if (other->isComputer() == 1 && --pick == 0)
                    world->m_controllingComputerPlayer = (char)other->m_index;
            }
        }
    }
    for (unsigned int i = 1; i < world->m_players.size(); i++) {
        WorldPlayer *other = world->m_players[i].get();
        if (other->m_index == m_mainAI->m_worldPlayer->m_index || other->isComputer() == 0
            || !m_mainAI->m_worldPlayer->isAlly(WorldPlayerIndexIncludingGaia(i)) || !other->isAllyOf(m_mainAI->m_worldPlayer))
            continue;
        int self = m_mainAI->m_worldPlayer->m_index;
        if ((self < other->m_index && other->m_index != (unsigned char)world->m_controllingComputerPlayer)
            || self == (unsigned char)world->m_controllingComputerPlayer)
            other->processAIMessage(self, 2, player, x, y);
    }
}

// 0x52bec0
// 0.957 (the civilians' count a one-element
// array, lever ag): the calls, tests and stores are the executable's in its order; the
// rest is frame slots (the ranges and the counts; two attempts, layout
// only).
void TribeTacticalAIModule::releaseGarrisons()
{
    int buildings = m_mainAI->m_informationAI.m_playerBuildings.m_count;
    for (int i = 0; i < buildings; i++) {
        RGE_Static_Object *building =
            m_mainAI->m_worldPlayer->m_world->getObject(m_mainAI->m_informationAI.m_playerBuildings[i]);
        if (building == NULL || building->m_state > 2 || building->m_carried == NULL
            || building->m_carried->m_count < 1 || building->isUnderAttack() != 0)
            continue;

        // No intruding unit it sees within its range.
        bool safe = true;
        int units = m_mainAI->m_informationAI.m_intruderUnits.m_count;
        for (int j = 0; j < units; j++) {
            RGE_Static_Object *intruder =
                m_mainAI->m_worldPlayer->m_world->getObject(m_mainAI->m_informationAI.m_intruderUnits[j]);
            if (intruder == NULL || intruder->m_state > 2)
                continue;
            unsigned char visible = intruder->get_visible(m_mainAI->m_worldPlayer);
            if (visible == 0 || (visible == 0x80 && intruder->m_master->m_fogVisibility == 0))
                continue;
            float range = building->getMaxRange();
            if (range < 1.0f)
                range = building->m_master->m_lineOfSight;
            if (!(building->distance_squared_to(intruder) > range * range)) {
                safe = false;
                break;
            }
        }
        // TODO(decomp): for any building but a town centre the test above is
        // replaced by the information AI's.
        if (building->m_master->m_id != 109)
            safe = m_mainAI->m_informationAI.isThreatened(building, 1.0f) == 0;
        if (!safe)
            continue;

        // Nor civilian.
        int civilians[1] = {m_mainAI->m_informationAI.m_intruderCivilians.m_count};
        int j;
        for (j = 0; j < civilians[0]; j++) {
            RGE_Static_Object *intruder =
                m_mainAI->m_worldPlayer->m_world->getObject(m_mainAI->m_informationAI.m_intruderCivilians[j]);
            if (intruder == NULL || intruder->m_state > 2)
                continue;
            unsigned char visible = intruder->get_visible(m_mainAI->m_worldPlayer);
            if (visible == 0 || (visible == 0x80 && intruder->m_master->m_fogVisibility == 0))
                continue;
            float range = building->getMaxRange();
            if (range < 1.0f)
                range = building->m_master->m_lineOfSight;
            if (!(building->distance_squared_to(intruder) > range * range))
                break;
        }
        if (j < civilians[0])
            continue;

        // Its objects let out.
        for (int k = 0; k < building->m_carried->m_count; k++) {
            RGE_Static_Object *object = building->m_carried->m_objects[k];
            if (object == NULL || static_cast<TRIBE_Combat_Object *>(object)->m_raiderBuildCountdown > 0)
                continue;
            if (object->m_owner->m_index != m_mainAI->m_worldPlayer->m_index || object->m_master->m_objectClass == 59)
                continue;
            if (m_mainAI->m_informationAI.m_intruderBoars.m_count > 0
                && (float)(object->m_master->m_hitPoints / 2) > object->m_hitPoints)
                continue;
            static_cast<TRIBE_Command *>(m_mainAI->m_worldPlayer->m_world->m_commands)
                ->sendUnload(&building, 1, -1.0f, -1.0f, 3, object->m_id);
        }
    }
}

// 0x52c290
void TribeTacticalAIModule::switchBoatResources()
{
    for (int i = 0; i < m_tradeBoats.m_count; i++) {
        RGE_Static_Object *boat = m_mainAI->getObject(m_tradeBoats[i]);
        if (boat == NULL)
            continue;
        short held = boat->m_heldAttribute;
        if (m_mainAI->m_resourceAI.getResource(held) >= m_strategicNumbers[216])
            continue;
        for (int resource = 2; resource >= 0; resource--) {
            if (resource != held && m_mainAI->m_resourceAI.getResource(resource) >= m_strategicNumbers[216]) {
                m_mainAI->m_player2->setUnitTradeAttribute(m_tradeBoats[i], resource);
                break;
            }
        }
    }
}

// 0x52c390
// 0.931: the calls, tests and stores are the executable's in its order; the
// rest is which locals live in registers or frame slots (the world and the
// array kept in registers; two attempts, layout only).
int TribeTacticalAIModule::findRepairer(TribeInformationPoint *place)
{
    float nearest = 0.0f;
    int found = -1;
    for (int i = 0; i < m_villagers.m_count; i++) {
        if (m_sentUnits.contains(m_villagers[i]))
            continue;
        RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (villager == NULL || villager->getUnitAI() == NULL)
            continue;
        short master = villager->m_master->m_id;
        if (master == 259 || master == 214 || villager->m_heldAmount > 7.0f)
            continue;
        if (villager->getUnitAI()->getOrder() == 0x2be || villager->getUnitAI()->getOrder() == 0x2ce
            || villager->getUnitAI()->getOrder() == 700 || villager->getUnitAI()->getOrder() == 0x2cd)
            continue;
        // Not one hunting a boar that attacks it.
        if (villager->getUnitAI()->getOrder() == 0x2c9
            && m_mainAI->m_worldPlayer->m_world->getObject(villager->getUnitAI()->getCurrentTarget()) != NULL
            && TribeInformationAIModule::isBoar(
                m_mainAI->m_worldPlayer->m_world->getObject(villager->getUnitAI()->getCurrentTarget())
                    ->m_master->m_id)) {
            int &id = m_villagers[i];
            if (m_mainAI->m_worldPlayer->m_world->getObject(villager->getUnitAI()->getCurrentTarget())
                    ->getUnitAI()
                    ->getCurrentTarget()
                == id)
                continue;
        }
        float distance = villager->distance_to_place((float)place->x, (float)place->y, villager->m_z);
        if (found == -1) {
            found = villager->m_id;
            nearest = distance;
        } else if (distance < nearest) {
            found = villager->m_id;
            nearest = distance;
        }
    }
    return found;
}

// 0x52c640
void TribeTacticalAIModule::defendVillager(int villagerId, int attackerId)
{
    GroupAttackPlanner *strength = g_game->world->m_groupAttackPlanner;
    if (strength == NULL)
        return;
    RGE_Static_Object *villager = m_mainAI->getObject(villagerId);
    if (villager == NULL || villagerId == -1 || villager->getUnitAI() == NULL)
        return;
    RGE_Static_Object *attacker = m_mainAI->getObject(attackerId);
    if (attacker == NULL || attackerId == -1 || TribeInformationAIModule::isBoar(attacker->m_master->m_id))
        return;

    // The attacker's side: it and the objects of its player about the
    // villager; how many of them shoot (a range above 0).
    int enemyCount = 1;
    int enemies[500];
    enemies[0] = attackerId;
    villager->getUnitAI()->findNearbyObjects(attacker->m_owner->m_index, enemies, &enemyCount, 500);
    int rangedEnemies = 0;
    int ranged = attacker->getMaxRange() > 0.0f;
    for (int i = 0; i < enemyCount; i++) {
        RGE_Static_Object *enemy = g_game->world->getObject(enemies[i]);
        if (enemy != NULL && enemy->getMaxRange() > 0.0f)
            rangedEnemies++;
    }

    // Its own side: the villager (unless the attacker shoots and it is a
    // civilian); the soldiers free, within their range (10 at least) of
    // it and in the attacker's zone, but rams, and mangonels when fewer
    // than half the enemies shoot; a soldier in a group only alone in an
    // explorers' group (101) led by a scout. Then the villagers within 5
    // of it in the attacker's zone (not itself unless the attacker
    // shoots), counted on its side only when the attacker does not shoot.
    int defenderCount = 0;
    int defenders[500];
    if (!ranged || villager->m_master->m_objectClass != 4) {
        defenders[0] = villagerId;
        defenderCount = 1;
    }
    for (int i = 0; i < m_soldiers.m_count && defenderCount < 500; i++) {
        RGE_Static_Object *soldier = g_game->world->getObject(m_soldiers[i]);
        if (soldier == NULL || soldier->getUnitAI() == NULL)
            continue;
        if (soldier->m_master->m_objectClass == 13) {
            short master = soldier->m_master->m_id;
            if (master == 35 || master == 422 || master == 548)
                continue;
            if (rangedEnemies < enemyCount / 2 && (master == 280 || master == 550 || master == 588))
                continue;
        }
        TacticalAIGroup *group = getGroupOf(soldier->m_id);
        if (group != NULL) {
            if (group->m_memberCount > 1 || group->m_state != 101)
                continue;
            RGE_Static_Object *leader = g_game->world->getObject(group->getMember(0));
            if (leader == NULL)
                continue;
            short master = leader->m_master->m_id;
            if (master != 448 && master != 546 && master != 441 && master != 751 && master != 752)
                continue;
        }
        if (!isFreeVillager(soldier->m_id))
            continue;
        float distance = villager->distance_squared_to(soldier);
        float range = soldier->getMaxRange();
        float reach = 10.0f > range ? 10.0f : range;
        if (distance > reach * reach)
            continue;
        if (soldier->getOwnZone() != soldier->getZone((int)attacker->m_x, (int)attacker->m_y))
            continue;
        defenders[defenderCount] = soldier->m_id;
        defenderCount++;
    }
    int listed = defenderCount;
    int villagers = 0;
    for (int i = 0; i < m_villagers.m_count && defenderCount < 500; i++) {
        RGE_Static_Object *other = g_game->world->getObject(m_villagers[i]);
        if (other == NULL || other->getUnitAI() == NULL)
            continue;
        if (!ranged && other == villager)
            continue;
        if (villager->distance_squared_to(other) > 25.0f)
            continue;
        if (other->getOwnZone() != other->getZone((int)attacker->m_x, (int)attacker->m_y))
            continue;
        defenders[listed] = other->m_id;
        listed++;
        if (!ranged) {
            defenderCount++;
            villagers++;
        }
    }
    // Against some units (126, 812, 486) two villagers count at most.
    short attackerMaster = attacker->m_master->m_id;
    if ((attackerMaster == 126 || attackerMaster == 812 || attackerMaster == 486) && villagers - 2 > 0) {
        defenderCount -= villagers - 2;
        villagers = 2;
    }

    // The two sides' strengths; the town centre's distance.
    float ourStrength = 0.0f;
    float theirStrength = 0.0f;
    float townDistance = FLT_MAX;
    if (defenderCount == 0)
        ourStrength = FLT_MAX;
    else
        strength->computeStrengths(defenders, defenderCount, enemies, enemyCount, &ourStrength, &theirStrength);
    RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
    if (townCentre != NULL)
        townDistance = villager->distance_squared_to(townCentre);
    // TODO(decomp): the executable compares the number 74 squared with
    // the town centre's distance and drops the result.
    bool nearTown = (float)m_strategicNumbers[74] * (float)m_strategicNumbers[74] > townDistance;
    (void)nearTown;

    // Its villagers flee (1) unless the enemies are stronger, fewer than
    // 5 and met by less than a third of the villagers, or the attacker is
    // one of seven units (1029, 126, 812, 486, 1031, 1137, 1135): then
    // its whole side attacks (0), as the executable has it.
    int flee;
    if ((theirStrength > ourStrength && villagers < m_villagers.m_count / 3 && enemyCount < 5)
        || attacker->m_master->m_id == 1029 || attacker->m_master->m_id == 126 || attacker->m_master->m_id == 812
        || attacker->m_master->m_id == 486 || attacker->m_master->m_id == 1031 || attacker->m_master->m_id == 1137
        || attacker->m_master->m_id == 1135)
        flee = 0;
    else
        flee = 1;
    switch (flee) {
    case 0:
        // Each of its side not attacking already sent against the
        // attacker.
        for (int i = 0; i < defenderCount; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(defenders[i]);
            if (unit == NULL || unit->getUnitAI() == NULL || unit->getUnitAI()->getCurrentAction() == 600)
                continue;
            if (unit->getUnitAI()->getCurrentTarget() == attacker->m_id)
                continue;
            sendToAttack(unit->m_id, attacker->m_x, attacker->m_y, attacker->m_id, attacker->m_owner->m_index, NULL, 0,
                         -1, 0, 100);
        }
        break;
    case 1: {
        // Its side (all listed) not attacking the attacker, nor attacking
        // but by an attack order (700) of a priority up to 50: the
        // villagers not garrisoning (0x262) flee, to the town centre
        // (sendToPlace) two times in three, else ordered 0x2c3; the
        // others sent against the attacker.
        int choice = debug_rand(__FILE__, 0x1b02) % 3;
        m_mainAI->m_informationAI.avoidAttackedPlace(villagerId, attackerId, getStrategicNumber(243));
        for (int i = 0; i < listed; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(defenders[i]);
            if (unit == NULL || unit->getUnitAI() == NULL)
                continue;
            if (unit->getUnitAI()->getCurrentAction() == 600 && unit->getUnitAI()->getCurrentTarget() == attackerId)
                continue;
            if (unit->getUnitAI()->getCurrentAction() == 600
                && (unit->getUnitAI()->getOrder() != 700 || unit->getUnitAI()->getOrderPriority() > 50))
                continue;
            if (unit->m_master->m_objectClass == 4) {
                if (unit->getUnitAI()->getCurrentAction() == 0x262)
                    continue;
                if (choice > 0 && townCentre != NULL) {
                    sendToPlace(unit->m_id, townCentre->m_x, townCentre->m_y, 0.8f, 100);
                } else {
                    WorldPlayer *player = m_mainAI->m_worldPlayer;
                    player->unitOrder(player->m_index, unit->m_id, 0x2c3, -1, -1, -1.0f, -1.0f, -1.0f, -1.0f, 1, 0,
                                      100);
                }
            } else {
                sendToAttack(unit->m_id, attacker->m_x, attacker->m_y, attacker->m_id, attacker->m_owner->m_index,
                             NULL, 0, -1, 0, 100);
            }
        }
        break;
    }
    }
}

// 0x52d040
int TribeTacticalAIModule::countBuilders(int *walls, int master)
{
    int count = 0;
    *walls = 0;
    for (int i = 0; i < m_villagers.m_count; i++) {
        RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (villager == NULL || villager->getUnitAI() == NULL || villager->m_state > 2)
            continue;
        if (villager->getUnitAI()->getCurrentAction() != 0x25a)
            continue;
        RGE_Static_Object *target =
            m_mainAI->m_worldPlayer->m_world->getObject(villager->getUnitAI()->getCurrentTarget());
        if (target != NULL && target->m_master->m_objectClass == 27)
            (*walls)++;
        if (master == -1 || (target != NULL && target->m_master->m_id == master))
            count++;
    }
    return count;
}

// 0x52d140
int TribeTacticalAIModule::countSoldiersAttacking(int id)
{
    int count = 0;
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_soldiers[i]);
        if (object != NULL && object->getUnitAI() != NULL && object->m_state <= 2
            && object->getUnitAI()->getCurrentTarget() == id && object->getUnitAI()->getCurrentAction() == 600)
            count++;
    }
    return count;
}

// 0x52d1f0
int TribeTacticalAIModule::countVillagersAttacking(int id)
{
    int count = 0;
    for (int i = 0; i < m_villagers.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (object != NULL && object->getUnitAI() != NULL && object->m_state <= 2
            && object->getUnitAI()->getCurrentTarget() == id && object->getUnitAI()->getCurrentAction() == 600)
            count++;
    }
    return count;
}

// 0x52d440
void TribeTacticalAIModule::checkUnits()
{
    // The villagers that carry something idle sent to drop it.
    for (int i = 0; i < m_villagers.m_count; i++) {
        RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (villager == NULL || villager->getUnitAI() == NULL)
            continue;
        if (m_sentUnits.contains(m_villagers[i]))
            continue;
        if (villager->getCurrentSpeed() == 0.0 && villager->m_heldAmount > 0.0f && villager->vfunc_84() == 0
            && villager->getActionState() <= 2) {
            RGE_Static_Object *dropSite = m_mainAI->m_informationAI.findDropSite(villager);
            if (dropSite != NULL) {
                m_mainAI->m_worldPlayer->vfunc_11(villager, dropSite, dropSite->m_x, dropSite->m_y);
                m_sentUnits.add(m_villagers[i]);
            } else {
                stopUnit(m_villagers[i], 100);
            }
        } else if (villager->getUnitAI()->getOrder() == 700) {
            RGE_Static_Object *target = m_mainAI->getObject(villager->getUnitAI()->getCurrentTarget());
            if (target == NULL || target->m_state > 2)
                stopUnit(m_villagers[i], 100);
        }
    }

    // The units gone or dying taken out.
    for (int i = 0; i < m_villagers.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (object == NULL || object->m_hitPoints < 1.0f || object->getUnitAI() == NULL)
            removeObject(m_villagers[i]);
    }
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_soldiers[i]);
        if (object == NULL || object->m_hitPoints < 1.0f || object->getUnitAI() == NULL)
            removeObject(m_soldiers[i]);
    }
    for (int i = 0; i < m_boats.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_boats[i]);
        if (object == NULL || object->m_hitPoints < 1.0f || object->getUnitAI() == NULL)
            removeObject(m_boats[i]);
    }

    // The transports' loads.
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups; group = group->m_next) {
        if (group == NULL)
            return;
        if (group->m_type != 104 || group->m_state != 10)
            continue;
        int carriedId = group->m_transportGroupId;
        TacticalAIGroup *carried = findGroup(carriedId, -1, -1, -1);
        if (carriedId == -1 || carried == NULL) {
            group->m_state = 1;
            group->m_targetId = -1;
            group->m_targetMasterId = -1;
            group->m_targetX = -1.0f;
            group->m_targetY = -1.0f;
            group->m_targetZ = -1.0f;
            group->m_placeX = -1.0f;
            group->m_placeY = -1.0f;
            group->m_placeZ = -1.0f;
            group->m_isUnderWay = 0;
        } else {
            RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
            if (leader != NULL && leader->getActionState() == 2 && carried->m_state == 14) {
                // The second object is the carried group's first member
                // (argsrcscan: `mov ecx, esi`, the found group, at
                // 0x52d895), not the transport's again, as it might seem.
                // TODO(decomp): the original then tests what that
                // unit itself carries.
                leader = m_mainAI->getObject(carried->getMember(0));
                if (leader != NULL && leader->m_carried != NULL && leader->m_carried->m_count > 0)
                    carried->m_state = 13;
            }
        }
    }
}

// 0x52d2a0
TacticalAIGroup *TribeTacticalAIModule::newGroup(int numbered)
{
    TacticalAIGroup *group = new TacticalAIGroup();
    if (group == NULL)
        return NULL;
    group->m_next = &m_groups;
    group->m_previous = m_groups.m_previous;
    m_groups.m_previous->m_next = group;
    m_groups.m_previous = group;
    if (numbered == 1) {
        group->m_id = m_nextGroupId++;
        m_groupCount++;
    }
    return group;
}

// 0x52d370
int TribeTacticalAIModule::deleteUnreachable(int id)
{
    RGE_Static_Object *building = m_mainAI->getObject(id);
    if (building != NULL && m_mainAI->m_player2->deleteObject(building) == true)
        return 1;
    return 0;
}

// 0x52d3b0
int TribeTacticalAIModule::getWantedExplorerCount()
{
    return m_explorers.unk_0x8;
}

// 0x52d3c0
int TribeTacticalAIModule::getWantedGathererCount()
{
    return m_wantedGathererCount;
}

// 0x52d3d0
void TribeTacticalAIModule::detask(int id)
{
    if (id == -1) {
        log("ERROR DETASKING Unit #%d!", id);
        return;
    }
    removeWorker(id);
    stopUnit(id, 100);
}

// 0x52d410
void TribeTacticalAIModule::requestAttack(int kind)
{
    if (m_attackRequested != 1 && (m_strategicNumbers[134] == 0 || m_strategicNumbers[134] == kind))
        m_attackRequested = 1;
}

// 0x52d950
void TribeTacticalAIModule::fillBoatGroups()
{
    collectFreeWarships();
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if ((group->m_type == 0x66 || group->m_type == 0x67) && (group->m_state == 0 || group->m_state == 1))
            placeGroupAtLeader(group);
    }
    for (int kind = 0x66; kind <= 0x68; kind++) {
        for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
            if (group->m_type != kind || group->m_memberCount >= group->m_wantedMemberCount)
                continue;
            if (groupFlag(group->m_flags, 3)) {
                group->m_wantedMemberCount = group->m_memberCount;
                continue;
            }
            int free = collectFreeWarships();
            if (free <= group->m_wantedMemberCount - group->m_memberCount) {
                for (int i = 0; i < m_freeUnits.m_count; i++)
                    group->addMember(m_freeUnits[i]);
            } else {
                // More than it wants: the nearest to its place, one by one.
                while (group->m_memberCount < group->m_wantedMemberCount) {
                    int nearest = -1;
                    float nearestDistance = FLT_MAX;
                    for (int i = 0; i < m_freeUnits.m_count; i++) {
                        RGE_Static_Object *object = m_mainAI->getObject(m_freeUnits[i]);
                        if (object == NULL)
                            continue;
                        float distance = object->distance_to_place(group->m_placeX, group->m_placeY, group->m_placeZ);
                        if (distance < nearestDistance) {
                            nearest = m_freeUnits[i];
                            nearestDistance = distance;
                        }
                    }
                    if (nearest == -1)
                        break;
                    group->addMember(nearest);
                    m_freeUnits.remove(nearest);
                }
            }
        }
    }
}

// 0x52dbe0
void TribeTacticalAIModule::fillGroups()
{
    collectFreeSoldiers();
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if ((group->m_type == 100 || group->m_type == 0x65) && (group->m_state == 0 || group->m_state == 1))
            placeGroupAtLeader(group);
    }
    for (int pass = 0; pass <= 1; pass++) {
        for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
            if (pass == 0) {
                if (group->m_type != 0x65)
                    continue;
            } else if (pass == 1 && group->m_type != 100) {
                continue;
            }
            if (group->m_memberCount >= group->m_wantedMemberCount)
                continue;
            if (groupFlag(group->m_flags, 3)) {
                group->m_wantedMemberCount = group->m_memberCount;
                continue;
            }
            if (group->m_isUnderWay == 1)
                continue;
            collectFreeSoldiers();
            if (group->m_type == 0x65 && group->m_wantedMemberCount == 1) {
                // A scout first.
                for (int i = 0; i < m_freeUnits.m_count; i++) {
                    RGE_Static_Object *object = m_mainAI->getObject(m_freeUnits[i]);
                    if (object != NULL
                        && (object->m_master->m_id == 448 || object->m_master->m_id == 546
                            || object->m_master->m_id == 441 || object->m_master->m_id == 751
                            || object->m_master->m_id == 752)) {
                        group->addMember(object->m_id);
                        m_freeUnits.remove(object->m_id);
                        break;
                    }
                }
                if (group->m_memberCount > 0)
                    continue;
            }
            g_orderGroupCount = 0;
            g_unitGrouping.groupUnits(&m_freeUnits, group->m_wantedMemberCount, (float)m_strategicNumbers[230],
                                      group->m_type == 0x65, this);
            int *units = g_unitGrouping.getGroup(0);
            int count = g_unitGrouping.getGroupSize(0);
            if (units != NULL && count > 0) {
                for (int i = 0; i < count; i++) {
                    if (i >= group->m_wantedMemberCount)
                        break;
                    group->addMember(units[i]);
                }
                group->m_wantedMemberCount = group->m_memberCount;
            }
        }
    }
}

// 0x52de90
void TribeTacticalAIModule::recallToTown()
{
    unsigned long now = g_game->world->m_worldTime;
    if (now - m_lastRecallTime < 60000)
        return;
    m_lastRecallTime = now;
    if (m_townUnderAttack != 0)
        return;
    if (m_town.x < 1e-07f && m_town.z < 1e-07f)
        return;
    // TODO(decomp): the town's row is its third word (+0x2544), its
    // second (+0x2540) passed as the height, as the executable has it.
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *object = g_game->world->getObject(m_soldiers[i]);
        if (object == NULL || object->getUnitAI() == NULL || getGroupOf(object->m_id) != NULL
            || !isFreeVillager(object->m_id))
            continue;
        float range = 7.0f;
        if (m_strategicNumbers[239] > 0)
            range = 1.0f;
        if (range > object->distance_to_place(m_town.x, m_town.z, m_town.y))
            continue;
        short zone = object->getZone((int)m_town.x, (int)m_town.z);
        if (object->getOwnZone() == zone)
            sendToPlace(object->m_id, m_town.x, m_town.z, range, 1);
    }
    if (m_strategicNumbers[239] > 0) {
        for (int i = 0; i < m_warships.m_count; i++) {
            RGE_Static_Object *object = g_game->world->getObject(m_warships[i]);
            if (object == NULL || object->getUnitAI() == NULL || getGroupOf(object->m_id) != NULL
                || !isFreeVillager(object->m_id))
                continue;
            if (4.0f > object->distance_to_place(m_town.x, m_town.z, m_town.y))
                continue;
            sendToPlace(object->m_id, m_town.x, m_town.z, 4.0f, 1);
        }
    }
}

// 0x52e160
TacticalAIEntry *TribeTacticalAIModule::getGatherer(int id)
{
    for (int i = 0; i < 250; i++) {
        if (m_gathererEntries[i].m_id == id)
            return &m_gathererEntries[i];
    }
    return NULL;
}

// 0x52e190
int TribeTacticalAIModule::getBoatCount()
{
    return m_boats.m_count;
}

// 0x52e1a0
int TribeTacticalAIModule::getGroupKind102MemberCount()
{
    int count = 0;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_type == 0x66)
            count += group->m_memberCount;
    }
    return count;
}

// 0x52e1d0 (com_speed.cpp writes the same body for CommSpeedControl: the
// linker kept one)
int TribeTacticalAIModule::getSoldierCount()
{
    return m_soldiers.m_count;
}

// 0x52e1e0
int TribeTacticalAIModule::getGroupKind100MemberCount()
{
    int count = 0;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_type == 0x64)
            count += group->m_memberCount;
    }
    return count;
}

// 0x52e210
int TribeTacticalAIModule::getWarshipCount()
{
    return m_warships.m_count;
}

// 0x52e220
TacticalAIGroup *TribeTacticalAIModule::findGroup(int id, int kind, int state, int target)
{
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if ((id == -1 || group->m_id == id) && (kind == -1 || group->m_type == kind)
            && (state == -1 || group->m_state == state)) {
            if (target == -1)
                return group;
            if (group->m_targetId == target)
                return group;
        }
    }
    return NULL;
}

// 0x52e290
int TribeTacticalAIModule::moveUnit(int id, int target, float x, float y, float z, float range, int priority)
{
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    player->unitOrder(player->m_index, id, 0x2d4, target, -1, x, y, z, range, 1, 0, priority);
    return 1;
}

// 0x52e300
TacticalAIGroup *TribeTacticalAIModule::getGroupOf(int id)
{
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->hasMember(id) == 1)
            return group;
    }
    return NULL;
}

// 0x52e350
bool TribeTacticalAIModule::isRelicTargeted(int id)
{
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_type == 0x6c && group->m_targetId == id)
            return true;
    }
    return false;
}

// 0x52e390
int TribeTacticalAIModule::tellToExplore(int id, int unk)
{
    // Not one sent to explore already, nor gone or without a unit AI (0);
    // one that attacks, gathers, builds, repairs or explores is left to it
    // (1); one that carries something, that takes resources to a place
    // with the priority 100, that is told to guard (0x2be) or has a stop
    // (0x2c1) waiting is not taken (0).
    if (m_sentUnits.contains(id))
        return 0;
    RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (object == NULL || object->getUnitAI() == NULL)
        return 0;
    if (object->getUnitAI()->getCurrentAction() == 600 || object->getUnitAI()->getCurrentAction() == 0x265
        || object->getUnitAI()->getCurrentAction() == 0x25a || object->getUnitAI()->getCurrentAction() == 0x26a
        || object->getUnitAI()->getCurrentAction() == 0x25d)
        return 1;
    if (object->m_heldAmount > 0.0f)
        return 0;
    if (object->getUnitAI()->getOrder() == 0x2c6 && object->getUnitAI()->getOrderPriority() == 100)
        return 0;
    if (object->getUnitAI()->getOrder() == 0x2be)
        return 0;
    if (object->getUnitAI()->hasQueuedOrder(0x2c1) == 1)
        return 0;
    if (sendExplorer(id, unk) == 0)
        return 0;
    return 1;
}

// 0x52e4f0
// 0.975 (the object a one-element
// array, lever ag): the calls, tests and stores are the executable's in its order; the
// rest is which locals live in registers or frame slots (the entry's index
// times three, the object, the shares; two attempts, layout only).
int TribeTacticalAIModule::taskGatherer(int id, unsigned int start)
{
    int tried[4] = {0, 0, 0, 0};
    int i;
    for (i = 0; i < m_gathererCount; i++) {
        if (m_gathererEntries[i].m_id == id)
            break;
    }
    if (i >= m_gathererCount)
        return 0;
    RGE_Static_Object *object[1] = {m_mainAI->m_worldPlayer->m_world->getObject(id)};
    m_gathererEntries[i].m_taskTime = m_mainAI->m_worldPlayer->m_world->getTime();
    if (object[0] == NULL || object[0]->getUnitAI() == NULL)
        return 0;
    if (object[0]->getUnitAI()->getCurrentAction() == 600 || object[0]->getUnitAI()->getCurrentAction() == 0x25a
        || object[0]->getUnitAI()->getCurrentAction() == 0x26a)
        return 1;

    // Whether it hunts a deer (65) or a boar already.
    RGE_Static_Object *target = object[0]->getActionTarget();
    int master = target != NULL ? target->m_master->m_id : 0;
    bool hunting = object[0]->getUnitAI()->getCurrentAction() == 0x265
                   && (master == 65 || TribeInformationAIModule::isBoar(master));
    int foodKind = m_strategicNumbers[244];
    int sentHunters = m_sentHunters.m_count;
    int hunters = m_mainAI->m_informationAI.countGroup255(m_mainAI->m_worldPlayer) + sentHunters;
    if (object[0]->m_heldAmount > 0.0f) {
        // Carrying: back to its resource once idle.
        if (object[0]->getUnitAI()->getCurrentAction() == -1)
            resendGatherer(&m_gathererEntries[i], tried, start);
        return 1;
    }
    if (object[0]->getUnitAI()->getOrder() == 0x2c6 && object[0]->getUnitAI()->getOrderPriority() == 100)
        return 1;
    if (object[0]->getUnitAI()->getOrder() == 0x2be)
        return 1;

    // To hunt the nearest food of the kind.
    if (hunters < m_strategicNumbers[245] && !hunting
        && m_mainAI->m_informationAI.getNearestFoodDistance(foodKind) < m_strategicNumbers[235]) {
        RGE_Static_Object *prey = m_mainAI->getObject(m_mainAI->m_informationAI.getNearestFoodId(foodKind));
        if (prey != NULL && prey->m_hitPoints >= 25.0f) {
            sendHunter(id, prey);
            return 1;
        }
    }

    // Back to its resource, or the same again while its quota is not met.
    if (m_gathererEntries[i].m_resource != -1
        && m_gatherPlan.m_gatherers[m_gathererEntries[i].m_resource] <= m_gatherPlan.m_wantedGatherers[m_gathererEntries[i].m_resource]) {
        if (object[0]->getUnitAI()->getCurrentAction() != -1 || resendGatherer(&m_gathererEntries[i], tried, start))
            return 1;
    }
    if (m_gathererEntries[i].m_quota > m_gathererEntries[i].m_gatheredAmount || hunting) {
        if (object[0]->getUnitAI()->getCurrentAction() != -1)
            return 1;
        tried[m_gathererEntries[i].m_resource] = 1;
        if (sendGatherer(m_gathererEntries[i].m_id, m_gathererEntries[i].m_resource, 0, start, NULL) == 1)
            return 1;
        m_gathererEntries[i].m_resource = -1;
        m_gathererEntries[i].m_quota = -1;
        m_gathererEntries[i].m_gatheredAmount = -1;
    }

    // The resources by the share of the gatherers they still want (the
    // most first; -100 for one that wants none).
    int sent = 0;
    unsigned int order[4];
    int share[4];
    for (int resource = 0; resource < 4; resource++) {
        order[resource] = resource;
        if (m_gatherPlan.m_wantedGatherers[resource] <= 0)
            share[resource] = -100;
        else
            share[resource] = (m_gatherPlan.m_wantedGatherers[resource] - m_gatherPlan.m_gatherers[resource]) * 100
                              / m_gatherPlan.m_wantedGatherers[resource];
    }
    for (unsigned int pass = 3; pass > 0; pass--) {
        for (int k = 0; k < 3; k++) {
            if (share[k] < share[k + 1]) {
                int value = share[k];
                share[k] = share[k + 1];
                share[k + 1] = value;
                unsigned int resource = order[k];
                order[k] = order[k + 1];
                order[k + 1] = resource;
            }
        }
    }
    for (int k = 0; k < 4; k++) {
        unsigned int resource = order[k];
        if (resource <= 3 && tried[resource] != 1
            && m_gatherPlan.m_gatherers[resource] < m_gatherPlan.m_wantedGatherers[resource]) {
            if ((unsigned int)m_gathererEntries[i].m_resource == resource) {
                if (object[0]->getUnitAI()->getCurrentAction() == 0x265)
                    return 1;
                if (object[0]->getUnitAI()->getCurrentAction() == 0x261)
                    return 1;
            }
            tried[resource] = 1;
            sent = sendGatherer(m_gathererEntries[i].m_id, resource, 0, start, NULL);
            if (sent == 1)
                return 1;
        }
    }
    if (sent != 0)
        return 1;
    if (m_gathererEntries[i].m_resource != -1
        && (object[0]->getUnitAI()->getCurrentAction() == 0x265 || object[0]->getUnitAI()->getCurrentAction() == 0x261))
        return 1;
    sendGatherer(m_gathererEntries[i].m_id, -1, 1, start, tried);
    return 1;
}

// 0x52eae0
int TribeTacticalAIModule::findIdleVillager(int kind)
{
    // First a villager not sent to explore, not a gatherer and not an
    // explorer that is free (isFreeVillager); then, by the kind, one that
    // may be a gatherer (0 and 3 any, 1 not an explorer, 2 neither).
    for (int i = 0; i < m_villagers.m_count; i++) {
        if (m_sentUnits.contains(m_villagers[i]))
            continue;
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        if (isGatherer(m_villagers[i]) == 0 && !m_explorers.contains(m_villagers[i]) && isFreeVillager(object->m_id) == true)
            return object->m_id;
    }
    for (int i = 0; i < m_villagers.m_count; i++) {
        if (m_sentUnits.contains(m_villagers[i]))
            continue;
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        if (kind != 0) {
            if (kind != 3 && isGatherer(m_villagers[i]) != 0)
                continue;
            if (kind != 1 && m_explorers.contains(m_villagers[i]))
                continue;
        }
        if (isFreeVillager(object->m_id) == true)
            return object->m_id;
    }
    return -1;
}

// 0x52ed90
int TribeTacticalAIModule::findVillagerNear(int kind, TribeInformationPoint *place, int nearest)
{
    float bestDistance = 0.0f;
    int best = -1;
    for (int i = 0; i < m_villagers.m_count; i++) {
        if (m_sentUnits.contains(m_villagers[i]))
            continue;
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        if (isGatherer(m_villagers[i]) == 0 && !m_explorers.contains(m_villagers[i]) && isFreeVillager(object->m_id) == true)
            return object->m_id;
    }
    for (int i = 0; i < m_villagers.m_count; i++) {
        if (m_sentUnits.contains(m_villagers[i]))
            continue;
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        if (kind != 0) {
            if (kind != 3 && isGatherer(m_villagers[i]) != 0)
                continue;
            if (kind != 1 && m_explorers.contains(m_villagers[i]))
                continue;
        }
        if (isFreeVillager(object->m_id) == true) {
            float distance = object->distance_to_place((float)place->x, (float)place->y, object->m_z);
            if (best == -1) {
                best = object->m_id;
                bestDistance = distance;
            }
            else if (nearest == 1) {
                if (distance < bestDistance) {
                    best = object->m_id;
                    bestDistance = distance;
                }
            }
            else if (nearest == 0 && distance > bestDistance) {
                best = object->m_id;
                bestDistance = distance;
            }
        }
    }
    return best;
}

// 0x52f0e0
int TribeTacticalAIModule::exploredEnough()
{
    if (m_strategicNumbers[167] > 0
        && (int)(m_mainAI->m_worldPlayer->m_visibleMap->explored_share() * 100.0f) < m_strategicNumbers[167])
        return 0;
    return 1;
}

// 0x52f130
int TribeTacticalAIModule::isGatherer(int id)
{
    for (int i = 0; i < 250; i++) {
        if (m_gathererEntries[i].m_id == id)
            return 1;
    }
    return 0;
}

// 0x52f160
int TribeTacticalAIModule::hasGroupOf(int id)
{
    return getGroupOf(id) != NULL;
}

// 0x52f180
// GameOptions::isScenarioMode (gameoptions.h), kept out of line here: the
// difficulty's scaling of the numbers calls it.
KEPT_OUT_OF_LINE(GameOptions::isScenarioMode);

// 0x52f1a0
bool TribeTacticalAIModule::isFreeVillager(int id)
{
    // Its object's action state 0 to 3, 13 or 14, with no action (a trader
    // with no target in state 2 too), and not held by a group that does not
    // let it go idle.
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (object == NULL)
        return false;
    int state = object->getActionState();
    if (state != 0 && state != 1 && state != 2 && state != 0xd && state != 3 && state != 0xe)
        return false;
    if (!(object->getUnitAI()->getCurrentAction() == 0x267 && object->getUnitAI()->getCurrentTarget() == -1
          && state == 2)
        && object->getUnitAI()->getCurrentAction() != -1)
        return false;
    BUnitGroup *group = g_game->world.get()->getUnitGroup(object->m_unitGroupId);
    if (group != NULL && group->canUnitsActAlone(0) == 0)
        return false;
    return true;
}

// 0x52f260
void TribeTacticalAIModule::startTownDefence()
{
    RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
    if (townCentre == NULL)
        return;

    // Its villagers that chase a villager far from the town stopped; the
    // others that attack counted.
    int defenders = 0;
    for (int i = 0; i < m_villagers.m_count; i++) {
        RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (villager == NULL || villager->getUnitAI() == NULL || villager->m_state > 2)
            continue;
        if (villager->getUnitAI()->getOrder() != 700 || villager->getUnitAI()->getOrderPriority() > 50)
            continue;
        RGE_Static_Object *target =
            m_mainAI->m_worldPlayer->m_world->getObject(villager->getUnitAI()->getCurrentTarget());
        if (target == NULL)
            continue;
        defenders++;
        if (target->m_master->m_objectClass == 4
            && townCentre->distance_squared_to(villager)
                   > (float)(m_strategicNumbers[74] * m_strategicNumbers[74])) {
            stopUnit(villager->m_id, 100);
            defenders--;
        }
    }

    // The intruding civilians that build near the town attacked by its
    // villagers, when it has fewer than two soldiers.
    if (m_soldiers.m_count > 1)
        return;
    int most = m_strategicNumbers[257];
    if (most == -1)
        most = m_villagers.m_count;
    int count = m_mainAI->m_informationAI.m_intruderCivilians.m_count;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *intruder =
            m_mainAI->m_worldPlayer->m_world->getObject(m_mainAI->m_informationAI.m_intruderCivilians[i]);
        if (intruder == NULL || intruder->getUnitAI() == NULL || intruder->m_state > 2)
            continue;
        unsigned char visible = intruder->get_visible(m_mainAI->m_worldPlayer);
        if (visible == 0 || (visible == 0x80 && intruder->m_master->m_fogVisibility == 0))
            continue;
        if (intruder->getUnitAI()->getCurrentAction() != 0x25a)
            continue;
        if (townCentre->distance_to(intruder) > (float)m_strategicNumbers[74])
            continue;
        if (countSoldiersAttacking(intruder->m_id) > 0)
            continue;
        // TODO(decomp): the attackers wanted are two less those that attack
        // it already, counted once: one attacker already makes none more.
        int attackers = countVillagersAttacking(intruder->m_id);
        int wanted = 2 - attackers;
        for (int j = 0; j < m_villagers.m_count; j++) {
            if (attackers >= wanted || defenders >= most)
                break;
            RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[j]);
            if (villager == NULL || villager->getUnitAI() == NULL || villager->m_state > 2)
                continue;
            if (villager->getUnitAI()->getCurrentAction() == 600 || villager->getUnitAI()->getOrder() == 700
                || villager->getUnitAI()->getOrder() == 0x2c6)
                continue;
            float range = 10.0f;
            if (villager->distance_squared_to(intruder) > range * range)
                continue;
            if (m_sentUnits.containsValue(villager->m_id))
                continue;
            if (villager->canReachObject(intruder->m_id, villager->getMaxRange(), 0, -1, -1, 0) == 0)
                continue;
            if (sendToAttack(villager->m_id, intruder->m_x, intruder->m_y, intruder->m_id,
                             intruder->m_owner->m_index, NULL, 0, -1, 0, 50)
                != 0) {
                defenders++;
                attackers++;
            }
        }
    }
}

// 0x52f690
bool TribeTacticalAIModule::runTownDefence(unsigned int start, unsigned int budget)
{
    if (m_mainAI->m_informationAI.m_intruderBuildings.m_count <= 0)
        return true;
    for (;;) {
        switch (m_townDefencePart) {
        case 1:
            // Its free soldiers in no group sent against the buildings.
            for (; m_townDefenceIndex < m_soldiers.m_count; m_townDefenceIndex++) {
                if (m_mainAI->m_worldPlayer->m_world->getTime() - start > budget)
                    return false;
                RGE_Static_Object *soldier = m_mainAI->m_worldPlayer->m_world->getObject(m_soldiers[m_townDefenceIndex]);
                if (soldier != NULL && soldier->m_state <= 2 && soldier->getUnitAI() != NULL
                    && getGroupOf(soldier->m_id) == NULL && sendAgainstIntruderBuilding(soldier))
                    m_townDefenceSentCount++;
            }
            m_townDefencePart = 2;
            m_townDefenceIndex = 0;
            break;
        case 2: {
            // The attack groups near the town given a better building.
            RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
            if (townCentre == NULL)
                return true;
            TacticalAIGroup *group = m_groups.m_next;
            for (int i = 0; group != &m_groups && group != NULL && i <= m_townDefenceIndex; i++)
                group = group->m_next;
            while (group != &m_groups && group != NULL) {
                if (group->m_type == 100
                    && (group->m_state == 0 || group->m_state == 1 || group->m_state == 2
                        || group->m_state == 18)
                    && townCentre->distance_to_place(group->m_middleX, group->m_middleY, 0.0f)
                           < (float)m_strategicNumbers[74] * 1.2f) {
                    int targetValue = -1;
                    if (group->m_state == 2) {
                        RGE_Static_Object *target = m_mainAI->m_worldPlayer->m_world->getObject(group->m_targetId);
                        if (target != NULL) {
                            if (m_mainAI->m_informationAI.isBuilding(target) == 0)
                                goto next;
                            targetValue = buildingTargetValue(target->m_master->m_id);
                        }
                    }
                    {
                        RGE_Static_Object *leader = m_mainAI->m_worldPlayer->m_world->getObject(group->getMember(0));
                        if (leader == NULL)
                            goto next;
                        int building = m_mainAI->m_informationAI.findIntruderBuildingTarget(leader);
                        if (building < 0 || building == group->m_targetId)
                            goto next;
                        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(building);
                        if (object == NULL)
                            goto next;
                        int value = buildingTargetValue(object->m_master->m_id);
                        if (value < targetValue || value <= buildingTargetValue(70))
                            goto next;
                        if (leader->canReachObject(building, leader->getMaxRange(), 0, -1, -1, 0) != 0) {
                            group->m_targetId = building;
                            group->m_targetMasterId = object->m_master->m_id;
                            group->m_targetX = object->m_x;
                            group->m_targetY = object->m_y;
                            group->m_targetZ = object->m_z;
                            group->m_state = 2;
                            group->task(this, m_mainAI, 2, 0);
                        }
                    }
                }
            next:
                group = group->m_next;
                m_townDefenceIndex++;
                if (m_mainAI->m_worldPlayer->m_world->getTime() - start > budget)
                    return false;
            }
            m_townDefencePart = 3;
            m_townDefenceIndex = 0;
            break;
        }
        case 3: {
            // Without soldiers sent, its villagers.
            if (m_townDefenceSentCount > 0)
                return true;
            int most = m_strategicNumbers[257];
            if (most <= -1)
                most = m_villagers.m_count;
            int sent = 0;
            while (m_townDefenceIndex < m_villagers.m_count && sent < most) {
                if (m_mainAI->m_worldPlayer->m_world->getTime() - start > budget)
                    return false;
                RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[m_townDefenceIndex]);
                if (villager != NULL && villager->m_state <= 2 && villager->getUnitAI() != NULL
                    && sendAgainstIntruderBuilding(villager)) {
                    sent++;
                    m_townDefenceSentCount++;
                }
                m_townDefenceIndex++;
            }
            return true;
        }
        default:
            return true;
        }
    }
}

// 0x52fb80
int TribeTacticalAIModule::sendToExplore(int id, float x, float y, int makeExplorer)
{
    m_sentUnits.addUnique(id);
    if (makeExplorer == 1) {
        if (!m_explorers.contains(id))
            m_explorers.add(id);
        removeGatherer(id);
    }
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    player->unitOrder(player->m_index, id, 0x2c1, -1, -1, x, y, -1.0f, 1.0f, 1, 0, 1);
    return 1;
}

// 0x52fc70
void TribeTacticalAIModule::moveAwayFrom(RGE_Static_Object *from, ManagedArray<int> *units, float range,
                                         float distance)
{
    if (from == NULL)
        return;
    for (int i = 0; i < units->m_count; i++) {
        RGE_Static_Object *unit = m_mainAI->m_worldPlayer->m_world->getObject((*units)[i]);
        if (unit == NULL || unit->getUnitAI() == NULL || unit->m_state > 2)
            continue;
        if (unit->getUnitAI()->getCurrentAction() != -1)
            continue;
        if (from->distance_squared_to(unit) > range * range)
            continue;
        float dy = unit->m_y - from->m_y;
        float dx = unit->m_x - from->m_x;
        float lengthSquared = dy * dy + dx * dx;
        if (lengthSquared < 1e-07f)
            continue;
        float length = (float)sqrt(lengthSquared);
        sendToPlace(unit->m_id, 1.0f / length * dx * distance + unit->m_x, 1.0f / length * dy * distance + unit->m_y,
                    0.0f, 50);
    }
}

// 0x52fde0
int TribeTacticalAIModule::sendToPlace(int id, float x, float y, float range, int priority)
{
    int order = 0x2c6;
    bool middle = false;
    if (fabs((float)(m_mainAI->m_worldPlayer->m_world->m_map->m_width / 2) - x) <= 3.0f
        && fabs((float)(m_mainAI->m_worldPlayer->m_world->m_map->m_height / 2) - y) <= 3.0f) {
        if (g_game->world->getGameOptions()->mGameMode == 6)
            middle = true;
    }
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if ((object == NULL || object->m_master->m_objectClass != 4) && m_strategicNumbers[247] == 1 && !middle)
        order = 0x2dd;
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    player->unitOrder(player->m_index, id, order, -1, -1, x, y, 1.0f, range, 1, 0, priority);
    return 1;
}

// GameOptions::getDifficulty as the executable calls it in this file: its
// copy kept out of line (0x515990, claimed in taimdmd.cpp), not expanded
// (lever cm: a local derived struct with a method that is not inlined).
struct GameOptionsCalledDifficulty : GameOptions {
    __declspec(noinline) ref_ptr<const Difficulty> getDifficultyCalled() const { return mrefDifficulty; }
};
static inline ref_ptr<const Difficulty> calledDifficulty(const GameOptions *options)
{
    return static_cast<const GameOptionsCalledDifficulty *>(options)->getDifficultyCalled();
}

// 0x52ff40
void TribeTacticalAIModule::notify(int id, int unk2, int message, int otherId, int unk5, int unk6)
{
    RGE_Static_Object *object = m_mainAI->m_player2->m_world->getObject(id);
    if (message != 0x72 && message != 0x73 && message != 0x6d && message != 0x6e && message != 0x6c
        && message != 0x88 && message != 0x68 && object == NULL)
        return;
    unsigned int start = m_mainAI->m_worldPlayer->m_world->getTime();
    switch (message) {
    case 0x68:
        clearBuildingPlace(otherId);
        return;
    case 0x6c:
        m_mainAI->m_informationAI.seeObject(g_game->world->getObject(otherId), 0);
        return;
    case 0x6d:
        m_mainAI->m_informationAI.setWonderTargetPlayer(id, 1);
        return;
    case 0x6e:
        m_mainAI->m_informationAI.setWonderTargetPlayer(id, 0);
        return;
    case 0x72:
        m_mainAI->m_informationAI.setMonkTargetPlayer(id, 1);
        return;
    case 0x73:
        m_mainAI->m_informationAI.setMonkTargetPlayer(id, 0);
        return;
    case 0x88: {
        // A unit of its own: what it works on cancelled.
        RGE_Static_Object *unit = m_mainAI->m_worldPlayer->m_world->getObject(otherId);
        if (unit != NULL && unit->m_owner->m_index == m_mainAI->m_worldPlayer->m_index && unit->getUnitAI() != NULL) {
            RGE_Static_Object *target =
                m_mainAI->m_worldPlayer->m_world->getObject(unit->getUnitAI()->getCurrentTarget());
            if (target != NULL)
                static_cast<TRIBE_Command *>(m_mainAI->m_worldPlayer->m_world->m_commands)->cancelBuild(target);
        }
        return;
    }
    case 0x201: {
        // An object of its own (id) attacked by another's (otherId), once
        // until maintain lets it go (+0x2524, +0x2510).
        RGE_Static_Object *attacker = m_mainAI->m_player2->m_world->getObject(otherId);
        RGE_Static_Object *victim = m_mainAI->m_player2->m_world->getObject(id);
        if (attacker == NULL || attacker->m_owner->m_index == m_mainAI->m_worldPlayer->m_index
            || attacker->m_master->m_masterType == 60 || victim == NULL
            || m_attackedThisTurn.containsValue(victim->m_id) == true)
            return;
        m_attackedThisTurn.add(victim->m_id);
        m_attackedObjects.add(victim->m_id);
        TacticalAIGroup *group = getGroupOf(victim->m_id);
        if (m_strategicNumbers[231] != 0 && group != NULL && (group->m_type == 100 || group->m_type == 102)
            && group->m_state == 2)
            return;
        if (group != NULL && (group->m_type == 101 || group->m_type == 103))
            return;

        // Attacked by a player: an attack asked (sooner at the difficulty
        // levels 3 and 4: the number 104 lowered) for a villager that is
        // not a worker, or a unit not told to stop.
        if (attacker->m_owner->m_index != 0) {
            if ((m_villagers.containsValue(id) == true && m_explorers.containsValue(id) == false)
                || (victim->getUnitAI() != NULL && victim->getUnitAI()->getOrder() != 0x2c1)) {
                if (m_mainAI->m_worldPlayer->m_world->getGameOptions()->getDifficulty().pointer->m_id == 3)
                    m_strategicNumbers[104] -= 2;
                else if (m_mainAI->m_worldPlayer->m_world->getGameOptions()->getDifficulty().pointer->m_id == 4)
                    m_strategicNumbers[104]--;
                else
                    m_mainAI->m_tacticalAI.requestAttack(3);
            }
        }

        // The attacks by each player counted; the diplomacy AI dislikes a
        // human attacker more (or, an ally attacking often enough with the
        // number 215 at 1, makes it an enemy), and a computer ally that is
        // its enemy too.
        m_attacksBy[attacker->m_owner->m_index]++;
        if (attacker->m_owner->isComputer() == 0 && attacker->m_owner->m_index != 0) {
            if (m_mainAI->m_worldPlayer->isAllyOf(attacker->m_owner) == true
                && m_attacksBy[attacker->m_owner->m_index] >= m_strategicNumbers[221]
                && m_strategicNumbers[215] == 1) {
                m_mainAI->m_diplomacyAI.setUnbounded(attacker->m_owner->m_index, 1);
                m_mainAI->m_diplomacyAI.setFeeling(attacker->m_owner->m_index, 0, 100);
                m_mainAI->m_diplomacyAI.requestRelation(attacker->m_owner->m_index, 3);
                m_mainAI->m_diplomacyAI.setUnbounded(attacker->m_owner->m_index, 0);
            } else {
                m_mainAI->m_diplomacyAI.changeFeeling(attacker->m_owner->m_index, 2, m_strategicNumbers[178]);
                m_mainAI->m_diplomacyAI.changeFeeling(attacker->m_owner->m_index, 0, m_strategicNumbers[178]);
            }
        } else if (m_mainAI->m_worldPlayer->isAllyOf(attacker->m_owner) == true
                   && m_mainAI->m_worldPlayer->m_world->m_players[attacker->m_owner->m_index]->isEnemyOf(
                          m_mainAI->m_worldPlayer)
                          == true) {
            m_mainAI->m_diplomacyAI.setUnbounded(attacker->m_owner->m_index, 1);
            m_mainAI->m_diplomacyAI.setFeeling(attacker->m_owner->m_index, 0, 100);
            m_mainAI->m_diplomacyAI.requestRelation(attacker->m_owner->m_index, 3);
            m_mainAI->m_diplomacyAI.setUnbounded(attacker->m_owner->m_index, 0);
        }
        int attackerPlayer = attacker->m_owner->m_index;
        if (attackerPlayer != 0)
            m_mainAI->m_informationAI.recordAttackAt(
                0, (unsigned char)(int)victim->m_x, (unsigned char)(int)victim->m_y, attackerPlayer,
                (unsigned char)m_mainAI->m_worldPlayer->m_index, attacker->m_master->m_id,
                (unsigned char)victim->m_master->m_id, m_mainAI->m_worldPlayer->m_world->m_worldTime, -1);
        // TODO(decomp): the original's doing: the victim's master id (its low byte) as
        // objectClass, where recordAttack in taitacmd.cpp passes m_objectClass; the
        // executable pushes the master's +0x10 (0x53057b).

        // A villager defends itself (nothing more against a boar); a
        // fishing boat (class 21) stops and leaves its place.
        if (victim->m_master->m_objectClass == 4) {
            defendVillager(victim->m_id, attacker->m_id);
            if (TribeInformationAIModule::isBoar(attacker->m_master->m_id))
                return;
        }
        if (victim->m_master->m_objectClass == 21) {
            stopUnit(victim->m_id, 100);
            m_mainAI->m_informationAI.avoidAttackedPlace(victim->m_id, attacker->m_id, getStrategicNumber(243));
        }

        // A ready attack group (or a boats' one, the only kind against a
        // boat) within the number 20 of the attacker, whose leader can
        // reach it, sent against it (state 2, task 2).
        TribeInformationPoint place;
        place.x = (int)attacker->m_x;
        place.y = (int)attacker->m_y;
        TacticalAIGroup *ready;
        if (m_mainAI->m_informationAI.isBoat(attacker) == 1) {
            ready = findReadyGroupNear(102, m_strategicNumbers[20], &place);
        } else {
            ready = findReadyGroupNear(100, m_strategicNumbers[20], &place);
            if (ready == NULL)
                ready = findReadyGroupNear(102, m_strategicNumbers[20], &place);
        }
        if (ready != NULL) {
            RGE_Static_Object *leader = m_mainAI->m_worldPlayer->m_world->getObject(ready->getMember(0));
            if (leader != NULL) {
                TilePoint tile;
                tile.m_x = (int)attacker->m_x;
                tile.m_y = (int)attacker->m_y;
                tile.m_z = (int)attacker->m_z;
                if (leader->canReachTile(tile, leader->getMaxRange(), attacker->m_id, NULL, -1, -1, 0) == 1) {
                    ready->m_targetId = otherId;
                    ready->m_targetMasterId = attacker->m_master->m_id;
                    ready->m_targetX = attacker->m_x;
                    ready->m_targetY = attacker->m_y;
                    ready->m_targetZ = attacker->m_z;
                    ready->m_state = 2;
                    ready->task(this, m_mainAI, 2, 0);
                    return;
                }
            }
        }

        // Else free units sent: near the town centre (within the number 74
        // and 4), or for a wall, a gate or a class 3, everyone with a
        // priority below 100 (the town then marked under attack, its
        // villagers garrisoned and the allies asked for help); otherwise,
        // unless the town is under attack, the number 19 percent of those
        // of a priority below the number 20.
        RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
        float distance = FLT_MAX;
        if (townCentre != NULL)
            distance = townCentre->distance_to(victim);
        int wanted;
        int everyone;
        if ((float)(m_strategicNumbers[74] + 4) > distance) {
            m_townUnderAttack = 1;
            everyone = 1;
        } else {
            everyone = 0;
            if (m_townUnderAttack != 0)
                return;
        }
        short kind = victim->m_master->m_objectClass;
        if (everyone != 0 || kind == 27 || kind == 39 || kind == 3) {
            // The two collections sequenced. The warships'
            // clears the list (+0x2144) and the soldiers' appends to it; the
            // operands of `+` are unsequenced, and this compiler calls the
            // soldiers' first (callorderscan CALLS), leaving the warships
            // alone in the list. The executable calls the warships' first.
            wanted = collectWarshipsAndSiege(100, -1, 1);
            wanted += collectSoldiersByPriority(100, -1, 0, 1);
            garrisonVillagers(victim, attacker);
            if (townCentre != NULL)
                askAlliesForHelp(attacker->m_owner->m_index, (int)townCentre->m_x, (int)townCentre->m_y);
            else
                askAlliesForHelp(attacker->m_owner->m_index, (int)victim->m_x, (int)victim->m_y);
        } else {
            int count;
            if (m_mainAI->m_informationAI.isBoat(attacker) == 1)
                count = collectWarshipsAndSiege(m_strategicNumbers[20], -1, 1);
            else {
                // Sequenced as above.
                count = collectWarshipsAndSiege(m_strategicNumbers[20], -1, 1);
                count += collectSoldiersByPriority(m_strategicNumbers[20], -1, 0, 1);
            }
            wanted = m_strategicNumbers[19] * count / 100;
        }
        int sent = 0;
        for (int i = 0; i < m_freeUnits.m_count && sent < wanted; i++) {
            if (i > 1
                && (unsigned int)(float)(m_mainAI->m_player2->m_world->getTimeScale() * 10.0f) // x87.h
                       < m_mainAI->m_worldPlayer->m_world->getTime() - start)
                break;
            RGE_Static_Object *unit = m_mainAI->m_player2->m_world->getObject(m_freeUnits[i]);
            if (unit == NULL || unit->getUnitAI() == NULL || unit->getUnitAI()->canAttack(attacker) == 0)
                continue;
            // Not one attacking something else (but a wall) by an order of
            // 100 or more, nor one with an order other than an attack of
            // a lesser priority; within the number 20 of the victim unless
            // everyone goes; a monk only when it can convert the attacker.
            RGE_Static_Object *target =
                m_mainAI->m_worldPlayer->m_world->getObject(unit->getUnitAI()->getCurrentTarget());
            if (unit->getUnitAI()->getCurrentAction() == 600 && unit->getUnitAI()->getOrderPriority() >= 100
                && target != NULL && target->m_master->m_objectClass != 27)
                continue;
            if (unit->getUnitAI()->getOrder() != -1
                && (unit->getUnitAI()->getOrder() != 700 || unit->getUnitAI()->getOrderPriority() >= 100))
                continue;
            if ((int)victim->distance_to(unit) > m_strategicNumbers[20] && everyone == 0)
                continue;
            if (unit->m_master->m_objectClass == 18
                && (unit->getUnitAI() == NULL || unit->getUnitAI()->canConvert(attacker->m_id, 0) == 0))
                continue;
            if (canReach(unit, attacker, unit->getPositionVector(), attacker->getPositionVector(), unit->getMaxRange(),
                         NULL, -1, -1, 0, NULL, NULL)
                != 0) {
                sendToAttack(unit->m_id, attacker->m_x, attacker->m_y, attacker->m_id, attacker->m_owner->m_index, NULL,
                             0, -1, 0, 100);
                sent++;
            }
        }
        return;
    }
    }
}

// 0x530ba0
int TribeTacticalAIModule::getExplorerCount()
{
    return m_explorers.m_count;
}

// 0x530bb0
int TribeTacticalAIModule::getGathererCount()
{
    return m_gathererCount;
}

// The linker's one body with RGE_Moving_Object's slot 130, at 0x4b0a40.
int TribeTacticalAIModule::getCivilianCount()
{
    return m_villagers.m_count;
}

// 0x530bc0
int TribeTacticalAIModule::countGroups(int kind, int state)
{
    int count = 0;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if ((kind == -1 || group->m_type == kind) && (state == -1 || group->m_state == state))
            count++;
    }
    return count;
}

// 0x530c10
int TribeTacticalAIModule::countTargetObjects()
{
    if (m_targetPlayers.m_count > 0)
        return m_mainAI->m_informationAI.countObjects(-1, m_targetPlayers[0]);
    return 0;
}

// 0x530c60
int TribeTacticalAIModule::countLandExploreMembers()
{
    return countGroupMembers(0x65);
}

// 0x530c70
int TribeTacticalAIModule::collectSoldiersByPriority(int priority, int compare, int clear, int finishedAttacks)
{
    int count = 0;
    if (clear == 1)
        m_freeUnits.m_count = 0;
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_player2->m_world->getObject(m_soldiers[i]);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        if (m_sentUnits.contains(m_soldiers[i]))
            continue;
        // Free: idle, or (when asked) attacking a target that is gone or a
        // wall; else taken by the priority of its order: below the one
        // given (compare < 0), equal to it (0), above it (> 0).
        bool free = false;
        if (object->getUnitAI()->getCurrentAction() == -1) {
            free = true;
        } else if (finishedAttacks != 0 && object->getUnitAI()->getCurrentAction() == 600) {
            RGE_Static_Object *target =
                m_mainAI->m_worldPlayer->m_world->getObject(object->getUnitAI()->getCurrentTarget());
            if (target == NULL || target->m_master->m_objectClass == 27)
                free = true;
        }
        if (compare < 0) {
            if (!free && object->getUnitAI()->getOrderPriority() >= priority)
                continue;
        } else if (compare == 0) {
            if (!free && object->getUnitAI()->getOrderPriority() != priority)
                continue;
        } else {
            if (!free && object->getUnitAI()->getOrderPriority() <= priority)
                continue;
        }
        m_freeUnits.add(m_soldiers[i]);
        count++;
    }
    return count;
}

// 0x530e40
int TribeTacticalAIModule::collectFreeFishingBoats()
{
    int count = 0;
    m_freeUnits.m_count = 0;
    for (int i = 0; i < m_fishingBoats.m_count; i++) {
        if (getGroupOf(m_fishingBoats[i]) == NULL) {
            m_freeUnits.addUnique(m_fishingBoats[i]);
            count++;
        }
    }
    return count;
}

// 0x530f30
int TribeTacticalAIModule::collectFreeSoldiers()
{
    int count = 0;
    m_freeUnits.m_count = 0;
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *object = g_game->world->getObject(m_soldiers[i]);
        if (object == NULL || object->m_master->m_objectClass == 43)
            continue;
        bool easier = !g_game->getGameOptions().pointer->getDifficulty().pointer->allows(0);
        if (easier && object->m_master->m_objectClass == 18)
            continue;
        if (getGroupOf(m_soldiers[i]) == NULL) {
            m_freeUnits.add(m_soldiers[i]);
            count++;
        }
    }
    return count;
}

// 0x5310e0
int TribeTacticalAIModule::collectFreeTradeBoats()
{
    int count = 0;
    m_freeUnits.m_count = 0;
    for (int i = 0; i < m_tradeBoats.m_count; i++) {
        if (getGroupOf(m_tradeBoats[i]) == NULL) {
            m_freeUnits.addUnique(m_tradeBoats[i]);
            count++;
        }
    }
    return count;
}

// 0x5311d0
int TribeTacticalAIModule::collectFreeTradeCarts()
{
    int count = 0;
    m_freeUnits.m_count = 0;
    for (int i = 0; i < m_tradeCarts.m_count; i++) {
        if (getGroupOf(m_tradeCarts[i]) == NULL) {
            m_freeUnits.addUnique(m_tradeCarts[i]);
            count++;
        }
    }
    return count;
}

// 0x5312c0
int TribeTacticalAIModule::collectFreeTransports()
{
    int count = 0;
    m_freeUnits.m_count = 0;
    for (int i = 0; i < m_transports.m_count; i++) {
        if (getGroupOf(m_transports[i]) == NULL) {
            m_freeUnits.addUnique(m_transports[i]);
            count++;
        }
    }
    return count;
}

// 0x5313b0
int TribeTacticalAIModule::collectFreeWarships()
{
    int count = 0;
    m_freeUnits.m_count = 0;
    for (int i = 0; i < m_warships.m_count; i++) {
        if (getGroupOf(m_warships[i]) == NULL) {
            m_freeUnits.addUnique(m_warships[i]);
            count++;
        }
    }
    return count;
}

// 0x5314a0
int TribeTacticalAIModule::countGroupMembers(int kind)
{
    int count = 0;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (kind == -1 || group->m_type == kind)
            count += group->m_memberCount;
    }
    return count;
}

// 0x5314e0
int TribeTacticalAIModule::collectWarshipsAndSiege(int priority, int compare, int finishedAttacks)
{
    int count = 0;
    m_freeUnits.m_count = 0;
    // The warships.
    for (int i = 0; i < m_warships.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_player2->m_world->getObject(m_warships[i]);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        if (m_sentUnits.contains(m_warships[i]))
            continue;
        bool free = false;
        if (object->getUnitAI()->getCurrentAction() == -1) {
            free = true;
        } else if (finishedAttacks != 0 && object->getUnitAI()->getCurrentAction() == 600) {
            RGE_Static_Object *target =
                m_mainAI->m_worldPlayer->m_world->getObject(object->getUnitAI()->getCurrentTarget());
            if (target == NULL || target->m_master->m_objectClass == 27)
                free = true;
        }
        if (compare < 0) {
            if (!free && object->getUnitAI()->getOrderPriority() >= priority)
                continue;
        } else if (compare == 0) {
            if (!free && object->getUnitAI()->getOrderPriority() != priority)
                continue;
        } else {
            if (!free && object->getUnitAI()->getOrderPriority() <= priority)
                continue;
        }
        m_freeUnits.add(m_warships[i]);
        count++;
    }
    // The soldiers of the classes 18 (monks), 13 and 54 (siege weapons);
    // one kept already counts again.
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_player2->m_world->getObject(m_soldiers[i]);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        if (m_sentUnits.contains(m_soldiers[i]))
            continue;
        short kind = object->m_master->m_objectClass;
        if (kind != 18 && kind != 13 && kind != 54)
            continue;
        bool free = false;
        if (object->getUnitAI()->getCurrentAction() == -1) {
            free = true;
        } else if (finishedAttacks != 0 && object->getUnitAI()->getCurrentAction() == 600) {
            RGE_Static_Object *target =
                m_mainAI->m_worldPlayer->m_world->getObject(object->getUnitAI()->getCurrentTarget());
            if (target == NULL || target->m_master->m_objectClass == 27)
                free = true;
        }
        if (compare < 0) {
            if (free || object->getUnitAI()->getOrderPriority() < priority) {
                m_freeUnits.addUnique(m_soldiers[i]);
                count++;
            }
        } else if (compare == 0) {
            if (free || object->getUnitAI()->getOrderPriority() == priority) {
                m_freeUnits.addUnique(m_soldiers[i]);
                count++;
            }
        } else {
            if (free || object->getUnitAI()->getOrderPriority() > priority) {
                m_freeUnits.addUnique(m_soldiers[i]);
                count++;
            }
        }
    }
    return count;
}

// 0x531980
int TribeTacticalAIModule::countBoatGroupsExploring()
{
    int count = 0;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        int kind = group->m_type;
        if ((kind == 0x66 || kind == 0x67 || kind == 0x68 || kind == 0x69 || kind == 0x6a) && group->m_state == 6)
            count++;
    }
    return count;
}

// 0x5319d0
int TribeTacticalAIModule::helpAttack(int from, int player, int x, int y)
{
    if (m_attackRequested == 0)
        return 0;
    m_mainAI->m_diplomacyAI.setFeeling(player, 0, 100);
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if ((group->m_type == 100 || group->m_type == 0x66) && group->m_wantedMemberCount > group->m_memberCount)
            group->m_wantedMemberCount = group->m_memberCount;
    }
    return 1;
}

// 0x531a50
TacticalAIGroup *TribeTacticalAIModule::findReadyGroupNear(int kind, int range, TribeInformationPoint *place)
{
    TacticalAIGroup *nearest = NULL;
    int nearestDistance = -1;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if ((kind == -1 || group->m_type == kind) && group->m_wantedMemberCount <= group->m_memberCount
            && group->isAtPlace(this, m_mainAI) != 0 && (group->m_flags & 1) != 0) {
            int dy = place->y - (int)group->m_placeY;
            int dx = place->x - (int)group->m_placeX;
            int distance = (int)(float)sqrt((float)(dx * dx + dy * dy));
            if ((distance < range && nearestDistance == -1) || distance < nearestDistance) {
                nearestDistance = distance;
                nearest = group;
            }
        }
    }
    return nearest;
}

// 0x531b40
void TribeTacticalAIModule::clearTargets()
{
    for (TacticalAITarget *target = m_targets.m_next; target != &m_targets && target != NULL;) {
        target->m_previous->m_next = target->m_next;
        target->m_next->m_previous = target->m_previous;
        TacticalAITarget *next = target->m_next;
        delete target;
        target = next;
    }
}

// 0x531ba0
int TribeTacticalAIModule::removeGroups(int kind)
{
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_type == kind || kind == -1) {
            group->m_previous->m_next = group->m_next;
            group->m_next->m_previous = group->m_previous;
            TacticalAIGroup *previous = group->m_previous;
            delete group;
            m_groupCount--;
            group = previous;
        }
    }
    return 1;
}

// 0x531c20
int TribeTacticalAIModule::removeFromGroup(int id)
{
    TacticalAIGroup *group = getGroupOf(id);
    if (group == NULL)
        return 0;
    int removed = group->removeMember(id);
    if (group->m_memberCount == 0)
        removeGroup(group->m_id);
    return removed;
}

// 0x531c70
void TribeTacticalAIModule::removeWorker(int id)
{
    m_explorers.removeValue(id);
    removeGatherer(id);
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (object != NULL && object->getUnitAI() != NULL
        && (object->getUnitAI()->getCurrentAction() == 0x261 || object->getUnitAI()->getCurrentAction() == 0x265)) {
        TacticalAIEntry *entry = getGatherer(id);
        if (entry != NULL)
            m_gatherPlan.m_gatherers[entry->m_resource]--;
    }
}

// 0x531d00
int TribeTacticalAIModule::removeGatherer(int id)
{
    if (id == -1) {
        log("ERROR removing gatherer id -1.");
        return 0;
    }
    for (int i = 0; i < 250; i++) {
        if (m_gathererEntries[i].m_id == id) {
            m_gathererEntries[i].m_id = -1;
            m_gathererEntries[i].m_resource = -1;
            m_gathererEntries[i].m_quota = -1;
            m_gathererEntries[i].m_gatheredAmount = -1;
            m_gathererEntries[i].m_targetId = -1;
            m_gathererCount--;
            for (; i < 249 && m_gathererEntries[i + 1].m_id != -1; i++) {
                m_gathererEntries[i].m_id = m_gathererEntries[i + 1].m_id;
                m_gathererEntries[i].m_resource = m_gathererEntries[i + 1].m_resource;
                m_gathererEntries[i].m_quota = m_gathererEntries[i + 1].m_quota;
                m_gathererEntries[i].m_gatheredAmount = m_gathererEntries[i + 1].m_gatheredAmount;
                m_gathererEntries[i].m_targetId = m_gathererEntries[i + 1].m_targetId;
                m_gathererEntries[i + 1].m_id = -1;
                m_gathererEntries[i + 1].m_resource = -1;
                m_gathererEntries[i + 1].m_quota = -1;
                m_gathererEntries[i + 1].m_gatheredAmount = -1;
                m_gathererEntries[i + 1].m_targetId = -1;
            }
            return 1;
        }
    }
    return 0;
}

// 0x531df0
int TribeTacticalAIModule::removeGroup(int groupId)
{
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_id == groupId) {
            group->m_previous->m_next = group->m_next;
            group->m_next->m_previous = group->m_previous;
            delete group;
            m_groupCount--;
            return 1;
        }
    }
    return 0;
}

// 0x531e60
void TribeTacticalAIModule::requestHunters(int count)
{
    for (int i = 0; i < m_gathererCount; i++) {
        TacticalAIEntry *entry = &m_gathererEntries[i];
        if (entry->m_resource != 0)
            continue;
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_objects->findById(entry->m_id);
        if (object == NULL || object->getUnitAI() == NULL || object->m_state > 2)
            continue;
        if (object->getUnitAI()->getCurrentAction() == 0x265 || object->getUnitAI()->getCurrentAction() == 0x261
            || object->getUnitAI()->getCurrentAction() == 0x278) {
            if (object->getActionTarget() != NULL) {
                int master = object->getActionTarget()->m_master->m_id;
                if (master != -1 && (master == 0x30 || master == 0x336 || master == 0x3a8 || master == 0x473)) {
                    RGE_Static_Object *prey = object->getActionTarget();
                    if (object->m_id != -1)
                        sendHelpers(object->m_id, count, prey->m_id);
                    return;
                }
            }
        }
    }
}

// 0x531f90
int TribeTacticalAIModule::getGatherQuota(int)
{
    return m_strategicNumbers[148];
}

// 0x531fa0
bool TribeTacticalAIModule::resendGatherer(TacticalAIEntry *entry, int *tried, unsigned int start)
{
    tried[entry->m_resource] = 1;
    int sent = sendGatherer(entry->m_id, entry->m_resource, 0, start, NULL);
    if (sent == 1)
        return (bool)sent;
    entry->m_resource = -1;
    entry->m_quota = -1;
    entry->m_gatheredAmount = -1;
    return false;
}

// 0x531ff0
// TODO(decomp): the resources tried are not cleared before resendGatherer
// reads them, as in the executable.
void TribeTacticalAIModule::retaskGatherers(int resource, int count)
{
    int kind = resource != 5 ? resource : 0;
    int tried[4];
    for (int i = 0; i < m_gathererCount; i++) {
        TacticalAIEntry *entry = &m_gathererEntries[i];
        if (entry->m_resource != kind)
            continue;
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(entry->m_id);
        if (object == NULL || object->getUnitAI() == NULL || object->m_state > 2)
            continue;
        if (object->getUnitAI()->getCurrentAction() == 600 || object->getUnitAI()->getCurrentAction() == 0x25a
            || object->getUnitAI()->getCurrentAction() == 0x26a)
            continue;
        if (resource == 5) {
            if (object->getUnitAI()->getCurrentAction() != 0x265 || object->getActionTarget() == NULL)
                continue;
            int master = object->getActionTarget()->m_master->m_id;
            if (master == -1 || !TribeInformationAIModule::isBoar(master))
                continue;
        }
        resendGatherer(entry, tried, m_mainAI->m_worldPlayer->m_world->getTime());
        if (--count == 0)
            break;
    }
}

// 0x532160
void TribeTacticalAIModule::retreatNow()
{
    Vector3 town = *(Vector3 *)&m_town;
    RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
    std::vector<RGE_Static_Object *> units;
    int room = m_soldiers.m_count + unk_0x134.m_count;
    if (room <= m_warships.m_count)
        room = m_warships.m_count;
    units.reserve(room);
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *unit = m_mainAI->m_worldPlayer->m_world->getObject(m_soldiers[i]);
        if (unit != NULL && unit->m_master->m_objectClass != 43)
            units.push_back(unit);
    }
    for (int i = 0; i < unk_0x134.m_count; i++) {
        RGE_Static_Object *unit = m_mainAI->m_worldPlayer->m_world->getObject(unk_0x134[i]);
        if (unit != NULL && unit->m_master->m_objectClass != 43)
            units.push_back(unit);
    }
    if (units.size() != 0) {
        if (townCentre != NULL)
            m_mainAI->m_worldPlayer->m_world->m_commands->sendWork(&units[0], (short)units.size(), townCentre,
                                                                  townCentre->m_x, townCentre->m_y);
        else
            m_mainAI->m_worldPlayer->m_world->m_commands->sendWork(&units[0], (short)units.size(), townCentre,
                                                                  town.x, town.y);
    }
    RGE_Static_Object *dock = m_mainAI->findObject(-1, 45, -1, -1, -1, -1, -1, -1, -1, -1);
    units.clear();
    for (int i = 0; i < m_warships.m_count; i++) {
        RGE_Static_Object *boat = m_mainAI->m_worldPlayer->m_world->getObject(m_warships[i]);
        if (boat != NULL)
            units.push_back(boat);
    }
    if (units.size() != 0) {
        if (dock != NULL)
            m_mainAI->m_worldPlayer->m_world->m_commands->sendWork(&units[0], (short)units.size(), dock, dock->m_x,
                                                                  dock->m_y);
        else
            m_mainAI->m_worldPlayer->m_world->m_commands->sendWork(&units[0], (short)units.size(), dock, town.x,
                                                                  town.y);
    }
}

// 0x532510
int TribeTacticalAIModule::placeGroupAtLeader(TacticalAIGroup *group)
{
    RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
    if (leader == NULL)
        return 0;
    float x = leader->m_x;
    float y = leader->m_y;
    float z = leader->m_z;
    group->m_placeX = x;
    group->m_placeY = y;
    group->m_placeZ = z;
    return 1;
}

// 0x532570
void TribeTacticalAIModule::markOnPlacementMap(InfluenceMap *map)
{
    TribeInformationPoint first;
    TribeInformationPoint second;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_placeX == -1.0f)
            continue;
        int radius = m_mainAI->m_informationAI.areaRadius(group->m_wantedMemberCount);
        int half = radius / 2;
        first.x = (int)(group->m_placeX - (float)half);
        first.y = (int)(group->m_placeY - (float)half);
        m_mainAI->m_informationAI.clampToMap(&first);
        second.x = (int)((float)half + group->m_placeX);
        second.y = (int)((float)half + group->m_placeY);
        m_mainAI->m_informationAI.clampToMap(&second);
        map->setArea(first.x, first.y, second.x, second.y, 0xff);
        first.x = (int)(group->m_placeX - (float)radius);
        first.y = (int)(group->m_placeY - (float)radius);
        m_mainAI->m_informationAI.clampToMap(&first);
        second.x = (int)((float)radius + group->m_placeX);
        second.y = (int)((float)radius + group->m_placeY);
        m_mainAI->m_informationAI.clampToMap(&second);
        map->lowerArea(first.x, first.y, second.x, second.y, 10);
    }
    for (int i = 0; i < unk_0x134.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->getObject(unk_0x134[i]);
        if (object == NULL)
            continue;
        second.x = (int)object->m_x;
        second.y = (int)object->m_y;
        m_mainAI->m_informationAI.clampToMap(&second);
        first.x = (int)object->m_x;
        first.y = (int)object->m_y;
        m_mainAI->m_informationAI.clampToMap(&first);
        map->setArea(second.x, second.y, first.x, first.y, 0xff);
        float radius = (float)m_mainAI->m_informationAI.areaRadius(1);
        second.x = (int)(object->m_x - radius);
        second.y = (int)(object->m_y - radius);
        m_mainAI->m_informationAI.clampToMap(&second);
        first.x = (int)(radius + object->m_x);
        first.y = (int)(radius + object->m_y);
        m_mainAI->m_informationAI.clampToMap(&first);
        map->lowerArea(second.x, second.y, first.x, first.y, 10);
    }
}

// 0x5328c0
// 0.923 (GameOptions::getDifficulty's out-of-line copy, 0x515990, called
// as the executable does, through calledDifficulty, and the modes'
// delays written in the executable's sense, ifflip):
// the tests, calls, factors and stores are the executable's in its order;
// it keeps the two factors of a level in frame slots across the call (two
// attempts; layout only). notify (0x52ff40) calls the copy too, but
// written so it drops (0.968 -> 0.964): left expanded there.
void TribeTacticalAIModule::setStrategicNumber(int number, int value)
{
    if ((unsigned int)number > 299)
        return;
    m_strategicNumbers[number] = value;
    if (value > 0
        && (number == 16 || number == 26 || number == 59 || number == 60 || number == 36 || number == 58
            || number == 104 || number == 19 || number == 20 || number == 227 || number == 228)
        && m_strategicNumbers[229] != 1) {
        // The numbers the difficulty scales: below the hardest, smaller
        // groups and forces, and more time (the number 104) before they
        // act; more so in the game modes 3 to 5 (GameOptions::isScenarioMode, 0x52f180).
        int difficulty = calledDifficulty(m_mainAI->m_worldPlayer->m_world->getGameOptions()).pointer->m_id;
        float high = 1.0f;
        float low = 1.0f;
        int delay = 0;
        float groupFactor = 1.0f;
        float forceFactor = 1.0f;
        float countFactor = 1.0f;
        float sizeFactor = 1.0f;
        switch (difficulty) {
        case 1: {
            bool modes = g_game->getGameOptions().pointer->isScenarioMode();
            if (modes) {
                forceFactor = 0.8f;
                groupFactor = 0.8f;
                countFactor = low;
                sizeFactor = 0.8f;
            } else {
                forceFactor = 1.0f;
                groupFactor = high;
                countFactor = high;
                sizeFactor = high;
            }
            break;
        }
        case 2: {
            high = 0.75f;
            low = 0.6f;
            bool modes = g_game->getGameOptions().pointer->isScenarioMode();
            delay = !modes ? 240 : 600;
            forceFactor = low;
            groupFactor = high;
            countFactor = high;
            sizeFactor = low;
            break;
        }
        case 3: {
            high = 0.5f;
            low = 0.4f;
            bool modes = g_game->getGameOptions().pointer->isScenarioMode();
            delay = !modes ? 900 : 1200;
            forceFactor = low;
            groupFactor = high;
            countFactor = high;
            sizeFactor = low;
            break;
        }
        case 4: {
            high = 0.25f;
            low = 0.2f;
            bool modes = g_game->getGameOptions().pointer->isScenarioMode();
            delay = modes ? 1800 : 1260;
            forceFactor = low;
            groupFactor = high;
            countFactor = high;
            sizeFactor = low;
            break;
        }
        }
        switch (number) {
        case 16:
        case 26:
        case 59:
        case 60:
            m_strategicNumbers[number] = (int)(m_strategicNumbers[number] * groupFactor);
            if (m_strategicNumbers[number] == 0)
                m_strategicNumbers[number] = 1;
            break;
        case 19:
        case 20:
            m_strategicNumbers[number] = (int)(m_strategicNumbers[number] * sizeFactor);
            if (m_strategicNumbers[number] == 0)
                m_strategicNumbers[number] = 1;
            break;
        case 36:
        case 58:
            m_strategicNumbers[number] = (int)(m_strategicNumbers[number] * forceFactor);
            if (m_strategicNumbers[number] == 0)
                m_strategicNumbers[number] = 1;
            break;
        case 104:
            m_strategicNumbers[number] += delay;
            break;
        case 227:
        case 228: {
            int scaled = (int)(m_strategicNumbers[number] * countFactor);
            m_strategicNumbers[number] = scaled == 0 ? 1 : scaled;
            break;
        }
        }
    }
    if (number == 86 || number == 87)
        m_mainAI->m_informationAI.findResourcesNearTown();
    if (number == 117 || number == 120 || number == 119 || number == 118 || number == 156 || number == 157
        || number == 158 || number == 159) {
        if (m_strategicNumbers[number] < 0)
            m_strategicNumbers[number] = 0;
        else if (m_strategicNumbers[number] > 100)
            m_strategicNumbers[number] = 100;
    }
    if (number == 20) {
        if (m_strategicNumbers[20] > 50)
            m_strategicNumbers[20] = 50;
        return;
    }
    if (number == 105) {
        m_mainAI->m_informationAI.setLearningEnabled(value);
        return;
    }
    if ((number == 43 || number == 44) && m_strategicNumbers[number] > 0)
        m_strategicNumbers[number] = 1;
    if (number == 230) {
        if (m_strategicNumbers[230] > 30)
            m_strategicNumbers[230] = 30;
    } else if (number == 204 && m_strategicNumbers[204] > 8) {
        m_strategicNumbers[204] = 8;
    }
}

// 0x532ea0
void TribeTacticalAIModule::planBoatGroups()
{
    // The boats' attack and explore groups left without members let go.
    ManagedArray<int> emptyGroups;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if ((group->m_type == 0x66 || group->m_type == 0x67) && group->m_memberCount == 0)
            emptyGroups.addUnique(group->m_id);
    }
    for (int i = 0; i < emptyGroups.m_count; i++)
        removeGroup(emptyGroups[i]);

    int attackGroups = countGroups(0x66, -1);
    int exploreGroups = countGroups(0x67, -1);

    // Each free fishing boat, trade boat and transport made a group of its
    // own (105, 106, 104) at its place; a transport's wants the strategic
    // number 66 more.
    collectFreeFishingBoats();
    while (m_freeUnits.m_count > 0) {
        int id = m_freeUnits[0];
        RGE_Static_Object *object = m_mainAI->getObject(id);
        if (object == NULL) {
            m_freeUnits.remove(id);
            continue;
        }
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            break;
        group->m_type = 0x69;
        group->m_wantedMemberCount = 1;
        group->addMember(id);
        group->m_placeX = object->m_x;
        group->m_placeY = object->m_y;
        group->m_placeZ = object->m_z;
        m_freeUnits.remove(id);
    }
    collectFreeTradeBoats();
    while (m_freeUnits.m_count > 0) {
        int id = m_freeUnits[0];
        RGE_Static_Object *object = m_mainAI->getObject(id);
        if (object == NULL) {
            m_freeUnits.remove(id);
            continue;
        }
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            break;
        group->m_type = 0x6a;
        group->m_wantedMemberCount = 1;
        group->addMember(id);
        group->m_placeX = object->m_x;
        group->m_placeY = object->m_y;
        group->m_placeZ = object->m_z;
        m_freeUnits.remove(id);
    }
    collectFreeTransports();
    while (m_freeUnits.m_count > 0) {
        int id = m_freeUnits[0];
        RGE_Static_Object *object = m_mainAI->getObject(id);
        if (object == NULL) {
            m_freeUnits.remove(id);
            continue;
        }
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            break;
        group->m_type = 0x68;
        group->m_wantedMemberCount = m_strategicNumbers[66] + 1;
        group->addMember(id);
        group->m_placeX = object->m_x;
        group->m_placeY = object->m_y;
        group->m_placeZ = object->m_z;
        m_freeUnits.remove(id);
    }

    // The boats' attack groups (102): one for each strategic number 59 of
    // warships (+0x15c), the number 58 at most; their explore groups (103):
    // one for each number 62 of the warships left, the number 61 at most.
    int wantedAttack = (int)ceil((float)m_warships.m_count / (float)m_strategicNumbers[59]);
    if (wantedAttack > m_strategicNumbers[58])
        wantedAttack = m_strategicNumbers[58];
    int wantedExplore = 0;
    int left = m_warships.m_count - m_strategicNumbers[59] * wantedAttack;
    if (left > 0) {
        wantedExplore = (int)ceil((float)left / (float)m_strategicNumbers[62]);
        if (wantedExplore > m_strategicNumbers[61])
            wantedExplore = m_strategicNumbers[61];
    }
    while (attackGroups < wantedAttack) {
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            break;
        group->m_type = 0x66;
        group->m_targetId = -1;
        group->m_targetMasterId = -1;
        group->m_state = 1;
        group->m_isUnderWay = 0;
        group->m_wantedMemberCount = m_strategicNumbers[59];
        attackGroups++;
    }
    while (attackGroups > wantedAttack) {
        TacticalAIGroup *group = findGroup(-1, 0x66, 0, -1);
        if (group == NULL) {
            group = findGroup(-1, 0x66, 1, -1);
            if (group == NULL)
                break;
        }
        if (groupFlag(group->m_flags, 3))
            break;
        removeGroup(group->m_id);
        attackGroups--;
    }
    while (exploreGroups < wantedExplore) {
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            break;
        group->m_type = 0x67;
        group->m_wantedMemberCount = m_strategicNumbers[62];
        exploreGroups++;
    }
    while (exploreGroups > wantedExplore) {
        TacticalAIGroup *group = findGroup(-1, 0x67, -1, -1);
        if (group == NULL)
            break;
        removeGroup(group->m_id);
        exploreGroups--;
    }
}

// 0x5335b0
void TribeTacticalAIModule::planGroups()
{
    // The groups left without members let go.
    ManagedArray<int> emptyGroups;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_memberCount == 0)
            emptyGroups.addUnique(group->m_id);
    }
    for (int i = 0; i < emptyGroups.m_count; i++)
        removeGroup(emptyGroups[i]);

    int attackGroups = countGroups(100, -1);
    int exploreGroups = countGroups(0x65, -1);

    // Each free trade cart made a trade group (109) of its own, at its
    // place.
    collectFreeTradeCarts();
    while (m_freeUnits.m_count > 0) {
        int id = m_freeUnits[0];
        RGE_Static_Object *object = m_mainAI->getObject(id);
        if (object == NULL) {
            m_freeUnits.remove(id);
            continue;
        }
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            break;
        group->m_type = 0x6d;
        group->m_wantedMemberCount = 1;
        group->addMember(id);
        group->m_placeX = object->m_x;
        group->m_placeY = object->m_y;
        group->m_placeZ = object->m_z;
        m_freeUnits.remove(id);
    }

    // The explorers' groups (101): one for each strategic number 43 of
    // soldiers, the number 42 at most; the attack groups (100): one for
    // each number 16 of the soldiers left, the number 36 at most.
    int wantedExplore = (int)ceil((float)m_soldiers.m_count / (float)m_strategicNumbers[43]);
    if (wantedExplore > m_strategicNumbers[42])
        wantedExplore = m_strategicNumbers[42];
    int wantedAttack = 0;
    int left = m_soldiers.m_count - m_strategicNumbers[43] * wantedExplore;
    if (left > 0) {
        wantedAttack = (int)ceil((float)left / (float)m_strategicNumbers[16]);
        if (wantedAttack > m_strategicNumbers[36])
            wantedAttack = m_strategicNumbers[36];
    }
    while (exploreGroups < wantedExplore) {
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            break;
        group->m_type = 0x65;
        exploreGroups++;
        group->m_wantedMemberCount = m_strategicNumbers[43];
        group->m_targetId = -1;
        group->m_targetMasterId = -1;
        group->m_state = 1;
        group->m_isUnderWay = 0;
    }
    while (exploreGroups > wantedExplore) {
        TacticalAIGroup *group = findGroup(-1, 0x65, 0, -1);
        if (group == NULL) {
            group = findGroup(-1, 0x65, 1, -1);
            if (group == NULL)
                break;
        }
        removeGroup(group->m_id);
        exploreGroups--;
    }
    // An attack group wants the strategic number 16 and up to the number
    // 98 more at random, the number 26 at most.
    while (attackGroups < wantedAttack) {
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            break;
        int size = m_strategicNumbers[16] + debug_rand(__FILE__, 4191) % (m_strategicNumbers[98] + 1);
        group->m_type = 100;
        group->m_targetId = -1;
        if (size > m_strategicNumbers[26])
            size = m_strategicNumbers[26];
        group->m_targetMasterId = -1;
        group->m_wantedMemberCount = size;
        attackGroups++;
        group->m_state = 1;
        group->m_isUnderWay = 0;
    }
    while (attackGroups > wantedAttack) {
        TacticalAIGroup *group = findGroup(-1, 100, -1, -1);
        if (group == NULL || groupFlag(group->m_flags, 3))
            break;
        removeGroup(group->m_id);
        attackGroups--;
    }
}

// 0x533a60
int TribeTacticalAIModule::stopUnit(int id, int priority)
{
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    player->unitOrder(player->m_index, id, 0x2c2, -1, -1, -1.0f, -1.0f, -1.0f, -1.0f, 1, 0, priority);
    return 1;
}

// 0x533ac0
int TribeTacticalAIModule::getStrategicNumber(int number)
{
    if ((unsigned int)number <= 299)
        return m_strategicNumbers[number];
    return -1;
}

// 0x533ae0 (same 0.939, the target object a one-element array: the calls, their arguments, the tests and the
// stores match in order; the executable keeps the target and the current
// target in the place parameters' slots, reads the world player again for
// the order's `this` and tests `keepTarget` the other way round; three
// attempts, a layout only)
int TribeTacticalAIModule::sendToAttack(int id, float x, float y, int target, int targetPlayer, float *path,
                                        int pathCount, int unk, int keepTarget, int priority)
{
    if (id == -1)
        return 0;
    RGE_Static_Object *unit = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (unit == NULL || unit->getUnitAI() == NULL)
        return 0;
    if (path != NULL) {
        for (int i = 0; i < pathCount; i++)
            addWaypoint(id, (int)path[i * 4], (int)path[i * 4 + 1]);
    }
    if (target == -1) {
        float distance = unit->distance_to_place(x, y, 1.0f);
        sendToPlace(id, x, y, 1.0f, priorityFor(distance));
    } else {
        RGE_Static_Object *targetObject[1] = {m_mainAI->m_worldPlayer->m_world->getObject(target)};
        if (targetObject[0] == NULL)
            return 0;
        RGE_Static_Object *current = unit->getActionTarget();
        if (current != NULL && current->m_id == target)
            return 1;
        int order = 0;
        if (unit->getUnitAI() != NULL)
            order = unit->getUnitAI()->getOrder();
        bool attack = true;
        if ((current != NULL && keepTarget != 0) || order == 0x2db)
            attack = false;
        bool patrolling = order == 0x2dd && unit->m_master->m_objectClass != 4;
        short objectClass = unit->m_master->m_objectClass;
        bool siege = objectClass == 51 || objectClass == 54;
        if (!patrolling) {
            if (siege || (attack && (m_strategicNumbers[247] == 0 || objectClass == 4))) {
                int owner = targetObject[0]->m_owner->m_index;
                WorldPlayer *player = m_mainAI->m_worldPlayer;
                player->unitOrder(player->m_index, id, 700, targetObject[0]->m_id, owner, targetObject[0]->m_x,
                                  targetObject[0]->m_y, 1.0f, unit->getMaxRange(), 1, 0, priority);
            } else {
                int owner = targetObject[0]->m_owner->m_index;
                WorldPlayer *player = m_mainAI->m_worldPlayer;
                player->unitOrder(player->m_index, id, 0x2dd, targetObject[0]->m_id, owner, targetObject[0]->m_x,
                                  targetObject[0]->m_y, 1.0f, unit->getMaxRange(), 1, 0, priority);
            }
        }
    }
    m_sentUnits.add(id);
    return 1;
}

// 0x533da0
// 0.964: the calls, tests, stores and the group passed over are the
// executable's, in its order; the rest is the frame's slots and the
// leader's place copied through integer registers where the executable
// uses SSE ones (two attempts).
void TribeTacticalAIModule::runBoatGroups()
{
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        int kind = group->m_type;
        if (kind == 100 || kind == 101 || kind == 102 || kind == 103)
            continue;
        if (group->m_state != 0 && group->m_state != 1)
            continue;
        int atPlace = group->isAtPlace(this, m_mainAI);
        if (group->m_wantedMemberCount > group->m_memberCount) {
            if (atPlace != 0)
                continue;
        }
        else if (atPlace != 0 || group->m_memberCount <= 1) {
            if ((group->m_flags & 1) != 0) {
                int kind = group->m_type;
                if (kind == 105)
                    group->m_state = 8;
                else if (kind == 106)
                    group->m_state = 9;
                else if (kind == 104)
                    group->m_state = 1;
                continue;
            }
            if (atPlace != 0)
                continue;
        }
        group->task(this, m_mainAI, 7, 0);
    }

    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        int kind = group->m_type;
        if (kind == 100 || kind == 101 || kind == 102 || kind == 103 || kind == 109)
            continue;
        int state = group->m_state;
        if (state == 0 || state == 1)
            continue;
        if (group->m_isUnderWay == 0) {
            float x;
            float y;
            float z;
            if (kind == 105) {
                RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
                if (leader == NULL) {
                    group->m_state = 1;
                    continue;
                }
                int excludedCount = 0;
                int targetId = -1;
                int unk = -1;
                int excluded[5];
                if (countBoatGroupsExploring() > 0) {
                    for (int i = 0; i < 5; i++) {
                        float gatherX = 0.0f;
                        float gatherY = 0.0f;
                        int id = m_mainAI->m_informationAI.findGatherTarget(0, leader, &gatherX, &gatherY, &unk,
                                                                             excluded, excludedCount, 0);
                        RGE_Static_Object *target = m_mainAI->getObject(id);
                        targetId = id;
                        if (id != -1 && target != NULL) {
                            if (canReach(leader, target, leader->getPositionVector(), target->getPositionVector(),
                                         1.0f, NULL, -1, -1, 0, 0, 0) == 1)
                                break;
                            excluded[excludedCount] = id;
                            excludedCount++;
                            targetId = -1;
                        }
                    }
                }
                RGE_Static_Object *target = m_mainAI->getObject(targetId);
                if (targetId < 0 || target == NULL) {
                    group->m_state = 6;
                    group->task(this, m_mainAI, 6, 0);
                    group->m_isUnderWay = 1;
                    continue;
                }
                group->m_targetId = targetId;
                group->m_targetMasterId = target->m_master->m_id;
                x = target->m_x;
                y = target->m_y;
                z = target->m_z;
            }
            else if (group->m_type == 106) {
                RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
                if (leader == NULL) {
                    group->m_state = 1;
                    continue;
                }
                TribeInformationEntry34 *trade = m_mainAI->m_informationAI.findTradePlace(group->getMember(0));
                if (trade == NULL) {
                    group->m_state = 6;
                    group->task(this, m_mainAI, 6, 0);
                    group->m_isUnderWay = 1;
                    continue;
                }
                float length;
                // The entry's tile is the slot's TilePoint (the same three
                // words).
                if (leader->canReachTile(*(TilePoint *)&trade->m_tile, 1.0f, trade->m_id, &length, -1, -1, 0) == 0) {
                    group->m_state = 1;
                    continue;
                }
                group->m_targetId = trade->m_id;
                group->m_targetMasterId = trade->m_masterId;
                x = (float)trade->m_tile.x;
                y = (float)trade->m_tile.y;
                z = (float)trade->m_tile.z;
            }
            else {
                group->task(this, m_mainAI, group->m_state, 0);
                continue;
            }
            group->m_isUnderWay = 1;
            group->m_targetZ = z;
            group->m_targetY = y;
            group->m_targetX = x;
            group->task(this, m_mainAI, group->m_state, 0);
            continue;
        }
        if (state == 6) {
            int found = 0;
            if (kind == 106 && m_mainAI->m_informationAI.findTradePlace(group->getMember(0)) != NULL)
                found = 1;
            if (group->m_type == 105) {
                RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
                if (countBoatGroupsExploring() > 1) {
                    float x = 0.0f;
                    float y = 0.0f;
                    int unk = -1;
                    if (m_mainAI->m_informationAI.findGatherTarget(0, leader, &x, &y, &unk, NULL, 0, 0) != -1)
                        found = 1;
                }
                else if (leader != NULL && leader->getUnitAI() != NULL && leader->getUnitAI()->getOrder() != 0x2c1) {
                    group->m_state = 6;
                    group->task(this, m_mainAI, 6, 0);
                    group->m_isUnderWay = 1;
                }
            }
            if (found == 1) {
                RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
                if (leader == NULL)
                    continue;
                group->m_isUnderWay = 0;
                group->m_state = 1;
                group->m_targetId = -1;
                group->m_targetCount = 0;
                group->m_targetMasterId = -1;
                group->m_targetX = -1.0f;
                group->m_targetY = -1.0f;
                group->m_targetZ = -1.0f;
                group->m_placeX = leader->m_x;
                group->m_placeY = leader->m_y;
                group->m_placeZ = leader->m_z;
                group->task(this, m_mainAI, 1, 0);
                continue;
            }
        }
        if (group->m_state == 8) {
            if (m_mainAI->getObject(group->m_targetId) == NULL) {
                group->m_isUnderWay = 0;
                group->m_state = 1;
                group->m_targetId = -1;
                group->m_targetMasterId = -1;
                group->m_targetX = -1.0f;
                group->m_targetY = -1.0f;
                group->m_targetZ = -1.0f;
                group->m_targetCount = 0;
                continue;
            }
            RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
            if (leader != NULL && leader->getUnitAI() != NULL && isFreeVillager(leader->m_id) == true) {
                group->m_isUnderWay = 0;
                group->m_state = 1;
                group->m_targetId = -1;
                group->m_targetCount = 0;
                group->m_targetMasterId = -1;
                group->m_targetX = -1.0f;
                group->m_targetY = -1.0f;
                group->m_targetZ = -1.0f;
                group = group->m_next;
            }
        }
        if (group->m_state == 9) {
            if (m_mainAI->getObject(group->m_targetId) == NULL) {
                group->m_isUnderWay = 0;
                group->m_state = 1;
                group->m_targetId = -1;
                group->m_targetCount = 0;
                group->m_targetMasterId = -1;
                group->m_targetX = -1.0f;
                group->m_targetY = -1.0f;
                group->m_targetZ = -1.0f;
                continue;
            }
            RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
            if (leader == NULL || leader->getUnitAI() == NULL)
                continue;
            if (isFreeVillager(leader->m_id) == true) {
                group->m_isUnderWay = 0;
                group->m_state = 1;
                group->m_targetId = -1;
                group->m_targetCount = 0;
                group->m_targetMasterId = -1;
                group->m_targetX = -1.0f;
                group->m_targetY = -1.0f;
                group->m_targetZ = -1.0f;
                group = group->m_next;
                continue;
            }
            if (leader->hasAction()) {
                TribeInformationEntry34 *trade = m_mainAI->m_informationAI.findTradePlace(leader->m_id);
                if (trade != NULL && trade->m_id != group->m_targetId) {
                    float length;
                    if (leader->canReachTile(*(TilePoint *)&trade->m_tile, 1.0f, trade->m_id, &length, -1, -1, 0)
                        == 0) {
                        group->m_state = 1;
                        continue;
                    }
                    group->m_targetId = trade->m_id;
                    group->m_targetMasterId = trade->m_masterId;
                    group->m_isUnderWay = 1;
                    group->m_targetX = (float)trade->m_tile.x;
                    group->m_targetY = (float)trade->m_tile.y;
                    group->m_targetZ = (float)trade->m_tile.z;
                    group->task(this, m_mainAI, group->m_state, 1);
                }
            }
        }
    }
}

// 0x534640
int TribeTacticalAIModule::buildWith(int villager, BuildItem *item, BaseItem *placement, unsigned int start)
{
    if (item == NULL) {
        item = m_mainAI->m_buildAI.getNextItem(0);
        if (item == NULL)
            return 0;
    }
    if (placement == NULL) {
        placement = m_mainAI->m_constructionAI.findPlace(item, villager, m_placementSearch, start, 0);
        if (placement == NULL)
            return 0;
    }
    if (villager == -1) {
        TribeInformationPoint place;
        place.x = (int)placement->getX();
        place.y = (int)placement->getY();
        villager = findRepairer(&place);
    }
    RGE_Static_Object *builder = m_mainAI->m_worldPlayer->m_world->getObject(villager);
    if (builder != NULL && builder->getUnitAI() != NULL) {
        char notDock = 1;
        if (placement->getTypeId() == 45)
            notDock = 0;
        if (canReachPoint(builder, builder->m_x, builder->m_y, placement->getX(), placement->getY(),
                          (float)ceil(placement->getWidth() / 2.0f), NULL, -1, -1, notDock)
            == 0) {
            m_mainAI->m_informationAI.setBuildingPlace(placement->getTypeId(), (unsigned char)(int)placement->getX(),
                                                       (unsigned char)(int)placement->getY(), 2);
        } else {
            item->setPending(1);
            item->setBuilt(0);
            m_explorers.removeValue(villager);
            m_sentUnits.add(villager);
            if (placement->getTypeId() == 276)
                m_hasStartedWonder = 1;
            m_mainAI->m_player2->build(villager, placement->getTypeId(), placement->getX(), placement->getY(),
                                          item->getUniqueBuildId());
            delete placement;
            return 1;
        }
    }
    delete placement;
    return 0;
}

// 0x5348b0
int TribeTacticalAIModule::sendRepairer(int id, RGE_Static_Object *building)
{
    if (building == NULL)
        return 0;
    RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (villager == NULL)
        return 0;
    if (canReach(villager, building, villager->getPositionVector(), building->getPositionVector(), 1.0f, NULL, -1,
                 -1, 0, 0, 0)
        == 0) {
        if (building->m_master->m_id != 276 && building->m_master->m_objectClass != 27)
            deleteUnreachable(building->m_id);
        return 0;
    }
    m_sentUnits.add(id);
    int priority = priorityFor(building->distance_to(villager));
    if (villager->getUnitAI() != NULL) {
        if (villager->getUnitAI()->getCurrentAction() == 600)
            return 0;
        if (villager->getUnitAI()->getCurrentAction() == 0x265) {
            RGE_Static_Object *prey =
                m_mainAI->m_worldPlayer->m_world->getObject(villager->getUnitAI()->getCurrentTarget());
            if (prey != NULL && prey->m_state == 2)
                return 0;
        }
    }
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    player->unitOrder(player->m_index, id, 0x2be, building->m_id, player->m_index, building->m_x, building->m_y,
                      building->m_z, 1.0f, 1, 1, priority);
    return 1;
}

// 0x534a80
void TribeTacticalAIModule::sendHelpers(int id, int count, int targetId)
{
    RGE_Static_Object *target = m_mainAI->getObject(targetId);
    if (target == NULL)
        return;
    int sent = 0;
    for (int i = 0; i < m_gathererCount; i++) {
        if (sent >= count)
            return;
        if (canHelp(i, target)) {
            RGE_Static_Object *helper = g_game->world->getObject(m_gathererEntries[i].m_id);
            if (helper != NULL) {
                m_mainAI->m_player2->orderUnit(helper->m_id, targetId, 0, target->m_x, target->m_y);
                m_sentUnits.add(helper->m_id);
                m_sentHunters.add(helper->m_id);
                sent++;
            }
        }
    }
}

// 0x534b80
int TribeTacticalAIModule::sendExplorer(int id, int unk)
{
    m_sentUnits.addUnique(id);
    TribeInformationPoint tile;
    if (findExploreTile(id, &tile) == 1)
        return sendToExplore(id, (float)tile.x, (float)tile.y, unk);
    return sendToExplore(id, -1.0f, -1.0f, unk);
}

// 0x534c40
int TribeTacticalAIModule::sendScout(int unit, float x, float y)
{
    m_sentUnits.addUnique(unit);
    int villager = m_villagers.contains(unit);
    TribeInformationPoint tile;
    if (findExploreTile(unit, &tile) == 1)
        return sendToExplore(unit, (float)tile.x, (float)tile.y, villager);
    return sendToExplore(unit, x, y, villager);
}

// 0x534d30
int TribeTacticalAIModule::sendGatherer(int id, int resource, int now, unsigned int, int *tried)
{
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (object == NULL)
        return 0;
    TacticalAIEntry *entry = getGatherer(id);
    if (entry != NULL && entry->m_quota > entry->m_gatheredAmount)
        resource = entry->m_resource;
    int targetId = -1;
    float x = 0.0f;
    float y = 0.0f;
    int excluded[5];
    int excludedCount = 0;
    if (resource == -1) {
        // Any: the resources in +0x2180's order, the ones tried left out.
        for (int i = 0; i < 4; i++) {
            resource = m_gatherPlan.m_resourceOrder[i];
            if (tried == NULL || tried[resource] != 1) {
                int unk = -1;
                targetId = m_mainAI->m_informationAI.findGatherTarget(resource, object, &x, &y, &unk, excluded, 0, 0);
                RGE_Static_Object *target = m_mainAI->getObject(targetId);
                if (targetId != -1 && target != NULL) {
                    if (canReach(object, target, object->getPositionVector(), target->getPositionVector(), 1.0f,
                                 NULL, -1, -1, 0, 0, 0) == 1)
                        break;
                    m_mainAI->m_informationAI.skipResource(resource, targetId, resource != 0 ? 5 : 2);
                    targetId = -1;
                }
            }
        }
        if (targetId == -1)
            return 0;
    } else {
        // Of the resource: five of its objects tried at most.
        do {
            int unk = -1;
            targetId = m_mainAI->m_informationAI.findGatherTarget(resource, object, &x, &y, &unk, excluded,
                                                               excludedCount, 0);
            RGE_Static_Object *target = m_mainAI->getObject(targetId);
            if (targetId == -1 || target == NULL)
                return 0;
            if (canReach(object, target, object->getPositionVector(), target->getPositionVector(), 1.0f, NULL,
                         -1, -1, 0, 0, 0) != 0) {
                if (targetId < 0)
                    return 0;
                goto found;
            }
            m_mainAI->m_informationAI.skipResource(resource, targetId, resource != 0 ? 15 : 2);
            excluded[excludedCount] = targetId;
            excludedCount++;
        } while (excludedCount < 5);
        return 0;
    }

found:

    RGE_Static_Object *target = m_mainAI->getObject(targetId);
    if (target == NULL)
        return 0;
    m_explorers.removeValue(id);
    entry = addGatherer(id);
    if (entry == NULL)
        return 0;
    m_gatherPlan.m_gatherers[resource]++;
    m_sentUnits.add(id);
    entry->m_resource = resource;
    RGE_Master_Static_Object *master = target->m_master;
    int masterId;
    if (resource == 0 && ((masterId = master->m_id) == 65 || TribeInformationAIModule::isBoar(masterId))) {
        m_sentHunters.add(id);
        master = target->m_master;
    }

    // Its quota.
    int quota = getGatherQuota(resource);
    if (now == 1) {
        quota = 10;
    } else {
        if (m_strategicNumbers[203] == 1) {
            if (master->m_id == 50 || master->m_id == 1187)
                quota = 50;
            else if (master->m_id == 59 || resource == 0)
                quota = (int)target->m_heldAmount;
            else if (resource == 1)
                quota = 75;
            else if (resource == 3)
                quota = 50;
            else if (resource == 2)
                quota = 50;
        } else if (quota < m_strategicNumbers[148]) {
            quota = m_strategicNumbers[148];
        } else if (quota > m_strategicNumbers[149]) {
            quota = m_strategicNumbers[149];
        }
        if (unk_0x2384 == 1)
            quota = 20;
    }
    entry->m_quota = quota;
    entry->m_gatheredAmount = 0;

    m_mainAI->m_player2->orderUnit(id, targetId, target->m_owner->m_index, x, y);
    m_gatherPlan.countTarget(targetId);
    // A boar (isBoar's masters, written out).
    if (target->m_master->m_id == 48 || target->m_master->m_id == 822 || target->m_master->m_id == 936
        || target->m_master->m_id == 1139)
        sendHelpers(id, m_strategicNumbers[204] - 1, targetId);
    if (target->m_master->m_id == 50 || target->m_master->m_id == 1187)
        m_mainAI->m_informationAI.m_takenFarms.add(target->m_id);
    return 1;
}

// 0x5351f0
int TribeTacticalAIModule::sendHunter(int id, RGE_Static_Object *prey)
{
    m_mainAI->m_player2->orderUnit(id, prey->m_id, 0, prey->m_x, prey->m_y);
    m_sentUnits.addUnique(id);
    m_sentHunters.addUnique(id);
    return 1;
}

// 0x5352c0
bool TribeTacticalAIModule::sendAgainstIntruderBuilding(RGE_Static_Object *object)
{
    if (object == NULL || object->getUnitAI() == NULL)
        return false;
    RGE_Action *action = ((RGE_Action_Object *)object)->m_actions->getAction();
    if (action != NULL && (action->m_actionType == 0x7d || action->m_actionType == 0x7c))
        return false;
    int currentValue = -1;
    if (object->getUnitAI()->getCurrentAction() == 600) {
        RGE_Static_Object *target =
            m_mainAI->m_worldPlayer->m_world->getObject(object->getUnitAI()->getCurrentTarget());
        if (target != NULL) {
            if (m_mainAI->m_informationAI.isBuilding(target) == 0)
                return false;
            currentValue = buildingTargetValue(target->m_master->m_id);
        }
    } else if (object->m_master->m_objectClass != 4 && object->getUnitAI()->getCurrentAction() != -1
               && object->getUnitAI()->getCurrentAction() != 0x262) {
        return false;
    }
    if (object->m_master->m_objectClass == 4) {
        if (object->getUnitAI()->getOrder() == 0x2c6)
            return false;
        if (object->getUnitAI()->getOrder() == 700)
            return false;
    }
    if (m_sentUnits.containsValue(object->m_id))
        return false;
    if (currentValue == -1 && (object->m_master->m_objectClass == 51 || object->m_master->m_objectClass == 54)
        && object->getUnitAI()->getOrderQueueSize() > 0 && object->getUnitAI()->getQueuedOrder(0)->m_kind == 700
        && object->getUnitAI()->getQueuedOrder(0)->m_target != -1) {
        RGE_Static_Object *target =
            m_mainAI->m_worldPlayer->m_world->getObject(object->getUnitAI()->getQueuedOrder(0)->m_target);
        if (target != NULL)
            currentValue = buildingTargetValue(target->m_master->m_id);
    }
    int targetId = m_mainAI->m_informationAI.findIntruderBuildingTarget(object);
    if (targetId < 0)
        return false;
    RGE_Static_Object *building = m_mainAI->m_worldPlayer->m_world->getObject(targetId);
    if (building == NULL)
        return false;
    if (buildingTargetValue(building->m_master->m_id) <= currentValue)
        return true;
    if (object->canReachObject(targetId, object->getMaxRange(), NULL, -1, -1, 0) == 0)
        return false;
    if (sendToAttack(object->m_id, building->m_x, building->m_y, targetId, building->m_owner->m_index, NULL, 0, -1, 0,
                     50)
        == 0)
        return false;
    return true;
}

// 0x535570
int TribeTacticalAIModule::sendToBuilding(int id, RGE_Static_Object *building)
{
    RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (villager == NULL || villager->canReachObject(building->m_id, 1.0f, 0, -1, -1, 0) == 0)
        return 0;
    m_sentUnits.add(id);
    int priority = priorityFor(building->distance_to(villager));
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    player->unitOrder(player->m_index, id, 0x2ce, building->m_id, player->m_index, building->m_x, building->m_y,
                      building->m_z, 1.0f, 1, 0, priority);
    return 1;
}

// 0x535660
int TribeTacticalAIModule::loadInto(int unit, int carrier)
{
    if (unit == -1)
        return 0;
    m_sentUnits.addUnique(unit);
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    player->unitOrder(player->m_index, unit, 0x2cd, carrier, player->m_index, -1.0f, -1.0f, -1.0f, 1.0f, 1, 0, 100);
    return 1;
}

// 0x535710
int TribeTacticalAIModule::sendToUnload(int carrier, float x, float y)
{
    RGE_Static_Object *object = m_mainAI->getObject(carrier);
    if (carrier == -1 || object == NULL)
        return 0;
    float distance = object->distance_to_place(x, y, 1.0f);
    int priority = priorityFor(distance);
    m_sentUnits.add(carrier);
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    player->unitOrder(player->m_index, carrier, 0x2ca, -1, player->m_index, x, y, 1.0f, 1.0f, 1, 0, priority);
    return 1;
}

// 0x5357f0
int TribeTacticalAIModule::sendUnitToTarget(int id, int target, float x, float y)
{
    RGE_Static_Object *unit = m_mainAI->getObject(id);
    if (id == -1 || unit == NULL)
        return 0;
    m_sentUnits.add(id);
    m_mainAI->m_player2->orderUnit(id, target, 0, x, y);
    return 1;
}

// 0x535860
void TribeTacticalAIModule::addDroppedOff(int id, int resource, int amount)
{
    TacticalAIEntry *gatherer = getGatherer(id);
    if (gatherer != NULL && gatherer->m_resource == resource)
        gatherer->m_gatheredAmount += amount;
}

// 0x535890
// 0.995 (the zone test's operands in the
// executable's order, lever ll): the executable places the fallback search
// after the last return (block order only; the test written the other way
// round gives 0.978).
int TribeTacticalAIModule::findExploreTile(int id, TribeInformationPoint *tile)
{
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (object == NULL)
        return 0;
    char zone = (char)object->getOwnZone();
    RGE_Static_Object *centre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
    float best = -1.0f;
    int bestX = -1;
    int bestY = -1;
    if (centre != NULL) {
        for (int range = 10; range < 25; range += 5) {
            for (int direction = 0; direction < 8; direction++) {
                tile->x = (int)centre->m_x;
                tile->y = (int)centre->m_y;
                switch (direction) {
                case 0:
                    tile->x -= range;
                    tile->y -= range;
                    break;
                case 1:
                    tile->y -= range;
                    break;
                case 2:
                    tile->x += range;
                    tile->y -= range;
                    break;
                case 3:
                    tile->x += range;
                    break;
                case 4:
                    tile->x += range;
                    tile->y += range;
                    break;
                case 5:
                    tile->y += range;
                    break;
                case 6:
                    tile->x -= range;
                    tile->y += range;
                    break;
                case 7:
                    tile->x -= range;
                    break;
                }
                if (tile->x >= 0 && tile->y >= 0 && tile->x < m_mainAI->m_informationAI.getMapWidth()
                    && tile->y < m_mainAI->m_informationAI.getMapHeight()
                    && m_mainAI->m_informationAI.isExplored(tile->x, tile->y) != 1
                    && zone == (char)object->getZone(tile->x, tile->y)) {
                    float distance = object->distance_to_place((float)tile->x, (float)tile->y, object->m_z);
                    if (best == -1.0f || distance < best) {
                        best = distance;
                        bestX = tile->x;
                        bestY = tile->y;
                    }
                }
            }
        }
    }
    if (best == -1.0f) {
        if (m_mainAI->m_informationAI.findExploreTile(id, tile) == 0)
            return 0;
    } else {
        tile->x = bestX;
        tile->y = bestY;
        m_mainAI->m_informationAI.tileExplored(bestX, bestY);
    }
    return 1;
}

// ManagedArray's contains, which the executable expands here where this
// compiler calls it.
static __forceinline bool containsExpanded(ManagedArray<int> &array, int value)
{
    for (int i = 0; i < array.m_count; i++) {
        if (array.m_values[i] == value)
            return true;
    }
    return false;
}

// 0x535b20
// 0.953 (the four percentages one-element
// arrays, lever ag; 0.814 while contains was called out of line, which the
// executable expands; containsExpanded above): the calls, tests, sums and
// stores are the executable's in its order; the executable keeps the four
// percents in frame slots and the wanted counts in registers, the compiler
// here the other way round, and loads them before the store of +0x2384
// (register allocation only; the sums' operands swapped change nothing).
// The villagers' gathering counted (+0x2180's m_gatherers: of each entry of
// +0x684 with a resource, the ones gathering or carrying, 0x261 and 0x265,
// or kept in +0x2158; each entry's target noted), and what each resource
// wants (m_wantedGatherers): the strategic numbers 117 to 120 plus 156 to
// 159 as percents of the villagers counted, rounded, and of those of
// +0x1df8 they leave over; the resources then sorted by it, the most first.
void TribeTacticalAIModule::updateGathererShares()
{
    int counted = 0;
    m_gatherPlan.m_gatherers[0] = 0;
    m_gatherPlan.m_gatherers[1] = 0;
    m_gatherPlan.m_gatherers[2] = 0;
    m_gatherPlan.m_gatherers[3] = 0;
    for (int i = 0; i < m_gathererCount; i++) {
        RGE_Static_Object *object = m_mainAI->getObject(m_gathererEntries[i].m_id);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        int action = object->getUnitAI()->getCurrentAction();
        unsigned int resource = m_gathererEntries[i].m_resource;
        m_gathererEntries[i].m_targetId = object->getUnitAI()->getCurrentTarget();
        if (resource > 3)
            continue;
        counted++;
        if (action == 0x261)
            m_gatherPlan.m_gatherers[resource]++;
        else if (action == 0x265)
            m_gatherPlan.m_gatherers[resource]++;
        else if (containsExpanded(m_sentUnits, m_gathererEntries[i].m_id))
            m_gatherPlan.m_gatherers[resource]++;
    }
    unk_0x2384 = 0;

    float villagers = (float)counted;
    int percent2[1] = {m_strategicNumbers[158] + m_strategicNumbers[119]};
    int percent3[1] = {m_strategicNumbers[159] + m_strategicNumbers[118]};
    int wanted2 = (int)((float)percent2[0] * villagers / 100.0f + 0.5f);
    int percent1[1] = {m_strategicNumbers[157] + m_strategicNumbers[120]};
    m_gatherPlan.m_wantedGatherers[2] = wanted2;
    int wanted3 = (int)((float)percent3[0] * villagers / 100.0f + 0.5f);
    int percent0[1] = {m_strategicNumbers[156] + m_strategicNumbers[117]};
    m_gatherPlan.m_wantedGatherers[3] = wanted3;
    int wanted1 = (int)((float)percent1[0] * villagers / 100.0f + 0.5f);
    m_gatherPlan.m_wantedGatherers[1] = wanted1;
    int wanted0 = (int)((float)percent0[0] * villagers / 100.0f + 0.5f);
    m_gatherPlan.m_wantedGatherers[0] = wanted0;
    int wanted = wanted0 + wanted1 + wanted3 + wanted2;
    int left = m_wantedGathererCount - wanted;
    if (left > 0) {
        float rest = (float)left;
        m_gatherPlan.m_wantedGatherers[2] = (int)((float)percent2[0] * rest / 100.0f + 0.5f) + wanted2;
        m_gatherPlan.m_wantedGatherers[3] = (int)((float)percent3[0] * rest / 100.0f + 0.5f) + wanted3;
        m_gatherPlan.m_wantedGatherers[1] = (int)((float)percent1[0] * rest / 100.0f + 0.5f) + wanted1;
        m_gatherPlan.m_wantedGatherers[0] = (int)((float)percent0[0] * rest / 100.0f + 0.5f) + wanted0;
    }

    m_gatherPlan.m_resourceOrder[0] = 0;
    m_gatherPlan.m_resourceOrder[1] = 1;
    m_gatherPlan.m_resourceOrder[2] = 2;
    m_gatherPlan.m_resourceOrder[3] = 3;
    for (int i = 0; i < 4; i++) {
        for (int j = i; j < 4; j++) {
            int first = m_gatherPlan.m_resourceOrder[i];
            if (m_gatherPlan.m_wantedGatherers[first] < m_gatherPlan.m_wantedGatherers[m_gatherPlan.m_resourceOrder[j]]) {
                m_gatherPlan.m_resourceOrder[i] = m_gatherPlan.m_resourceOrder[j];
                m_gatherPlan.m_resourceOrder[j] = first;
            }
        }
    }
}

// 0x535e30
void TribeTacticalAIModule::garrisonVillagers(RGE_Static_Object *object, RGE_Static_Object *attacker)
{
    if (object == NULL || attacker == NULL)
        return;
    RGE_Static_Object *shelter;
    // TODO(decomp): the object's class is compared with 0x6d, the town
    // centre's master number, as the executable has it.
    if (object->m_master->m_objectClass == 0x6d || object->m_master->m_objectClass == 52 || object->m_master->m_id == 82) {
        shelter = object;
    } else {
        // The nearest town centre (109), castle (82) or tower (class 52)
        // within 15 of the object.
        float nearest = 15.0f;
        shelter = NULL;
        RGE_Static_Object *found = object->m_owner->m_objects->findObject(109, object->m_x, object->m_y, 1, 2, object);
        if (found != NULL) {
            float distance = (float)sqrt((found->m_y - object->m_y) * (found->m_y - object->m_y)
                                         + (found->m_x - object->m_x) * (found->m_x - object->m_x));
            if (distance < 15.0f) {
                nearest = distance;
                shelter = found;
            }
        }
        found = object->m_owner->m_objects->findObject(82, object->m_x, object->m_y, 1, 2, object);
        if (found != NULL) {
            float distance = (float)sqrt((found->m_y - object->m_y) * (found->m_y - object->m_y)
                                         + (found->m_x - object->m_x) * (found->m_x - object->m_x));
            if (distance < nearest) {
                nearest = distance;
                shelter = found;
            }
        }
        found = object->m_owner->m_objects->findByGroup(52, object->m_x, object->m_y, 1, 2, object);
        if (found != NULL) {
            float distance = (float)sqrt((found->m_y - object->m_y) * (found->m_y - object->m_y)
                                         + (found->m_x - object->m_x) * (found->m_x - object->m_x));
            if (distance < nearest)
                shelter = found;
        }
        if (shelter == NULL)
            return;
    }
    if (shelter == NULL || (float)shelter->m_master->m_hitPoints * 0.2f >= shelter->m_hitPoints)
        return;
    // The attacker within its range: the villagers within 8 of it, idle
    // or not attacking but by an attack order (700) of a priority up to
    // 50, sent into it while it has room (20 at most).
    float distance = shelter->distance_to(attacker);
    if (distance > shelter->getMaxRange() - 0.5f)
        return;
    int room = shelter->m_master->m_garrisonCapacity - (shelter->m_carried == NULL ? 0 : shelter->m_carried->m_count);
    if (room > 20)
        room = 20;
    RGE_Static_Object *villagers[20];
    int count = 0;
    for (int i = 0; i < m_villagers.m_count; i++) {
        RGE_Static_Object *villager = m_mainAI->m_worldPlayer->m_world->getObject(m_villagers[i]);
        if (villager == NULL || villager->m_state > 2)
            continue;
        if (villager->getUnitAI()->getCurrentAction() == 600
            && (villager->getUnitAI()->getOrder() != 700 || villager->getUnitAI()->getOrderPriority() > 50))
            continue;
        if (villager->distance_squared_to(shelter) > 8.0f * 8.0f)
            continue;
        villagers[count] = villager;
        count++;
        if (count >= room)
            break;
    }
    if (count > 0)
        static_cast<TRIBE_Command *>(m_mainAI->m_worldPlayer->m_world->m_commands)
            ->sendUnitOrder(villagers, (short)count, 5, 0, shelter, -1.0f, -1.0f, -1);
}

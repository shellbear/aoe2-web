// stat_obj.cpp: the objects of the world (stat_obj.h).

// The units' debugging log formats with vsprintf, which /sdl rejects without
// this.
#define _CRT_SECURE_NO_WARNINGS

#include "stat_obj.h"

#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "aspritelist.h"
#include "colortable.h"
#include "dopl_obj.h"
#include "engine/render/shape.h"
#include "engine/core/strformat.h"
#include "engine/strings/strings.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"
#include "game/baseworld.h"
#include "group.h"
#include "game/basegame.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "game/world/worldplayer.h"
#include "game/settings/gameoptions.h"
#include "game/comm/commhandler/commhandler.h"
#include "fpscontrol.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "rgesound.h"
#include "engine/render/drawsystem.h"
#include "engine/render/sprite.h"
#include "map.h"
#include "obj_list.h"
#include "obstructionmanager.h"
#include "victoryconditions.h"
#include "view.h"
#include "zonemap.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// Set while the game runs without its sounds (0xaeefbc).
extern bool g_isGeneratingMap;
// Whether the view's records keep the frames drawn in order (0xde0428),
// with their shapes (0xde0429), and the outline colour they are recorded
// with (0xde042c): view.cpp's.
extern char g_drawsOccludedOutline;
extern char g_drawsAsOccluder;
extern int g_occludedOutlineColor;
// The colour of the darker copy of a selection's outline (view.cpp's).
extern unsigned char g_shadowColor;
// The colours of the selections (Decomp/Data.cpp): 0xab4cc0 a selected
// object's, 0xab4cc1 an unselected one's outline, 0xab4cc3 to 0xab4cc5 the
// flashing ones'.
extern unsigned char g_paletteWhite;
extern unsigned char g_paletteLightGray;
extern unsigned char g_paletteRed;
extern unsigned char g_paletteGreen;
extern unsigned char g_paletteYellow;

// 0xde21d0: never set (no code writes it): set, an object's move would be
// drawn at its place at once.
char g_noDrawnMoves;
// 0xde21d1: never set either (the next byte of the zeroed data; only the
// buildings' slots 61 and 62 read it, t_b_obj.cpp).
char g_noEvenWallSight;


// 0x428c50 (the linker's one body for functions that return a 0 byte)
char RGE_Static_Object::vfunc_84()
{
    return 0;
}

// 0x431a20 (the linker's one body for functions of one argument that
// return 0, among view.cpp's code)
// Slot 189: no object but a gate lets a player's units through.
int RGE_Static_Object::passableFor(WorldPlayerIndexIncludingGaia player)
{
    return 0;
}

// Slots 131, 151 and 191: no patrol path, no answer to the unit AI's
// question and no number from its flags here; the same body (0x431a20).
UnitPath *RGE_Static_Object::copyPatrolPath(int *waypoint)
{
    return NULL;
}

int RGE_Static_Object::hasActionOfType(int)
{
    return 0;
}

int RGE_Static_Object::getNextGroup(int unk)
{
    return 0;
}

// Slot 54: no speed here; the same body (0x428c50).
bool RGE_Static_Object::hasSpeed()
{
    return false;
}

// 0x439d50 (the linker's one body for functions that return 0)
// Slot 135: its action's checksum (the world player's checksums); none here.
int RGE_Static_Object::getActionChecksum()
{
    return 0;
}

// Slot 168: not moving here; the same body (0x439d50).
int RGE_Static_Object::isMoving()
{
    return 0;
}

// Slot 171: no flags of its move here; the same body (0x439d50).
unsigned int RGE_Static_Object::getLastMoveTime()
{
    return 0;
}

// Slot 111: nothing to stop here; the same body (0x439d50).
int RGE_Static_Object::stopAllActions()
{
    return 0;
}

// 0x439da0 (the linker's one body for functions that return 0.0f)
float RGE_Static_Object::getSpeed()
{
    return 0.0f;
}

// Slots 72, 74 and 75: 0 here; the linker kept the one body above (at
// 0x439da0) for them.
float RGE_Static_Object::getReloadTime()
{
    return 0.0f;
}

float RGE_Static_Object::getTotalAttack()
{
    return 0.0f;
}

float RGE_Static_Object::getMaxRange()
{
    return 0.0f;
}

// Slot 69, the speed it moves at now: 0 here, the same body (0x439da0).
float RGE_Static_Object::getCurrentSpeed()
{
    return 0.0f;
}

// Slot 55, the target of the action it carries out: none here; the
// linker's body that returns 0 (0x439d50, slot 135's above).
RGE_Static_Object *RGE_Static_Object::getActionTarget()
{
    return NULL;
}

// 0x43c7b0 (the linker's one body for the empty functions of two arguments)
void RGE_Static_Object::onRelationChanged(int player, unsigned char relation)
{
}

// Slot 83: nothing here; the linker's one empty body of one argument
// (at 0x43a3d0, scored with launchlevel.cpp's).
void RGE_Static_Object::vfunc_83(char flag)
{
}

// 0x4b0270 (the linker's one body for slot 68 of every object class that
// does not override it)
float RGE_Static_Object::getAttackFactor(RGE_Static_Object *target)
{
    return 1.0f;
}

// 0x4b0370 (the linker's one body for functions that return -1; slots
// 125, 150 and 174 are it too)
int RGE_Static_Object::getActionTargetId()
{
    return -1;
}

// Slot 125, the type of the action it carries out: none here, the same
// body (0x4b0370).
int RGE_Static_Object::getActionType()
{
    return -1;
}

// 0x4b0390 (the linker's one body for functions of one argument that return
// 0.0f; slot 175 is it too)
float RGE_Static_Object::getDamageFrom(RGE_Static_Object *target)
{
    return 0.0f;
}

// 0x4b0580 (the linker's one body for functions of four arguments that
// return 0.0f; slot 142 is it too)
float RGE_Static_Object::calcFutureVel(float speed, float acceleration, float seconds, const Vector3 &position)
{
    return 0.0f;
}

// 0x4b0760 (its code lies among actn_obj.cpp's)
unsigned char RGE_Static_Object::get_visible(WorldPlayerBase *player)
{
    return player->m_visibleMap->get_visible((int)m_x, (int)m_y);
}

// 0x4b0870 (the linker's one body for functions of six arguments that
// return 0; slots 113 and 116 are it too)
int RGE_Static_Object::moveToPlace(float x, float y, float z, float range, int restart, int walk)
{
    return 0;
}

// 0x88b310 (the linker's one body for functions of nine arguments that
// return 0, among ani_obj.cpp's code; slot 117 is it too)
int RGE_Static_Object::canReachTile(TilePoint tile, float range, int target, float *length, int unk1, int unk2,
                                 int unk3)
{
    return 0;
}

// The static object's other slots that do nothing here, by the linker's
// shared body each is (in the executable's virtual table).

// 0x4773a0 (the linker's one body for functions of four arguments that return 0)
int RGE_Static_Object::unloadAt(int unk, float x, float y, float z)
{
    return 0;
}

int RGE_Static_Object::transportOverWall(int unk, float x, float y, float z)
{
    return 0;
}

int RGE_Static_Object::transportTo(float x, float y, float z, int unk)
{
    return 0;
}

int RGE_Static_Object::vfunc_121(int *from, int *to, float within, int *blocked)
{
    return 0;
}

int RGE_Static_Object::setGroupPath(UnitPath *path, int targetId, float range, int state)
{
    return 0;
}

int RGE_Static_Object::canStandAt(float x, float y, int *ignored, int ignoredCount)
{
    return 0;
}

int RGE_Static_Object::attackGround(float x, float y, float z, int restart)
{
    return 0;
}

int RGE_Static_Object::findWaterTileOnLine(int *from, int *to, int *found, int check)
{
    return 0;
}

int RGE_Static_Object::findBeachTileOnLine(int *from, int *to, int *found, int check)
{
    return 0;
}

int RGE_Static_Object::addCurrentPath(UnitPath *path, int targetId, float range, int level)
{
    return 0;
}

// 0x4773b0 (the linker's one body for functions of three arguments that return 0)
int RGE_Static_Object::moveToObjectWithin(int target, float range, int unk)
{
    return 0;
}

int RGE_Static_Object::exploreToward(int x, int y, int unk)
{
    return 0;
}

int RGE_Static_Object::canShortPathToObject(int target, float range, float *length)
{
    return 0;
}

int RGE_Static_Object::findWaterPointOnPath(float *x, float *y, UnitPath *path)
{
    return 0;
}

int RGE_Static_Object::findBeachPointOnPath(float *x, float *y, UnitPath *path)
{
    return 0;
}

int RGE_Static_Object::calculateOrientation(Vector3 *position, Vector3 *waypoint, Vector3 *orientation)
{
    return 0;
}

int RGE_Static_Object::addWaypoint(float x, float y, float z)
{
    return 0;
}

UnitPath *RGE_Static_Object::findPathToTile(int *tile, float range, int targetId)
{
    return NULL;
}

// Shared body: 0x4773c0, the linker's one body for functions of two arguments
// that return 0 (scored with aiexpert.cpp's).
int RGE_Static_Object::healObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::vfunc_78(float x, float y)
{
    return 0;
}

int RGE_Static_Object::attackObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::moveToObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::huntObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::gatherObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::convertObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::repairObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::buildObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::tradeWithObject(int target, int unk)
{
    return 0;
}

int RGE_Static_Object::enterObject(int target, int unk)
{
    return 0;
}

void RGE_Static_Object::vfunc_99(int, int)
{
}

// Shared body: 0x4773d0, the linker's one body for functions of five
// arguments that return 0; nothing read here.
int RGE_Static_Object::vfunc_120(int fromX, int fromY, int toX, int toY, float within)
{
    return 0;
}

void RGE_Static_Object::vfunc_152(int, int, int, int, int)
{
}

void RGE_Static_Object::checkAcceleration(Vector3 *waypoint, int last, int limitedYawAngle, const char *file, int line)
{
}

// Shared body: 0x44a090, the linker's one empty body without arguments.
void RGE_Static_Object::stop()
{
}

void RGE_Static_Object::playCommandSound()
{
}

void RGE_Static_Object::playMoveSound()
{
}

void RGE_Static_Object::clearWaypoints()
{
}

void RGE_Static_Object::freeWaypoints()
{
}

void RGE_Static_Object::stopAndResetPath()
{
}

// Shared body: 0x43c7a0, the linker's one empty body of three arguments.
void RGE_Static_Object::setVelocityVector(const Vector3 &velocity, const char *file, int line)
{
}

void RGE_Static_Object::setAccelerationVector(const Vector3 &acceleration, const char *file, int line)
{
}

void RGE_Static_Object::setVelocityZ(float, const char *file, int line)
{
}

void RGE_Static_Object::setAccelerationZ(float, const char *file, int line)
{
}

// Shared body: 0x43c7b0, the empty body of two arguments above.
void RGE_Static_Object::stopMoving(const char *file, int line)
{
}

// Shared body: 0x43a3d0, the linker's one empty body of one argument.
void RGE_Static_Object::vfunc_46(int)
{
}

void RGE_Static_Object::setFacing(float facing)
{
}

void RGE_Static_Object::vfunc_137(int)
{
}

void RGE_Static_Object::moveForward(float distance)
{
}

void RGE_Static_Object::setPositionVector(float *position)
{
}

void RGE_Static_Object::turnByYaw(float yaw)
{
}

void RGE_Static_Object::pausePath(float seconds)
{
}

void RGE_Static_Object::setGateLocked(int)
{
}

void RGE_Static_Object::vfunc_193(int)
{
}

// Shared body: 0x439d50, the linker's one body that returns 0.
int RGE_Static_Object::canAffordRepair()
{
    return 0;
}

int RGE_Static_Object::isPatrolling()
{
    return 0;
}

int RGE_Static_Object::addConverter()
{
    return 0;
}

int RGE_Static_Object::removeConverter()
{
    return 0;
}

int RGE_Static_Object::converterCount()
{
    return 0;
}

int RGE_Static_Object::setRunningSprite()
{
    return 0;
}

int RGE_Static_Object::setWalkingSprite()
{
    return 0;
}

int RGE_Static_Object::setStandingSprite()
{
    return 0;
}

int RGE_Static_Object::isGateLocked()
{
    return 0;
}

unsigned int RGE_Static_Object::getGroups()
{
    return 0;
}

int RGE_Static_Object::vfunc_112()
{
    return 0;
}

int RGE_Static_Object::getWaypointCount()
{
    return 0;
}


PathData *RGE_Static_Object::getCurrentPath()
{
    return NULL;
}

int RGE_Static_Object::countGroups()
{
    return 0;
}

// Shared body: 0x439da0, the linker's one body that returns 0.0f.
float RGE_Static_Object::getMinRange()
{
    return 0.0f;
}

float RGE_Static_Object::getTurnRadius()
{
    return 0.0f;
}

float RGE_Static_Object::getFacing()
{
    return 0.0f;
}

float RGE_Static_Object::getVelocityZ()
{
    return 0.0f;
}

float RGE_Static_Object::getAccelerationZ()
{
    return 0.0f;
}

// Shared body: 0x428c50, the linker's one body that returns a 0 byte.
unsigned char RGE_Static_Object::getActionState()
{
    return 0;
}

char RGE_Static_Object::isIdle()
{
    return 0;
}

bool RGE_Static_Object::hasAction()
{
    return false;
}

char RGE_Static_Object::isReadyToAttack()
{
    return 0;
}

// Shared body: 0x431a20, the body of passableFor above. Slot 65: no
// override and no caller found (its type is that of the shared body);
// slot 126: no waypoint of its own; slot 136: no path to describe.
int RGE_Static_Object::vfunc_65(int)
{
    return 0;
}

Vector3 *RGE_Static_Object::getWaypoint(int index)
{
    return NULL;
}

int RGE_Static_Object::describePath(String &text)
{
    return 0;
}

// Shared body: 0x541660, the linker's one body of four arguments that returns
// a 0 byte (scored with map.cpp's): the order not taken.
char RGE_Static_Object::moveTo(RGE_Static_Object *target, float x, float y, float z)
{
    return 0;
}

// 0x453b60 (the linker's one body of one argument that returns a 0 byte)
char RGE_Static_Object::vfunc_86(int masterId)
{
    return 0;
}

// 0x4b0ab0 (a body of one argument that returns 1)
char RGE_Static_Object::vfunc_87(int)
{
    return 1;
}

// Shared body: 0x49b080, the linker's one body that returns 1 (scored with
// the saved games' extensions).
char RGE_Static_Object::vfunc_88()
{
    return 1;
}

// 0x4b0a30 (the linker's one empty body of six arguments)
void RGE_Static_Object::notify(int, int, int, int, int, int)
{
}

// 0x4b0380 (the linker's one body that returns -1.0f)
float RGE_Static_Object::getActionTargetX()
{
    return -1.0f;
}

float RGE_Static_Object::getActionTargetY()
{
    return -1.0f;
}

float RGE_Static_Object::getActionTargetZ()
{
    return -1.0f;
}

// Shared body: 0x4b0870, the body of moveToPlace above.
int RGE_Static_Object::canReachObject(int target, float range, float *length, int, int, int)
{
    return 0;
}

int RGE_Static_Object::canGridPathToObject(int target, float range, float *length, int player, int avoid, ManagedArray<int> *found)
{
    return 0;
}

// Shared body: 0x88b310, the body of canReachTile above.
int RGE_Static_Object::canGridPathToTile(TilePoint tile, float range, int target, float *length, int, int, UnitPath *path)
{
    return 0;
}

// Shared body: 0x4b0580, the body of calcFutureVel above.
float RGE_Static_Object::getTravelCost(float x, float y, float unk1, float unk2)
{
    return 0.0f;
}

// Shared body: 0x4b0390, the body of getDamageFrom above.
float RGE_Static_Object::getSpeedOnTerrain(int terrain)
{
    return 0.0f;
}

// Shared body: 0x4b0370, the body of getActionTargetId above.
int RGE_Static_Object::getActionTypeIfAny()
{
    return -1;
}

int RGE_Static_Object::updateMovement()
{
    return -1;
}

// 0x4b0440 (the linker's one body of one argument that returns -1)
int RGE_Static_Object::getAnnexId(int index)
{
    return -1;
}
// 0x4cc250
UnitAIModule *RGE_Static_Object::getUnitAI()
{
    return m_unitAI;
}

// 0x4db460 (its code lies among the unit AI's, unitaimodule.cpp's)
// The square of the distance from its edges (its master's radii, none below
// 0) to a place; the height is not read.
float RGE_Static_Object::distance_squared_to_place(float x, float y, float z)
{
    float dx = (float)fabs(x - m_x);
    float dy = (float)fabs(y - m_y);
    float gapX = dx - m_master->m_radiusX;
    if (gapX < 0.0f)
        gapX = 0.0f;
    float gapY = dy - m_master->m_radiusY;
    if (gapY < 0.0f)
        gapY = 0.0f;
    return gapY * gapY + gapX * gapX;
}

// 0x73e3a0 (the linker's one body for the empty functions of four
// arguments, among dmap.cpp's code)
// Slot 41: told to act on a target: nothing here.
void RGE_Static_Object::interactWith(RGE_Static_Object *target, float x, float y, float z)
{
}

// Slot 44: told to work on a target: nothing here; the same body.
void RGE_Static_Object::workOn(RGE_Static_Object *target, float x, float y, float z)
{
}

// 0x8b1200
RGE_Static_Object::RGE_Static_Object(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y,
                                     float z, int setUp)
    : m_sprite(NULL), m_previousSprite(NULL), m_obstruction(NULL), m_obstructionList(NULL), m_pathingGroup(NULL), m_pathingGroupSize(0), m_pathingGroupCapacity(0),
      m_unitAI(NULL), m_zoneMapIndex(-1), unk_0x80(0), m_unitGroupId(-1)
{
    m_tile = NULL;
    m_listEntry = NULL;
    if (setUp)
        init(master, owner, x, y, z);
}

// 0x8b12b0
RGE_Static_Object::RGE_Static_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : m_sprite(NULL), m_previousSprite(NULL), m_obstruction(NULL), m_obstructionList(NULL), m_pathingGroup(NULL), m_pathingGroupSize(0), m_pathingGroupCapacity(0),
      m_unitAI(NULL), m_zoneMapIndex(-1), unk_0x80(0), m_unitGroupId(-1)
{
    m_tile = NULL;
    m_listEntry = NULL;
    if (load)
        *result = RGE_Static_Object::load(stream, world);
}

// 0x8b13f0
RGE_Object_Node_List::~RGE_Object_Node_List()
{
    while (m_first != NULL) {
        RGE_Object_Node *next = m_first->next;
        free(m_first);
        m_first = next;
    }
}

// 0x8b1450, 0x8b1640 (deleting)
// Takes the object out of what knows it: its owner (and its victory
// points and selection), its tile, the obstructions, the object carrying
// it, the objects it carries (which slot 58 lets go), and the entry of
// +0x84.
RGE_Static_Object::~RGE_Static_Object()
{
    removeFromPlayersSight();
    if (m_owner != NULL) {
        if (m_state < 3)
            takeBackHeldAttributes();
        if (m_state < 7 && m_owner->m_victoryConditions != NULL)
            m_owner->m_victoryConditions->removeObject(this);
    }
    if (m_spriteList != NULL) {
        delete m_spriteList;
        m_spriteList = NULL;
    }
    if (m_owner != NULL) {
        if (m_selectionFlags & 1)
            m_owner->removeFromSelection(this);
        m_owner->removeObject(this, m_alive, m_doppleganger, m_listEntry);
        m_owner = NULL;
    }
    if (m_tile != NULL && !m_tile->m_isDeletingObjects) {
        if (g_game->world && g_game->world->m_map != NULL)
            g_game->world->m_map->removeTileObject(m_tile, this);
        m_tile = NULL;
    }
    if (m_master != NULL && m_master->m_radiusZ > 0.0f && !m_isObstructionRemoved)
        g_obstructionManager->removeObject(this);
    if (m_obstructionList != NULL)
        g_obstructionManager->releaseObjectList(this);
    if (m_carrier != NULL) {
        m_carrier->m_carried->remove(this);
        m_carrier = NULL;
    }
    if (m_carried != NULL) {
        for (int i = m_carried->m_count - 1; i >= 0; i--)
            m_carried->m_objects[i]->leaveCarrier();
        delete m_carried;
        m_carried = NULL;
    }
    if (m_unitGroupId != -1) {
        BUnitGroup *group = g_game->world->getUnitGroup(m_unitGroupId);
        if (group != NULL)
            group->removeUnit(m_id);
    }
    if (m_unitAI != NULL) {
        delete m_unitAI;
        m_unitAI = NULL;
    }
    if (m_pathingGroup != NULL) {
        delete[] m_pathingGroup;
        m_pathingGroup = NULL;
    }
    m_pathingGroupCapacity = 0;
    m_pathingGroupSize = 0;
}

// 0x8b1670
// A number put after the others in the growing array at +0x68, its room
// (+0x70) made 24 when it had none, else twice the count, the new room's
// rest filled with -1 (nothing put in when the room cannot be had).
void RGE_Static_Object::addToPathingGroup(int id)
{
    if (m_pathingGroupSize >= m_pathingGroupCapacity) {
        m_pathingGroupCapacity = m_pathingGroupCapacity != 0 ? m_pathingGroupSize * 2 : 0x18;
        int *numbers = new int[m_pathingGroupCapacity];
        if (numbers == NULL)
            return;
        if (m_pathingGroup != NULL) {
            int i;
            for (i = 0; i < m_pathingGroupSize; i++)
                numbers[i] = m_pathingGroup[i];
            for (; i < m_pathingGroupCapacity; i++)
                numbers[i] = -1;
            delete[] m_pathingGroup;
        }
        m_pathingGroup = numbers;
    }
    m_pathingGroup[m_pathingGroupSize] = id;
    m_pathingGroupSize++;
}

// 0x8b1710
void RGE_Object_Node_List::add(RGE_Static_Object *object, float unk1, float unk2, unsigned char unk3)
{
    RGE_Object_Node *node = (RGE_Object_Node *)calloc(1, sizeof(RGE_Object_Node));
    node->unk_0x4 = unk1;
    node->next = m_first;
    node->object = object;
    node->unk_0x8 = unk2;
    node->unk_0xc = unk3;
    m_first = node;
}

// 0x8b1750
void RGE_Static_Object::addCarriedObject(RGE_Static_Object *object)
{
    if (m_carried == NULL)
        m_carried = makeCarriedArray();
    m_carried->add(object);
    object->m_carrier = this;
    object->m_x = m_x;
    object->m_y = m_y;
}

// 0x8b1790
void RGE_Static_Object::addOverlaySprite(RGE_Sprite *sprite, unsigned char order)
{
    if (m_spriteList != NULL)
        m_spriteList->addSprite(sprite, order, 0, 0, m_frame);
}

// 0x8b17c0
// The frame's index is asked first and not used.
bool RGE_Static_Object::inBox(short screenX, short screenY, short x1, short y1, short x2, short y2)
{
    if (m_sprite == NULL)
        return false;
    if (m_spriteList != NULL) {
        m_spriteList->getFrameIndex(m_sprite, m_frame);
    } else {
        int index = 0;
        m_sprite->getFrameIndex(m_frame, 0, &index);
    }
    short left;
    short top;
    short right;
    short bottom;
    if (getDrawBounds(&left, &top, &right, &bottom) == 0)
        return false;
    left = m_drawX + left + screenX;
    top = m_drawY + top + screenY;
    bottom = m_drawY + bottom + screenY;
    right = right + m_drawX + screenX;
    if (left >= x1 && left <= x2 && top >= y1 && top <= y2)
        return true;
    if (right >= x1 && right <= x2 && bottom >= y1 && bottom <= y2)
        return true;
    if (x1 >= left && x1 <= right && y1 >= top && y1 <= bottom)
        return true;
    if (x2 >= left && x2 <= right && y2 >= top && y2 <= bottom)
        return true;
    if (x1 < left && x2 > right && ((y1 > top && y1 < bottom) || (y2 > top && y2 < bottom)))
        return true;
    if (y1 < top && y2 > bottom && ((x1 > left && x1 < right) || (x2 > left && x2 < right)))
        return true;
    return false;
}

// 0x8b1960
// The damage of a list of attacks: the sum of their amounts, each by the
// factor (the player and the attacker are not read here). The loop is the
// compiler's, unrolled by four. Exact with one exit (the
// sum's loop under `attacks != NULL`).
float RGE_Static_Object::calculateDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                                  RGE_Static_Object *attacker)
{
    float damage = 0.0f;
    if (attacks != NULL) {
        for (int i = 0; i < count; i++)
            damage += (float)attacks[i].amount * factor;
    }
    return damage;
}

// 0x8b1a40
void RGE_Static_Object::draw_selection(TDrawArea *area, short x, short y)
{
    if (g_shapeDrawRenderer != 0 && g_game->game_mode != 1) {
        switch ((unsigned char)g_game->frame_draw_mode) {
        case 0:
        case 1:
            return;
        case 2:
        case 3:
            draw_selection_frame(area, x, y);
            return;
        }
    }
}

// 0x8b1a90
// 0.885 with the group's choice as
// `group != 10 ? group : 0`.
// The selection drawn into the view's records (g_shapeRenderer) at the
// object's place of the screen (x, y; also the records' row): its outline
// (the master's radii in the editor's mode 3, its outline radii otherwise)
// in the colour of its selection, drawn round its obstruction (a circle, or
// a square of a master no wider than a tile half) or as the box of its four
// corners, with a darker copy a pixel lower; then, while it is selected and
// seen from the player viewing, the numbers of its groups (10 shown as 0)
// and the bar of its hit points; and the number of its unit group when the
// game shows them (+0x5e0). The records' outline colour (g_occludedOutlineColor)
// blinks for a flashing object (flags 2 and 4).
// 0.884 (two attempts, a screen's draw): the calls, their arguments, the
// tests and the stores follow the executable's in order; it keeps the
// corners, the bar's places and the digits in other frame slots (its frame
// is 0x10 bytes larger), and picks the flag 4's colour with a branch where
// this build has a cmov (layout only). The corner variables are used again
// for the bar's places and flags (the executable stores to them too).
void RGE_Static_Object::draw_selection_frame(TDrawArea *area, short x, short y)
{
    RGE_Master_Static_Object *master = m_master;
    RGE_Map *map = m_owner->m_world->m_map;
    float radiusX;
    float radiusY;
    float radiusZ;
    if (g_game->frame_draw_mode == 3) {
        radiusX = master->m_radiusX;
        radiusY = master->m_radiusY;
        radiusZ = master->m_radiusZ;
    } else {
        radiusX = master->m_outlineRadiusX;
        radiusY = master->m_outlineRadiusY;
        radiusZ = master->m_outlineRadiusZ;
    }
    unsigned char color;
    if (m_selectionFlags & 1) {
        color = (m_selectionFlags & 8) ? 0xf3 : g_paletteWhite;
    } else if (g_game->frame_draw_mode == 3)
        color = g_paletteLightGray;
    else if ((master->m_selectionEffect & 1) && g_game->prog_mode.pointer->m_mode == 4)
        color = master->m_editorSelectionColor;
    else
        color = g_paletteWhite;
    if (m_selectionFlags & 2) {
        color = g_paletteGreen;
        if (g_occludedOutlineColor == g_paletteGreen)
            g_occludedOutlineColor = g_paletteRed;
        else
            g_occludedOutlineColor = g_paletteGreen;
    }
    if (m_selectionFlags & 4) {
        color = g_paletteYellow;
        g_occludedOutlineColor = g_occludedOutlineColor == g_paletteYellow ? g_paletteRed : g_paletteYellow;
    }

    short x1, y1, x2, y2, x3, y3, x4, y4;
    map->mapToScreen(&x1, &y1, radiusX, -radiusY, 0.0f, x, y);
    map->mapToScreen(&x2, &y2, radiusX, radiusY, 0.0f, x, y);
    map->mapToScreen(&x3, &y3, -radiusX, radiusY, 0.0f, x, y);
    map->mapToScreen(&x4, &y4, -radiusX, -radiusY, 0.0f, x, y);
    int row;
    int outlineColor;
    ObstructionRecord *record = m_obstruction;
    if (record != NULL && record->m_type >= 5) {
        if (color == g_paletteWhite && m_selectionFlags == 0)
            color = g_paletteLightGray;
        float radius = record->m_bounds[2];
        if (m_master->m_outlineRadiusX > 0.0f)
            m_obstruction->m_bounds[2] = m_master->m_outlineRadiusX;
        outlineColor = color;
        row = y;
        g_obstructionManager->drawRecord(m_obstruction, row, outlineColor, g_shapeDrawUnk3, 0);
        g_obstructionManager->drawRecord(m_obstruction, row, g_shadowColor, g_shapeDrawUnk3, 1);
        m_obstruction->m_bounds[2] = radius;
    } else if (record != NULL && m_master->m_radiusX <= 0.5f) {
        outlineColor = color;
        row = y;
        g_obstructionManager->drawRecord(record, row, outlineColor, g_shapeDrawUnk3, 0);
        g_obstructionManager->drawRecord(m_obstruction, row, g_shadowColor, g_shapeDrawUnk3, 1);
    } else {
        map->mapToScreen(&x1, &y1, radiusX, -radiusY, 0.0f, x, y);
        map->mapToScreen(&x2, &y2, radiusX, radiusY, 0.0f, x, y);
        map->mapToScreen(&x3, &y3, -radiusX, radiusY, 0.0f, x, y);
        map->mapToScreen(&x4, &y4, -radiusX, -radiusY, 0.0f, x, y);
        outlineColor = color;
        row = y;
        g_shapeRenderer->addFigure(1, row, x1, y1, x2, y2, x3, y3, x4, y4, 11, outlineColor, g_shapeDrawUnk3);
        g_shapeRenderer->addFigure(1, row, x1, y1 + 1, x2, y2 + 1, x3, y3 + 1, x4, y4 + 1, 10, g_shadowColor,
                                   g_shapeDrawUnk3);
    }

    int digits[5];
    TShape *numbers;
    if ((m_selectionFlags & 9) == 1 && getGroups() != 0 && m_owner->isViewedPlayer()
        && (numbers = g_game->get_shape(0)) != NULL) {
        for (int group = getNextGroup(0); group != 0; group = getNextGroup(group)) {
            int number = group != 10 ? group : 0;
            int value = abs(number);
            digits[0] = value / 10000;
            value %= 10000;
            digits[1] = value / 1000;
            value %= 1000;
            digits[2] = value / 100;
            value %= 100;
            digits[3] = value / 10;
            digits[4] = value % 10;
            int first = number < 10000;
            if (number < 1000)
                first = 2;
            if (number < 100)
                first = 3;
            if (number < 10)
                first = 4;
            for (int i = first; i <= 4; i++) {
                x2 += 7;
                SLPHeader *data = numbers->m_data;
                g_shapeRenderer->addFrame(data, (SLPFrame *)(data + digits[i] + 1), row, x2, y2, 0, NULL, 0, 30,
                                          g_shapeDrawUnk3, NULL, 0);
            }
        }
    }

    short numberX = x2;
    short numberY = y2;
    if ((m_selectionFlags & 9) == 1 && !(m_master->m_selectionEffect & 2)) {
        int hitPoints = (int)m_hitPoints;
        if (hitPoints > 0) {
            short barX, barY;
            map->mapToScreen(&barX, &barY, radiusX, -radiusY, radiusZ, x, y);
            int shown = hitPoints >= 1 ? hitPoints : 0;
            int most = m_master->m_hitPoints;
            if (most > 0) {
                short left = barX - 16;
                x1 = left;
                short right = left + 31;
                x2 = right;
                y2 = barY;
                short top = barY - 3;
                y1 = top;
                int full;
                int empty;
                if (shown == most) {
                    x3 = right;
                    x4 = -1;
                    y4 = 0;
                    empty = 0;
                    full = 1;
                    y3 = 1;
                } else {
                    y4 = 1;
                    if (shown == 0) {
                        x3 = -1;
                        x4 = left;
                        y3 = 0;
                        empty = 1;
                        full = 0;
                    } else {
                        x3 = (short)((shown << 5) / most + left);
                        short end = left + 29;
                        x3 = Minimum(x3, end);
                        x4 = x3 + 1;
                        empty = 1;
                        full = 1;
                        y3 = 1;
                    }
                }
                if ((m_selectionFlags & 1) && !(m_master->m_selectionEffect & 2))
                    g_shapeRenderer->addFigure(2, row, left, top, right, barY, x3, full, x4, empty, 30, outlineColor,
                                               g_shapeDrawUnk3);
            }
        }
    }

    x2 = numberX;
    y2 = numberY;
    if (g_game->unit_group_numbers_shown == 1 && m_unitGroupId != -1) {
        TShape *shape = g_game->get_shape(0);
        int id = m_unitGroupId;
        int value = id;
        digits[0] = value / 10000;
        value %= 10000;
        digits[1] = value / 1000;
        value %= 1000;
        digits[2] = value / 100;
        value %= 100;
        digits[3] = value / 10;
        digits[4] = value % 10;
        int first = id < 10000;
        if (id < 1000)
            first = 2;
        if (id < 100)
            first = 3;
        if (id < 10)
            first = 4;
        for (int i = first; i <= 4; i++) {
            x2 += 7;
            if (digits[i] != 0) {
                SLPHeader *data = shape->m_data;
                g_shapeRenderer->addFrame(data, (SLPFrame *)(data + digits[i]), row, x2, y2, 0, NULL, 0, 30,
                                          g_shapeDrawUnk3, NULL, 0);
            } else
                g_shapeRenderer->addFigure(4, row, x2 + 1, y2, x2 + 5, y2 + 5, 0, 0, 0, 0, 30, g_paletteWhite,
                                           g_shapeDrawUnk3);
        }
    }
}

// 0x8b23f0
// Taken over by another player that has its master: let go of as a
// selection, its held attributes taken back, out of the old owner's sight
// and list and into the new one's, its sprite the new master's of the same
// kind (standing, dying or undead), its hit points kept at the same share of
// the new master's, its attributes given, and the change told (0x20b).
void RGE_Static_Object::changeOwner(WorldPlayerBase *owner)
{
    if (owner->m_masterObjects[m_master->m_id] == NULL)
        return;
    if (m_selectionFlags & 1)
        m_owner->removeFromSelection(this);
    float share = m_hitPoints / (float)m_master->m_hitPoints;
    takeBackHeldAttributes();
    if (m_state == 2)
        unexploreTerrain(m_owner, 0, -1, 0);
    m_owner->removeObject(this, m_alive, m_doppleganger, m_listEntry);
    m_listEntry = owner->addObject(this, m_alive, m_doppleganger);
    RGE_Master_Static_Object *master = owner->m_masterObjects[m_master->m_id];
    RGE_Sprite *sprite;
    if (m_sprite == m_master->m_standingSprite)
        sprite = master->m_standingSprite;
    else if (m_sprite == m_master->m_dyingSprite)
        sprite = master->m_dyingSprite;
    else if (m_sprite == m_master->m_undeadSprite)
        sprite = master->m_undeadSprite;
    else
        sprite = master->m_standingSprite;
    if (sprite != NULL)
        new_sprite(sprite);
    m_master = master;
    m_owner = owner;
    m_hitPoints = (float)master->m_hitPoints * share;
    if (m_state == 2)
        exploreTerrain(owner, 0, -1, 0);
    giveHeldAttributes();
    notify(m_id, m_id, 0x20b, owner->m_index, 0, 0);
}

// 0x8b2530
// The object given a new number: out of its owner's lists, a new number
// (one kept out of the world's table for a master that is recycled), and
// into them again.
void RGE_Static_Object::assignNewId()
{
    m_owner->removeObject(this, m_alive, m_doppleganger, m_listEntry);
    if (m_master->m_recyclable)
        m_id = m_owner->m_world->getNextNegativeObjectId();
    else
        m_id = m_owner->m_world->getNextObjectId();
    m_listEntry = m_owner->addObject(this, m_alive, m_doppleganger);
}

// 0x8b2590
// A damage sprite's apply mode: 0 drawn over the object, 1 drawn at a
// random place over its outline (two of the game's random numbers), 2 its
// sprite in place of the object's (the master's standing one back after).
void RGE_Static_Object::updateDamageSprites()
{
    RGE_Master_Static_Object *master = m_master;
    short maxHitPoints = master->m_hitPoints;
    if (maxHitPoints <= 0 || master->m_damageSpriteCount == 0)
        return;
    float hitPoints = m_hitPoints;
    if (hitPoints > (float)maxHitPoints) {
        hitPoints = (float)maxHitPoints;
        m_hitPoints = hitPoints;
    } else if (hitPoints < 0) {
        m_hitPoints = 0;
        hitPoints = 0;
    }
    unsigned char percent = 100 - (unsigned char)(int)(hitPoints * 100.0f / master->m_hitPoints);
    unsigned char old = m_damagePercent;
    if (percent == old)
        return;
    unsigned char count;
    if (percent < 100 && (count = master->m_damageSpriteCount) != 0) {
        int index = -1;
        int oldIndex = -1;
        RGE_Damage_Sprite_Info *sprites = m_master->m_damageSprites;
        for (int i = 0; i < count; i++) {
            if (sprites[i].percent < percent)
                index = i;
            if (sprites[i].percent < old)
                oldIndex = i;
        }
        if (index != oldIndex) {
            if (index > -1) {
                RGE_Sprite *sprite = sprites[index].sprite;
                if (sprite != NULL) {
                    switch (sprites[index].flag) {
                    case 0:
                        if (m_spriteList != NULL)
                            m_spriteList->addSprite(sprite, 90, 0, 0, 0);
                        break;
                    case 1:
                        if (m_spriteList != NULL) {
                            int randomX = debug_rand(__FILE__, 2418);
                            float x = m_master->m_radiusX * 2.0f * randomX / 32767.0f - m_master->m_radiusX +
                                      (m_x - (short)m_x);
                            int randomY = debug_rand(__FILE__, 2419);
                            float y = m_master->m_radiusY * 2.0f * randomY / 32767.0f - m_master->m_radiusY +
                                      (m_y - (short)m_y);
                            short screenX;
                            short screenY;
                            m_owner->m_world->m_map->mapToScreen(&screenX, &screenY, x, y, m_z, 0, 0);
                            m_spriteList->addSprite(m_master->m_damageSprites[index].sprite, 90, screenX, screenY,
                                                    0);
                        }
                        break;
                    case 2:
                        new_sprite(sprite);
                        break;
                    }
                }
            }
            if (oldIndex > -1) {
                RGE_Damage_Sprite_Info *oldSprites = m_master->m_damageSprites;
                RGE_Sprite *sprite = oldSprites[oldIndex].sprite;
                if (sprite != NULL) {
                    unsigned char flag = oldSprites[oldIndex].flag;
                    if (flag <= 1) {
                        if (m_spriteList != NULL)
                            m_spriteList->removeSprite(sprite);
                    } else if (flag == 2 && (index < 0 || oldSprites[index].flag != 2)) {
                        new_sprite(m_master->m_standingSprite);
                    }
                }
            }
        }
    }
    m_damagePercent = percent;
}

// 0x8b2850
// Slot 25: an upgrade makes it an object of another master. Alive and on
// the map, its owner's sight of it taken away and given again with the new
// master's line of sight; its hit points kept in the same share of the new
// master's (its damage sprites updated at the old master's full hit points
// in between, when alive); its standing, dying or undead sprite swapped for
// the new master's of the same kind; its damage sprites updated for the
// new master, which it does not keep (the callers' overrides and the
// player's list of masters set it).
void RGE_Static_Object::upgradeTo(RGE_Master_Static_Object *master)
{
    if (m_tile != NULL && m_state == 2) {
        unexploreTerrain(m_owner, 0, -1, 0);
        exploreTerrain(m_owner, 0, (int)master->m_lineOfSight, 0);
    }
    float share = m_hitPoints / (float)m_master->m_hitPoints;
    m_hitPoints = (float)m_master->m_hitPoints;
    if (m_state == 2)
        updateDamageSprites();
    RGE_Sprite *sprite;
    if (m_sprite == m_master->m_standingSprite)
        sprite = master->m_standingSprite;
    else if (m_sprite == m_master->m_dyingSprite)
        sprite = master->m_dyingSprite;
    else if (m_sprite == m_master->m_undeadSprite)
        sprite = master->m_undeadSprite;
    else
        sprite = NULL;
    m_hitPoints = (float)master->m_hitPoints * share;
    if (sprite != NULL)
        new_sprite(sprite);
    RGE_Master_Static_Object *oldMaster = m_master;
    m_master = master;
    if (m_state == 2)
        updateDamageSprites();
    m_master = oldMaster;
}

// 0x8b2930
// As removeFromPlayersSight (slot 27) leaves a doppleganger with each player
// that has explored the object's tile and does not see it now, for a master
// that leaves one of the kind 2 (a building); the object is then added to its
// owner's buildings with its tile's entry.
// 0.955: the loop's end tests the explored bits as `>= 2` before
// the shift where the executable tests the shift's own flags, and keeps the
// bits in a register one step longer; the loop as a while or a guarded
// do-while gives the same (layout only; two attempts).
void RGE_Static_Object::leaveBuildingDopplegangers()
{
    if (m_id >= 0 && m_owner != NULL && m_master != NULL && m_master->m_createDopplegangerOnDeath == 2) {
        int player = 0;
        unsigned int bits = g_unifiedVisMapRows[(int)m_y][(int)m_x] & 0x1ff01ff;
        unsigned int seen = (unsigned short)bits;
        for (unsigned int explored = bits >> 16; explored != 0; explored >>= 1) {
            if ((explored & 1) && (seen & 1) == 0 && player > 0) {
                WorldPlayer *viewer = m_owner->m_world->m_players[player].get();
                ((RGE_Master_Doppleganger_Object *)viewer->m_masterObjects[243])
                    ->make_new_doppleganger(viewer, m_x, m_y, m_z, this);
            }
            seen >>= 1;
            player++;
        }
        m_owner->m_buildingTiles->addBuilding(this, &g_unifiedVisMapRows[(int)m_y][(int)m_x]);
    }
}

// 0x8b2a30
ObjectArray *RGE_Static_Object::makeCarriedArray()
{
    return new ObjectArray(8, 8);
}

// 0x8b2ac0
RGE_Active_Sprite_List *RGE_Static_Object::makeSpriteList()
{
    return new RGE_Active_Sprite_List(this);
}

// 0x8b2b50
short RGE_Static_Object::getOwnZone()
{
    RGE_Zone_Map *zoneMap;
    if (m_zoneMapIndex == -1)
        zoneMap = m_owner->m_world->m_map->m_mapZones->getZoneMap(
            m_owner->m_world->m_terrainRestrictions[m_master->m_terrainRestriction], false,
            (unsigned int *)&m_zoneMapIndex);
    else
        zoneMap = m_owner->m_world->m_map->m_mapZones->m_zoneMaps[m_zoneMapIndex].get();
    if (zoneMap != NULL)
        return zoneMap->getZone((int)m_x, (int)m_y);
    return 0;
}

// 0x8b2bd0
// The damage sound is played with the game's random numbers put back
// afterwards, as the death sound is (update).
void RGE_Static_Object::takeDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                                 RGE_Static_Object *attacker, int unk)
{
    m_hitPoints = m_hitPoints - calculateDamage(count, attacks, factor, player, attacker);
    if (m_hitPoints < 1.0f) {
        m_hitPoints = 0.0f;
        setAlive(0);
    }
    if (m_master->m_damageSound != NULL) {
        int seed = debug_rand(__FILE__, __LINE__); // :3985
        int pan;
        int volume;
        if (getSoundPlace(&pan, &volume))
            m_master->m_damageSound->play(1, pan, volume, -1, -1);
        debug_srand(__FILE__, __LINE__, seed); // :3991
    }
}

// 0x8b2c90
void RGE_Static_Object::flagForDeletion()
{
    if (m_state < 7) {
        String name;
        if (g_game->prog_mode.pointer->m_mode == 4)
            name.Format("Scenario Player %d", m_owner->m_index);
        else
            name = static_cast<const String &>(m_owner->getName(1));
        if (g_syncLogger->FUN_0076bc60(3))
            g_syncLogger->FUN_008b0f60(__FILE__, __LINE__, 3, // :3371
                                       "Object flagged for deletion: %s (id=%d, dbId=%d, pos=%.1f,%.1f,%.1f, owner=%s)",
                                       m_master->m_name, m_id, m_master->m_id, m_x, m_y, m_z, name);
        if (m_carrier != NULL)
            leaveCarrier();
        if (m_selectionFlags & 1)
            m_owner->removeFromSelection(this);
        m_hitPoints = 0.0f;
        setAlive(0);
        set_object_state(7);
    }
}

// 0x8b2e10
void RGE_Static_Object::kill()
{
    if (m_selectionFlags & 1)
        m_owner->removeFromSelection(this);
    setAlive(0);
    m_hitPoints = 0.0f;
}

// 0x8b2e40
float RGE_Static_Object::distance_to(RGE_Static_Object *other)
{
    return distance_to_at(other, m_x, m_y);
}

// 0x8b2e70
float RGE_Static_Object::distance_to_at(RGE_Static_Object *other, float x, float y)
{
    if (other == NULL)
        return FLT_MAX;
    float dx = (float)fabs(other->m_x - x);
    float dy = (float)fabs(other->m_y - y);
    float gapX = dx - m_master->m_radiusX - other->m_master->m_radiusX;
    if (gapX < 0.0f)
        gapX = 0.0f;
    float gapY = dy - m_master->m_radiusY - other->m_master->m_radiusY;
    if (gapY < 0.0f)
        gapY = 0.0f;
    float distance = (float)sqrt(gapY * gapY + gapX * gapX);
    if (distance <= 0.0f)
        return 0.0f;
    return distance;
}

// 0x8b2f30
float RGE_Static_Object::distance_squared_to(RGE_Static_Object *other)
{
    return distance_squared_to_at(other, m_x, m_y);
}

// 0x8b2f60
float RGE_Static_Object::distance_squared_to_at(RGE_Static_Object *other, float x, float y)
{
    if (other == NULL)
        return FLT_MAX;
    float dx = (float)fabs(other->m_x - x);
    float dy = (float)fabs(other->m_y - y);
    float gapX = dx - m_master->m_radiusX - other->m_master->m_radiusX;
    if (gapX < 0.0f)
        gapX = 0.0f;
    float gapY = dy - m_master->m_radiusY - other->m_master->m_radiusY;
    if (gapY < 0.0f)
        gapY = 0.0f;
    return gapY * gapY + gapX * gapX;
}

// 0x8b3000
float RGE_Static_Object::distance_to_place(float x, float y, float z)
{
    float dx = (float)fabs(x - m_x);
    float dy = (float)fabs(y - m_y);
    float gapX = dx - m_master->m_radiusX;
    float gapY = dy - m_master->m_radiusY;
    gapX = 0.0f > gapX ? 0.0f : gapX;
    gapY = 0.0f > gapY ? 0.0f : gapY;
    float distance = (float)sqrt(gapY * gapY + gapX * gapX);
    if (distance <= 0.0f)
        return 0.0f;
    return distance;
}

// 0x8b30a0
void RGE_Static_Object::draw(TDrawArea *area, short x, short y, RGE_Color_Table *colorTable)
{
    g_shapeDrawUnk3 = m_id;
    if (m_master->m_occlusionMode & 1) {
        g_drawsOccludedOutline = 1;
        g_occludedOutlineColor = m_owner->m_displayColor->m_unitOutlineColor;
    }
    if ((m_master->m_occlusionMode & 4) && m_state < 2) {
        g_drawsOccludedOutline = 1;
        g_occludedOutlineColor = m_owner->m_displayColor->m_unitOutlineColor;
    }
    if (m_master->m_occlusionMode & 2)
        g_drawsAsOccluder = 1;
    if (m_type == 25) {
        RGE_Doppleganger_Object *doppleganger = static_cast<RGE_Doppleganger_Object *>(this);
        if (doppleganger->m_alsoSeenByBits & (1 << m_owner->m_world->m_localPlayerIndex)) {
            g_shapeDrawUnk3 = -1;
            g_drawsOccludedOutline = 0;
            g_drawsAsOccluder = 0;
            return;
        }
        if (doppleganger->m_original != NULL)
            g_shapeDrawUnk3 = doppleganger->m_original->m_id;
        else
            g_shapeDrawUnk3 = -1;
    }
    if (m_tile != NULL && m_state < 7) {
        short drawX;
        short drawY;
        short drawX2;
        short drawY2;
        if (m_isDrawnMoving != 0 && !g_noDrawnMoves) {
            float progress =
                (float)((double)g_fpsControl->m_now.QuadPart * g_fpsControl->m_secondsPerTick - m_moveStartTime) *
                m_moveDuration;
            if (progress >= 1.0f) {
                progress = 1.0f;
                m_isDrawnMoving = 0;
            }
            RGE_View *view = reinterpret_cast<RGE_View *>(g_baseGame->getMainView());
            if (view != NULL) {
                m_drawTo[0] = m_drawMove[0] * progress + m_drawFrom[0];
                m_drawTo[1] = m_drawMove[1] * progress + m_drawFrom[1];
                m_drawTo[2] = m_drawMove[2] * progress + m_drawFrom[2];
                drawX = (short)(int)m_drawTo[0] - (short)view->m_cornerPixelX;
                drawY = (short)((int)m_drawTo[1] - view->m_cornerPixelY);
                drawY2 = (short)((int)m_drawTo[2] - view->m_cornerPixelY);
                drawX2 = drawX;
            } else {
                drawY = 0;
                drawX2 = 0;
                drawY2 = 0;
                drawX = 0;
            }
        } else {
            drawX = m_drawX + x;
            drawY = m_drawY + y;
            drawX2 = m_drawX2 + x;
            drawY2 = m_drawY2 + y;
        }
        if (m_selectionFlags != 0 || g_game->frame_draw_mode == 3 ||
            ((m_master->m_selectionEffect & 1) && g_game->prog_mode.pointer->m_mode == 4))
            draw_selection(area, drawX, drawY);
        g_shapeDrawUnk1 = m_drawY2 + y;
        if (m_spriteList != NULL)
            m_spriteList->draw(m_frame, drawX, drawY, drawX2, drawY2, colorTable, area);
        else if (m_sprite != NULL)
            m_sprite->draw(m_frame, 0, drawX, drawY, drawX2, drawY2, colorTable, area, 0, -1);
    }
    g_shapeDrawUnk3 = -1;
    g_drawsOccludedOutline = 0;
    g_drawsAsOccluder = 0;
}

// 0x8b3380
void RGE_Static_Object::draw_back_frame(TDrawArea *area, short x, short y)
{
    if (g_game->game_mode == 1 || g_game->frame_draw_mode == 1) {
        draw_frame_3d_cube_back(area, x, y);
        return;
    }
    if ((unsigned char)(g_game->frame_draw_mode - 2) <= 1)
        draw_frame_3d_square_back(area, x, y);
}

// 0x8b33b0
// 0.888 (two attempts, a screen's draw): the calls, their arguments and the
// tests are the executable's in order; it keeps the box's corners from
// other bases (its left less one, its top less six) in other frame slots
// and picks the bar's length with a cmov of its own (layout only).
// The index of the frame shown is asked for (its sprites' slot 11, or its
// sprite's 0x45bee0) and not used: TODO(decomp), as the executable has it.
// Order 0.830 with the bar's length as `>= 0 ? hp : 0`;
// the executable's cmovge from the frame is still its own (layout).
void RGE_Static_Object::draw_frame(TDrawArea *area, short x, short y)
{
    if (m_sprite == NULL)
        return;
    int frameIndex;
    if (m_spriteList != NULL)
        frameIndex = m_spriteList->getFrameIndex(m_sprite, m_frame);
    else {
        frameIndex = 0;
        m_sprite->getFrameIndex(m_frame, 0, &frameIndex);
    }
    short left;
    short top;
    short right;
    short bottom;
    if (!getDrawBounds(&left, &top, &right, &bottom))
        return;
    int barX = left + x + m_drawX;
    int barY = top - 1 + y + m_drawY;
    area->DrawRect(barX - 1, barY, right + 1 + x + m_drawX, bottom + y + 1 + m_drawY, g_paletteWhite);
    if (m_state <= 2) {
        int hitPoints = (int)m_hitPoints;
        int maximum = m_master->m_hitPoints;
        if (maximum > 0) {
            area->DrawRect(barX - 1, barY - 6, barX + 25, barY - 1, g_paletteWhite);
            area->FillRect(barX, barY - 5, barX + 23, barY - 3, g_paletteRed);
            int shown = hitPoints >= 0 ? hitPoints : 0;
            area->FillRect(barX, barY - 5, shown * 25 / maximum - 1 + barX, barY - 2, g_paletteGreen);
        }
    }
}

// One line of a selection frame: between two points of the object's space
// (about its place on the screen), drawn with the area's device context.
#define FRAME_LINE(x1, y1, z1, x2, y2, z2)                                                  \
    map->mapToScreen(&fromX, &fromY, x1, y1, z1, x, y);                                     \
    map->mapToScreen(&toX, &toY, x2, y2, z2, x, y);                                         \
    MoveToEx(area->m_dc, fromX, fromY, NULL);                                               \
    LineTo(area->m_dc, toX, toY)

// 0x8b3520
void RGE_Static_Object::draw_frame_3d_cube_back(TDrawArea *area, short x, short y)
{
    RGE_Map *map = m_owner->m_world->m_map;
    RGE_Master_Static_Object *master = m_master;
    float radiusX = master->m_outlineRadiusX;
    float quarterX = radiusX * 0.25f;
    float radiusY = master->m_outlineRadiusY;
    float quarterY = radiusY * 0.25f;
    float radiusZ = master->m_outlineRadiusZ;
    float quarterZ = radiusZ * 0.25f;
    float threeQuartersZ = radiusZ * 0.75f;
    if (g_game->getMainView() == 0)
        return;
    area->Unlock("stat_obj::draw_frame_3d_cube_back");
    if (area->AcquireDC("stat_obj::draw_frame_3d_cube_back") != NULL) {
        HGDIOBJ previous = SelectObject(area->m_dc, GetStockObject(WHITE_PEN));
        x += m_drawX;
        y += m_drawY;
        short fromX;
        short fromY;
        short toX;
        short toY;
        FRAME_LINE(radiusX, -radiusY, 0.0f, radiusX, -radiusY, quarterZ);
        FRAME_LINE(radiusX, -radiusY, threeQuartersZ, radiusX, -radiusY, radiusZ);
        FRAME_LINE(radiusX, -radiusY, 0.0f, quarterX, -radiusY, 0.0f);
        FRAME_LINE(-radiusX, -radiusY, 0.0f, -quarterX, -radiusY, 0.0f);
        FRAME_LINE(radiusX, -radiusY, 0.0f, radiusX, -quarterY, 0.0f);
        FRAME_LINE(radiusX, radiusY, 0.0f, radiusX, quarterY, 0.0f);
        SelectObject(area->m_dc, previous);
        SelectClipRgn(area->m_dc, NULL);
        area->ReleaseDC("stat_obj::draw_frame_3d_cube_back");
    }
    area->Lock("stat_obj::draw_frame_3d_cube_back");
}

// 0x8b3a20
// The pen the frame selects is not put back, nor the clip region cleared
// (TODO(decomp): as the executable has it; the back's does both).
void RGE_Static_Object::draw_frame_3d_cube_front(TDrawArea *area, short x, short y)
{
    RGE_Map *map = m_owner->m_world->m_map;
    RGE_Master_Static_Object *master = m_master;
    float radiusX = master->m_outlineRadiusX;
    float quarterX = radiusX * 0.25f;
    float radiusY = master->m_outlineRadiusY;
    float quarterY = radiusY * 0.25f;
    float radiusZ = master->m_outlineRadiusZ;
    float quarterZ = radiusZ * 0.25f;
    float threeQuartersZ = radiusZ * 0.75f;
    if (g_game->getMainView() == 0)
        return;
    area->Unlock("stat_obj::draw_frame_3d_cube_front");
    if (area->AcquireDC("stat_obj::draw_frame_3d_cube_front") != NULL) {
        SelectObject(area->m_dc, GetStockObject(WHITE_PEN));
        x += m_drawX;
        y += m_drawY - 16;
        short fromX;
        short fromY;
        short toX;
        short toY;
        FRAME_LINE(radiusX, -radiusY, radiusZ, quarterX, -radiusY, radiusZ);
        FRAME_LINE(-radiusX, -radiusY, radiusZ, -quarterX, -radiusY, radiusZ);
        FRAME_LINE(radiusX, radiusY, radiusZ, quarterX, radiusY, radiusZ);
        FRAME_LINE(-radiusX, radiusY, radiusZ, -quarterX, radiusY, radiusZ);
        FRAME_LINE(radiusX, radiusY, radiusZ, radiusX, quarterY, radiusZ);
        FRAME_LINE(radiusX, -radiusY, radiusZ, radiusX, -quarterY, radiusZ);
        FRAME_LINE(-radiusX, radiusY, radiusZ, -radiusX, quarterY, radiusZ);
        FRAME_LINE(-radiusX, -radiusY, radiusZ, -radiusX, -quarterY, radiusZ);
        FRAME_LINE(-radiusX, -radiusY, 0.0f, -radiusX, -quarterY, 0.0f);
        FRAME_LINE(-radiusX, radiusY, 0.0f, -radiusX, quarterY, 0.0f);
        FRAME_LINE(radiusX, radiusY, 0.0f, quarterX, radiusY, 0.0f);
        FRAME_LINE(-radiusX, radiusY, 0.0f, -quarterX, radiusY, 0.0f);
        FRAME_LINE(-radiusX, radiusY, 0.0f, -radiusX, radiusY, quarterZ);
        FRAME_LINE(-radiusX, radiusY, threeQuartersZ, -radiusX, radiusY, radiusZ);
        FRAME_LINE(-radiusX, -radiusY, 0.0f, -radiusX, -radiusY, quarterZ);
        FRAME_LINE(-radiusX, -radiusY, threeQuartersZ, -radiusX, -radiusY, radiusZ);
        FRAME_LINE(radiusX, radiusY, 0.0f, radiusX, radiusY, quarterZ);
        FRAME_LINE(radiusX, radiusY, threeQuartersZ, radiusX, radiusY, radiusZ);
        area->ReleaseDC("stat_obj::draw_frame_3d_cube_front");
    }
    area->Lock("stat_obj::draw_frame_3d_cube_front");
}

// 0x8b46d0
void RGE_Static_Object::draw_frame_3d_square_back(TDrawArea *area, short x, short y)
{
    RGE_Map *map = m_owner->m_world->m_map;
    float radiusX = m_master->m_outlineRadiusX;
    float radiusY = m_master->m_outlineRadiusY;
    if (g_game->getMainView() == 0)
        return;
    area->Unlock("stat_obj::draw_frame_3d_square_back");
    if (area->AcquireDC("stat_obj::draw_frame_3d_square_back") != NULL) {
        HGDIOBJ previous = SelectObject(area->m_dc, GetStockObject(WHITE_PEN));
        x += m_drawX;
        y += m_drawY;
        short fromX;
        short fromY;
        short toX;
        short toY;
        FRAME_LINE(radiusX, -radiusY, 0.0f, radiusX, radiusY, 0.0f);
        FRAME_LINE(radiusX, -radiusY, 0.0f, -radiusX, -radiusY, 0.0f);
        SelectObject(area->m_dc, previous);
        SelectClipRgn(area->m_dc, NULL);
        area->ReleaseDC("stat_obj::draw_frame_3d_square_back");
    }
    area->Lock("stat_obj::draw_frame_3d_square_back");
}

// 0x8b4900
void RGE_Static_Object::draw_frame_3d_square_front(TDrawArea *area, short x, short y)
{
    RGE_Map *map = m_owner->m_world->m_map;
    float radiusX = m_master->m_outlineRadiusX;
    float radiusY = m_master->m_outlineRadiusY;
    float height = m_master->m_radiusZ;
    if (g_game->getMainView() == 0)
        return;
    area->Unlock("stat_obj::draw_frame_3d_square_front");
    x += m_drawX;
    y += m_drawY;
    short fromX;
    short fromY;
    short toX;
    short toY;
    if (area->AcquireDC("stat_obj::draw_frame_3d_square_front") != NULL) {
        HGDIOBJ previous = SelectObject(area->m_dc, GetStockObject(WHITE_PEN));
        FRAME_LINE(-radiusX, -radiusY, 0.0f, -radiusX, radiusY, 0.0f);
        FRAME_LINE(radiusX, radiusY, 0.0f, -radiusX, radiusY, 0.0f);
        SelectObject(area->m_dc, previous);
        area->ReleaseDC("stat_obj::draw_frame_3d_square_front");
    }
    area->Lock("stat_obj::draw_frame_3d_square_front");
    int hitPoints = (int)m_hitPoints;
    if (hitPoints > 0) {
        map->mapToScreen(&fromX, &fromY, radiusX, -radiusY, height, x, y);
        int maximum = m_master->m_hitPoints;
        if (maximum > 0) {
            area->FillRect(fromX - 12, fromY - 2, fromX + 12, fromY - 1, g_paletteRed);
            int shown = 0;
            if (hitPoints > 0)
                shown = hitPoints;
            area->FillRect(fromX - 12, fromY - 2, shown * 24 / maximum - 12 + fromX, fromY - 1, g_paletteGreen);
        }
    }
}

#undef FRAME_LINE

// 0x8b4c00
void RGE_Static_Object::draw_front_frame(TDrawArea *area, short x, short y)
{
    if (g_game->game_mode == 1) {
        draw_frame_3d_cube_front(area, x, y);
        return;
    }
    switch ((unsigned char)g_game->frame_draw_mode) {
    case 0:
        draw_frame(area, x, y);
        return;
    case 1:
        draw_frame_3d_cube_front(area, x, y);
        return;
    case 2:
    case 3:
        draw_frame_3d_square_front(area, x, y);
        return;
    }
}

// 0x8b4c50
// Each object it carries, from the last, put down at a place near the one
// it last put one at (its own first), within that one's radii: the places
// it found are kept, 29 at most, and tried from the newest; a place that
// has none left round it is dropped, and once none is left no more are
// put down. TODO(decomp): the count of places is not set back for each
// object, as the executable has it.
char RGE_Static_Object::unloadCarried(int zone)
{
    unsigned char count = 0;
    int places = 1;
    float placeX[30];
    float placeY[30];
    float rangeX[30];
    float rangeY[30];
    placeX[1] = m_x;
    placeY[1] = m_y;
    rangeX[1] = m_master->m_radiusX;
    rangeY[1] = m_master->m_radiusY;
    if (m_carried == NULL)
        return 0;
    for (int i = m_carried->m_count - 1; i >= 0; i--) {
        RGE_Static_Object *object = m_carried->m_objects[i];
        for (; places > 0; places--) {
            float x;
            float y;
            if (findPlaceNear(zone, &x, &y, object->m_master, object, placeX[places], placeY[places],
                              rangeX[places], rangeY[places])) {
                object->setLocation(m_x, m_y, m_z);
                object->leaveCarrier();
                object->placeAt(x, y, m_z);
                if (object->getUnitAI() != NULL) {
                    UnitAIModule *unitAI = object->getUnitAI();
                    unitAI->m_stateX = x;
                    unitAI->m_stateY = y;
                }
                count++;
                if (places < 29) {
                    places++;
                    placeX[places] = x;
                    placeY[places] = y;
                    rangeX[places] = object->m_master->m_radiusX;
                    rangeY[places] = object->m_master->m_radiusY;
                }
                break;
            }
        }
    }
    return count;
}

// 0x8b4e20
// The old carrier is told slot 58 (its own leaving of its carrier), not
// this object: TODO(decomp): kept as the executable has it.
void RGE_Static_Object::enterCarrier(RGE_Static_Object *carrier, char force)
{
    if (force == 0 && !carrier->hasRoomFor(NULL))
        return;
    if (m_carrier != NULL)
        m_carrier->leaveCarrier();
    if (m_tile != NULL) {
        unexploreTerrain(m_owner, 0, -1, 0);
        g_game->world->m_map->removeTileObject(m_tile, this);
        m_tile = NULL;
    }
    g_obstructionManager->removeObject(this);
    if (m_obstructionList != NULL)
        g_obstructionManager->releaseObjectList(this);
    if (m_unitGroupId != -1) {
        BUnitGroup *group = m_owner->m_world->getUnitGroup(m_unitGroupId);
        if (group != NULL)
            group->removeUnit(m_id);
        stopAndResetPath();
    }
    carrier->addCarriedObject(this);
    if (m_selectionFlags & 1)
        m_owner->removeFromSelection(this);
}

// 0x8b4f00
void RGE_Static_Object::leaveCarrier()
{
    if (m_carrier != NULL)
        m_carrier->removeCarriedObject(this);
}

// 0x8b4f20
// What the player sees of the map is told the object's sight: a circle of
// the radius about its tile (the master's line of sight for -1), or, when
// `bySize` (not for the kind 112), the rectangle of its size when it has
// one; with whether the world is seen from the player and the object's
// number. What that returns, else 0 (no player, no sight, no size).
// What is left of the difference is registers (the executable selects the
// rectangle flag the other way round): layout only.
int RGE_Static_Object::exploreTerrain(WorldPlayerBase *player, unsigned char bySize, int radius, int unk)
{
    if (player != NULL) {
        unsigned char rectangle = 0;
        if (m_master->m_id != 112)
            rectangle = bySize;
        if (radius == -1)
            radius = (int)m_master->m_lineOfSight;
        if (radius > 0) {
            RGE_Visible_Map *seen = player->m_visibleMap;
            int viewed = player->isViewedPlayer();
            if (!rectangle)
                return seen->explore_terrain((int)m_x, (int)m_y, radius, unk, viewed, m_id);
            float radiusX = m_master->m_radiusX;
            if (radiusX <= 0.0f)
                return 0;
            float radiusY = m_master->m_radiusY;
            if (radiusY <= 0.0f)
                return 0;
            int left = (int)(m_x - radiusX);
            int right = (int)(radiusX + m_x - 0.01f);
            int top = (int)(m_y - radiusY);
            int bottom = (int)(radiusY + m_y - 0.01f);
            return seen->explore_terrain_sq(left, top, right, bottom, viewed, m_id);
        }
    }
    return 0;
}

// 0x8b5010
// 0.883, the getZone pattern (0x8b5af0). Calls and arguments match; our compiler
// makes the last call a jump (a tail call) where the executable calls and
// returns, though it does jump in getZone, the same code with two arguments
// (tried: the callee's return and argument types, an inline
// wrapper, a result variable, the test's sense, a ternary, and /GL with
// /LTCG: each still jumps; a char return too).
int RGE_Static_Object::findZoneTileNear(int x, int y, int *point, unsigned int zone, unsigned int otherZone,
                                        int radius)
{
    RGE_Zone_Map *zoneMap;
    if (m_zoneMapIndex == -1)
        zoneMap = m_owner->m_world->m_map->m_mapZones->getZoneMap(
            m_owner->m_world->m_terrainRestrictions[m_master->m_terrainRestriction], false,
            (unsigned int *)&m_zoneMapIndex);
    else
        zoneMap = m_owner->m_world->m_map->m_mapZones->m_zoneMaps[m_zoneMapIndex].get();
    if (zoneMap != NULL)
        return zoneMap->findTerrainNear(x, y, point, zone, otherZone, radius);
    return 0;
}

// 0x8b5090
// The map's bounds as tests to leave the try (`x < 0 || ...`,
// the executable's ja/jae), so a NaN place goes on to the checks as in the
// executable; the `x >= 0 && ...` form would skip it.
char RGE_Static_Object::findPlaceNear(int zone, float *x, float *y, RGE_Master_Static_Object *master,
                                      RGE_Static_Object *object, float fromX, float fromY, float rangeX, float rangeY)
{
    float spreadX = rangeX * 2.0f;
    float spreadY = rangeY * 2.0f;
    float offsetX = master->m_radiusX + 0.01f + rangeX;
    float offsetY = master->m_radiusY + 0.01f + rangeY;
    for (short tries = 0; tries < 50; tries++) {
        switch (debug_rand(__FILE__, 5002) * 4 / 0x7fff) {
        case 0:
            *x = fromX + offsetX;
            *y = (float)debug_rand(__FILE__, 5006) * spreadY / 32767.0f - rangeY + fromY;
            break;
        case 1:
            *x = fromX - offsetX;
            *y = (float)debug_rand(__FILE__, 5010) * spreadY / 32767.0f - rangeY + fromY;
            break;
        case 2:
            *y = fromY + offsetY;
            *x = (float)debug_rand(__FILE__, 5014) * spreadX / 32767.0f - rangeX + fromX;
            break;
        case 3:
            *y = fromY - offsetY;
            *x = (float)debug_rand(__FILE__, 5018) * spreadX / 32767.0f - rangeX + fromX;
            break;
        }
        if (*x < 0.0f || *y < 0.0f || *x >= (float)m_owner->m_world->m_map->m_width
            || *y >= (float)m_owner->m_world->m_map->m_height)
            continue;
        if (zone != -1) {
            unsigned char here = (unsigned char)getZone((int)*x, (int)*y);
            if (here != zone && !zonesTouch(here, zone))
                continue;
        }
        if (!master->checkPlacement(m_owner, *x, *y, NULL, 1, 1, 1, 0, 1, 1, 0, 0) && object->vfunc_78(*x, *y) == 1)
            return 1;
    }
    return 0;
}

// 0x8b5300
// Slot 138: the number of objects it carries (0 without the array).
int RGE_Static_Object::getCarriedCount()
{
    if (m_carried == NULL)
        return 0;
    return m_carried->m_count;
}

// 0x8b5310
// Where the object is drawn to (+0xb4, +0xb8) from the corner of the view the
// game shows (BaseGame slot 12; 0, 0 without one).
void RGE_Static_Object::getScreenPlace(short *x, short *y)
{
    RGE_View *view = reinterpret_cast<RGE_View *>(g_baseGame->getMainView());
    if (view != NULL) {
        *x = (short)m_drawTo[0] - (short)view->m_cornerPixelX;
        *y = (short)m_drawTo[1] - (short)view->m_cornerPixelY;
        return;
    }
    *x = 0;
    *y = 0;
}

// 0x8b5370
bool RGE_Static_Object::getSoundPlace(int *pan, int *volume)
{
    int x = (int)m_x;
    int y = (int)m_y;
    WorldPlayer *viewer = g_game->getViewedPlayer();
    if (viewer == NULL || viewer->m_visibleMap == NULL)
        return false;
    if (x >= 0 && y >= 0 && x < m_owner->m_world->m_map->m_width && y < m_owner->m_world->m_map->m_height) {
        char seen = viewer->m_visibleMap->get_visible(x, y);
        bool heard;
        if (seen == 15)
            heard = true;
        else if (seen == -128)
            heard = !m_owner->m_world->m_map->m_fogFlag;
        else
            heard = seen == 0 && m_owner->m_world->m_map->m_mapVisibleFlag && !m_owner->m_world->m_map->m_fogFlag;
        if (heard) {
            float dy = m_y - viewer->m_viewY;
            float dx = m_x - viewer->m_viewX;
            *pan = (int)((dy + dx) * m_owner->m_world->m_soundPanScale);
            int distance = (int)((dy - dx) * m_owner->m_world->m_soundPanScale +
                                 (float)m_drawY * 2000.0f / (float)g_game->draw_system->getSize().x);
            int falloff = distance > 0 ? 1000 - distance : distance + 1000;
            if (falloff > 0) {
                *volume = 0;
                falloff = 0;
            } else {
                falloff *= 3;
                *volume = falloff;
            }
            if (*pan < -1000) {
                *volume = falloff + (*pan + 1000) * 6;
                *pan = -1000;
            } else if (*pan > 1000) {
                *volume = falloff + (1000 - *pan) * 6;
                *pan = 1000;
            }
            return *volume > -5000;
        }
    }
    *pan = 0;
    *volume = -5000;
    return false;
}

// 0x8b5540
unsigned short RGE_Static_Object::getSpriteFrame()
{
    if (m_sprite != NULL && m_spriteList != NULL)
        return m_spriteList->getFrame(m_sprite);
    return 0;
}

// 0x8b5560
int RGE_Static_Object::getDrawBounds(short *left, short *top, short *right, short *bottom)
{
    if (m_sprite == NULL)
        return 0;
    if (m_spriteList != NULL)
        return m_spriteList->getSpriteBounds(left, top, right, bottom, m_sprite, m_frame);
    return m_sprite->getBounds(left, top, right, bottom, m_frame, 0);
}

// 0x8b55b0
unsigned int RGE_Static_Object::getSelectFlags(int number)
{
    if (number >= 1 && number <= 10)
        return 1 << number;
    return 0;
}

// 0x8b55d0
TileSpan *RGE_Static_Object::getSightShape()
{
    if (m_owner == NULL)
        return NULL;
    return m_owner->m_visibleMap->getSightShape((int)m_master->m_lineOfSight, 0);
}

// 0x8b55f0
RGE_Static_Object *RGE_Static_Object::getObject(int id)
{
    return m_owner->m_world->getObject(id);
}

// 0x8b5600
RGE_Sprite *RGE_Static_Object::getWorldSprite(short index)
{
    if (index >= 0) {
        BaseWorld *world = m_owner->m_world;
        if (index < (int)world->m_sprites.size())
            return world->m_sprites[index].pointer;
    }
    return NULL;
}

// 0x8b5640
// The attribute the object holds: the last of the master's three that is
// held by the object itself (flag 0), with its amount.
void RGE_Static_Object::setHeldAttribute()
{
    RGE_Master_Static_Object *master = m_master;
    m_heldAttribute = -1;
    m_heldAmount = 0.0f;
    if (master->m_attributeFlag[0] == 0 && master->m_attributeTypeHeld[0] != -1) {
        m_heldAttribute = master->m_attributeTypeHeld[0];
        m_heldAmount = master->m_attributeAmountHeld[0];
    }
    if (master->m_attributeFlag[1] == 0 && master->m_attributeTypeHeld[1] != -1) {
        m_heldAttribute = master->m_attributeTypeHeld[1];
        m_heldAmount = master->m_attributeAmountHeld[1];
    }
    if (master->m_attributeFlag[2] == 0 && master->m_attributeTypeHeld[2] != -1) {
        m_heldAttribute = master->m_attributeTypeHeld[2];
        m_heldAmount = master->m_attributeAmountHeld[2];
    }
}

// 0x8b56b0
// The master's attributes that go to the owner when the object is made
// (flags 1 and 2) are added to the owner's.
void RGE_Static_Object::giveHeldAttributes()
{
    for (int i = 0; i < 3; i++) {
        RGE_Master_Static_Object *master = m_master;
        if ((unsigned char)(master->m_attributeFlag[i] - 1) <= 1) {
            short attribute = master->m_attributeTypeHeld[i];
            if (attribute >= 0)
                m_owner->setAttribute(attribute, master->m_attributeAmountHeld[i], 0);
        }
    }
}

// 0x8b5710
float RGE_Static_Object::setZ(float z)
{
    switch (m_master->m_flyMode) {
    case 0:
        m_z = z;
        break;
    case 1:
        if (z > m_z)
            m_z = z;
        break;
    }
    return m_z;
}

// 0x8b5750
unsigned char RGE_Static_Object::addHitPoints(float amount)
{
    m_hitPoints += amount;
    if (amount < 0.0f && m_hitPoints < 1.0f)
        m_hitPoints = 1.0f;
    if (m_hitPoints >= (float)m_master->m_hitPoints) {
        m_hitPoints = (float)m_master->m_hitPoints;
        return 1;
    }
    return 0;
}

// 0x8b57b0
bool RGE_Static_Object::isUnderPoint(short screenX, short screenY, short x, short y, short margin)
{
    if (m_sprite == NULL)
        return false;
    short frame = m_spriteList != NULL ? m_spriteList->getFrame(m_sprite) : 0;
    short dx = x - m_drawX - screenX;
    short dy = y - m_drawY - screenY;
    if (m_sprite->isPixelAt(dx, dy, m_frame, frame))
        return true;
    if (margin != 0) {
        for (short i = -margin; i < margin; i++) {
            for (short j = -margin; j < margin; j++) {
                if (m_sprite->isPixelAt(dx + i, dy + j, m_frame, frame))
                    return true;
            }
        }
    }
    return false;
}

// 0x8b5890
int RGE_Static_Object::isInFormation()
{
    int inFormation = 0;
    if (m_unitGroupId != -1) {
        BUnitGroup *group = m_owner->m_world->getUnitGroup(m_unitGroupId);
        if (group != NULL && group->m_isInFormation != 0)
            inFormation = 1;
    }
    return inFormation;
}

// 0x8b58c0
bool RGE_Static_Object::withinRangeOf(RGE_Static_Object *other, float range)
{
    float dx = other->m_x - m_x;
    float dy = other->m_y - m_y;
    if (dx < 0.0f)
        dx = -dx;
    if (dy < 0.0f)
        dy = -dy;
    float gapX = dx - m_master->m_radiusX - other->m_master->m_radiusX;
    float gapY = dy - m_master->m_radiusY - other->m_master->m_radiusY;
    gapX = 0.0f > gapX ? 0.0f : gapX;
    gapY = 0.0f > gapY ? 0.0f : gapY;
    return gapY * gapY + gapX * gapX < range * range;
}

// 0x8b5940
int RGE_Static_Object::passesMoveCheck(int check)
{
    if (check == 2) {
        if (getSpeed() == 0)
            return 1;
    } else if (check == 1) {
        if (m_master->m_radiusZ <= 0 || m_master->m_radiusX <= 0 || m_master->m_radiusY <= 0)
            return 0;
        return 1;
    } else if (check == 3 || check == 4) {
        return 1;
    }
    return 0;
}

// 0x8b59b0
char RGE_Static_Object::isDead()
{
    if (m_state >= 3 && m_state != 6)
        return 1;
    return 0;
}

// fopen, kept in a function of main.cpp (0x7d4160).
FILE *openLogFile(const char *path, const char *mode);

// The units' log file (0xde21c8), opened ("w") at the first line.
static FILE *s_unitLog;

// 0x8b59d0

void RGE_Static_Object::logDebug(const char *format, ...)
{
    if (DAT_00aeefd0 != 0 && (DAT_00aad42c == -1 || DAT_00aad42c == m_id)) {
        if (s_unitLog == NULL) {
            s_unitLog = openLogFile("logs\\aoeunit.txt", "w");
            if (s_unitLog == NULL)
                return;
            fprintf(s_unitLog, "WORLD TIME: %ld\n", m_owner->m_world->m_worldTime);
        }
        char text[1024];
        va_list arguments;
        va_start(arguments, format);
        vsprintf(text, format, arguments);
        if (strlen(text) != 0 && m_owner != NULL && m_owner->m_world != NULL) {
            fprintf(s_unitLog, "UNIT #%5d (U=%ld): %s\n", m_id, m_owner->m_world->m_worldTime, text);
            return;
        }
        fprintf(s_unitLog, "UNIT #%5d\n", m_id);
    }
}

// 0x8b5af0
short RGE_Static_Object::getZone(int x, int y)
{
    if (x >= 0 && y >= 0) {
        RGE_Zone_Map *zoneMap;
        if (m_zoneMapIndex == -1)
            zoneMap = m_owner->m_world->m_map->m_mapZones->getZoneMap(
                m_owner->m_world->m_terrainRestrictions[m_master->m_terrainRestriction], false,
                (unsigned int *)&m_zoneMapIndex);
        else
            zoneMap = m_owner->m_world->m_map->m_mapZones->m_zoneMaps[m_zoneMapIndex].get();
        if (zoneMap != NULL)
            return zoneMap->getZone(x, y);
    }
    return 0;
}

// 0x8b5b70
// 0.988: the executable returns the zone map's short as it comes, where
// this widens it (cwde) after the call (the call, the tests and the loads
// are the executable's).
int RGE_Static_Object::getZoneCopy(int x, int y)
{
    if (x >= 0 && y >= 0) {
        RGE_Zone_Map *zoneMap;
        if (m_zoneMapIndex == -1)
            zoneMap = m_owner->m_world->m_map->m_mapZones->getZoneMap(
                m_owner->m_world->m_terrainRestrictions[m_master->m_terrainRestriction], false,
                (unsigned int *)&m_zoneMapIndex);
        else
            zoneMap = m_owner->m_world->m_map->m_mapZones->m_zoneMaps[m_zoneMapIndex].get();
        if (zoneMap != NULL)
            return zoneMap->getZone(x, y);
    }
    return 0;
}

// 0x8b5bf0
// Attribute 0, the hit points: kept in the same share of the master's (the
// amount over the master's), as a whole number. Attribute 1, the line of
// sight: what the players see of it told again (slot 62, then slot 61 with
// the new range) while it is on the map. Attribute 21, what it holds: for
// a master whose first attribute goes to the owner while the object is
// there (flag 2), the owner's amount of it moved from the master's to the
// new one.
void RGE_Static_Object::modifyAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 0:
        m_hitPoints = (float)(short)(m_hitPoints * amount / (float)m_master->m_hitPoints);
        break;
    case 1:
        if (m_tile != NULL && m_state == 2) {
            unexploreTerrain(m_owner, 0, -1, 0);
            exploreTerrain(m_owner, 0, (int)amount, 0);
        }
        break;
    case 21: {
        RGE_Master_Static_Object *master = m_master;
        if (master->m_attributeFlag[0] == 2) {
            if (master->m_attributeTypeHeld[0] >= 0) {
                m_owner->setAttribute(master->m_attributeTypeHeld[0], -master->m_attributeAmountHeld[0], 0);
                master = m_master;
            }
            m_owner->setAttribute(master->m_attributeTypeHeld[0], amount, 0);
        }
        break;
    }
    }
}

// 0x8b5cd0
// Raised by amount: the hit points kept in the same share of the master's
// raised ones, the line of sight told again with the master's raised.
void RGE_Static_Object::modifyAttributeDelta(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 0:
        m_hitPoints = (float)(short)(m_hitPoints * ((float)m_master->m_hitPoints + amount) / (float)m_master->m_hitPoints);
        break;
    case 1:
        if (m_tile != NULL && m_state == 2) {
            unexploreTerrain(m_owner, 0, -1, 0);
            exploreTerrain(m_owner, 0, (int)(m_master->m_lineOfSight + amount), 0);
        }
        break;
    }
}

// 0x8b5d70
// Multiplied by amount: the hit points rounded, the line of sight told
// again with the master's multiplied.
void RGE_Static_Object::modifyAttributePercent(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 0:
        m_hitPoints = (float)(short)(m_hitPoints * amount + 0.5f);
        break;
    case 1:
        if (m_tile != NULL && m_state == 2) {
            unexploreTerrain(m_owner, 0, -1, 0);
            exploreTerrain(m_owner, 0, (int)(m_master->m_lineOfSight * amount), 0);
        }
        break;
    }
}

// 0x8b5df0
// Slot 56: room for the object (its load and itself; one without an
// object) beside what it carries, within its master's +0x30.
bool RGE_Static_Object::hasRoomFor(RGE_Static_Object *object)
{
    int load = 1;
    if (object != NULL)
        load = object->getCarriedCount() + 1;
    int carried;
    if (m_carried == NULL)
        carried = 0;
    else
        carried = m_carried->m_count;
    return carried + load <= m_master->m_garrisonCapacity;
}

// 0x8b5e40
// The master's standing sprite for none. With a list of sprites the list
// changes; without, a sprite that draws low has the map's view told of the
// tiles under it, before and after.
void RGE_Static_Object::new_sprite(RGE_Sprite *sprite)
{
    if (sprite == NULL)
        sprite = m_master->m_standingSprite;
    if (m_sprite == sprite)
        return;
    m_previousSprite = m_sprite;
    if (m_spriteList != NULL)
        m_spriteList->removeSprite(m_sprite);
    else if (m_sprite != NULL && m_sprite->drawsLow())
        redrawTiles();
    m_sprite = sprite;
    if (m_spriteList != NULL) {
        m_spriteList->addSprite(sprite, 0x3c, 0, 0, m_frame);
    } else if (sprite != NULL && sprite->drawsLow()) {
        redrawTiles();
    }
    m_frame = 0;
}

// 0x8b5ed0
void RGE_Static_Object::normal_draw(TDrawArea *area, short x, short y)
{
    if (m_tile == NULL || m_state >= 7)
        return;
    bool framed;
    if (m_selectionFlags == 0 && g_game->frame_draw_mode != 3)
        framed = false;
    else {
        framed = true;
        draw_back_frame(area, x, y);
    }
    if (m_spriteList != NULL)
        m_spriteList->normal_draw(m_frame, m_drawX + x, m_drawY + y, m_owner->m_displayColor, area);
    else if (m_sprite != NULL)
        m_sprite->normal_draw(m_frame, 0, m_drawX + x, m_drawY + y, m_owner->m_displayColor, area, -1);
    if (framed)
        draw_front_frame(area, x, y);
}

// 0x8b5fa0 (folded with slot 147)
Vector3 RGE_Static_Object::getPositionVector()
{
    return Vector3(m_x, m_z, m_y);
}

// The linker's one body with getPositionVector (0x8b5fa0).
Vector3 RGE_Static_Object::vfunc_147()
{
    return Vector3(m_x, m_z, m_y);
}

// 0x8b5fd0
void RGE_Static_Object::recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    m_owner = owner;
    m_master = master;
    m_previousSprite = NULL;
    m_unitAI = NULL;
    m_underAttackValue = 0;
    m_sprite = NULL;
    m_tile = NULL;
    m_carrier = NULL;
    m_hitPoints = (float)master->m_hitPoints;
    m_alive = m_hitPoints > 0.0f;
    m_frame = 0;
    m_selectionFlags = 0;
    m_x = -999.0f;
    m_doppleganger = master->m_masterType == 25;
    m_y = -999.0f;
    m_z = 0.0f;
    m_drawX = 0;
    m_drawY = 0;
    m_drawX2 = 0;
    m_drawY2 = 0;
    m_isDrawnMoving = 0;
    m_moveStartTime = 0.0;
    m_moveDuration = 0.0f;
    m_drawFrom[0] = 0.0f;
    m_drawFrom[1] = 0.0f;
    m_drawFrom[2] = 0.0f;
    m_drawMove[0] = 0.0f;
    m_drawMove[1] = 0.0f;
    m_drawMove[2] = 0.0f;
    m_drawTo[0] = 0.0f;
    m_drawTo[1] = 0.0f;
    m_drawTo[2] = 0.0f;
    m_workerCount = 0;
    m_state = 2;
    m_damagePercent = 0;
    m_gotoSleepFlag = 0;
    m_listEntry = NULL;
    m_obstruction = NULL;
    m_obstructionList = NULL;
    m_unitGroupId = -1;
    m_isObstructionRemoved = 0;
    setHeldAttribute();
    giveHeldAttributes();
    m_x = x;
    m_y = y;
    m_z = z;
    new_sprite(m_master->m_standingSprite);
    RGE_Sprite *sprite = m_sprite;
    m_previousSprite = NULL;
    if (sprite != NULL && (sprite->m_sequenceType & 4) && sprite->m_angleCount > 0) {
        m_frame = (unsigned char)(debug_rand(__FILE__, __LINE__) * sprite->m_angleCount / 0x7fff); // :470
        if ((short)m_frame >= sprite->m_angleCount)
            m_frame = (unsigned char)(sprite->m_angleCount - 1);
    }
    new_location(x, y, z);
    m_listEntry = m_owner->addObject(this, m_alive, m_doppleganger);
    clearNumbers();
    if (!g_isGeneratingMap && m_master->m_trainSound != NULL && m_owner->isViewedPlayer())
        m_master->m_trainSound->play(1, 0, 0, -1, -1);
}

// 0x8b61f0
// An object its owner's list lets go (update said so): one of a master that
// can be recycled and that the world keeps is taken out of everything as the
// destructor does and kept, without its master; any other is deleted (a
// master 0x26d object's going in game mode 11 makes the master available to
// its owner again while the player cannot be eliminated by sudden death).
void RGE_Static_Object::destroy()
{
    RGE_Map *map = g_game->world->m_map;
    if (m_master->m_recyclable && m_owner->m_world->keepForRecycling(m_master->m_masterType, this)) {
        if (m_state < 3)
            takeBackHeldAttributes();
        if (m_state < 7)
            m_owner->m_victoryConditions->removeObject(this);
        if (m_spriteList != NULL)
            m_spriteList->clearSprites();
        if (m_owner != NULL) {
            if (m_selectionFlags & 1)
                m_owner->removeFromSelection(this);
            m_owner->removeObject(this, m_alive, m_doppleganger, m_listEntry);
            m_owner = NULL;
        }
        if (m_tile != NULL && !m_tile->m_isDeletingObjects) {
            map->removeTileObject(m_tile, this);
            m_tile = NULL;
        }
        if (m_carrier != NULL) {
            m_carrier->m_carried->remove(this);
            m_carrier = NULL;
        }
        if (m_carried != NULL) {
            for (int i = m_carried->m_count - 1; i >= 0; i--)
                m_carried->m_objects[i]->leaveCarrier();
            delete m_carried;
            m_carried = NULL;
        }
        if (m_unitAI != NULL) {
            delete m_unitAI;
            m_unitAI = NULL;
        }
        clearNumbers();
        if (m_master != NULL && m_master->m_radiusZ > 0.0f)
            g_obstructionManager->removeObject(this);
        if (m_obstructionList != NULL)
            g_obstructionManager->releaseObjectList(this);
        m_master = NULL;
        return;
    }
    if (m_master->m_id == 0x26d) {
        WorldPlayer *owner = static_cast<WorldPlayer *>(m_owner);
        bool available = g_game->getGameOptions().pointer->mGameMode == 11 && !owner->m_suddenDeathCanBeEliminated;
        if (available)
            owner->m_masterObjects[0x26d]->m_disabled = 0;
    }
    delete this;
}

// 0x8b6440
void RGE_Static_Object::addHeldAttributes()
{
    for (int i = 0; i < 3; i++) {
        RGE_Master_Static_Object *master = m_master;
        if (master->m_attributeFlag[i] == 2) {
            short attribute = master->m_attributeTypeHeld[i];
            if (attribute >= 0)
                m_owner->setAttribute(attribute, master->m_attributeAmountHeld[i], 0);
        }
    }
}

// 0x8b64b0
Result RGE_Static_Object::rehook()
{
    new_location(m_x, m_y, m_z);
    if (m_carrier != NULL) {
        // The load keeps the carrier's number plus 1 in the pointer.
        int carrierId = (int)m_carrier;
        m_carrier = NULL;
        RGE_Static_Object *carrier = getObject(carrierId - 1);
        if (carrier != NULL)
            enterCarrier(carrier, 1);
    }
    return Result();
}

// 0x8b6590
// Slot 53: an action lets it go as its target: its count of holders
// (+0x54) down by one; at none, one alive with hit points (not below 0) or
// in state 6 is counted as with them again (setAlive 1).
// A NaN of hit points is not counted. Exact with the tests
// as one condition.
void RGE_Static_Object::removeTargetingObject(RGE_Static_Object *object)
{
    int holders = m_workerCount;
    if (holders > 0)
        m_workerCount = --holders;
    if (holders == 0 && ((m_state == 2 && m_hitPoints >= 0.0f) || m_state == 6))
        setAlive(1);
}

// 0x8b65d0
void RGE_Static_Object::clearNumbers()
{
    m_pathingGroupSize = 0;
}

// 0x8b65e0
void RGE_Static_Object::removeCarriedObject(RGE_Static_Object *object)
{
    m_carried->remove(object);
    object->m_carrier = NULL;
}

// 0x8b6600
void RGE_Static_Object::removeOverlaySprite(RGE_Sprite *sprite)
{
    if (m_spriteList != NULL)
        m_spriteList->removeSprite(sprite);
}

// 0x8b6620
// The map's view is told to redraw the tiles under the object: its
// rectangle, a tile wider on the left and the top, and its height higher.
// The executable keeps `this` on the stack across the arguments' sums
// (one register fewer). Same 1.000 with `this` read
// through a volatile local for the call (lever cd; behaviour unchanged).
void RGE_Static_Object::redrawTiles()
{
    RGE_Master_Static_Object *master = m_master;
    int height = (int)master->m_radiusZ;
    int left = (int)(m_x - master->m_radiusX);
    int right = (int)(master->m_radiusX + m_x);
    int top = (int)(m_y - master->m_radiusY);
    int bottom = (int)(master->m_radiusY + m_y);
    RGE_Static_Object *volatile self = this;
    self->m_owner->m_world->m_map->requestRedraw(left - 1, top - height - 1, right, bottom, 0);
}

// 0x8b66a0
// Only while a game is on (the world's state 0 or 3). The tile's word
// (g_unifiedVisMapRows) holds the players that see it in its low half and those
// that have explored it in its high half; master 243 is a player's
// doppleganger master. Gaia (0) never keeps one.
void RGE_Static_Object::removeFromPlayersSight()
{
    if (m_id >= 0 && m_owner != NULL && m_master != NULL
        && (m_owner->m_world->m_gameState == 0 || m_owner->m_world->m_gameState == 3)
        && (m_master->m_createDopplegangerOnDeath != 0 || m_master->m_trackAsResource != 0)) {
        int player = 0;
        unsigned int bits = g_unifiedVisMapRows[(int)m_y][(int)m_x] & 0x1ff01ff;
        unsigned int seen = (unsigned short)bits;
        for (unsigned int explored = bits >> 16; explored != 0; explored >>= 1) {
            if (explored & 1) {
                if (m_master->m_trackAsResource)
                    m_owner->m_world->m_players[player]->m_visibleResources->removeObject(m_id, m_master->m_resourceGroup);
                if (m_master->m_createDopplegangerOnDeath == 1 && (seen & 1) == 0 && player > 0) {
                    WorldPlayer *viewer = m_owner->m_world->m_players[player].get();
                    ((RGE_Master_Doppleganger_Object *)viewer->m_masterObjects[243])
                        ->make_new_doppleganger(viewer, m_x, m_y, m_z, this);
                }
            }
            seen >>= 1;
            player++;
        }
        if (m_master->m_createDopplegangerOnDeath == 2)
            m_owner->m_buildingTiles->removeBuilding(this);
    }
}

// 0x8b67f0
void RGE_Static_Object::turnByFacets(int steps)
{
    int count = m_sprite->m_angleCount;
    int facet = m_frame + steps;
    while (facet < 0)
        facet += count;
    while (facet >= count)
        facet -= count;
    setFrame((unsigned char)facet);
}

// 0x8b6820
// In the order the load (slot 143) reads them: its type, its owner's index
// (a byte), its master's number, its sprite's (-1 for none), its carrier's
// number (-1), its hit points, its state and flags, its number, its frame,
// its place, where it is drawn, what it holds, its numbers' array, its
// unit group and +0x83, then whether it has a list of sprites and the list.
Result RGE_Static_Object::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_type, 1));
    {
        char ownerId = (char)m_owner->m_index;
        RESULT_CHECK(SWrite("", 0, "owner->getId()", stream, &ownerId));
    }
    RESULT_CHECK(stream->Write(&m_master->m_id, 2));
    int spriteId;
    if (m_sprite == NULL)
        spriteId = -1;
    else
        spriteId = (unsigned short)m_sprite->m_id;
    RESULT_CHECK(stream->Write(&spriteId, 2));
    int carrierId;
    if (m_carrier == NULL)
        carrierId = -1;
    else
        carrierId = m_carrier->m_id;
    RESULT_CHECK(stream->Write(&carrierId, 4));
    RESULT_CHECK(stream->Write(&m_hitPoints, 4));
    RESULT_CHECK(stream->Write(&m_state, 1));
    RESULT_CHECK(stream->Write(&m_alive, 1));
    RESULT_CHECK(stream->Write(&m_doppleganger, 1));
    RESULT_CHECK(stream->Write(&m_gotoSleepFlag, 1));
    RESULT_CHECK(stream->Write(&m_id, 4));
    RESULT_CHECK(stream->Write(&m_frame, 1));
    RESULT_CHECK(stream->Write(&m_x, 4));
    RESULT_CHECK(stream->Write(&m_y, 4));
    RESULT_CHECK(stream->Write(&m_z, 4));
    RESULT_CHECK(stream->Write(&m_drawX, 2));
    RESULT_CHECK(stream->Write(&m_drawY, 2));
    RESULT_CHECK(stream->Write(&m_drawX2, 2));
    RESULT_CHECK(stream->Write(&m_drawY2, 2));
    RESULT_CHECK(stream->Write(&m_heldAttribute, 2));
    RESULT_CHECK(stream->Write(&m_heldAmount, 4));
    RESULT_CHECK(stream->Write(&m_workerCount, 4));
    RESULT_CHECK(stream->Write(&m_damagePercent, 1));
    RESULT_CHECK(stream->Write(&m_damagedLatelyTimer, 1));
    RESULT_CHECK(stream->Write(&m_lastAttackOrDamageTime, 4));
    RESULT_CHECK(stream->Write(&m_underAttackValue, 1));
    RESULT_CHECK(stream->Write(&m_pathingGroupSize, 4));
    for (int i = 0; i < m_pathingGroupSize; i++) {
        int number = m_pathingGroup[i];
        RESULT_CHECK(stream->Write(&number, 4));
    }
    RESULT_CHECK(stream->Write(&m_unitGroupId, 4));
    RESULT_CHECK(stream->Write(&m_isObstructionRemoved, 1));
    bool hasSpriteList = m_spriteList != NULL;
    RESULT_CHECK(stream->Write(&hasSpriteList, 1));
    if (m_spriteList != NULL)
        RESULT_CHECK(m_spriteList->save(stream));
    return Result("", 0);
}

// 0x8b7200
float RGE_Static_Object::getSearchRadius()
{
    return m_master->m_lineOfSight;
}

// 0x8b7210
// The frame for the way's angle on the ground from (1, 0, 1), in the
// sprite's angles (at least 8, rounded to the nearest), counted the other
// way for a way on the other side.
// 0.922: the arithmetic, the calls and the frame chosen are the
// executable's; it picks the side and the rounding with cmov where this
// build branches (layout only). 0.939 with the rounding's test in
// the executable's sense (a NaN keeps the lower frame).
// 0.942 with the side's choice written `!sameSide ? ... : ...`.
// 0.976 with the other side a flag set to 1 under `cross.y < 0`
// (the executable's cmova; a NaN keeps the same side).
void RGE_Static_Object::faceAlong(Vector3 *forward, Vector3 *up)
{
    Vector3 direction = *forward;
    direction.y = 0.0f;
    float length = direction.length();
    direction.x /= length;
    direction.y /= length;
    direction.z /= length;
    Vector3 reference(1.0f, 0.0f, 1.0f);
    length = reference.length();
    reference.x /= length;
    reference.y /= length;
    reference.z /= length;
    float dot = reference.x * direction.x + reference.y * direction.y + reference.z * direction.z;
    float angle;
    if (dot == 1.0f)
        angle = 0.0f;
    else if (dot == -1.0f)
        angle = 3.1415927f;
    else
        angle = (float)acos(dot);
    Vector3 cross = direction.cross(reference);
    int otherSide = 0;
    if (cross.y < 0.0f)
        otherSide = 1;
    int angles;
    short count;
    if (m_sprite == NULL || (count = m_sprite->m_angleCount, angles = count, count <= 8))
        angles = 8;
    float facet = angle / (2.0f * 3.1415927f / (float)angles);
    int index = (int)(float)floor(facet);
    int frame = facet >= (float)index + 0.5f ? index + 1 : index;
    setFrame(otherSide != 0 ? (unsigned char)(angles - frame) : (unsigned char)frame);
}

// 0x8b7440
void RGE_Static_Object::setUnderAttack(unsigned char value)
{
    m_underAttackValue = value;
}

// 0x8b7450
// The frame its sprite shows set (its sprite list's slot 7), when it has a
// sprite and a list (a doppleganger takes its original's).
void RGE_Static_Object::setSpriteFrame(int value)
{
    if (m_sprite != NULL && m_spriteList != NULL)
        m_spriteList->setSpriteFrame(m_sprite, value);
}

// 0x8b7470
void RGE_Static_Object::setHeldAttributeAndAmount(short attribute, float amount)
{
    m_heldAttribute = attribute;
    m_heldAmount = amount;
}

// 0x8b7490
void RGE_Static_Object::setHeldAmount(float amount, char add, char clamp)
{
    m_heldAmount = add ? m_heldAmount + amount : amount;
    if (clamp && m_heldAmount > (float)m_master->m_attributeMaxAmount)
        m_heldAmount = (float)m_master->m_attributeMaxAmount;
}

// 0x8b74e0
// Slot 52: one more object taking it (counted up to 550), and it is no
// longer alive.
void RGE_Static_Object::addTargetingObject(RGE_Static_Object *object, unsigned short actionType, int unk)
{
    if (m_workerCount < 0x226)
        m_workerCount++;
    setAlive(0);
}

// 0x8b7500
// The frame its sprite starts on; its list of sprites is told of a change.
void RGE_Static_Object::setFrame(unsigned char frame)
{
    if (m_frame == frame)
        return;
    m_frame = frame;
    if (m_spriteList != NULL)
        m_spriteList->onObjectFrameChanged(frame, (int)m_x, (int)m_y);
}

// 0x8b7540
void RGE_Static_Object::setLocation(float x, float y, float z)
{
    m_x = x;
    m_y = y;
    m_z = z;
}

// 0x8b7570
// Exact with the state tests as `state >= 3` (lever am).
void RGE_Static_Object::set_object_state(int newState)
{
    unsigned char state = (unsigned char)newState;
    if (m_state == state || (state < m_state && state != 0))
        return;
    if (state >= 3 && m_state < 3) {
        takeBackHeldAttributes();
        if (m_master->m_createDopplegangerOnDeath == 2)
            leaveBuildingDopplegangers();
    }
    if (m_state <= 3 && state >= 7)
        removeFromPlayersSight();
    if ((state >= 3 || state == 0) && m_state == 2 && m_tile != NULL) {
        unexploreTerrain(m_owner, 0, -1, 0);
        if (m_master->m_lineOfSight > 0.0f)
            exploreTerrain(m_owner, 1, -1, 0);
    }
    if (m_state < 7 && state == 7 && m_tile != NULL && m_master->m_lineOfSight > 0.0f)
        unexploreTerrain(m_owner, 1, -1, 0);
    m_state = state;
    if (m_alive && state != 2 && state != 6)
        setAlive(0);
}

// 0x8b7670
void RGE_Static_Object::setAlive(char alive)
{
    char was = m_alive;
    if (was == alive)
        return;
    if (!alive) {
        if (m_gotoSleepFlag != alive) {
            m_alive = alive;
            m_gotoSleepFlag = alive;
            return;
        }
        m_owner->removeObject(this, (unsigned char)was, m_doppleganger, m_listEntry);
        m_alive = false;
        m_listEntry = m_owner->addObject(this, false, m_doppleganger);
        return;
    }
    m_gotoSleepFlag = 1;
    m_alive = alive;
}

// 0x8b76e0
// Reads what save (slot 12) writes, in its order (the type byte is read by
// the caller, which picks the class by it); a saved game of this build's
// version reads exactly the fields save writes. The older versions' fields
// are kept: before 7.09 no doppleganger flag, before 11.58 a byte after
// the drawn place, before 9.85 no +0x74, before 12.42 no +0x58, before
// 10.85 two numbers and a list of numbers (6.991 six numbers more), all
// dropped; 9.11 to 9.62 a number after the numbers' list; +0x84 from 9.66,
// +0x83 from 11.33; before 11.11 a list of sprites always, after it a flag
// first. The carrier is kept as its number plus 1 until slot 11.
Result RGE_Static_Object::load(Stream *stream, BaseWorld *world)
{
    m_type = 10;
    unsigned char ownerId;
    RESULT_CHECK(stream->Read(&ownerId, 1));
    m_owner = world->m_players[ownerId].get();
    short id;
    RESULT_CHECK(stream->Read(&id, 2));
    m_master = m_owner->m_masterObjects[id];
    RESULT_CHECK(stream->Read(&id, 2));
    if (id < 0)
        m_sprite = NULL;
    else
        m_sprite = world->m_sprites[id].pointer;
    m_previousSprite = NULL;
    int carrierId;
    RESULT_CHECK(stream->Read(&carrierId, 4));
    if (carrierId == -1)
        m_carrier = NULL;
    else
        m_carrier = (RGE_Static_Object *)(carrierId + 1);
    RESULT_CHECK(stream->Read(&m_hitPoints, 4));
    RESULT_CHECK(stream->Read(&m_state, 1));
    bool *alive = &m_alive;
    RESULT_CHECK(stream->Read(alive, 1));
    if (g_readVersion >= 7.09f)
        RESULT_CHECK(stream->Read(&m_doppleganger, 1));
    char *unk4f = &m_gotoSleepFlag;
    RESULT_CHECK(stream->Read(unk4f, 1));
    if (*unk4f)
        *alive = false;
    RESULT_CHECK(stream->Read(&m_id, 4));
    RESULT_CHECK(stream->Read(&m_frame, 1));
    RESULT_CHECK(stream->Read(&m_x, 4));
    RESULT_CHECK(stream->Read(&m_y, 4));
    RESULT_CHECK(stream->Read(&m_z, 4));
    RESULT_CHECK(stream->Read(&m_drawX, 2));
    RESULT_CHECK(stream->Read(&m_drawY, 2));
    RESULT_CHECK(stream->Read(&m_drawX2, 2));
    RESULT_CHECK(stream->Read(&m_drawY2, 2));
    char flag;
    if (g_readVersion < 11.58f)
        RESULT_CHECK(stream->Read(&flag, 1));
    RESULT_CHECK(stream->Read(&m_heldAttribute, 2));
    RESULT_CHECK(stream->Read(&m_heldAmount, 4));
    RESULT_CHECK(stream->Read(&m_workerCount, 4));
    RESULT_CHECK(stream->Read(&m_damagePercent, 1));
    if (g_readVersion >= 9.85f) {
        RESULT_CHECK(stream->Read(&m_damagedLatelyTimer, 1));
    } else {
        m_damagedLatelyTimer = 0;
    }
    if (g_readVersion >= 12.42f) {
        RESULT_CHECK(stream->Read(&m_lastAttackOrDamageTime, 4));
    } else {
        m_lastAttackOrDamageTime = 0;
    }
    RESULT_CHECK(stream->Read(&m_underAttackValue, 1));
    m_tile = NULL;
    int number;
    if (g_readVersion < 10.85f) {
        RESULT_CHECK(stream->Read(&number, 4));
        RESULT_CHECK(stream->Read(&number, 4));
    }
    if (g_readVersion == 6.991f) {
        int unused;
        int other;
        RESULT_CHECK(stream->Read(&unused, 4));
        RESULT_CHECK(stream->Read(&unused, 4));
        RESULT_CHECK(stream->Read(&unused, 4));
        RESULT_CHECK(stream->Read(&other, 4));
        RESULT_CHECK(stream->Read(&number, 4));
        RESULT_CHECK(stream->Read(&number, 4));
    }
    int count;
    int value;
    if (g_readVersion < 10.85f) {
        RESULT_CHECK(stream->Read(&count, 4));
        for (int i = 0; i < count; i++)
            RESULT_CHECK(stream->Read(&value, 4));
    }
    RESULT_CHECK(stream->Read(&count, 4));
    for (int i = 0; i < count; i++) {
        RESULT_CHECK(stream->Read(&number, 4));
        addToPathingGroup(number);
    }
    if (g_readVersion >= 9.11f && g_readVersion <= 9.62f) {
        int unused;
        RESULT_CHECK(stream->Read(&unused, 4));
    }
    if (g_readVersion >= 9.66f)
        RESULT_CHECK(stream->Read(&m_unitGroupId, 4));
    if (g_readVersion >= 11.33f) {
        RESULT_CHECK(stream->Read(&m_isObstructionRemoved, 1));
    } else {
        m_isObstructionRemoved = 0;
    }
    if (g_readVersion >= 11.11f) {
        RESULT_CHECK(stream->Read(&flag, 1));
        if (flag) {
            m_spriteList = makeSpriteList();
            RESULT_CHECK(m_spriteList->load(stream, &world->m_sprites));
        } else {
            m_spriteList = NULL;
        }
    } else {
        m_spriteList = makeSpriteList();
        RESULT_CHECK(m_spriteList->load(stream, &world->m_sprites));
    }
    // TODO(decomp): Gaia's objects go through addObject (slot 67), which
    // counts them again on top of the counts the player's load read, so
    // Gaia's object and class counts double at each load (a save and load
    // round trip: every recording's Gaia saves them twice as high); the
    // executable's load calls the same slot for player 0, kept.
    if (m_owner->m_index == 0)
        m_owner->addObject(this, m_alive, m_doppleganger);
    else {
        // TODO(decomp): the place in the list is not kept (+0x64), as the
        // executable drops the add's result.
        (m_alive ? m_owner->m_sleepingObjects : m_doppleganger ? m_owner->m_dopplegangerObjects : m_owner->m_objects)->add(this);
        m_owner->m_world->addObject(this);
    }
    m_carried = NULL;
    m_selectionFlags = 0;
    world->recordInvalidUnit(m_master->m_id);
    return Result("", 0);
}

// 0x8b8580
int RGE_Static_Object::init(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    m_owner = owner;
    m_type = 10;
    m_master = master;
    m_tile = NULL;
    m_carrier = NULL;
    m_carried = NULL;
    m_hitPoints = (float)master->m_hitPoints;
    m_alive = m_hitPoints > 0.0f;
    m_frame = 0;
    m_selectionFlags = 0;
    m_x = -999.0f;
    m_doppleganger = master->m_masterType == 25;
    m_y = -999.0f;
    m_z = 0.0f;
    m_drawX = 0;
    m_drawY = 0;
    m_drawX2 = 0;
    m_drawY2 = 0;
    m_workerCount = 0;
    m_state = 2;
    m_damagePercent = 0;
    m_gotoSleepFlag = 0;
    m_damagedLatelyTimer = 0;
    m_lastAttackOrDamageTime = 0;
    setHeldAttribute();
    giveHeldAttributes();
    int id;
    if (m_master->m_recyclable)
        id = m_owner->m_world->getNextNegativeObjectId();
    else
        id = m_owner->m_world->getNextObjectId();
    m_x = x;
    m_id = id;
    m_y = y;
    m_spriteList = NULL;
    m_z = z;
    new_sprite(m_master->m_standingSprite);
    RGE_Sprite *sprite = m_sprite;
    m_previousSprite = NULL;
    if (sprite != NULL && (sprite->m_sequenceType & 4) && sprite->m_angleCount > 0) {
        m_frame = (unsigned char)(debug_rand(__FILE__, __LINE__) * sprite->m_angleCount / 0x7fff); // :654
        if ((short)m_frame >= sprite->m_angleCount)
            m_frame = (unsigned char)(sprite->m_angleCount - 1);
    }
    new_location(x, y, z);
    m_listEntry = m_owner->addObject(this, m_alive, m_doppleganger);
    if (!g_isGeneratingMap && m_master->m_trainSound != NULL && m_owner->isViewedPlayer())
        m_master->m_trainSound->play(1, 0, 0, -1, -1);
    clearNumbers();
    owner->m_world->recordInvalidUnit(master->m_id);
    String name;
    if (g_game->prog_mode.pointer->m_mode == 4)
        name.Format("Scenario Player %d", m_owner->m_index);
    else
        name = static_cast<const String &>(m_owner->getName(0));
    if (g_syncLogger->FUN_0076bc60(3))
        g_syncLogger->FUN_008b0f60(__FILE__, __LINE__, 3, // :702
                                   "Object setup: %s (id=%d, dbId=%d, pos=%.1f,%.1f,%.1f, owner=%s)",
                                   m_master->m_name, m_id, m_master->m_id, m_x, m_y, m_z,
                                   m_owner->getName(0));
    return 1;
}

// 0x8b88c0
void RGE_Static_Object::shadow_draw(TDrawArea *area, short x, short y, unsigned char skipLayer)
{
    if (m_tile == NULL || m_state >= 7)
        return;
    if (m_spriteList != NULL) {
        m_spriteList->shadow_draw(m_frame, m_drawX2 + x, m_drawY2 + y, m_owner->m_displayColor, area, skipLayer);
        return;
    }
    if (m_sprite != NULL)
        m_sprite->shadow_draw(m_frame, 0, m_drawX2 + x, m_drawY2 + y, m_owner->m_displayColor, area, skipLayer, -1);
}

// 0x8b8960
RGE_Static_Object *RGE_Static_Object::makeDeadObject()
{
    short dead = m_master->m_deadId;
    if (dead >= 0) {
        RGE_Master_Static_Object *master = m_owner->m_masterObjects[dead];
        if (master != NULL)
            return master->make_new_obj(m_owner, m_x, m_y, m_z);
    }
    return NULL;
}

// 0x8b89b0
void RGE_Static_Object::takeBackHeldAttributes()
{
    for (int i = 0; i < 3; i++) {
        RGE_Master_Static_Object *master = m_master;
        if (master->m_attributeFlag[i] == 2) {
            short attribute = master->m_attributeTypeHeld[i];
            if (attribute >= 0)
                m_owner->setAttribute(attribute, -master->m_attributeAmountHeld[i], 0);
        }
    }
}

// 0x8b8a30
// It goes to a place (kept within the map), and onto the place's tile when it
// is another: the old tile's list left, the new one's joined, and what the
// players see of it told (slot 62; slot 61 too for an object being made):
// every player but Gaia for master 0x11e in game mode 10, else its owner.
// 0.930: the calls, the tests and their order follow the executable's; the
// frame's slots and the clamps' and the slopes' register forms differ. Its height follows the
// tile's slope, and so does where it is drawn: the move from where it was
// drawn is timed (+0x88 to +0xbc) when it moved from a place it had.
// Each bound computed first, then cut (`v = e; if (v < 0) v = 0;`).
// 0.934 with the slopes 1, 2 and 16 tested in the executable's
// sense (a NaN takes its second value) and case 0 storing the slope, which
// keeps the jump table from 0 as the executable's (no `dec`).
// 0.937 with slope 1's test as `!(... < 1.0f)` with the branches
// swapped (the same NaN result, the executable's block order).
// 0.940 with `raised` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
// 0.944 with the column's floor as 0 replaced by the last column
// when that is not below 0 (greedy's clamp form; integers, the same value).
// Order 0.807 with slope 1's test and the test of
// the larger fraction back with their branches the other way (ifflip: a
// negation of the whole test, so a NaN takes the same branch).
float RGE_Static_Object::new_location(float x, float y, float z)
{
    float raised = 0.0f;
    char moved = 0;
    RGE_Map *map = m_owner->m_world->m_map;
    if (m_carrier != NULL)
        return 0.0f;
    float newX = 0.0f > x ? 0.0f : x;
    if (newX >= map->m_widthF)
        newX = map->m_widthF - 0.001f;
    float newY = 0.0f > y ? 0.0f : y;
    if (newY >= map->m_heightF)
        newY = map->m_heightF - 0.001f;
    if ((m_x != newX || m_y != newY) && m_x != 0.0f && m_y != 0.0f)
        moved = 1;
    int tileX = (int)newX;
    int tileY = (int)newY;
    int lastColumn = tileX;
    if (lastColumn >= map->m_width)
        lastColumn = map->m_width - 1;
    int lastRow = tileY;
    if (lastRow >= map->m_height)
        lastRow = map->m_height - 1;
    int row = lastRow;
    if (row < 0)
        row = 0;
    float fractionX = newX - (float)tileX;
    int column = 0;
    if (lastColumn >= 0)
        column = lastColumn;
    float fractionY = newY - (float)tileY;
    RGE_Tile *tile = &map->m_tileRows[row][column];
    if (tile != m_tile) {
        if (m_tile != NULL)
            map->removeTileObject(m_tile, this);
        map->addTileObject(tile, this);
        if (m_tile != NULL) {
            int mode = g_game->getGameOptions().pointer->mGameMode;
            if (mode != 10 || m_master->m_id != 0x11e) {
                unexploreTerrain(m_owner, 0, -1, 0);
            } else {
                for (int i = 1; i < (int)g_game->world.get()->m_players.size(); i++)
                    unexploreTerrain(g_game->world.get()->m_players[i].get(), 0, -1, 0);
            }
        }
        m_x = newX;
        m_y = newY;
        m_z = z;
        m_tile = tile;
        if (m_state == 2) {
            int mode = g_game->getGameOptions().pointer->mGameMode;
            if (mode != 10 || m_master->m_id != 0x11e) {
                exploreTerrain(m_owner, 0, -1, 0);
            } else {
                for (int i = 1; i < (int)g_game->world.get()->m_players.size(); i++)
                    exploreTerrain(g_game->world.get()->m_players[i].get(), 0, -1, 0);
            }
        }
    } else {
        m_x = newX;
        m_y = newY;
        m_z = z;
    }
    if (m_master->m_radiusZ > 0.0f)
        g_obstructionManager->placeObject(this);
    float slope = 0.0f;
    switch (tile->m_type) {
    case 0:
        slope = 0.0f;
        break;
    case 1:
        if (fractionY + fractionX < 1.0f)
            slope = fractionY;
        else
            slope = 1.0f - fractionX;
        break;
    case 2:
        if (fractionY + fractionX < 1.0f)
            slope = fractionX;
        else
            slope = 1.0f - fractionY;
        raised = 1.0f;
        break;
    case 3:
        if (fractionY < fractionX)
            slope = 1.0f - fractionX;
        else
            slope = 1.0f - fractionY;
        break;
    case 4:
        slope = fractionY < fractionX ? fractionY : fractionX;
        break;
    case 5:
        slope = 1.0f - fractionX;
        break;
    case 6:
        slope = 1.0f - fractionY;
        raised = 1.0f;
        break;
    case 7:
        slope = fractionY;
        break;
    case 8:
        slope = fractionX;
        raised = 1.0f;
        break;
    case 9:
        if (fractionX - fractionY < 0.0f)
            slope = -(fractionX - fractionY);
        break;
    case 10:
        slope = fractionX - fractionY > 0.0f ? fractionX - fractionY : 0.0f;
        raised = 1.0f;
        break;
    case 11:
        if (fractionY + fractionX < 1.0f)
            slope = 1.0f - (fractionY + fractionX);
        break;
    case 12:
        if (fractionY + fractionX > 1.0f)
            slope = fractionY + fractionX - 1.0f;
        break;
    case 13:
        slope = fractionY;
        if (fractionY + fractionX < 1.0f)
            slope = 1.0f - fractionX;
        break;
    case 14:
        slope = fractionX;
        if (fractionY + fractionX < 1.0f)
            slope = 1.0f - fractionY;
        raised = 1.0f;
        break;
    case 15:
        slope = fractionX > fractionY ? fractionX : fractionY;
        raised = 1.0f;
        break;
    case 16:
        if (!(fractionX > fractionY))
            slope = 1.0f - fractionX;
        else
            slope = 1.0f - fractionY;
        raised = 1.0f;
        break;
    }
    float height = (float)m_tile->m_height + slope;
    setZ(height);
    float drawY = raised + 1.0f + fractionY - fractionX;
    if (moved) {
        m_isDrawnMoving = 1;
        if (m_moveStartTime == 0.0) {
            m_moveDuration = (float)g_fpsControl->m_ticksPerSecond;
            m_drawTo[0] = m_drawMove[0] + m_drawFrom[0];
            m_drawTo[1] = m_drawMove[1] + m_drawFrom[1];
            m_drawTo[2] = m_drawMove[2] + m_drawFrom[2];
        } else {
            CommHandler *comm = g_game->comm_handler.get();
            if (comm != NULL && comm->m_commandLog.m_replaying)
                m_moveDuration = (float)(1.0 / ((double)g_fpsControl->m_now.QuadPart *
                                                    g_fpsControl->m_secondsPerTick -
                                                m_moveStartTime));
            else
                m_moveDuration = (float)g_fpsControl->m_ticksPerSecond;
            if (m_drawFrom[0] == m_drawTo[0] && m_drawFrom[1] == m_drawTo[1]) {
                m_drawTo[0] = m_drawMove[0] + m_drawFrom[0];
                m_drawTo[1] = m_drawMove[1] + m_drawFrom[1];
                m_drawTo[2] = m_drawMove[2] + m_drawFrom[2];
            }
        }
        m_moveStartTime = (double)g_fpsControl->m_now.QuadPart * g_fpsControl->m_secondsPerTick;
    }
    m_drawFrom[0] = m_drawMove[0] + m_drawFrom[0];
    m_drawFrom[1] = m_drawFrom[1] + m_drawMove[1];
    m_drawFrom[2] = m_drawFrom[2] + m_drawMove[2];
    RGE_Tile *drawTile = m_tile;
    m_drawMove[0] = (float)map->m_tileHalfWidth * (fractionY + fractionX);
    m_drawMove[1] = (drawY - m_z) * (float)map->m_tileHalfHeight;
    m_drawX = (short)(int)m_drawMove[0];
    m_drawX2 = (short)(int)m_drawMove[0];
    m_drawY = (short)(int)m_drawMove[1];
    m_drawMove[2] = (drawY - height) * (float)map->m_tileHalfHeight;
    m_drawY2 = (short)(int)m_drawMove[2];
    m_drawMove[0] = (float)drawTile->m_screenX + m_drawMove[0];
    m_drawMove[1] = (float)(drawTile->m_height * map->m_tileHalfHeight) + (float)drawTile->m_screenY + m_drawMove[1];
    float drawZ = (float)(drawTile->m_height * map->m_tileHalfHeight) + (float)drawTile->m_screenY + m_drawMove[2];
    if (!moved) {
        m_drawTo[0] = m_drawMove[0];
        m_drawTo[1] = m_drawMove[1];
        m_drawTo[2] = m_drawFrom[2];
    }
    m_drawMove[0] = m_drawMove[0] - m_drawFrom[0];
    m_drawMove[1] = m_drawMove[1] - m_drawFrom[1];
    m_drawMove[2] = drawZ - m_drawFrom[2];
    return height;
}

// 0x8b9340
// TODO(decomp): the height it is drawn to is the height it is drawn from
// doubled (+0xa4 twice), where x and y add the move: kept as it is.
float RGE_Static_Object::placeAt(float x, float y, float z)
{
    float height = new_location(x, y, z);
    m_isDrawnMoving = 0;
    m_drawTo[0] = m_drawMove[0] + m_drawFrom[0];
    m_drawTo[1] = m_drawMove[1] + m_drawFrom[1];
    m_drawTo[2] = m_drawFrom[2] + m_drawFrom[2];
    return height;
}

// 0x8b93d0
void RGE_Static_Object::takeOffMap()
{
    if (m_tile != NULL) {
        if (m_master->m_radiusZ > 0.0f)
            g_obstructionManager->removeObject(this);
        if (m_obstructionList != NULL)
            g_obstructionManager->releaseObjectList(this);
        g_game->world->m_map->removeTileObject(m_tile, this);
        unexploreTerrain(m_owner, 0, -1, 0);
        m_tile = NULL;
        m_x = -1.0f;
        m_y = -1.0f;
        m_z = -1.0f;
        m_isDrawnMoving = 0;
        m_drawFrom[0] = 0;
        m_drawFrom[1] = 0;
        m_drawFrom[2] = 0;
        m_owner->removeFromSelection(this);
        vfunc_193(0);
    }
}

// 0x8b94a0
void RGE_Static_Object::changeMaster(RGE_Master_Static_Object *master)
{
    if (m_state <= 2) {
        takeBackHeldAttributes();
        float share = m_hitPoints / m_master->m_hitPoints;
        m_hitPoints = m_master->m_hitPoints;
        if (m_state == 2)
            updateDamageSprites();
        if (m_tile != NULL)
            unexploreTerrain(m_owner, 0, -1, 0);
        m_owner->changeObjectCount(m_master->m_id, -1);
        m_owner->changeFinishedObjectCount(m_master->m_id, -1);
        g_obstructionManager->removeObject(this);
        m_master = master;
        m_owner->changeObjectCount(master->m_id, 1);
        m_owner->changeFinishedObjectCount(m_master->m_id, 1);
        if (m_tile != NULL)
            exploreTerrain(m_owner, 0, -1, 0);
        g_obstructionManager->placeObject(this);
        new_sprite(master->m_standingSprite);
        m_hitPoints = master->m_hitPoints * share;
        if (m_state == 2)
            updateDamageSprites();
        addHeldAttributes();
    }
}

// 0x8b95c0
unsigned char RGE_Static_Object::isUnderAttack()
{
    return m_underAttackValue;
}

// 0x8b95d0
// 0.947 with the radii held in one-element arrays
// (lever ag).
// The object's sight taken away from what a player sees, as slot 61 adds
// it (vismap.cpp's 0x883540 and 0x883690). Same 0.91: the calls, tests and
// arguments match; the compiler selects `rectangle` the other way round
// (cmove for cmovne) and swaps the two argument slots it reuses for the
// map and the viewed flag (layout only, two attempts).
// 0.960 with the rectangle flag as a ternary in the
// executable's sense (`== 112 ? 0 : bySize`, its cmovne).
void RGE_Static_Object::unexploreTerrain(WorldPlayerBase *player, int bySize, int radius, int unk)
{
    if (player != NULL) {
        char rectangle = m_master->m_id == 112 ? 0 : (char)bySize;
        if (radius == -1)
            radius = (int)m_master->m_lineOfSight;
        if (radius > 0) {
            RGE_Visible_Map *seen = player->m_visibleMap;
            int viewed = player->isViewedPlayer();
            if (!rectangle) {
                seen->unexplore_terrain((int)m_x, (int)m_y, radius, unk, viewed, m_id);
                return;
            }
            float radiusX[1] = {m_master->m_radiusX};
            if (radiusX[0] <= 0.0f)
                return;
            float radiusY[1] = {m_master->m_radiusY};
            if (radiusY[0] <= 0.0f)
                return;
            int left = (int)(m_x - radiusX[0]);
            int right = (int)(radiusX[0] + m_x - 0.01f);
            int top = (int)(m_y - radiusY[0]);
            int bottom = (int)(radiusY[0] + m_y - 0.01f);
            seen->unexplore_terrain_sq(left, top, right, bottom, viewed, m_id);
        }
    }
}

// 0x8b96b0
// The death sound is played between the sync log's marks with the game's
// random numbers put back afterwards (a draw kept and given back as the
// seed): the sound's own draws must not change the game's.
// 0.937 (two attempts): the calls, the random draws, the tests and the
// stores are the executable's in order; it keeps the result's 0 in a
// register (bl) from the start and pushes one more register, where this
// build uses immediates (registers only).
unsigned char RGE_Static_Object::update()
{
    unsigned char gone = 0;
    if (m_gotoSleepFlag) {
        m_gotoSleepFlag = 0;
        m_alive = true;
        m_owner->removeObject(this, 0, m_doppleganger, m_listEntry);
        m_listEntry = m_owner->addObject(this, 1, m_doppleganger);
        return gone;
    }
    if (m_carrier == NULL) {
        switch (m_state) {
        case 2:
            updateDamageSprites();
            // fall through
        case 0:
            if (m_hitPoints < 1.0f) {
                set_object_state(3);
                new_sprite(m_master->m_dyingSprite);
                RGE_Sprite *sprite;
                if (m_spriteList == NULL && (sprite = m_sprite) != NULL && (sprite->m_sequenceType & 4) &&
                    sprite->m_angleCount > 0) {
                    m_frame = (unsigned char)(debug_rand(__FILE__, __LINE__) * sprite->m_angleCount / 0x7fff); // :2273
                    if ((short)m_frame >= sprite->m_angleCount)
                        m_frame = (unsigned char)(sprite->m_angleCount - 1);
                }
                if (m_master->m_dyingSound != NULL) {
                    int seed = debug_rand(__FILE__, __LINE__); // :2292
                    g_syncLogger->FUN_0076dca0(0, "deathsound->play", __FILE__, __LINE__); // :2293
                    if (m_owner->isViewedPlayer())
                        m_master->m_dyingSound->play(1, 0, 0, -1, -1);
                    g_syncLogger->FUN_0076dca0(1, "deathsound->play", __FILE__, __LINE__); // :2298
                    debug_srand(__FILE__, __LINE__, seed); // :2299
                    return gone;
                }
            }
            break;
        case 3:
        case 5:
            if (m_heldAttribute != -1 && m_heldAmount > 0.0f) {
                if (m_master->m_attributeRot > 0.0f) {
                    m_heldAmount = m_heldAmount - m_owner->m_world->m_worldTimeDeltaSeconds * m_master->m_attributeRot;
                    if (m_heldAmount < 0.0f) {
                        m_heldAmount = 0.0f;
                        return gone;
                    }
                }
                break;
            }
            if (m_master->m_undeadMode) {
                set_object_state(6);
                new_sprite(m_master->m_undeadSprite);
                return gone;
            }
            set_object_state(7);
            makeDeadObject();
            return gone;
        case 7:
            set_object_state(8);
            return gone;
        case 8:
            gone = (m_master->m_recyclable != 0) + 1;
            return gone;
        }
    } else if (m_carrier->m_state > 2) {
        set_object_state(m_carrier->m_state);
    }
    return gone;
}

// 0x8b9920
int RGE_Static_Object::zoneWithinRange(unsigned char zone, float range)
{
    int y = (int)m_y;
    int x = (int)m_x;
    RGE_Zone_Map *zoneMap;
    if (m_zoneMapIndex == -1)
        zoneMap = m_owner->m_world->m_map->m_mapZones->getZoneMap(
            m_owner->m_world->m_terrainRestrictions[m_master->m_terrainRestriction], false,
            (unsigned int *)&m_zoneMapIndex);
    else
        zoneMap = m_owner->m_world->m_map->m_mapZones->m_zoneMaps[m_zoneMapIndex].get();
    if (zoneMap != NULL)
        return zoneMap->zoneWithin(zone, x, y, range, NULL);
    return 0;
}

// 0x8b99b0
char RGE_Static_Object::zonesTouch(unsigned char zone, unsigned char other)
{
    RGE_Zone_Map *zoneMap;
    if (m_zoneMapIndex == -1)
        zoneMap = m_owner->m_world->m_map->m_mapZones->getZoneMap(
            m_owner->m_world->m_terrainRestrictions[m_master->m_terrainRestriction], false,
            (unsigned int *)&m_zoneMapIndex);
    else
        zoneMap = m_owner->m_world->m_map->m_mapZones->m_zoneMaps[m_zoneMapIndex].get();
    if (zoneMap != NULL)
        return zoneMap->isAdjacent(zone, other);
    return 0;
}

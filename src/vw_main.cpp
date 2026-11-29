// vw_main.cpp: the game's main view (vw_main.h).
//
// Written here: the constructor, the destructor, the objects the view
// follows (with the markers put at a place, 0x8842c0, and the flashes of a
// kind ended, 0x888200), the drawing and the update (slots 15, 17) with the edge
// scrolling, the pick of what lies under a point (0x887660), the object
// the selection would act on (slot 67), the mouse's buttons (slots 29,
// 36, 38, 39, 41, 44), the drag slots 54 to 56 (RGE_View's) and the
// placement (slot 62), and at the span's end three writers of the zone
// map's save, claimed from their templates. Not reconstructed yet: the help, the pointer's other
// slots (35 is), and the slots 57, 58, 60, 61, 64, 65 and 68.

#include "vw_main.h"

#include <stdlib.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "engine/core/timesystem.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/serialize/streamserializer.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenpanel.h"
#include "fpscontrol.h"
#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "aspritelist.h"
#include "engine/render/sprite.h"
#include "masterobject.h"
#include "move_obj.h"
#include "t_b_obj.h"
#include "task.h"
#include "tmasterobject.h"
#include "tvw_main.h"

// The world's particles (its +0xc4, ParticleSystem in game/baseworld.h): the
// view follows a sprite's with findParticle (0x845690) and releases one
// with removeEntry (0x845f90).

// 0x884090
RGE_Main_View::RGE_Main_View(Panel *parent, const ui::Rect &rect, bool unk) : RGE_View(parent, rect, unk)
{
    m_diamondMap = 0;
    m_lastScrollTime = 0;
    m_scrolling = 0;
    m_lastPickX = -1;
    m_lastPickY = -1;
    m_lastKeyScrollTime = 0;
    m_keyScrolling = 0;
    m_playerBeforeMove = NULL;
    for (int i = 0; i < 10; i++) {
        m_followed[i] = NULL;
        m_followedKind[i] = -1;
    }
    m_nextFollowed = 0;
    m_randomPlacedFacing = true;
    m_lastPlacedMasterId = 0;
}

// 0x884230, 0x884290 (deleting)
RGE_Main_View::~RGE_Main_View()
{
    releaseFollowedObjects();
}

// 0x8842c0
// A marker (a particle of the world's sprite `spriteId`: 0xb91 the
// destination's flag, 0xb92 the gather point's) put at a place and kept in
// the next of the ten followed slots: with `release` all the followed ones
// let go first, else only the one the slot held, when it is still that
// sprite's. The flashes of the kind 2 end; the particle's flags are 0x22
// (0x23 for 0xb92) with `flags` added.
void RGE_Main_View::addMarker(int spriteId, float x, float y, unsigned char flags, int passes, int release)
{
    if (release != 0)
        releaseFollowedObjects();
    int next = m_nextFollowed;
    if (next == 10) {
        m_nextFollowed = 0;
        next = 0;
    }
    if (release == 0) {
        SpriteParticle *object = m_followed[next];
        if (object != NULL && (object->m_flags & 4) != 0 && object->m_sprite != NULL
            && object->m_sprite->m_id == m_followedKind[next]) {
            m_world->m_particleSystem->removeEntry(object);
            m_followed[next] = NULL;
        }
    }
    endFlashes(2);
    unsigned char base = (unsigned char)((spriteId == 0xb92) + 0x22);
    unsigned char bits = flags != 0 ? (unsigned char)(base | flags) : base;
    m_followed[m_nextFollowed] = m_world->m_particleSystem->addSpriteParticle(spriteId, x, y, 0.0f, 0, bits, passes, -1);
    m_followedKind[m_nextFollowed] = spriteId;
    m_nextFollowed++;
}

// 0x8843c0
// The selection ordered to the panel's point (x, y), unless the game is
// watched or nothing of the player's is selected. The target is the object
// slot 67 finds there for an order of `actionType` (with option 7 off,
// always in mode 1), else the moving object the pointer left there within
// 300 ms and 20 pixels (the views' drawing keeps it). With a target that has
// a task (slot 67's flag), a unit of the selection that cannot reach it is
// told of: too close (0xbfb), or out of range without moving (0xbfc;
// with option 3, unless the selection is all units of level 3 and some of
// them shoot, buildings that train or hold units get a gather point
// instead: the game's mode 0x6f and 0x86e330, and 1). Then the selection
// is ordered on the target (on the building it annexes to, unless its
// class is 0x27): by the player's slot 44, or 0x73ec70 when slot 67 finds
// the same object for action 3; when it was, the object flashes 1.5 s.
// Without a target, with `toPlace`: a selection with anything but units of
// level 3 is sent to the tile under the point (slot 42) and a marker
// (0xb91) is put there; one of level 3 only gets a gather point as
// above (returning 0).
// 0.933: the master's capacity (+0x30, a byte) tested
// `> 0` for the executable's `jbe`. Left: the frame, layout only.
int RGE_Main_View::orderSelection(int x, int y, int toPlace, short actionType, int mode)
{
    releaseFollowedObjects();
    if (g_game->world->isWatching())
        return 0;
    RGE_Static_Object **units = NULL;
    short count;
    if (!m_player->findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0))
        return 0;
    if (g_registryOptions->getNumberOption(7) == 0)
        mode = 1;
    int taskFlag;
    RGE_Static_Object *target = findSelectionTarget(x, y, &taskFlag, actionType, 0, NULL, NULL, mode);
    if (target != NULL
        || (g_recentTargetId != -1 && abs(g_recentTargetX - x) < 20 && abs(g_recentTargetY - y) < 20
            && TimeSystem::GetMilliseconds() - g_recentTargetTime <= 300
            && (target = m_world->getObject(g_recentTargetId)) != NULL && target->hasSpeed())) {
        if (taskFlag != 0) {
            for (int i = 0; i < m_player->m_selectionCount; i++) {
                RGE_Static_Object *unit = m_player->m_selection[i];
                if (unit == NULL || unit->m_master->m_masterType < 0x46 || unit->getUnitAI() == NULL)
                    continue;
                RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(unit->m_master);
                RGE_Static_Object *aim = target;
                if (target->m_master->m_masterType == 0x50
                    && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
                    aim = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
                float distance = unit->distance_to(aim);
                if (distance < master->m_minRange) {
                    g_game->showPlayerMessage(0xbfb, WorldPlayerIndexIncludingGaia(m_player->m_index));
                    goto order;
                }
                if (distance > master->m_maxRange && unit->getSpeed() == 0.0f) {
                    if (g_registryOptions->getNumberOption(3) != 0) {
                        bool ranged = false;
                        for (short j = 0; j < count; j++) {
                            if (units[j]->m_master->m_selectLevel != 3)
                                goto tooFar;
                            if (static_cast<RGE_Master_Combat_Object *>(units[j]->m_master)->m_maxRange > 0.0f)
                                ranged = true;
                        }
                        if ((taskFlag == 0 || !ranged)
                            && m_player->findSelectedObjects(&units, &count, 3, -1, -1, -1, 0, 0, 0)) {
                            TrainableUnit *trainable = NULL;
                            short trainableCount;
                            bool gathers;
                            for (int j = 0; j < count; j++) {
                                m_player->getTrainableUnits(&trainable, &trainableCount, units[j]->m_master->m_id);
                                if (trainableCount > 0
                                    || (units[j]->m_master->m_garrisonCapacity > 0
                                        && static_cast<TRIBE_Master_Building_Object *>(units[j]->m_master)
                                                   ->m_garrisonType != 0)) {
                                    gathers = true;
                                    g_game->set_game_mode(0x6f, 1);
                                    static_cast<TRIBE_Main_View *>(this)->commandMode(0, x, y, 0, 0);
                                    goto freeTrainable;
                                }
                            }
                            gathers = false;
                        freeTrainable:
                            if (trainable != NULL)
                                free(trainable);
                            if (gathers)
                                return 1;
                        }
                    }
                tooFar:
                    g_game->showPlayerMessage(0xbfc, WorldPlayerIndexIncludingGaia(m_player->m_index));
                    goto order;
                }
            }
        }
    order:
        if (target != NULL) {
            bool ordered;
            if (mode == 0 || findSelectionTarget(x, y, NULL, 3, 0, NULL, NULL, mode) != target) {
                if (target->m_master->m_masterType == 0x50 && target->m_master->m_objectClass != 0x27
                    && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
                    target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
                ordered = m_player->orderSelection(target, target->m_x, target->m_y);
            } else {
                if (target->m_master->m_masterType == 0x50 && target->m_master->m_objectClass != 0x27
                    && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
                    target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
                ordered = m_player->FUN_0073ec70(target);
            }
            if (ordered) {
                int id = target->m_id;
                if (target->m_master->m_masterType == 0x50
                    && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
                    id = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding->m_id;
                flashObject(id, 1500, 2, 2);
            }
            return ordered;
        }
    }
    if (toPlace != 0) {
        for (short i = 0; i < count; i++) {
            if (units[i]->m_master->m_selectLevel != 3) {
                PickResult pick;
                if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3')
                    return 0;
                clampToMap(&pick);
                bool moved = m_player->moveSelection(0, pick.x, pick.y);
                if (moved)
                    addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
                return moved;
            }
        }
        if (g_registryOptions->getNumberOption(3) != 0 && m_player->findSelectedObjects(&units, &count, 3, -1, -1, -1, 0, 0, 0)) {
            TrainableUnit *trainable = NULL;
            short trainableCount;
            for (int j = 0; j < count; j++) {
                m_player->getTrainableUnits(&trainable, &trainableCount, units[j]->m_master->m_id);
                if (trainableCount > 0
                    || (units[j]->m_master->m_garrisonCapacity > 0
                        && static_cast<TRIBE_Master_Building_Object *>(units[j]->m_master)->m_garrisonType != 0)) {
                    g_game->set_game_mode(0x6f, 1);
                    static_cast<TRIBE_Main_View *>(this)->commandMode(0, x, y, 0, 0);
                    break;
                }
            }
            if (trainable != NULL)
                free(trainable);
        }
    }
    return 0;
}

// 0x884a10
// The game mode 4's click (the command 2), out of a watched game and with
// some of the player's objects selected: the selection sent to the object
// or the place under the point (the player's slot 42), with the marker 0xb91
// when it went; the game mode ends. 1 when it went.
int RGE_Main_View::moveSelectionTo(int x, int y)
{
    releaseFollowedObjects();
    if (g_game->world->isWatching())
        return 0;
    RGE_Static_Object **objects;
    short count;
    if (!m_player->findSelectedObjects(&objects, &count, -1, -1, -1, -1, 0, 0, 0))
        return 0;
    int sent = 0;
    PickResult pick;
    if (pickUnderPoint(0x2a, 1, x, y, &pick, NULL, 1) != '2') {
        clampToMap(&pick);
        sent = m_player->moveSelection(pick.object, pick.x, pick.y);
        if (sent)
            addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
    }
    g_game->set_game_mode(0, 0);
    return sent;
}

// 0x884b30
// The game mode 5's click (the order button), out of a watched game and
// with some of the player's objects selected: the selection given an
// order (the player's slot 43) on the object under the point (slot 67),
// which flashes (an annex's head building for it) when it was; or at the
// tile under the point, with the marker 0xb91. The game mode ends; 1 when
// it was given.
int RGE_Main_View::sendSelectionToWork(int x, int y, int mode)
{
    releaseFollowedObjects();
    if (g_game->world->isWatching())
        return 0;
    RGE_Static_Object **objects;
    short count;
    if (!m_player->findSelectedObjects(&objects, &count, -1, -1, -1, -1, 0, 0, 0))
        return 0;
    int taskFlag;
    RGE_Static_Object *target = findSelectionTarget(x, y, &taskFlag, -1, 0, NULL, NULL, mode);
    if (target != NULL) {
        int ordered = m_player->sendSelectionToWork(target, target->m_x, target->m_y);
        if (ordered) {
            int id = target->m_id;
            if (target->m_master->m_masterType == 0x50
                && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
                id = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding->m_id;
            flashObject(id, 1500, 2, 2);
        }
        g_game->set_game_mode(0, 0);
        return ordered;
    }
    PickResult pick;
    if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3') {
        g_game->set_game_mode(0, 0);
        return 0;
    }
    clampToMap(&pick);
    int ordered = m_player->sendSelectionToWork(NULL, pick.x, pick.y);
    if (ordered)
        addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
    g_game->set_game_mode(0, 0);
    return ordered;
}

// 0x884d10
int RGE_Main_View::placeWall(int x1, int y1, int x2, int y2, int single)
{
    set_selected_area(-1, -1, -1, -1);
    return 0;
}

// 0x884d30
// TODO(decomp): with no sprite, or one without bit 4, nothing is placed
// (BaseGame::setPlacedMaster is not called); with several angles and +0x434 clear, the
// frame placed next is the colour (+0xce), as the executable has it.
char RGE_Main_View::placeObject(int x, int y, int single)
{
    int obstacle = -1;
    if (g_game->world->isWatching())
        return 0;
    PickResult pick;
    if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3')
        return 0;
    clampToMap(&pick);
    short masterId = g_game->placed_master_id;
    int master = masterId;
    if (master == -1)
        return 0;
    if (g_game->getViewedPlayer()->m_masterObjects[master] == NULL)
        return 0;
    RGE_Master_Static_Object *object = g_game->getViewedPlayer()->m_masterObjects[master];
    int editorMode = g_game->editor_placement_mode;
    char snap = g_game->prog_mode.pointer->m_mode != 4 || editorMode == 0;
    object->adjustPlacement(&pick.x, &pick.y, m_world, snap);
    int blocked = (unsigned char)object->checkPlacement(g_game->getViewedPlayer(), pick.x, pick.y, &obstacle,
                                                  g_game->game_mode != 8, object->m_hillMode, 0, 1, 1, 1, NULL, 0);
    if (blocked != 0 && editorMode != 2) {
        if (blocked == 9 && g_game->game_mode == 8) {
            RGE_Static_Object *carrier = g_game->world->getObject(obstacle);
            if (carrier != NULL) {
                RGE_Static_Object *placed = g_game->getViewedPlayer()->createObject(master, pick.x, pick.y, 0.0f, 1);
                if (placed != NULL) {
                    if (carrier->m_master->m_masterType == 'P') {
                        TRIBE_Building_Object *head = static_cast<TRIBE_Building_Object *>(carrier)->m_headBuilding;
                        if (head != NULL)
                            placed->enterCarrier(head, 0);
                        else
                            placed->enterCarrier(carrier, 0);
                    } else {
                        placed->enterCarrier(carrier, 0);
                    }
                    return 9;
                }
            }
        }
        return 0;
    }
    if (g_game->game_mode == 1) {
        if (!g_game->getViewedPlayer()->sendCreateObject(masterId, pick.x, pick.y, 0.0f))
            return 0;
        if (single != 0)
            g_game->set_game_mode(0, 0);
        return 1;
    }
    if (g_game->game_mode != 8)
        return 0;
    RGE_Static_Object *placed;
    if (g_game->sub_game_mode == 1) {
        for (int i = 1; i < 5; i++) {
            RGE_Static_Object *annex = m_movedObjects[i];
            if (annex != NULL)
                annex->new_location(pick.x - m_movedObjects[0]->m_x + annex->m_x,
                                    pick.y - m_movedObjects[0]->m_y + annex->m_y, 0.0f);
        }
        placed = m_movedObjects[0];
        placed->new_location(pick.x, pick.y, 0.0f);
    } else {
        placed = g_game->getViewedPlayer()->createObject(master, pick.x, pick.y, 0.0f, 1);
        if (placed == NULL)
            return 0;
        RGE_Sprite *sprite = object->m_standingSprite;
        if (sprite != NULL && (sprite->m_sequenceType & 4) != 0) {
            unsigned short color = g_game->placed_facing;
            short frame = color;
            if (sprite->m_angleCount == 1) {
                if (placed->m_spriteList != NULL)
                    placed->m_spriteList->setSpriteFrame(placed->m_sprite, (unsigned char)color);
                if (placed->m_master->m_masterType == 'P')
                    static_cast<TRIBE_Building_Object *>(placed)->unk_0x254 = (char)color;
                short count = object->m_standingSprite->m_frameCount;
                frame = (short)(debug_rand(__FILE__, __LINE__) * count / 0x7fff); // :1918
                if (frame >= count)
                    frame = count - 1;
            } else {
                placed->setFrame((unsigned char)color);
                RGE_Moving_Object *moving = dynamic_cast<RGE_Moving_Object *>(placed);
                if (moving != NULL)
                    moving->setFacingFromFrame();
                if (m_randomPlacedFacing) {
                    short count = object->m_standingSprite->m_angleCount;
                    frame = (short)(debug_rand(__FILE__, __LINE__) * count / 0x7fff); // :1932
                    if (frame >= count)
                        frame = count - 1;
                }
            }
            g_game->setPlacedMaster(masterId, g_game->placed_ignore_selected, frame);
        }
    }
    if (placed->m_spriteList != NULL) {
        placed->m_spriteList->getLowestLayer();
        return 1;
    }
    if (placed->m_sprite != NULL)
        placed->m_sprite->getLowestLayer();
    return 1;
}

// 0x885220
// While a game of the main modes is on and the game's screen allows it, the
// options' edge scrolling is on, the window has the focus and no dialog or
// other panel holds the mouse: the pointer at the window's edge (within
// the options' margin) sets the ways the view scrolls, unless it lies in
// the strips beyond the edges the panels use (option 1 or 4 change them),
// and the view moves (smoothly through TRIBE_Main_View while the frame
// control says so, else by the time since the last move, at most the
// options' speed; twice that down). Returns whether it scrolls.
int RGE_Main_View::scrollAtEdge()
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if ((mode == 1 || mode == 3 || mode == 4 || mode == 2) && g_gameScreen->canTakeOrders()
        && reinterpret_cast<const bool *>(&g_game->prog_info->unk_0x390)[1]
        && m_renderArea->m_window == GetForegroundWindow() && get_screen()->get_dialog() == NULL
        && (get_screen()->get_mouse_panel() == NULL || get_screen()->get_mouse_panel() == this)
        && m_keyScrolling == 0) {
        RGE_Prog_Info *info = g_game->prog_info;
        int margin = info->scrollEdgeMargin;
        ui::Position size = get_area_size();
        int right = size.x - margin;
        int bottom = size.y - margin;
        POINT pointer;
        g_game->getCursorInWindow(&pointer);
        if (m_dragMode != 2) {
            bool scrolls;
            if (g_registryOptions->getNumberOption(1) != 0) {
                scrolls = true;
            } else if (g_registryOptions->getNumberOption(4) != 0) {
                scrolls = pointer.y >= 0 || pointer.y < -10 - margin;
            } else {
                bool left = pointer.x < 0 && pointer.x >= -margin;
                bool beyondRight = pointer.x > right + margin && pointer.x <= right + margin + 8;
                bool top = pointer.y < 0 && pointer.y >= -0x15 - margin;
                bool beyondBottom = pointer.y >= bottom + margin && pointer.y < bottom + margin + 8;
                scrolls = !left && !beyondRight && !top && !beyondBottom;
            }
            if (scrolls) {
                if (pointer.x < margin)
                    setScrollX(-1);
                else if (pointer.x > right)
                    setScrollX(1);
                if (pointer.y < margin)
                    setScrollY(-1);
                else if (pointer.y > bottom)
                    setScrollY(1);
            }
            if (g_fpsControl->unk_0x100) {
                static_cast<TRIBE_Main_View *>(this)->scrollBy((float)m_scrollX, (float)m_scrollY, true);
            } else if (m_scrollX != 0 || m_scrollY != 0) {
                unsigned int now = TimeSystem::GetMilliseconds();
                unsigned int elapsed = now - m_lastScrollTime;
                double step;
                if (m_scrolling == 0) {
                    setScrolling(1);
                    step = 1.0;
                } else {
                    step = (float)g_registryOptions->getNumberOption(12) * (float)elapsed * 0.001f;
                }
                double speed = info->maxScrollStep;
                if (step > speed)
                    step = speed;
                if (step > 0.0) {
                    double stepDown = step * 2.0;
                    if (stepDown > speed)
                        stepDown = speed;
                    if (m_scrollX == -1)
                        m_player->setViewPosition(m_player->m_viewX - step, m_player->m_viewY - step, 0);
                    else if (m_scrollX == 1)
                        m_player->setViewPosition(m_player->m_viewX + step, m_player->m_viewY + step, 0);
                    if (m_scrollY == -1)
                        m_player->setViewPosition(m_player->m_viewX + stepDown, m_player->m_viewY - stepDown, 0);
                    else if (m_scrollY == 1)
                        m_player->setViewPosition(m_player->m_viewX - stepDown, m_player->m_viewY + stepDown, 0);
                    m_lastScrollTime = now;
                }
            }
        }
        if (m_scrollX == 0 && m_scrollY == 0)
            setScrolling(0);
        return m_scrolling;
    }
    setScrolling(0);
    return 0;
}

// A temporary's address (the executable clears the area of a temporary
// rectangle, which /GS does not guard; standard C++ does not let the address
// of a temporary be taken).
static inline ui::Rect *temporaryRect(ui::Rect &&rect)
{
    return &rect;
}

// 0x885660
// The view drawn (without a world and a player, its area cleared), timed:
// timer 6 takes the time drawing took less what timer 11 counted inside it,
// timer 12 that; the game counts the frame.
void RGE_Main_View::draw()
{
    TimeSystem::TimeMs start = TimeSystem::GetMilliseconds();
    unsigned int before = g_game->getTimingTotal(11);
    if (m_world != NULL && m_player != NULL) {
        RGE_View::draw();
    } else {
        m_renderArea->ClearIndex(temporaryRect(get_rect()), 0);
    }
    unsigned int inside = g_game->getTimingTotal(11) - before;
    g_game->addTiming(6, TimeSystem::GetMilliseconds() - inside - start);
    g_game->countViewDraw();
    g_game->addTiming(12, inside);
}

// 0x885720
// RGE_View's: the drag ended.
void RGE_Main_View::endDrag()
{
    RGE_View::endDrag();
}

// 0x885730
// A place in tiles (x, y) kept half a tile inside the map.
void RGE_Main_View::clampToMap(PickResult *place)
{
    if (place->x < 0.5f)
        place->x = 0.5f;
    if (place->x >= (float)m_map->m_width - 0.5f)
        place->x = (float)m_map->m_width - 0.5f;
    if (place->y < 0.5f)
        place->y = 0.5f;
    if (place->y >= (float)m_map->m_height - 0.5f)
        place->y = (float)m_map->m_height - 0.5f;
}

// LocalizedString::GetText, which the executable expands here (its one copy
// out of line, 0x5970a0, lies in commplayer.cpp).
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *key;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        key = DAT_00ada368;
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        key = text.m_keyOrText.cString();
    }
    const char *value = g_localization->GetString(key);
    return value != NULL ? value : "";
}

// 0x8857c0
// The help of the object under the point (its master's help text and
// hotkey number); the panel's own elsewhere.
bool RGE_Main_View::get_help_info(PanelHelp &help, int x, int y)
{
    PickResult pick;
    if (pickUnderPoint(0x29, 2, x, y, &pick, NULL, 1) != '4')
        return Panel::get_help_info(help, x, y);
    int id = pick.object->m_master->FUN_00898920();
    help.text = String(localizedText(pick.object->m_master->getHelp()));
    help.id = id;
    return true;
}

// 0x885920
// Game modes 18 (with an object selected): each arrow key held moves the
// selected object by the options' step (+0x3a8) diagonally on the map (up
// and down, then left and right). Otherwise each arrow key scrolls the
// view: by a tile the first time, then by the time since the last move
// over the option 12 (whole, a half kept as a half), at most the options'
// speed (twice that up and down). Returns 1 when something moved.
// 0.935: the calls, tests and stores match in order; the executable reads
// the window before GetForegroundWindow, keeps `moved` in a frame slot
// and gives the right arrow's move its own copy of the way out (layout).
int RGE_Main_View::keyScroll()
{
    if (!g_gameScreen->canTakeOrders()
        || (g_game->prog_mode.pointer->m_mode != 1 && g_game->prog_mode.pointer->m_mode != 3
            && g_game->prog_mode.pointer->m_mode != 4 && g_game->prog_mode.pointer->m_mode != 2)
        || m_renderArea->m_window != GetForegroundWindow() || !get_focus()) {
        setKeyScrolling(0);
        return 0;
    }
    BYTE keys[256];
    GetKeyboardState(keys);
    short scrollX = 0;
    short scrollY = 0;
    int moved = 0;
    RGE_Prog_Info *info = g_game->prog_info;
    if (g_game->game_mode == 18 && m_player != NULL && m_player->m_selectedObject != NULL) {
        RGE_Static_Object *object = m_player->m_selectedObject;
        if (keys[VK_UP] > 1) {
            m_player->m_selectedObject->new_location((float)(object->m_x + info->objectMoveStep),
                                                     (float)(object->m_y - info->objectMoveStep), 0.0f);
            moved = 1;
        }
        if (keys[VK_DOWN] > 1) {
            m_player->m_selectedObject->new_location((float)(object->m_x - info->objectMoveStep),
                                                     (float)(object->m_y + info->objectMoveStep), 0.0f);
            moved = 1;
        }
        if (keys[VK_LEFT] > 1) {
            m_player->m_selectedObject->new_location((float)(object->m_x - info->objectMoveStep),
                                                     (float)(object->m_y - info->objectMoveStep), 0.0f);
            moved = 1;
        }
        if (keys[VK_RIGHT] > 1) {
            m_player->m_selectedObject->new_location((float)(object->m_x + info->objectMoveStep),
                                                     (float)(object->m_y + info->objectMoveStep), 0.0f);
            moved = 1;
        }
        setKeyScrolling(0);
        return moved;
    }
    if (m_player != NULL) {
        if (keys[VK_LEFT] > 1)
            scrollX = -1;
        else if (keys[VK_RIGHT] > 1)
            scrollX = 1;
        if (keys[VK_UP] > 1)
            scrollY = -1;
        else if (keys[VK_DOWN] > 1)
            scrollY = 1;
        if (scrollX != 0 || scrollY != 0) {
            unsigned int now = TimeSystem::GetMilliseconds();
            unsigned int elapsed = now - m_lastKeyScrollTime;
            double step;
            if (m_keyScrolling == 0) {
                setKeyScrolling(1);
                step = 1.0;
            } else {
                double steps = (double)(elapsed / (unsigned int)g_registryOptions->getNumberOption(12));
                double whole = (double)(int)steps;
                step = (steps - whole < 0.5 ? 0.0 : 0.5) + whole;
            }
            double speed = info->maxScrollStep;
            if (step > speed)
                step = speed;
            if (step > 0.0) {
                double stepDown = step * 2.0;
                if (stepDown > speed)
                    stepDown = speed;
                if (scrollX == -1)
                    m_player->setViewPosition(m_player->m_viewX - step, m_player->m_viewY - step, 0);
                else if (scrollX == 1)
                    m_player->setViewPosition(m_player->m_viewX + step, m_player->m_viewY + step, 0);
                if (scrollY == -1)
                    m_player->setViewPosition(m_player->m_viewX + stepDown, m_player->m_viewY - stepDown, 0);
                else if (scrollY == 1)
                    m_player->setViewPosition(m_player->m_viewX - stepDown, m_player->m_viewY + stepDown, 0);
                m_lastKeyScrollTime = now;
                moved = 1;
            }
            if (scrollX == 0 && scrollY == 0)
                setKeyScrolling(0);
            return moved;
        }
    }
    setKeyScrolling(0);
    return moved;
}

// 0x885e50
// As a panel takes it, its time kept in the game's timing 13.
// The clock is TimeSystem::GetMilliseconds (0x4706d0). Exact with
// g_game read before the clock, as the executable does (lever l).
int RGE_Main_View::handle_mouse_up(unsigned char button, int x, int y, int control, int shift)
{
    DWORD start = TimeSystem::GetMilliseconds();
    int result = Panel::handle_mouse_up(button, x, y, control, shift);
    Game *game = g_game;
    game->addTiming(0xd, TimeSystem::GetMilliseconds() - start);
    return result;
}

// 0x885ea0
// RGE_View's: the drag moved to (x, y); whether the view moved, as 0 or 1.
int RGE_Main_View::dragTo(int x, int y)
{
    return RGE_View::dragTo(x, y) != 0;
}

// 0x885ec0
int RGE_Main_View::handle_update()
{
    keyScroll();
    scrollAtEdge();
    int result = RGE_View::handle_update();
    setScrollX(0);
    setScrollY(0);
    return result;
}

// 0x885f00
// The right button pressed on the view, while it may scroll and in the
// program modes 1 to 4: in the game mode 8 the facing of the master being
// placed turned to its standing sprite's next angle (when it has more than
// one); in 0x13 the selection emptied, the game in its sub-mode 1 and slot
// 54 told (9); else the mouse captured.
int RGE_Main_View::mouse_right_down_action(int x, int y, int control, int shift)
{
    if (!g_gameScreen->canTakeOrders())
        return 0;
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    if (g_game->game_mode == 8) {
        short id = g_game->placed_master_id;
        RGE_Master_Static_Object *master = g_game->getViewedPlayer()->m_masterObjects[id];
        if (id != -1 && master != NULL && master->m_standingSprite != NULL
            && (master->m_standingSprite->m_sequenceType & 4) != 0 && master->m_standingSprite->m_angleCount > 0) {
            m_randomPlacedFacing = false;
            short angle = g_game->placed_facing + 1;
            g_game->setPlacedMaster(id, g_game->placed_ignore_selected,
                                 angle < master->m_standingSprite->m_angleCount ? angle : 0);
        }
        return 1;
    }
    if (g_game->game_mode != 0x13) {
        capture_mouse();
        return 1;
    }
    if (m_player->m_selectedObject != NULL)
        m_player->deselectAll();
    g_game->set_game_mode(0x13, 1);
    beginDrag(9, x, y, control, shift);
    return 1;
}

// 0x886030
// The right button let go on the view, in the program modes 1 to 4: a
// drag ended; else the mouse let go and, in the game mode 0x14, the object
// under the point given slot 33 (-1). While the view may scroll and the
// button went down on it: with option 3 (orders on the right button), in
// the game mode 0 the selection ordered to the point (slot 63) or, with
// shift, the selected units sent to the tile with a marker; in another mode
// the mode ended (0x15's frame forgotten). Without it, the followed objects
// let go and, in the mode 0, the selection emptied, else the mode ended.
int RGE_Main_View::mouse_right_up_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    int gameMode = g_game->game_mode;
    if (m_dragMode != 0) {
        endDrag();
        return 1;
    }
    release_mouse();
    PickResult pick;
    if (gameMode == 0x14) {
        if (pickUnderPoint(0x29, 2, x, y, &pick, m_player->m_selectedObject, 1) == '4')
            pick.object->turnByFacets(-1);
        return 1;
    }
    if (!g_gameScreen->canTakeOrders())
        return 0;
    int alt = GetKeyState(VK_MENU) < 0;
    if (m_mouseAction < 1)
        return 0;
    if (g_registryOptions->getNumberOption(3) != 0) {
        if (g_game->prog_mode.pointer->m_mode == 2 || g_game->prog_mode.pointer->m_mode == 4)
            return 1;
        if (g_game->game_mode == 0) {
            if (shift == 0) {
                orderSelection(x, y, 1, -1, alt);
                return 1;
            }
            RGE_Static_Object **units;
            short count;
            if (m_player->findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0) && !g_game->world->isWatching()
                && pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) == '3') {
                clampToMap(&pick);
                m_player->addSelectionWaypoint(pick.x, pick.y, 1.0f);
                addMarker(0xb92, pick.x, pick.y, 0, 0, 0);
            }
            return 1;
        }
        if (g_game->game_mode == 0x15)
            set_selected_area(-1, -1, -1, -1);
    } else {
        if (g_game->prog_mode.pointer->m_mode == 4)
            return 1;
        releaseFollowedObjects();
        if (g_game->game_mode == 0) {
            m_player->deselectAll();
            return 1;
        }
    }
    g_game->set_game_mode(0, 0);
    return 1;
}

// 0x886320
// The left button pressed on the view, in the program modes 1 to 4 and
// while the view may scroll (GameScreen's 0x6ba2e0), by the game mode:
// 1 the master being placed (the game's +0xcc) put on the tile under the
// point, by the player or by Gaia when the player has no such master;
// 2, 3 and 0x11 the selection emptied and slot 54 told (3); 0x15 slot 54
// told (3); 9, 10, 0x13 and 0x16 the selection emptied and slot 54 told
// (9), 0x13 ended first; 0xf the object under the point picked up (with
// its annexes, for a building), its owner made the player seen, its
// master the one placed, and the game in mode 8; 0x12 the object under
// the point selected and slot 54 told (4) of the point's place in its
// drawing; 0x18 the parent told of the object (0x19) or the tile (0x1a)
// under the point, the game back in mode 0; any other the mouse captured.
// TODO(decomp): mode 0xf works out the lowest layer of the sprites of the
// object and its annexes (as left-up's mode 5 does) and never uses it;
// kept.
// 0.851: the cases, calls, their arguments, tests and stores follow the
// executable's; it gives each return its own epilogue where this build
// jumps to one, keeps the annexes' loop in frame slots, and passes the
// game's slot 11 its player index as a 4-byte object by value (the slot is
// declared with an int here): layout and argument passing only.
int RGE_Main_View::mouse_left_down_action(int x, int y, int control, int shift)
{
    if (!g_gameScreen->canTakeOrders())
        return 0;
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    int gameMode = g_game->game_mode;
    PickResult pick;
    switch (gameMode) {
    case 1:
        if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) == '3') {
            clampToMap(&pick);
            short id = g_game->placed_master_id;
            int index = id;
            if (index != -1) {
                RGE_Master_Static_Object *master = m_player->m_masterObjects[index];
                if (master != NULL) {
                    master->adjustPlacement(&pick.x, &pick.y, m_world, 0);
                    m_player->sendCreateObject(id, pick.x, pick.y, 0);
                } else {
                    master = m_world->m_players[0]->m_masterObjects[index];
                    if (master == NULL)
                        break;
                    master->adjustPlacement(&pick.x, &pick.y, m_world, 0);
                    m_world->m_players[0]->sendCreateObject(id, pick.x, pick.y, 0);
                }
                return 1;
            }
        }
        break;
    case 2:
    case 3:
    case 0x11:
        if (m_player->m_selectedObject != NULL)
            m_player->deselectAll();
    case 0x15:
        beginDrag(3, x, y, control, shift);
        return 1;
    default:
        capture_mouse();
        return 1;
    case 9:
    case 10:
    case 0x13:
    case 0x16:
        if (m_player->m_selectedObject != NULL)
            m_player->deselectAll();
        if (gameMode == 0x13)
            g_game->set_game_mode(0x13, 0);
        beginDrag(9, x, y, control, shift);
        return 1;
    case 0xf:
        if (pickUnderPoint(0x29, 0, x, y, &pick, m_player->m_selectedObject, 1) == '4'
            && pick.object->m_master->m_objectClass != 0x22) {
            unsigned char layer;
            if (pick.object->m_spriteList != NULL)
                layer = pick.object->m_spriteList->getLowestLayer();
            else if (pick.object->m_sprite != NULL)
                layer = pick.object->m_sprite->getLowestLayer();
            else
                layer = 0x14;
            m_playerBeforeMove = g_game->getViewedPlayer();
            g_game->setViewedPlayer(WorldPlayerIndexIncludingGaia(pick.object->m_owner->m_index));
            g_game->setPlacedMaster(pick.object->m_master->m_id, 0, 0);
            m_movedObjects[0] = pick.object;
            pick.object->m_state = 7;
            RGE_Static_Object **moved = &m_movedObjects[1];
            m_randomPlacedFacing = true;
            m_movedObjects[1] = NULL;
            m_movedObjects[2] = NULL;
            m_movedObjects[3] = NULL;
            m_movedObjects[4] = NULL;
            if (m_movedObjects[0]->m_master->m_masterType == 'P') {
                g_game->setPlacedMaster(pick.object->m_master->m_id, 0, 0);
                TRIBE_Building_Object **annexes = static_cast<TRIBE_Building_Object *>(m_movedObjects[0])->m_annexes;
                for (int i = 4; i != 0; i--) {
                    TRIBE_Building_Object *annex = *annexes;
                    if (annex != NULL) {
                        if (annex->m_spriteList != NULL) {
                            if (annex->m_spriteList->getLowestLayer() <= layer)
                                layer = annex->m_spriteList->getLowestLayer();
                        } else if (annex->m_sprite != NULL) {
                            if (annex->m_sprite->getLowestLayer() <= layer)
                                layer = annex->m_sprite->getLowestLayer();
                        } else if (layer >= 0x14) {
                            layer = 0x14;
                        }
                        *moved = annex;
                        annex->m_state = 7;
                    }
                    annexes++;
                    moved++;
                }
            }
            g_game->set_game_mode(8, 1);
            beginDrag(9, x, y, control, shift);
        }
        break;
    case 0x12:
        if (pickUnderPoint(0x29, 0, x, y, &pick, m_player->m_selectedObject, 1) == '4') {
            m_player->deselectAll();
            m_player->addToSelection(pick.object, 1);
            if (pick.object->m_sprite != NULL) {
                short left, top, right, bottom;
                pick.object->getDrawBounds(&left, &top, &right, &bottom);
                beginDrag(4, pick.screenX - left, pick.screenY - top, control, shift);
                return 1;
            }
        }
        break;
    case 0x18: {
        char found = pickUnderPoint(0x2a, 1, x, y, &pick, NULL, 1);
        if (m_parent != NULL) {
            if (found == '4') {
                m_parent->action(this, 0x19, (unsigned int)pick.object, (unsigned int)pick.object);
                m_player->addToSelection(pick.object, 1);
            } else {
                m_parent->action(this, 0x1a, (int)pick.x, (int)pick.y);
                set_selected_area((int)pick.x, (int)pick.y, (int)pick.x, (int)pick.y);
            }
        }
        g_game->set_game_mode(0, 0);
        return 1;
    }
    }
    return 1;
}

// 0x8868b0
// The pointer moved with the left button down, in the program modes 1 to
// 4. While the view may scroll: with no drag going on in the game mode 0,
// a box selection (drag 2) begun where the button went down; the drag
// moved to (x, y) and the view placed again (1). While it may not: the
// drag ended, or the mouse let go when there was none (0).
int RGE_Main_View::mouse_left_move_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    if (!g_gameScreen->canTakeOrders()) {
        if (m_dragMode != 0) {
            endDrag();
            return 0;
        }
        release_mouse();
        return 0;
    }
    if (m_dragMode == 0) {
        if (g_game->game_mode != 0)
            goto place;
        release_mouse();
        beginDrag(2, m_mouseDownPosition.x, m_mouseDownPosition.y, control, shift);
    }
    dragTo(x, y);
place:
    place_view();
    return 1;
}

// 0x886970
// The left button let go on the view, in the program modes 1 to 4. After
// a drag: the drag ended (for 0x15, slot 66 told of the view's frame of
// tiles, kept inside the map); in the game mode 8 the moved object put down
// (slot 62) and, in the scenario editor's sub-mode 1, it and its annexes
// back to state 2, the game in mode 0xf and the player seen before seen
// again. Without one, while the view may scroll: with control or shift
// (but in the modes 7 and 0x15), the object under the point added to or
// taken from the selection; else by the game mode: 0 and 6 the object
// under the point selected (with option 3, the objects only; else an
// object or the tile, slot 63 asked first to order the selection to it,
// and a shift-click on a tile sends the selected units there with a
// marker), the click's place kept so that a click there again picks the
// next object; 4, 5, 7 and 8 the slots 64, 65 and 62; 0xe the object
// under the point removed (the scenario editor) or slot 29; 0x10 the
// parent told of the object; 0x11 the parent told; 0x14 the object
// selected and its slot 33; 0x17 its slots 30 and 26. In the sub-mode 5
// the parent is told (0) and the game set back to it. 1 when the program
// mode takes the mouse.
// TODO(decomp): the modes 0xe and 0x17 work out the lowest layer of the
// object's sprites (and its annexes') and never use it; kept.
int RGE_Main_View::mouse_left_up_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    int gameMode = g_game->game_mode;
    PickResult pick;
    if (m_dragMode != 0) {
        endDrag();
        if (g_game->game_mode == 0x15) {
            PickResult corner;
            corner.x = (float)g_viewFrame[0];
            corner.y = (float)g_viewFrame[1];
            clampToMap(&corner);
            PickResult other;
            other.x = (float)g_viewFrame[2];
            other.y = (float)g_viewFrame[3];
            clampToMap(&other);
            placeWall((int)corner.x, (int)corner.y, (int)other.x, (int)other.y,
                     (control == 0 && shift == 0) ? 1 : 0);
        }
        if (gameMode == 0)
            goto subMode;
        if (gameMode == 8) {
            placeObject(x, y, 1);
            if (g_game->sub_game_mode == 1) {
                m_movedObjects[0]->m_state = 2;
                m_movedObjects[0] = NULL;
                for (int i = 1; i < 5; i++) {
                    if (m_movedObjects[i] != NULL) {
                        m_movedObjects[i]->m_state = 2;
                        m_movedObjects[i] = NULL;
                    }
                }
                g_game->set_game_mode(0xf, 0);
                if (m_playerBeforeMove != NULL) {
                    g_game->setViewedPlayer(WorldPlayerIndexIncludingGaia(m_playerBeforeMove->m_index));
                    m_playerBeforeMove = NULL;
                }
            }
        }
        return 1;
    }
    release_mouse();
    if (!g_gameScreen->canTakeOrders())
        return 0;
    {
        int alt = GetKeyState(VK_MENU) < 0;
        if (shift != 0 || control != 0) {
            if (gameMode != 7 && gameMode != 0x15) {
                if (pickUnderPoint(0x29, 2, x, y, &pick, NULL, 0) == '4') {
                    RGE_Static_Object *object = pick.object;
                    if ((object->m_selectionFlags & 1) != 0 && (object->m_selectionFlags & 8) == 0) {
                        if (control == 0 && shift == 0) {
                            m_player->deselectAll();
                            m_player->addToSelection(object, 0);
                        } else {
                            m_player->removeFromSelection(object);
                        }
                    } else {
                        RGE_Static_Object *selected = m_player->m_selectedObject;
                        if (selected != NULL
                            && (selected->m_owner != m_player
                                || m_player->getLowestSelectLevel() != object->m_master->m_selectLevel)) {
                            m_player->deselectAll();
                        }
                        if (control == 0 && shift == 0)
                            m_player->selectObject(pick.object, 1);
                        else
                            m_player->addToSelection(pick.object, 1);
                    }
                    return 1;
                }
            }
            if ((control != 0 || shift != 0) && gameMode == 0) {
                if (g_game->sub_game_mode == 5) {
                    if (m_parent != NULL)
                        m_parent->action(this, 0, 0, 0);
                    g_game->set_game_mode(0, 5);
                    return 1;
                }
            }
        }
        switch (gameMode) {
        case 0:
        case 6:
            if (gameMode == 6)
                g_game->set_game_mode(0, 0);
            if (g_registryOptions->getNumberOption(3) != 0) {
                char found = pickUnderPoint(0x29, 2, x, y, &pick,
                                          (x == m_lastPickX && y == m_lastPickY) ? m_player->m_selectedObject : NULL, 0);
                m_lastPickX = -1;
                m_lastPickY = -1;
                if (found == '4') {
                    if ((pick.object->m_selectionFlags & 1) != 0 && (pick.object->m_selectionFlags & 8) == 0) {
                        int count = m_player->m_selectionCount;
                        m_player->deselectAll();
                        if (count > 1)
                            m_player->addToSelection(pick.object, 1);
                        else
                            m_player->selectObject(pick.object, 1);
                        m_lastPickX = x;
                        m_lastPickY = y;
                    } else {
                        m_player->deselectAll();
                        m_player->selectObject(pick.object, 1);
                        m_lastPickX = x;
                        m_lastPickY = y;
                    }
                } else {
                    m_player->deselectAll();
                }
                goto subMode;
            } else {
                char found = pickUnderPoint(0x2a, 1, x, y, &pick,
                                          (x == m_lastPickX && y == m_lastPickY) ? m_player->m_selectedObject : NULL, 1);
                if (found == '4' && x == m_lastPickX && y == m_lastPickY
                    && pick.object != m_player->m_selectedObject)
                    m_player->deselectAll();
                m_lastPickX = -1;
                m_lastPickY = -1;
                if (found == '4') {
                    if (g_game->prog_mode.pointer->m_mode != 2 && m_player->m_selectionCount > 0
                        && g_game->prog_mode.pointer->m_mode != 4 && orderSelection(x, y, 0, -1, alt) != 0)
                        break;
                    if ((pick.object->m_selectionFlags & 1) != 0 && (pick.object->m_selectionFlags & 8) == 0) {
                        if (m_player->m_selectionCount > 1) {
                            m_player->deselectAll();
                            m_player->addToSelection(pick.object, 1);
                            m_lastPickX = x;
                            m_lastPickY = y;
                        }
                        break;
                    }
                    if (pick.object->m_owner != m_player && m_player->m_selectionCount != 0) {
                        if (g_game->prog_mode.pointer->m_mode != 2 && g_game->prog_mode.pointer->m_mode != 4
                            && orderSelection(x, y, 1, -1, alt) != 0)
                            break;
                    }
                    if (pick.object->m_master->m_selectLevel < 2)
                        break;
                    if (m_map->m_mapVisibleFlag == 0
                        && m_player->m_visibleMap->get_visible((int)pick.object->m_x, (int)pick.object->m_y) != 0xf)
                        break;
                    m_player->deselectAll();
                    m_player->selectObject(pick.object, 1);
                    m_lastPickX = x;
                    m_lastPickY = y;
                } else if (found == '3' && g_game->prog_mode.pointer->m_mode != 2
                           && g_game->prog_mode.pointer->m_mode != 4) {
                    if (shift == 0) {
                        orderSelection(x, y, 1, -1, 0);
                    } else {
                        RGE_Static_Object **units;
                        short count;
                        if (m_player->findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0)
                            && !g_game->world->isWatching()) {
                            clampToMap(&pick);
                            m_player->addSelectionWaypoint(pick.x, pick.y, 1.0f);
                            addMarker(0xb92, pick.x, pick.y, 0, 0, 0);
                        }
                    }
                }
            }
            break;
        case 4:
            moveSelectionTo(x, y);
            break;
        case 5:
            sendSelectionToWork(x, y, 0);
            break;
        case 7:
            if (control == 0 && shift == 0)
                placeObject(x, y, 1);
            else
                placeObject(x, y, 0);
            break;
        case 8:
            pickUnderPoint(0x29, 1, x, y, &pick, NULL, 0);
            if (placeObject(x, y, 1) == 9) {
                m_player->deselectAll();
                m_player->addToSelection(pick.object, 0);
            }
            if (g_game->sub_game_mode == 1) {
                m_movedObjects[0]->m_state = 2;
                m_movedObjects[0] = NULL;
                for (int i = 1; i < 5; i++) {
                    if (m_movedObjects[i] != NULL) {
                        m_movedObjects[i]->m_state = 2;
                        m_movedObjects[i] = NULL;
                    }
                }
                g_game->set_game_mode(0xf, 0);
                if (m_playerBeforeMove != NULL) {
                    g_game->setViewedPlayer(WorldPlayerIndexIncludingGaia(m_playerBeforeMove->m_index));
                    m_playerBeforeMove = NULL;
                }
            }
            break;
        case 0xe:
            if (pickUnderPoint(0x29, 0, x, y, &pick, m_player->m_selectedObject, 1) == '4') {
                unsigned char layer;
                if (pick.object->m_spriteList != NULL)
                    layer = pick.object->m_spriteList->getLowestLayer();
                else if (pick.object->m_sprite != NULL)
                    layer = pick.object->m_sprite->getLowestLayer();
                else
                    layer = 0x14;
                if (g_game->prog_mode.pointer->m_mode == 4) {
                    if (pick.object->m_master->m_masterType == 'P') {
                        TRIBE_Building_Object **annexes = static_cast<TRIBE_Building_Object *>(pick.object)->m_annexes;
                        for (int i = 4; i != 0; i--) {
                            TRIBE_Building_Object *annex = *annexes;
                            if (annex != NULL) {
                                if (annex->m_spriteList != NULL) {
                                    if (annex->m_spriteList->getLowestLayer() <= layer)
                                        layer = annex->m_spriteList->getLowestLayer();
                                } else if (annex->m_sprite != NULL) {
                                    if (annex->m_sprite->getLowestLayer() <= layer)
                                        layer = annex->m_sprite->getLowestLayer();
                                } else if (layer >= 0x14) {
                                    layer = 0x14;
                                }
                                delete annex;
                            }
                            annexes++;
                        }
                    }
                    // TODO(decomp): the screen's slot 51 is given the object
                    // (its declaration takes an int).
                    Panel *screen = g_panelSystem->findPanel("Scenario Editor Screen");
                    if (screen != NULL)
                        screen->object_deleted((int)pick.object);
                    if (pick.object != NULL)
                        delete pick.object;
                } else {
                    pick.object->flagForDeletion();
                }
            }
            break;
        case 0x10:
            if (pickUnderPoint(0x29, 1, x, y, &pick, m_player->m_selectedObject, 1) == '4') {
                if (m_parent != NULL) {
                    m_parent->action(this, 0x10, (unsigned int)pick.object, 0);
                    m_player->addToSelection(pick.object, 1);
                }
                g_game->set_game_mode(0, 0);
            }
            break;
        case 0x11:
            if (m_parent != NULL)
                m_parent->action(this, 0x11, 0, 0);
            break;
        case 0x14:
            if (pickUnderPoint(0x29, 0, x, y, &pick, NULL, 1) == '4') {
                if (m_player->m_selectedObject != pick.object) {
                    m_player->deselectAll();
                    m_player->addToSelection(pick.object, 1);
                }
                pick.object->turnByFacets(1);
            }
            break;
        case 0xf:
        case 0x18:
            break;
        case 0x17:
            if (pickUnderPoint(0x29, 0, x, y, &pick, m_player->m_selectedObject, 1) == '4') {
                if (pick.object->m_spriteList != NULL)
                    pick.object->m_spriteList->getLowestLayer();
                else if (pick.object->m_sprite != NULL)
                    pick.object->m_sprite->getLowestLayer();
                pick.object->kill();
                pick.object->set_object_state(3);
            }
            break;
        }
        return 1;
    }
subMode:
    if (g_game->sub_game_mode == 5) {
        if (m_parent != NULL)
            m_parent->action(this, 0, 0, 0);
        g_game->set_game_mode(0, 5);
    }
    return 1;
}

// 0x887570
// Whether the program is in one of the modes 1 to 4 (the point and the keys
// are not read).
int RGE_Main_View::mouse_move_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4 || mode == 2)
        return 1;
    return 0;
}

// 0x8875a0
// A drag with the right button, in the program modes 1 to 4 with the
// option 10 set: while the view may scroll, a drag started (slot 54, mode 1,
// at the press's point) unless one is going or the player has a selection,
// then the drag moved to the point; otherwise the mouse let go, or the
// drag going ended (slot 56).
int RGE_Main_View::mouse_right_move_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if ((mode == 1 || mode == 3 || mode == 4 || mode == 2) && g_registryOptions->getNumberOption(10) != 0) {
        if (g_gameScreen->canTakeOrders()) {
            if (m_dragMode == 0) {
                if (m_player->m_selectionCount != 0)
                    return 0;
                release_mouse();
                beginDrag(1, m_mouseDownPosition.x, m_mouseDownPosition.y, control, shift);
            }
            dragTo(x, y);
            return 1;
        }
        if (m_dragMode == 0) {
            release_mouse();
            return 0;
        }
        endDrag();
    }
    return 0;
}

// 0x887660
// At 0x29: the objects near the point (slot 61: from the layer 10 to 0x1e
// with a selection level, else all), at most 59, an annex standing for its
// head building (a building's +0x1fc), the objects of class 15 first; the
// best by slot 53 (pickScore) among those the player sees (the map visible, slot 52,
// or the object's slot 64 giving 0xf), or, after `previous`, the next one
// seen (the first when `previous` was last).
// TODO(decomp): the class is read of the object of the entry at the
// front's place, not of the one moved; each pick is copied as 0x14 bytes
// into a table of 0xc-byte
// entries (the next entry's first eight bytes with it), and with `previous`
// last its screen place is read from the entry after the last; kept (the
// local table has one entry more than the executable's, for the copy's
// overrun).
char RGE_Main_View::pickUnderPoint(char level, unsigned char selectLevel, int x, int y, PickResult *found,
                                 RGE_Static_Object *previous, int seeAll)
{
    int unused[60];
    PickCandidate picks[60];
    RECT rect;
    short bestX = 0;
    short bestY = 0;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    if (level != 0x29) {
        if (level == 0x2a && pickUnderPoint(0x29, selectLevel, x, y, found, previous, 1) == '4')
            return '4';
        return pickAtPoint(0x28, selectLevel, x, y, found, previous);
    }
    found->x = 0;
    found->screenX = 0;
    found->screenY = 0;
    found->object = NULL;
    found->tile = NULL;
    found->y = 0;
    int count;
    if (selectLevel == 0)
        count = findObjectsNearPoint(x, y, 0, 0x28, 0xf, 4, 1);
    else
        count = findObjectsNearPoint(x, y, 10, 0x1e, 0xf, 4, 1);
    if (count == 0)
        return '2';
    if (count >= 0x3c)
        count = 0x3b;
    for (int i = 0; i < count; i++) {
        if (g_pickedObjects[i].id < 0)
            continue;
        RGE_Static_Object *object = static_cast<RGE_Static_Object *>(m_world->m_objects[g_pickedObjects[i].id]);
        if (object != NULL && object->m_master->m_masterType == 0x50
            && static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
            g_pickedObjects[i].id = static_cast<TRIBE_Building_Object *>(object)->m_headBuilding->m_id;
    }
    int front = 0;
    PickCandidate *back = &picks[count - 1];
    for (int i = count - 1; i >= 0; i--) {
        RGE_Static_Object *object;
        if (g_pickedObjects[i].id >= 0
            && (object = static_cast<RGE_Static_Object *>(m_world->m_objects[g_pickedObjects[front].id])) != NULL
            && object->m_master->m_objectClass == 0xf) {
            memcpy(&picks[front], &g_pickedObjects[i], 0x14);
            front++;
        } else {
            memcpy(back, &g_pickedObjects[i], 0x14);
            back--;
        }
    }
    RGE_Static_Object *best = NULL;
    if (previous != NULL) {
        int passed = 0;
        int i;
        for (i = 0; i < count; i++) {
            if (picks[i].id < 0)
                continue;
            RGE_Static_Object *object = static_cast<RGE_Static_Object *>(m_world->m_objects[picks[i].id]);
            if (object == NULL || object->m_state >= 7 || object->m_master->m_selectLevel < selectLevel)
                continue;
            if (pickScore(object, picks[i].pickClass) <= 0)
                continue;
            if (seeAll == 0 && m_map->m_mapVisibleFlag == 0 && alwaysSeen(object) == 0
                && object->get_visible(m_player) != 0xf)
                continue;
            if (object == previous) {
                passed = 1;
                continue;
            }
            if (passed) {
                best = object;
                bestX = picks[i].x + (short)rect.left;
                bestY = picks[i].y + (short)rect.top;
                break;
            }
            if (best == NULL) {
                best = object;
                bestX = picks[i].x + (short)rect.left;
                bestY = picks[i].y + (short)rect.top;
            }
        }
        if (passed && i == count && best == NULL) {
            best = previous;
            bestX = picks[i].x + (short)rect.left;
            bestY = picks[i].y + (short)rect.top;
        }
        if (best == NULL)
            return '2';
    } else {
        int bestScore = 0;
        for (int i = 0; i < count; i++) {
            unused[i] = 0;
            if (picks[i].id < 0)
                continue;
            RGE_Static_Object *object = static_cast<RGE_Static_Object *>(m_world->m_objects[picks[i].id]);
            if (object == NULL || object->m_state >= 7 || object->m_master->m_selectLevel < selectLevel)
                continue;
            if (seeAll == 0 && m_map->m_mapVisibleFlag == 0 && alwaysSeen(object) == 0
                && object->get_visible(m_player) != 0xf)
                continue;
            int score = pickScore(object, picks[i].pickClass);
            if (score > bestScore) {
                bestX = picks[i].x + (short)rect.left;
                bestY = picks[i].y + (short)rect.top;
                best = object;
                bestScore = score;
            }
        }
        if (best == NULL)
            return '2';
    }
    found->screenX = bestX;
    found->screenY = bestY;
    found->object = best;
    found->x = best->m_x;
    found->y = best->m_y;
    return '4';
}

// 0x887c20
// TODO(decomp): as in 0x887660, the class is read of the object of the
// entry at the front's place, not of the one moved, and each pick is copied
// as 0x14 bytes into a table of 0xc-byte entries (at most 59 of them, so
// the copy stays inside the table); kept.
// 0.885: the calls, their arguments, the tests and the stores match in
// order; the compiler evaluates the tasks' first argument (the unit) at
// another place among the others, and keeps other frame slots.
// The flags' clearing loop with an unsigned index (count is a pick
// count, 0 to 0x3b): 0.897.
RGE_Static_Object *RGE_Main_View::findSelectionTarget(int x, int y, int *taskFlag, short actionType, int scoreOnly,
                                           RGE_Master_Static_Object *master, RGE_Static_Object *actor, int mode)
{
    int flags[60];
    int scores[60];
    RGE_Static_Object **selection = NULL;
    short selected;
    PickCandidate picks[60];
    if (taskFlag != NULL)
        *taskFlag = 0;
    int count = findObjectsNearPoint(x, y, 10, 0x1e, 0xf, 4, 1);
    if (count == 0)
        return NULL;
    if (count >= 0x3c)
        count = 0x3b;
    int front = 0;
    PickCandidate *back = &picks[count - 1];
    for (int i = count - 1; i >= 0; i--) {
        RGE_Static_Object *object;
        if (g_pickedObjects[i].id >= 0
            && (object = static_cast<RGE_Static_Object *>(m_world->m_objects[g_pickedObjects[front].id])) != NULL
            && object->m_master->m_objectClass == 0xf) {
            memcpy(&picks[front], &g_pickedObjects[i], 0x14);
            front++;
        } else {
            memcpy(back, &g_pickedObjects[i], 0x14);
            back--;
        }
    }
    if (master != NULL)
        selected = 1;
    else if (!m_player->findSelectedObjects(&selection, &selected, -1, -1, -1, -1, 0, 0, 0))
        return NULL;
    for (int i = 0; i < count; i++)
        scores[i] = 0;
    for (unsigned int i = 0; i < count; i++)
        flags[i] = 0;
    for (int unit = 0; unit < selected; unit++) {
        RGE_Master_Action_Object *kind = static_cast<RGE_Master_Action_Object *>(
            master != NULL ? master : selection[unit]->m_master);
        for (int i = 0; i < count; i++) {
            if (picks[i].id < 0)
                continue;
            RGE_Static_Object *target = static_cast<RGE_Static_Object *>(m_world->m_objects[picks[i].id]);
            if (target == NULL || target->m_state >= 7)
                continue;
            if (scoreOnly) {
                scores[i] += pickScore(target, picks[i].pickClass);
                continue;
            }
            RGE_Task *task = kind->m_tasks->findTask(actor != NULL ? actor : selection[unit], kind, target, 0, 0, 0,
                                                     actionType, mode);
            if (task != NULL && (actionType == -1 || task->m_actionType == actionType)) {
                scores[i] += pickScore(target, picks[i].pickClass);
                if (kind->m_tasks->vfunc_2(task))
                    flags[i] = 1;
                continue;
            }
            if (kind->m_taskSwapGroup == 0)
                continue;
            for (int m = 0; m < m_player->m_masterObjectCount; m++) {
                RGE_Master_Action_Object *other =
                    static_cast<RGE_Master_Action_Object *>(m_player->m_masterObjects[m]);
                if (other == NULL || other->m_objectClass != kind->m_objectClass || other->m_masterType != kind->m_masterType
                    || other->m_taskSwapGroup != kind->m_taskSwapGroup)
                    continue;
                RGE_Task *swapped = other->m_tasks->findTask(actor == NULL ? selection[unit] : actor, other, target,
                                                            0, 0, 0, actionType, 0);
                if (swapped != NULL && (actionType == -1 || swapped->m_actionType == actionType)) {
                    scores[i] += pickScore(target, picks[i].pickClass);
                    if (other->m_tasks->vfunc_2(swapped))
                        flags[i] = 1;
                    break;
                }
            }
        }
    }
    int bestScore = 0;
    RGE_Static_Object *best = NULL;
    for (int i = 0; i < count; i++) {
        if (scores[i] > bestScore) {
            best = static_cast<RGE_Static_Object *>(m_world->m_objects[picks[i].id]);
            if (taskFlag != NULL)
                *taskFlag = flags[i];
            bestScore = scores[i];
        }
    }
    return best;
}

// 0x8881a0
void RGE_Main_View::releaseFollowedObjects()
{
    for (int i = 0; i < 10; i++) {
        SpriteParticle *object = m_followed[i];
        if (object != NULL && (object->m_flags & 4) != 0 && object->m_sprite != NULL
            && object->m_sprite->m_id == m_followedKind[i]) {
            m_world->m_particleSystem->removeEntry(object);
            m_followed[i] = NULL;
        }
    }
    m_nextFollowed = 0;
}

// 0x888200
// The flashing objects of a kind (ObjectFlash's +0x10) brought to their
// end: each one's start moved back by its duration.
void RGE_Main_View::endFlashes(int kind)
{
    for (int i = 0; i < m_flashCapacity; i++) {
        if (m_flashes[i].active == 1
            && m_flashes[i].bits == kind)
            m_flashes[i].start -= m_flashes[i].duration;
    }
}

// 0x888250
void RGE_Main_View::followObjects()
{
    if (m_world == NULL || m_world->m_particleSystem == NULL)
        return;
    for (SpriteParticle *object = m_world->m_particleSystem->findParticle(NULL, 0xb92); object != NULL;
         object = m_world->m_particleSystem->findParticle(object, 0xb92)) {
        m_followed[m_nextFollowed] = object;
        m_followedKind[m_nextFollowed] = 0xb92;
        m_nextFollowed++;
        if (m_nextFollowed == 10)
            m_nextFollowed = 0;
    }
}

// 0x8882e0
void RGE_Main_View::setKeyScrolling(int scrolling)
{
    if (scrolling != m_keyScrolling)
        m_keyScrolling = scrolling;
}

// 0x888300
void RGE_Main_View::setScrolling(int scrolling)
{
    if (scrolling != m_scrolling)
        m_scrolling = scrolling;
}

// 0x888320
void RGE_Main_View::setScrollX(int way)
{
    m_scrollX = way;
}

// 0x888330
void RGE_Main_View::setScrollY(int way)
{
    m_scrollY = way;
}

// 0x888340
// RGE_View's: a drag begun.
int RGE_Main_View::beginDrag(int mode, int x, int y, int control, int shift)
{
    return RGE_View::beginDrag(mode, x, y, control, shift);
}

// 0x888350
// The view placed; when the game's +0xcc changed since the last time, the
// view keeps it and sets its +0x434 (slot 62, 0x884d30, reads it).
// TODO(decomp): what the game's +0xcc and the view's +0x434 mean is not
// known.
void RGE_Main_View::place_view()
{
    RGE_View::place_view();
    if (g_game->placed_master_id != m_lastPlacedMasterId) {
        m_lastPlacedMasterId = g_game->placed_master_id;
        m_randomPlacedFacing = true;
    }
}

// The writers of a zone map's save (game/zonemap.cpp, 0x88a6f0) that the
// executable keeps at the end of this file's span: from the templates of
// engine/serialize/streamserializer.h.

// 0x888380
// 0.967, as int's instance 0x4323d0: the template's exception states for
// the write's temporary are numbered otherwise, layout only.
template
Result SWrite<short>(const char *file, int line, const char *expression, Stream *stream, const short *value);

// 0x888460
template
Result WriteArray<short>(const char *file, int line, const char *expression, Stream *stream,
                         const short *pElements, unsigned int count);

// 0x888600
template
Result WriteArray<int>(const char *file, int line, const char *expression, Stream *stream, const int *pElements,
                       unsigned int count);

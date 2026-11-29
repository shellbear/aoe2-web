// tribepanelobject.cpp: the panel of the selected object
// (tribepanelobject.h).
//
// Original path: not known (provisional). The file lies at 0x713910 to
// about 0x719a80; the functions are in address order.

// vsprintf, as the original calls it.
#define _CRT_SECURE_NO_WARNINGS

#include "game/ui/tribepanelobject.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "colortable.h"
#include "comb_obj.h"
#include "engine/core/strformat.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/uicolor.h"
#include "engine/core/timesystem.h"
#include "game/settings/gameoptions.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "tcommand.h"
#include "ucs2utf8.h"
#include "map.h"
#include "game/baseworld.h"
#include "game/world.h"
#include "techtree.h"
#include "game/dlc/civilization.h"
#include "group.h"
#include "obj_list.h"
#include "t_c_obj.h"
#include "tmasterobject.h"
#include "Decomp/Placeholders.h"

#include "engine/filesystem/storagepoint.h"
#include "engine/render/shape.h"
#include "engine/ui/font.h"
#include "engine/ui/panelposition.h"
#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/action.h"
#include "game/ai/unitaimodule.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "masterobject.h"
#include "move_obj.h"
#include "t_b_obj.h"
#include "victoryconditions.h"
#include "stat_obj.h"
#include "keptoutofline.h"

// Defined here.

// The key of the infinity symbol's text in the string tables (0xaae3d8).
const char *s_infinitySymbolKey = "INFINITY_SYMBOL";

// The formatting into a buffer the executable expands, with a size of 0x1000
// whatever the buffer's (as game/ui/gamescreen.cpp's).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return FormatToBuffer(buffer, 0x1000, format, 3, arguments);
}

// A temporary's address (the executable draws each of the texts below in a
// temporary context of the device context, which lives to the end of the
// statement; standard C++ does not let the address of a temporary be taken).
static inline ui::DrawContext *temporary(ui::DrawContext &&context)
{
    return &context;
}

// A text drawn at a place of a device context (where the old code had
// TextOut).
static __forceinline void textOut(HDC dc, int x, int y, const char *text, unsigned int length)
{
    DrawString(temporary(ui::DrawContext(dc)), text, length, ui::Position(x, y));
}

// 0x713910
// The victory numbers cleared with
// memset, the executable's inline fill (0.962).
TRIBE_Panel_Object::TRIBE_Panel_Object(TDrawArea *area, Panel *parent, const ui::Font *font, ref_ptr<TShape> buttons,
                                       ref_ptr<TShape> units, ref_ptr<TShape> *buildings, WorldPlayer *player)
    : Panel(parent, PanelPosition()), m_font(font)
{
    m_healthShape = NULL;
    m_itemShape = NULL;
    m_unitShape = units;
    m_buildingShapes = buildings;
    m_buttonShape = buttons;
    m_sundialShape = NULL;
    m_haloShape = NULL;
    m_shownHeldAttribute = -1;
    unk_0xc30 = 0;
    m_shownAttack = 0;
    m_shownRange = 0;
    m_shownReloadTime = 0;
    unk_0xc40 = 0;
    m_shownProgressPercent = 0;
    m_player = NULL;
    m_object = NULL;
    m_shownObjectId = -1;
    m_lastUpdate = 0;
    m_updateInterval = 500;
    m_mode = 1;
    m_shownMaster = NULL;
    m_shownHeldAmount = 0;
    m_shownBuildingState = 0;
    m_shownBuiltPercent = 0;
    m_shownHitPoints = 0;
    unk_0xc46[0] = '\0';
    m_shownFrame = '\0';
    m_shownFacing = 0;
    m_shownLineOfSight = 0;
    m_shownPopulation = 0;
    m_shownPopulationHeadroom = 0;
    m_shownGroups = 0;
    m_shownOwner = NULL;
    m_shownIsIdle = 0;
    m_shownFoodLeft = 0;
    unk_0xcf4 = 0;
    m_shownUnqueuedCount = 0;
    m_shownQueueWaitReason = -1;
    m_shownUnitGroupId = -1;
    m_shownStone = 0;
    m_shownObjectClass = -1;
    m_shownGateLocked = 0;
    memset(unk_0xccc, 0, 9 * sizeof(unk_0xccc[0]));
    for (int i = 0; i < 61; i++)
        m_entries[i].m_used = false;
    m_pressedInside = 0;
    m_pressedEntry = -1;
    setPlayer(player);
    m_healthShape = TShape::Load("health.shp", 50745, StoragePoint::SLP);
    m_itemShape = TShape::Load("itemicon.shp", 50731, StoragePoint::SLP);
    m_sundialShape = TShape::Load("sundial.shp", 50764, StoragePoint::SLP);
    m_haloShape = TShape::Load("unithalo.shp", 53003, StoragePoint::SLP);
    m_itemCount = 0;
    m_pictureDrawn = 0;
}

// 0x713da0, 0x713ea0 (deleting)
// The destructor is the compiler's, left implicit (no declaration in the
// class): the executable's has no virtual table store, which an empty one
// declared gives (0.99; exact implicit). The compiler emits it
// out of line, as the executable has it, for the deleting one's call.
KEPT_OUT_OF_LINE_CALLED(TRIBE_Panel_Object::~TRIBE_Panel_Object);

// 0x713ed0
void TRIBE_Panel_Object::releaseLostEntry()
{
    if (m_pressedEntry != -1 && !m_entries[m_pressedEntry].m_used) {
        m_pressedEntry = -1;
        release_mouse();
    }
}

// 0x713f00
// Every exception state matches the executable's; the gap is
// elsewhere (not chased further).
// The shown object found again by its number; then by the mode and the
// selection: the players' victory numbers (mode 2), the selected group's
// icons (more than one selected), or the one object: what its building
// does or trains, its queue or buttons, its picture (its master's icon,
// a building's by its owner's culture and its angle, in the owner's
// colour) and halo, its bar of hit points; its name (with its number in
// the developer's mode; a relic's text for a monastery that holds one),
// its owner's civilization and name and whether the player is allied,
// neutral (red) or an enemy, its hit points; the developer's numbers; then
// the lines of numbers by the kind of unit (draw_item): what a dock,
// market or the like trades (task 0x7c/0x7d), attack, armours, range,
// what it carries or holds, how many it garrisons; a building's progress,
// arrows, a farm's food, a trade unit's gold from a foreign market.
// TODO(decomp): the comparisons of the object's state with 0 and then 2
// (both kept as the executable makes them), and the dock's held kind 9
// that its own test excludes, are translated as they are.
// 0.87: the calls, their arguments, the tests and the stores follow the
// executable's; the rest is its frame (it shares stack slots between the
// blocks' locals) and its block order (two attempts made: the texts' context
// as a temporary, the out-number as an int read as a short).
// `queueShown` declared at its block's top (declup.py;
// 0.875).
void TRIBE_Panel_Object::draw()
{
    TRIBE_Building_Object *building = NULL;
    int unit = 0;
    int count = 0;
    int kind = 0;
    if (m_shownObjectId == -1)
        m_object = NULL;
    else if (m_player != NULL) {
        m_object = m_player->m_world->getObject(m_shownObjectId);
        if (m_object == NULL)
            m_shownObjectId = -1;
    } else
        m_object = NULL;
    m_itemCount = 0;
    m_pictureDrawn = 0;
    for (int i = 0; i < 61; i++)
        m_entries[i].m_used = false;
    if (m_mode == 2) {
        draw_scores();
    } else if (m_object != NULL) {
        if (m_player->m_selectionCount > 1) {
            draw_group();
        } else {
            int queueShown = 0;
            int task = -1;
            char busy = 0;
            char training = 0;
            if (m_object->m_master->m_masterType == 80) {
                building = static_cast<TRIBE_Building_Object *>(m_object);
                if (m_object->m_owner == m_player) {
                    building->getCurrentActivity(reinterpret_cast<short *>(&task), reinterpret_cast<short *>(&unit),
                                        reinterpret_cast<short *>(&count), 0, 0);
                    if ((short)task == 0x67 || (short)task == 0x66 || (short)task == 0x7b || (short)task == 0x7c ||
                        (short)task == 0x7d) {
                        if ((short)task == 0x66)
                            training = 1;
                        busy = 1;
                    } else {
                        busy = (char)building->getTrainingProgress(reinterpret_cast<short *>(&unit),
                                                            reinterpret_cast<short *>(&count));
                        if (busy) {
                            task = 0x66;
                            training = 1;
                        }
                    }
                }
            }
            RGE_Static_Object *object = m_object;
            int constructing = 0;
            if (object->m_master->m_masterType == 80 && !busy)
                constructing = object->m_state == 0;
            int showQueue = 0;
            short id;
            if (object->getCarriedCount() > 0 && (id = m_object->m_master->m_id, id != 0x1c0) && id != 0x222)
                showQueue = 1;
            else if (m_object->m_master->m_id == 0x44 && m_object->m_state == 2 && m_object->m_owner == m_player &&
                     m_player->getFarmQueueCount() > 0)
                showQueue = 1;
            if (busy) {
                if (training)
                    draw_training((short)count);
                else
                    draw_research((short)task, (short)unit, (short)count);
            }
            if (showQueue)
                queueShown = draw_garrison(busy);

            if (m_renderArea->Lock("tpnl_obj::draw") != NULL) {
                RGE_Master_Static_Object *master = m_object->m_master;
                int frame = (unsigned short)master->m_iconId;
                if ((short)frame == -1) {
                    draw_picture(NULL, -1, m_rect.x + 0x12, m_rect.y + 0x18, 0x24, 0x24, 1);
                } else {
                    TShape *shape;
                    int offset = 0;
                    if (master->m_unitLevel == 2 || master->m_unitLevel == 10) {
                        offset = 1;
                        frame = (unsigned short)(frame +
                                                 static_cast<TRIBE_Master_Building_Object *>(master)->m_graphicsAngle);
                        shape = m_buildingShapes[static_cast<TRIBE_Building_Object *>(m_object)->m_culture].pointer;
                    } else
                        shape = m_unitShape.pointer;
                    RGE_Color_Table *color = m_object->m_owner->m_displayColor;
                    if (color != NULL)
                        g_shapeDrawOptions.m_playerColor = (unsigned char)color->m_playerColorBase;
                    draw_picture(shape, (short)frame, offset + m_rect.x + 0x11, m_rect.y + 0x17 + offset, 0x24, 0x24, 1);
                }
                if (m_haloShape.pointer != NULL)
                    m_haloShape.pointer->shape_draw(m_renderArea, m_rect.x + 0xf, m_rect.y + 0x15, 0, NULL,
                                                    &g_shapeDrawOptions);
                m_pictureDrawn = 1;
                m_renderArea->Unlock("tpnl_obj::draw");
                ui::DrawContext context(m_renderArea);
                RGE_Master_Static_Object *shown = m_object->m_master;
                if ((shown->m_selectionEffect & 2) == 0) {
                    int hitPoints = (int)m_object->m_hitPoints;
                    int maximum = shown->m_hitPoints;
                    if (hitPoints > 0 && maximum > 0) {
                        HealthBarDrawable bar(hitPoints, maximum);
                        bar.Draw(&context, ui::Rect(m_rect.x + 0xf, m_rect.y + 0x3d, 0x28, 4));
                    }
                }
            }

            if (m_renderArea->AcquireDC("tpnl_obj::draw") != NULL) {
                SetBkMode(m_renderArea->m_dc, TRANSPARENT);
                SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
                HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, m_font.pointer->m_font);
                char name[100];
                int nameId = m_object->m_master->m_nameStringId;
                if (nameId < 1)
                    name[0] = '\0';
                else
                    g_game->get_string(nameId, name, 100);
                if (name[0] == '\0')
                    CopyText(name, m_object->m_master->m_name.cString());
                char text[200];
                text[0] = '\0';
                if (g_game->m_showObjectIds != 0)
                    formatText(text, "%d-%s", (long)m_object->m_id, name);
                else if (m_object->m_master->m_objectClass == 0x27 && m_object->isGateLocked() != 0)
                    formatMessage(text, get_text(0x5081), name);
                else
                    formatText(text, "%s", name);
                textOut(m_renderArea->m_dc, m_rect.x + 0xf, m_rect.y + 4, text, strlen(text));
                if (g_game->m_showObjectIds == 0) {
                    WorldPlayerBase *owner = m_object->m_owner;
                    if (owner->m_index != 0 && queueShown == 0 &&
                        (owner != m_player || (!busy && constructing == 0))) {
                        g_game->getTypedStringWithValue(0x69, owner->m_civilization.pointer->m_id, 0, name, 100);
                        textOut(m_renderArea->m_dc, m_rect.x + 0x96, m_rect.y + 0x22, name, strlen(name));
                        formatMessage(name, "%s", m_object->m_owner->getName(0).cString());
                        textOut(m_renderArea->m_dc, m_rect.x + 0x96, m_rect.y + 0x36, name, strlen(name));
                        owner = m_object->m_owner;
                        if (owner != m_player) {
                            if (m_player->isAllyOf(owner)) {
                                get_string(0x267d, name, 100);
                                textOut(m_renderArea->m_dc, m_rect.x + 0x96, m_rect.y + 0x4a, name, strlen(name));
                            } else if (m_player->isNeutralOf(m_object->m_owner)) {
                                get_string(0x267e, name, 100);
                                textOut(m_renderArea->m_dc, m_rect.x + 0x95, m_rect.y + 0x4b, name, strlen(name));
                                SetTextColor(m_renderArea->m_dc, ui::Color(0xff0000, false).ToColorRef());
                                textOut(m_renderArea->m_dc, m_rect.x + 0x96, m_rect.y + 0x4a, name, strlen(name));
                                SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
                            } else {
                                get_string(0x267f, name, 100);
                                textOut(m_renderArea->m_dc, m_rect.x + 0x95, m_rect.y + 0x4b, name, strlen(name));
                                SetTextColor(m_renderArea->m_dc, ui::Color(0xff0000, false).ToColorRef());
                                textOut(m_renderArea->m_dc, m_rect.x + 0x96, m_rect.y + 0x4a, name, strlen(name));
                                SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
                            }
                        }
                    }
                }
                if (m_object->m_hitPoints > 0.0f) {
                    SelectObject(m_renderArea->m_dc, g_fontManager->GetFont(6)->m_font);
                    formatText(name, "%d/%d", (int)m_object->m_hitPoints, (int)m_object->m_master->m_hitPoints);
                    textOut(m_renderArea->m_dc, m_rect.x + 0x39, m_rect.y + 0x38, name, strlen(name));
                }
                SelectObject(m_renderArea->m_dc, oldFont);
                SelectClipRgn(m_renderArea->m_dc, NULL);
                m_renderArea->ReleaseDC("tpnl_obj::draw");
            }

            int line = 0;
            short full;
            short base;
            float range;
            float rangeBase;
            if (g_game->m_showObjectIds != 0) {
                RGE_Master_Static_Object *master = m_object->m_master;
                if (g_game->game_mode == 0x14) {
                    drawDebugValue(0, "angl", static_cast<RGE_Moving_Object *>(m_object)->m_facing);
                    line = 1;
                    RGE_Static_Object *center =
                        m_object->m_owner->m_objects->findObject(0x6d, -1.0f, -1.0f, 0, 2, NULL);
                    if (center != NULL) {
                        drawDebugValue(1, "to_a", static_cast<RGE_Moving_Object *>(m_object)
                                                      ->facetsToward(center, center->m_x, center->m_y));
                        line = 2;
                    }
                } else if (g_game->game_mode == 0x12) {
                    drawDebugValue(0, "x", m_object->m_x);
                    drawDebugValue(1, "y", m_object->m_y);
                    drawDebugValue(2, "radx", m_object->m_master->m_radiusX);
                    drawDebugValue(3, "rady", m_object->m_master->m_radiusY);
                    drawDebugValue(4, "radz", m_object->m_master->m_radiusZ);
                    line = 5;
                } else {
                    RGE_Master_Action_Object *action = static_cast<RGE_Master_Action_Object *>(master);
                    if (master->m_unitLevel == 3 || master->m_objectClass == 0x15 || master->m_objectClass == 0x13 ||
                        master->m_objectClass == 2) {
                        drawDebugValue(0, "rate", action->m_workRate);
                        drawDebugValue(1, "cary", (float)master->m_attributeMaxAmount);
                        drawDebugValue(2, "spd", action->m_speed);
                        static_cast<RGE_Combat_Object *>(m_object)->getAttack(reinterpret_cast<short *>(&kind), &base);
                        drawDebugValue(3, "atak", (float)(short)kind);
                        static_cast<RGE_Combat_Object *>(m_object)->getDisplayedReloadTime(&range, &rangeBase);
                        drawDebugValue(4, "aspd", range);
                        drawDebugValue(5, "los", m_object->m_master->m_lineOfSight);
                        releaseLostEntry();
                        return;
                    }
                    if (master->m_masterType >= 70) {
                        if (m_object->m_unitGroupId != -1) {
                            BUnitGroup *group = g_game->world->getUnitGroup(m_object->m_unitGroupId);
                            if (group != NULL) {
                                drawDebugText(0, "Group %d", group->m_number);
                                line = 1;
                            }
                        }
                        drawDebugValue(line, "rate", action->m_workRate);
                        line++;
                        drawDebugValue(line, "spd", action->m_speed);
                        line++;
                        static_cast<RGE_Combat_Object *>(m_object)->getAttack(reinterpret_cast<short *>(&kind), &base);
                        drawDebugValue(line, "atak", (float)(short)kind);
                        line++;
                        static_cast<RGE_Combat_Object *>(m_object)->getDisplayedReloadTime(&range, &rangeBase);
                        drawDebugValue(line, "aspd", range);
                        line++;
                        static_cast<RGE_Combat_Object *>(m_object)->getMeleeArmor(reinterpret_cast<short *>(&kind), &base);
                        drawDebugValue(line, "armr", (float)(short)kind);
                        line++;
                        static_cast<TRIBE_Combat_Object *>(m_object)->getPierceArmor(reinterpret_cast<short *>(&kind), &base);
                        drawDebugValue(line, "pier", (float)(short)kind);
                        drawDebugValue(line + 1, "los", m_object->m_master->m_lineOfSight);
                        releaseLostEntry();
                        return;
                    }
                }
            }

            RGE_Static_Object *shown = m_object;
            RGE_Master_Static_Object *master = shown->m_master;
            unsigned char level = master->m_unitLevel;
            if (level == 3 || level == 9 || level == 4 || level == 5 || level == 6 || level == 7 || level == 12) {
                TRIBE_Combat_Object *combat = static_cast<TRIBE_Combat_Object *>(shown);
                if (master->m_objectClass == 0x36 || master->m_objectClass == 0x33 || master->m_id == 0x118 ||
                    master->m_id == 0x1df) {
                    combat->getCurrentActivity(reinterpret_cast<short *>(&task), reinterpret_cast<short *>(&unit),
                                      reinterpret_cast<short *>(&count), 0, 0);
                    if ((short)task == 0x7c || (short)task == 0x7d) {
                        draw_item(line, 9, 3, (short)count, 0, 0, 0, ((short)task != 0x7c) + 0xa426);
                        line++;
                    }
                }
                level = m_object->m_master->m_unitLevel;
                if (level == 3 || level == 4 || level == 7) {
                    static_cast<RGE_Combat_Object *>(m_object)->getAttack(reinterpret_cast<short *>(&kind), &base);
                    draw_item(line, 7, 1, base, (short)kind, 0, 0, 0xa428);
                    line++;
                }
                static_cast<RGE_Combat_Object *>(m_object)->getMeleeArmor(reinterpret_cast<short *>(&kind), &base);
                short pierce;
                short pierceBase;
                static_cast<TRIBE_Combat_Object *>(m_object)->getPierceArmor(&pierce, &pierceBase);
                if ((short)kind > 0 || pierce > 0 || m_object->m_master->m_unitLevel == 4 ||
                    m_object->m_master->m_unitLevel == 6 || m_object->m_master->m_unitLevel == 7) {
                    draw_item(line, 8, 4, base, (short)kind, pierceBase, pierce, 0xa429);
                    line++;
                }
                master = m_object->m_master;
                level = master->m_unitLevel;
                if ((level == 4 || level == 6 || level == 7) && master->m_objectClass != 0x35) {
                    static_cast<RGE_Combat_Object *>(m_object)->getRange(&range, &rangeBase);
                    if (range > 0.99f) {
                        draw_item(line, 6, 1, (int)rangeBase, (int)range, 0, 0, 0xa42a);
                        line++;
                    }
                }
                shown = m_object;
                if (shown->m_master->m_unitLevel == 6 || shown->m_master->m_objectClass == 0x35) {
                    draw_item(line, 9, 3, (int)(shown->m_heldAmount + 0.5f), 0, 0, 0, 0xa42b);
                    shown = m_object;
                    line++;
                }
                if (shown->m_owner == m_player) {
                    master = shown->m_master;
                    if (master->m_traits & 1) {
                        draw_item(line, 4, 2, shown->getCarriedCount(), master->m_garrisonCapacity, 0, 0, 0xa42c);
                    } else if (master->m_unitLevel == 9) {
                        if (shown->m_heldAttribute == 0x11 || shown->m_heldAttribute == 0)
                            kind = (unsigned short)(int)(shown->m_heldAmount + 0.5f);
                        else
                            kind = 0;
                        draw_item(line, 2, 0, (short)kind, 0, 0, 0, 0xa42d);
                    } else if (master->m_unitLevel == 5) {
                        int help;
                        int icon;
                        if (shown->m_heldAmount > 0.0f) {
                            kind = 3;
                            help = 0xa42e;
                            icon = 3;
                        } else {
                            switch (shown->m_heldAttribute) {
                            case 0:
                            case 15:
                            case 16:
                            case 17:
                                kind = 2;
                                icon = 2;
                                help = -1;
                                break;
                            case 1:
                                icon = 0;
                                kind = 0;
                                help = -1;
                                break;
                            case 2:
                                kind = 1;
                                icon = 1;
                                help = -1;
                                break;
                            case 3:
                                kind = 3;
                                help = 0xa42e;
                                icon = 3;
                                break;
                            case 9:
                                kind = 5;
                                help = 0xa42f;
                                icon = 5;
                                break;
                            case 0x38:
                                kind = 3;
                                icon = 3;
                                help = -1;
                                break;
                            default:
                                kind = -1;
                                releaseLostEntry();
                                return;
                            }
                        }
                        draw_item(line, icon, 0, (int)(shown->m_heldAmount + 0.5f), 0, 0, 0, help);
                    } else if ((int)(shown->m_heldAmount + 0.5f) >= 1) {
                        int help = -1;
                        short type = master->m_objectClass;
                        int icon;
                        switch (m_object->m_heldAttribute) {
                        case 0:
                        case 15:
                        case 16:
                        case 17:
                            kind = 2;
                            icon = 2;
                            help = (type != 4) * 4 + 0xa430;
                            break;
                        case 1:
                            kind = 0;
                            icon = 0;
                            help = (type != 4) * 4 + 0xa431;
                            break;
                        case 2:
                            kind = 1;
                            icon = 1;
                            help = (type != 4) * 4 + 0xa433;
                            break;
                        case 3:
                            kind = 3;
                            icon = 3;
                            help = (type != 4) * 4 + 0xa432;
                            break;
                        case 9:
                            kind = 5;
                            icon = 5;
                            break;
                        case 0x38:
                            kind = 3;
                            icon = 3;
                            break;
                        case 0x39:
                            kind = 4;
                            icon = 4;
                            break;
                        default:
                            kind = -1;
                            releaseLostEntry();
                            return;
                        }
                        draw_item(line, icon, 0, (int)(m_object->m_heldAmount + 0.5f), 0, 0, 0, help);
                    }
                }
            } else if (level == 1) {
                if (master->m_objectClass == 0x28) {
                    TRIBE_Combat_Object *holder = static_cast<TRIBE_Combat_Object *>(shown);
                    for (int i = 0; i < 6; i++) {
                        if (holder->m_counters[i] > 0) {
                            switch (i) {
                            case 0:
                            case 2:
                                kind = 1;
                                break;
                            case 1:
                                kind = 0;
                                break;
                            case 3:
                                kind = 3;
                                break;
                            case 4:
                                kind = 2;
                                break;
                            }
                            draw_item(line, (short)kind, 0, holder->m_counters[i], 0, 0, 0, -2);
                            line++;
                        }
                    }
                } else {
                    int help = -2;
                    int icon;
                    switch (shown->m_heldAttribute) {
                    case 0:
                    case 15:
                    case 16:
                    case 17:
                        kind = 2;
                        help = 0xa434;
                        icon = 2;
                        break;
                    case 1:
                        help = 0xa435;
                        icon = 0;
                        break;
                    case 2:
                        kind = 1;
                        help = 0xa437;
                        icon = 1;
                        break;
                    case 3:
                        kind = 3;
                        help = 0xa436;
                        icon = 3;
                        break;
                    case 9:
                        kind = 5;
                        icon = 5;
                        break;
                    case 0x38:
                        kind = 3;
                        icon = 3;
                        break;
                    default:
                        kind = -1;
                        releaseLostEntry();
                        return;
                    }
                    draw_item(line, icon, 0, (int)(shown->m_heldAmount + 0.5f), 0, 0, 0, help);
                }
            } else if (level == 2 || level == 10 || level == 8) {
                if (master->m_masterType == 80) {
                    if (shown->m_owner == m_player && !busy && building->m_state == 0) {
                        draw_research(0x65, building->m_master->m_id, building->getBuiltPercent());
                        shown = m_object;
                    }
                    if (shown->m_owner == m_player && building->m_state != 0 && shown->m_master->m_garrisonCapacity != 0) {
                        draw_item(line, 4, 2, shown->getCarriedCount(), shown->m_master->m_garrisonCapacity, 0, 0, 0xa42c);
                        shown = m_object;
                        line++;
                    }
                    if (shown->m_state != 0) {
                        building->getAttack(reinterpret_cast<short *>(&kind), &base);
                        if ((short)kind > 0) {
                            draw_item(line, 7, 5, base, (short)kind, building->getExtraArrowCount(), 0, 0xa439);
                            line++;
                        }
                        building->getRange(&range, &rangeBase);
                        if ((int)range > 0) {
                            draw_item(line, 6, 1, (int)rangeBase, (int)range, 0, 0, 0xa42a);
                            line++;
                        }
                        short id = m_object->m_master->m_id;
                        if (FUN_004aa9c0(id) || id == 199) {
                            RGE_Action *action = building->m_actions->getAction();
                            if (action != NULL) {
                                float amount = m_object->m_heldAmount + action->m_timer + 0.5f;
                                draw_item(line, 2, amount < 2147483648.0f ? 0 : 7, (int)amount, 0, 0, 0, 0xa434);
                                line++;
                            }
                        }
                    }
                }
                shown = m_object;
                if (shown->m_state != 0 && shown->m_state == 2) {
                    int showHeld;
                    if (shown->m_owner == m_player && !busy) {
                        short id = shown->m_master->m_id;
                        if (id == 0x2d)
                            goto trade;
                        showHeld = !(FUN_004aa9c0(id) || id == 199) && shown->m_heldAttribute != -1 &&
                                   (int)shown->m_heldAmount > 0;
                    } else
                        showHeld = 0;
                    if (showHeld) {
                        if (shown->m_master->m_id == 0x2d)
                            kind = 9;
                        else
                            kind = shown->m_heldAttribute;
                        int help;
                        int icon;
                        switch (shown->m_heldAttribute) {
                        case 0:
                        case 15:
                        case 16:
                        case 17:
                            kind = 2;
                            help = 0xa434;
                            icon = 2;
                            break;
                        case 1:
                            kind = 0;
                            help = 0xa435;
                            icon = 0;
                            break;
                        case 2:
                            kind = 1;
                            help = 0xa437;
                            icon = 1;
                            break;
                        case 3:
                            kind = 3;
                            help = 0xa436;
                            icon = 3;
                            break;
                        case 9:
                            kind = 5;
                            icon = 5;
                            help = -2;
                            break;
                        case 0x38:
                            kind = 3;
                            icon = 3;
                            help = -2;
                            break;
                        default:
                            kind = -1;
                            goto trade;
                        }
                        draw_item(line, icon, 0, (int)(shown->m_heldAmount + 0.5f), 0, 0, 0, help);
                        shown = m_object;
                        line++;
                    }
                trade:
                    if (shown->m_owner != m_player &&
                        (shown->m_master->m_id == 0x2d || shown->m_master->m_id == 0x54))
                        draw_item(line, 3, 0, g_game->getViewedPlayer()->getTradeProfit(shown), 0, 0, 0, 0xa438);
                }
            }
        }
    }
    releaseLostEntry();
}

// 0x715c00
void TRIBE_Panel_Object::draw_picture(TShape *shape, short frame, int x, int y, int width, int height, char fill)
{
    RECT panel;
    SetRect(&panel, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    int right = x + width - 1;
    int bottom = y + height - 1;
    m_renderArea->SetClipRect(x, y, right, bottom);
    if (fill)
        m_renderArea->FillRect(x, y, right, bottom, 0);
    if (shape != NULL && frame != -1)
        shape->shape_draw(m_renderArea, x, y, frame, NULL, &g_shapeDrawOptions);
    m_renderArea->SetClipRect(&panel);
}

// 0x715cd0
// The row test `count <= perRow` first (ifflip).
// The several kinds' help as a ternary over the two ids, the
// executable's neg/sbb/add: 0.927.
// The buttons fill rows of `perRow` from the right end of the last row
// back (perRow widened, and the buttons drawn closer, when they do not
// fit); past the most a row's or three rows' room holds, the first ones are
// left out (none of the farms). A unit inside that is a combat unit with
// +0x1a8 set is not shown. The help text: the farms', one unit's, several
// of one kind's, or several kinds' (unit levels other than 3).
// TODO(decomp): a NULL unit is tested for after it was skipped, and three
// rows' room is tested whatever the rows (both as the executable does).
// 0.90: the calls and the tests follow the executable's; the difference is
// register and frame layout.
int TRIBE_Panel_Object::draw_garrison(int busy)
{
    RGE_Static_Object *object = m_object;
    int count = 0;
    float spacing = 41.0f;
    int perRow = (m_rect.width >= 0x136) * 2 + 4;
    int skip = 0;
    if (object->m_owner != m_player) {
        if (object->m_carried != NULL) {
            int inside = object->m_carried->m_count;
            for (int i = 0; i < inside; i++) {
                RGE_Static_Object *unit = m_object->m_carried->m_objects[i];
                if (unit->m_owner == m_player ||
                    (unit->m_master->m_id == 0x11d && m_object->m_owner->isAllyOf(m_player) &&
                     m_player->isAllyOf(m_object->m_owner)))
                    count++;
            }
            object = m_object;
        }
    } else {
        if (object->m_carried != NULL)
            count = object->m_carried->m_count;
    }
    int farms = 0;
    if (object->m_master->m_id == 0x44 && object->m_owner == m_player) {
        count = m_player->getFarmQueueCount();
        farms = 1;
    }
    if (count < 1)
        return 0;
    int rows = (busy == 0) * 2 + 1;
    int most = busy == 0 ? 0x3c : 0x1d;
    if (count > most) {
        skip = farms ? 0 : count - most;
        count = most;
    }
    if (m_renderArea->Lock("tpnl_obj::draw_garrison") != NULL) {
        if (count > rows * perRow) {
            int needed = (int)((float)count / (float)rows + 0.5f);
            int old = perRow - 1;
            perRow = needed * 3 >= count ? needed : needed + 1;
            spacing = (float)old * 41.0f / (float)(perRow - 1);
        }
        TShape *shape;
        if (farms)
            shape = static_cast<GameScreen *>(m_parent)->getBuildingShape();
        else
            shape = static_cast<GameScreen *>(m_parent)->getUnitShape();
        int row;
        int column;
        if (count <= perRow) {
            row = 0;
            column = count - 1;
        } else {
            row = (count - 1) / perRow;
            if (row == 0)
                column = perRow - 1;
            else
                column = count - perRow - 1;
            // The wrap as a while after
            // both branches (it does nothing after the first: perRow - 1 is
            // below perRow).
            while (column >= perRow)
                column -= perRow;
        }
        int multiple = m_object->m_master->m_traits & 1;
        int help;
        if (farms)
            help = 0xa48b;
        else if (count == 1)
            help = (multiple ^ 1) + 0xa492;
        else {
            RGE_Static_Object *first = NULL;
            ObjectArray *carried = m_object->m_carried;
            if (carried != NULL) {
                int inside = carried->m_count;
                for (int i = 0; i < inside; i++) {
                    RGE_Static_Object *unit = carried->m_objects[i];
                    if (unit->m_master->m_masterType == 70 && static_cast<TRIBE_Combat_Object *>(unit)->m_raiderBuildCountdown > 0)
                        continue;
                    if (first == NULL) {
                        first = unit;
                        continue;
                    }
                    if (unit->m_master->m_id != first->m_master->m_id &&
                        (unit->m_master->m_unitLevel != 3 || first->m_master->m_unitLevel != 3)) {
                        help = multiple != 0 ? 0xa496 : 0xa497;
                        goto chosen;
                    }
                }
            }
            help = (multiple ^ 1) + 0xa494;
        }
    chosen:
        int index = busy ? 0x1e : 0;
        int last = most - 1 + index;
        int inside = m_object->m_carried == NULL ? 0 : m_object->m_carried->m_count;
        if (!farms)
            count = inside;
        for (int i = 0; i < count; i++) {
            if (skip > 0) {
                skip--;
                continue;
            }
            RGE_Static_Object *unit;
            if (farms)
                unit = NULL;
            else {
                unit = m_object->m_carried->m_objects[i];
                if (unit == NULL)
                    continue;
                WorldPlayerBase *owner = m_object->m_owner;
                if (owner != m_player && unit->m_owner != m_player &&
                    (unit->m_master->m_id != 0x11d || !owner->isAllyOf(m_player) ||
                     !m_player->isAllyOf(m_object->m_owner)))
                    continue;
                if (unit->m_master->m_masterType == 70 && static_cast<TRIBE_Combat_Object *>(unit)->m_raiderBuildCountdown > 0)
                    continue;
            }
            int y = row * 0x2a + 4;
            int x = (int)((float)column * spacing + 122.0f);
            if (farms)
                setButton(index, x, y, 0x28, 0x28, shape, 0x23, NULL, -4, 1, help, -2);
            else {
                if (unit == NULL || m_object->m_owner == m_player || unit->m_owner == m_player)
                    setButton(index, x, y, 0x28, 0x28, shape, unit->m_master->m_iconId, unit->m_owner, -3, unit->m_id,
                              help, unit->m_master->m_nameStringId);
                else
                    setButton(index, x, y, 0x28, 0x28, shape, unit->m_master->m_iconId, unit->m_owner, 0, unit->m_id,
                              -2, unit->m_master->m_nameStringId);
                if ((unit->m_master->m_selectionEffect & 2) == 0) {
                    int hitPoints = (int)unit->m_hitPoints;
                    int maximum = unit->m_master->m_hitPoints;
                    if (hitPoints > 0 && maximum > 0) {
                        int width = 0x24;
                        if ((int)spacing - 2 < width)
                            width = (int)spacing - 2;
                        ui::DrawContext context(m_renderArea);
                        HealthBarDrawable bar(hitPoints, maximum);
                        bar.Draw(&context, ui::Rect(m_rect.x + (x + 2), y + 0x24 + m_rect.y, width, 2));
                    }
                }
            }
            index++;
            if (column == 0) {
                row--;
                column = perRow;
            }
            column--;
            if (index > last)
                break;
        }
        RECT panel;
        SetRect(&panel, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
        m_renderArea->SetClipRect(&panel);
        m_renderArea->Unlock("tpnl_obj::draw_garrison");
    }
    return 1;
}

// 0x716360
// The selected units as buttons (the last selected first), in three rows
// from the right end of the last row back, with their bars of hit points;
// past sixty the first ones are left out. The help text: one unit's,
// several of one kind's, or several kinds' (unit levels other than 3).
void TRIBE_Panel_Object::draw_group()
{
    float spacing = 41.0f;
    int perRow = (m_rect.width - 8) / 0x28;
    if (m_renderArea->Lock("tpnl_obj::draw_group") != NULL) {
        int count = m_player->m_selectionCount;
        if (count > perRow * 3) {
            int needed = (int)((float)count / 3.0f + 0.5f);
            int old = perRow - 1;
            perRow = needed * 3 < count ? needed + 1 : needed;
            spacing = (float)old * 41.0f / (float)(perRow - 1);
        }
        TShape *unitShape = static_cast<GameScreen *>(m_parent)->getUnitShape();
        TShape *buildingShape = static_cast<GameScreen *>(m_parent)->getBuildingShape();
        count = m_player->m_selectionCount;
        int skip = count > 0x3c ? count - 0x3c : 0;
        int row;
        int column;
        if (count <= perRow) {
            row = 0;
            column = count - 1;
        } else {
            row = (count - 1) / perRow;
            if (row == 0)
                column = perRow - 1;
            else
                for (column = count - perRow - 1; column >= perRow; column -= perRow)
                    ;
        }
        int help;
        if (count == 1)
            help = 0xa488;
        else {
            RGE_Static_Object *first = NULL;
            for (int i = 0; i < m_player->m_selectionCount; i++) {
                RGE_Static_Object *unit = m_player->m_selection[i];
                if (unit == NULL)
                    continue;
                if (first == NULL) {
                    first = unit;
                    continue;
                }
                if (unit->m_master->m_id != first->m_master->m_id &&
                    (unit->m_master->m_unitLevel != 3 || first->m_master->m_unitLevel != 3)) {
                    help = 0xa48a;
                    goto chosen;
                }
            }
            help = 0xa489;
        }
    chosen:
        int index = 0;
        for (int i = 59; i >= 0; i--) {
            if (index >= m_player->m_selectionCount)
                break;
            if (skip > 0) {
                skip--;
                continue;
            }
            RGE_Static_Object *unit = m_player->m_selection[i];
            if (unit == NULL)
                continue;
            RGE_Master_Static_Object *master = unit->m_master;
            TShape *shape;
            if (master->m_unitLevel == 2 || master->m_unitLevel == 10)
                shape = buildingShape;
            else
                shape = unitShape;
            float x = (float)column * spacing + 8.0f;
            int y = row * 0x2a + 4;
            setButton(index, (int)x, y, 0x28, 0x28, shape, master->m_iconId, unit->m_owner, -2, unit->m_id, help,
                      master->m_nameStringId);
            if ((unit->m_master->m_selectionEffect & 2) == 0) {
                int hitPoints = (int)unit->m_hitPoints;
                int maximum = unit->m_master->m_hitPoints;
                if (hitPoints > 0 && maximum > 0) {
                    int width = 0x24;
                    if ((int)spacing - 2 < width)
                        width = (int)spacing - 2;
                    ui::Rect area(m_rect.x + ((int)x + 2), y + 0x24 + m_rect.y, width, 2);
                    ui::DrawContext context(m_renderArea);
                    context.SetClip(area);
                    HealthBarDrawable bar(hitPoints, maximum);
                    bar.Draw(&context, area);
                }
            }
            index++;
            if (column == 0) {
                row--;
                column = perRow;
            }
            column--;
        }
        RECT panel;
        SetRect(&panel, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
        m_renderArea->SetClipRect(&panel);
        m_renderArea->Unlock("tpnl_obj::draw_group");
    }
}

// 0x7167c0
void TRIBE_Panel_Object::draw_item(int line, int icon, int format, int value, int limit, int value2, int limit2,
                                   int helpId)
{
    if (line > 3)
        return;
    if (m_itemShape.pointer != NULL && icon != -1 && m_renderArea->Lock("tpnl_obj::draw_item") != NULL) {
        m_itemShape.pointer->shape_draw(m_renderArea, m_rect.x + 0xf, m_rect.y + (line * 5 + 0x12) * 4, icon, NULL,
                                        &g_shapeDrawOptions);
        m_renderArea->Unlock("tpnl_obj::draw_item");
    }
    char text[40];
    char first[20];
    char second[20];
    switch (format) {
    case 0:
        formatMessage(text, "%d", value);
        break;
    case 1:
        if (limit > value)
            formatMessage(text, "%d+%d", value, limit - value);
        else
            formatMessage(text, "%d", value);
        break;
    case 2:
        formatMessage(text, "%d/%d", value, limit);
        break;
    case 3:
        formatMessage(text, "%d%%", value);
        break;
    case 4:
        if (limit > value)
            formatMessage(first, "%d+%d", value, limit - value);
        else
            formatMessage(first, "%d", value);
        if (limit2 > value2)
            formatMessage(second, "%d+%d", value2, limit2 - value2);
        else
            formatMessage(second, "%d", value2);
        formatMessage(text, "%s/%s", first, second);
        break;
    case 5:
        if (limit > value) {
            if (value2 > 0)
                formatText(text, "%d+%d (%d)", value, limit - value, value2);
            else
                formatMessage(text, "%d+%d", value, limit - value);
        } else if (value2 > 0)
            formatMessage(text, "%d (%d)", value, value2);
        else
            formatMessage(text, "%d", value);
        break;
    case 7: {
        const char *symbol = g_localization->GetString(s_infinitySymbolKey);
        formatMessage(text, symbol != NULL ? symbol : "");
        break;
    }
    default:
        m_itemHelpIds[m_itemCount] = helpId;
        m_itemCount++;
        return;
    }
    if (text[0] != '\0' && m_renderArea->AcquireDC("tpnl_obj::draw_item") != NULL) {
        ui::Font *font = g_fontManager->GetFont(6);
        SetBkMode(m_renderArea->m_dc, TRANSPARENT);
        SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
        HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, font->m_font);
        textOut(m_renderArea->m_dc, m_rect.x + 0x39, m_rect.y + line * 0x14 + 0x4a, text, strlen(text));
        SelectObject(m_renderArea->m_dc, oldFont);
        m_renderArea->ReleaseDC("tpnl_obj::draw_item");
    }
keepHelp:
    m_itemHelpIds[m_itemCount] = helpId;
    m_itemCount++;
}

// 0x716c50
// What a building trains: its queue's units as buttons (the first, being
// made, alone on the top row; 0x3c at most, 0x1d when it holds units),
// packed closer when there are many, each numbered (as it is drawn when
// packed, all at the end otherwise); then the sundial at the percent and
// the label (the kind of what is made, with the percent) and the name, or
// why the training is held (m_queueWaitReason 4 or 0x20) drawn twice, the second
// time in 0xff0000 a pixel wider each way.
// 0.78: the calls, their arguments, the tests and the texts are the
// executable's in order; the difference is the frame's slots and where the
// compiler lays the switch's ends (two attempts made at its structure).
// A ternary's test in the executable's sense.
// The last index as (std::min) of the two last indexes (the
// executable's lea/lea/cmp/cmovge), and the number's rectangle built before
// the draw context. Left: frame slots, the rectangle's
// members stored in another order, the help id kept in a register.
// `held` declared at the top (declup.py; 0.859).
void TRIBE_Panel_Object::draw_training(int percent)
{
    int held = 0;
    float width = 41.0f;
    int panelWidth = m_rect.width;
    int maxButtons = 0x3c;
    if (m_object->m_owner == m_player && m_object->getCarriedCount() > 0)
        maxButtons = 0x1d;
    TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(m_object);
    if (building->m_queueCount >= (panelWidth >= 0x136) * 2 + 5)
        width = width * (float)((panelWidth >= 0x136) * 2 + 3) / (float)(building->m_queueCount - 2);
    bool packed = width < 16.4f;
    char label[256];
    char name[100];
    char text[256];
    get_string(0x507c, label, 0x100);
    name[0] = '\0';
    int offset = m_rect.height <= 0x8c ? 0 : 0xc;
    int row;
    if (m_renderArea->Lock("tpnl_obj::draw_research") != NULL) {
        TShape *shape = static_cast<GameScreen *>(m_parent)->getUnitShape();
        for (int i = (std::min)(building->m_queueCount - 1, maxButtons - 1); i >= 0; i--) {
            short masterId = building->getQueuedMaster(i);
            if (masterId == -1)
                continue;
            RGE_Master_Static_Object *master = building->m_owner->m_masterObjects[masterId];
            if (master == NULL)
                continue;
            get_string(master->m_nameStringId, name, 100);
            if (name[0] == '\0')
                CopyText(name, master->m_name.cString());
            int helpId;
            float x;
            switch (master->m_objectClass) {
            case 4:
            case 0xd:
            case 0x33:
            case 0x36:
            case 0x37:
                if (i == 0) {
                    get_string(0x507d, text, 0x100);
                    helpId = 0xa479;
                    goto first;
                }
                break;
            case 2:
            case 0x14:
            case 0x15:
            case 0x16:
            case 0x35:
                if (i == 0) {
                    get_string(0x507e, text, 0x100);
                    helpId = 0xa47a;
                    goto first;
                }
                break;
            default:
                if (i == 0) {
                    get_string(0x507c, text, 0x100);
                    helpId = 0xa47b;
                    goto first;
                }
                break;
            }
            helpId = 0xa478;
            x = i < 2 ? 0.0f : (float)(i - 1) * width;
            goto place;
        first:
            FormatToBuffer(label, 0x1000, text, 0, NULL);
            x = 0.0f;
        place:
            row = i != 0 ? 0x2a : 0;
            setButton(i, (int)(x + 122.0f), offset + 0x30 + row, 0x28, 0x28, shape, master->m_iconId,
                      building->m_owner, 0x97, i, helpId, -2);
            if (!packed)
                continue;
            m_renderArea->Unlock("tpnl_obj::draw_research2");
            if (m_renderArea->AcquireDC("tpnl_obj::draw_research") != NULL) {
                ui::Font *font = g_fontManager->GetFont(6);
                SetBkMode(m_renderArea->m_dc, TRANSPARENT);
                HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, font->m_font);
                SetTextColor(m_renderArea->m_dc, ui::Color(0xffffff, false).ToColorRef());
                formatText(text, "%d", i + 1);
                int pressed = i == m_pressedEntry && m_pressedInside != 0 ? 1 : 0;
                float dx = i < 2 ? 0.0f : (float)(i - 1) * width;
                ui::Rect rect((int)((float)(m_rect.x + 0x7a + pressed) + dx), row + 0x49 + m_rect.y + offset + pressed,
                              0x25, 0x14);
                DrawStringInRect(temporary(ui::DrawContext(m_renderArea->m_dc)), text, strlen(text), rect, 0x22);
                SelectObject(m_renderArea->m_dc, oldFont);
                m_renderArea->ReleaseDC("tpnl_obj::draw_research");
            }
            if (m_renderArea->Lock("tpnl_obj::draw_research3") == NULL)
                break;
        }
        RECT panel;
        SetRect(&panel, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
        m_renderArea->SetClipRect(&panel);
        m_renderArea->Unlock("tpnl_obj::draw_research");
    }
    if (building->m_queueWaitReason == 4 || building->m_queueWaitReason == 0x20) {
        held = 1;
    } else if (m_sundialShape.pointer != NULL && m_renderArea->Lock("tpnl_obj::draw_research") != NULL) {
        int frames = m_sundialShape.pointer->m_frameCount;
        short frame = (short)((unsigned int)(frames * percent) / 100);
        if (frame >= (short)frames)
            frame = (short)(frames - 1);
        int sundialWidth;
        int sundialHeight;
        m_sundialShape.pointer->shape_bounds(frames - 1, &sundialWidth, &sundialHeight);
        draw_picture(m_sundialShape.pointer, frame, m_rect.x + 0xa6, m_rect.y + offset + 0x4c, sundialWidth,
                     sundialHeight, 1);
        m_renderArea->Unlock("tpnl_obj::draw_research");
    }
    if (m_renderArea->AcquireDC("tpnl_obj::draw_research") == NULL)
        return;
    SetBkMode(m_renderArea->m_dc, TRANSPARENT);
    SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
    HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, m_font.pointer->m_font);
    if (held) {
        text[0] = '\0';
        if (building->m_queueWaitReason == 4)
            get_string(0x507f, text, 0x100);
        else if (building->m_queueWaitReason == 0x20)
            get_string(0x5080, text, 0x100);
        unsigned int length = strlen(text);
        ui::Rect rect(m_rect.x + 0xa5, offset + 0x36 + m_rect.y, 0x80, 0x1e);
        DrawStringInRect(temporary(ui::DrawContext(m_renderArea->m_dc)), text, length, rect, 0x10);
        SetTextColor(m_renderArea->m_dc, ui::Color(0xff0000, false).ToColorRef());
        rect = ui::Rect(rect.x - 1, rect.y - 1, rect.width + 2, rect.height + 2);
        DrawStringInRect(temporary(ui::DrawContext(m_renderArea->m_dc)), text, length, rect, 0x10);
        SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
    } else {
        if (building->m_queueWaitReason != -1)
            sprintf_s(text, "%s - 0%%", label);
        else
            sprintf_s(text, "%s - %d%%", label, percent);
        textOut(m_renderArea->m_dc, m_rect.x + 0xa6, offset + 0x30 + m_rect.y, text, strlen(text));
        if (name[0] != '\0')
            textOut(m_renderArea->m_dc, m_rect.x + 0xa6, offset + 0x3e + m_rect.y, name, strlen(name));
    }
    if (!packed) {
        SelectObject(m_renderArea->m_dc, g_fontManager->GetFont(6)->m_font);
        SetTextColor(m_renderArea->m_dc, ui::Color(0xffffff, false).ToColorRef());
        for (int i = (std::min)(building->m_queueCount - 1, maxButtons - 1); i >= 0; i--) {
            formatText(text, "%d", i + 1);
            int pressed = i == m_pressedEntry && m_pressedInside != 0 ? 1 : 0;
            float dx = i < 2 ? 0.0f : (float)(i - 1) * width;
            ui::Rect rect((int)((float)(m_rect.x + 0x7a + pressed) + dx),
                          (i == 0 ? 0x49 : 0x73) + m_rect.y + offset + pressed, 0x25, 0x14);
            DrawStringInRect(temporary(ui::DrawContext(m_renderArea->m_dc)), text, strlen(text), rect, 0x22);
        }
    }
    SelectObject(m_renderArea->m_dc, oldFont);
    m_renderArea->ReleaseDC("tpnl_obj::draw_research");
}

// 0x7178a0
// What a building does (a research 0x67, a unit's promotion 0x7c or 0x7d,
// its own building 0x65): the button of it, the sundial at the percent, the
// label with the percent and the name (of the technology, or of the shown
// object's master; the data's name when the text has none). Other tasks
// draw nothing. 0.85: the calls, their arguments and the tests are the
// executable's; it keeps the id in a register (and widens it with movzx for
// each call) and lays out its frame otherwise.
// A ternary's test in the executable's sense (0.864); the
// rest is the frame.
void TRIBE_Panel_Object::draw_research(int task, int id, int percent)
{
    int offset = m_rect.height <= 0x8c ? 0 : 0xc;
    int helpId = id;
    char label[256];
    char name[100];
    label[0] = '\0';
    name[0] = '\0';
    TShape *shape;
    int frame;
    if (task == 0x67) {
        shape = static_cast<GameScreen *>(m_parent)->getTechShape();
        frame = static_cast<World *>(g_game->world.get())->m_techTree->getIconId((short)id);
        get_string(static_cast<World *>(g_game->world.get())->m_techTree->getNameId((short)id), name, 100);
        if (name[0] == '\0')
            CopyText(name, static_cast<World *>(g_game->world.get())->m_techTree->getName((short)id));
        get_string(0x5078, label, 0x100);
        helpId = 0xa474;
    } else if (task == 0x7c || task == 0x7d) {
        int master = m_object->m_master->m_id;
        shape = static_cast<GameScreen *>(m_parent)->getCommandShape();
        frame = (task != 0x7c) + 0xc;
        get_string(m_player->m_masterObjects[master]->m_nameStringId, name, 100);
        if (name[0] == '\0')
            CopyText(name, m_player->m_masterObjects[master]->m_name.cString());
        if (task == 0x7c) {
            get_string(0x5079, label, 0x100);
            helpId = 0xa475;
        } else {
            get_string(0x507a, label, 0x100);
            helpId = 0xa476;
        }
    } else if (task == 0x65) {
        int master = m_object->m_master->m_id;
        shape = static_cast<GameScreen *>(m_parent)->getCommandShape();
        frame = (m_object->m_master->m_unitLevel != 2) + 0x1e;
        get_string(m_player->m_masterObjects[master]->m_nameStringId, name, 100);
        if (name[0] == '\0')
            CopyText(name, m_player->m_masterObjects[master]->m_name.cString());
        get_string(0x507b, label, 0x100);
        helpId = 0xa477;
    } else {
        return;
    }
    if (shape != NULL && frame != -1 && m_renderArea->Lock("tpnl_obj::draw_research") != NULL) {
        setButton(0, 0x7a, offset + 0x30, 0x28, 0x28, shape, frame, NULL, task == 0x65 ? 0xa7 : 5, 0, helpId, -2);
        ui::Rect panel = m_rect;
        RECT clip = panel.toRECT();
        m_renderArea->SetClipRect(&clip);
        m_renderArea->Unlock("tpnl_obj::draw_research");
    }
    if (m_sundialShape.pointer != NULL && m_renderArea->Lock("tpnl_obj::draw_research") != NULL) {
        TShape *sundial = m_sundialShape.pointer;
        int frames = sundial->m_frameCount;
        int width;
        int height;
        sundial->shape_bounds(frames - 1, &width, &height);
        draw_picture(m_sundialShape.pointer, (short)((unsigned int)(frames * percent) / 100), m_rect.x + 0xa6,
                     m_rect.y + offset + 0x4c, width, height, 1);
        m_renderArea->Unlock("tpnl_obj::draw_research");
    }
    ui::DrawContext context(m_renderArea);
    HGDIOBJ font = m_font.pointer->m_font;
    if (m_rect.width < 0x136)
        font = g_fontManager->GetFont(10)->m_font;
    SetBkMode(m_renderArea->m_dc, TRANSPARENT);
    SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
    HGDIOBJ oldFont = SelectObject(context.GetHDC(), font);
    char text[256];
    formatText(text, "%s - %d%%", label, percent);
    DrawString(&context, text, strlen(text), ui::Position(m_rect.x + 0xa6, offset + 0x2e + m_rect.y));
    if (name[0] != '\0')
        DrawString(&context, name, strlen(name), ui::Position(m_rect.x + 0xa6, offset + 0x3c + m_rect.y));
    SelectObject(m_renderArea->m_dc, oldFont);
}

// 0x717e90
// The panel cleared, then for each of the eight players with a place in the
// world: its name (with its civilization's) in its colour, and its victory
// conditions' number (+0x1c) to the right, a line of 0xe further down each.
// TODO(decomp): the number's box takes the line's running offset as its
// height, as the executable passes it.
// 0.911 (the comm players walked with a pointer,
// as the executable keeps the player's address apart from the count): the
// calls, their arguments, the colours and the tests are the executable's
// in order; what is left is the frame's slots.
void TRIBE_Panel_Object::draw_scores()
{
    ui::Color color;
    ui::Rect panel = m_rect;
    m_renderArea->Clear(&panel, ColorPreset::Get(ColorPreset::Black));
    if (m_renderArea->AcquireDC("tpnl_obj::draw_score") == NULL)
        return;
    SetBkMode(m_renderArea->m_dc, TRANSPARENT);
    SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
    HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, m_font.pointer->m_font);
    int line = 0;
    short left = m_rect.x + 3;
    short right = m_rect.x + 0x5a;
    short top = m_rect.y - 1;
    CommPlayer *commPlayer = g_commPlayers.m_players.m_items.data();
    for (unsigned int i = 1; i < 9; i++, commPlayer++) {
        WorldPlayer *player = commPlayer->getWorldPlayer();
        if (player == NULL)
            continue;
        switch (player->m_displayColor->m_statisticsText) {
        case 0:
            color = ui::Color(0xff, false);
            break;
        case 1:
            color = ui::Color(0xc63921, false);
            break;
        case 2:
            color = ui::Color(0xffff00, false);
            break;
        case 3:
            color = ui::Color(0xa3734f, false);
            break;
        case 4:
            color = ui::Color(0xf3770f, false);
            break;
        case 5:
            color = ui::Color(0xc700, false);
            break;
        case 6:
            color = ui::Color(0xa2907b, false);
            break;
        case 7:
            color = ui::Color(0xadad, false);
            break;
        default:
            color = ui::Color(0xffffff, false);
            break;
        }
        SetTextColor(m_renderArea->m_dc, color.ToColorRef());
        char text[100];
        CopyText(text, g_commHandler->getPlayerName(CommPlayerIndexIncludingGaia(i)).getText().cString());
        int y = top + line;
        DrawString(temporary(ui::DrawContext(m_renderArea->m_dc)), text, strlen(text), ui::Position(left, y));
        formatText(text, "%d", player->m_victoryConditions->getScore());
        line += 0xe;
        DrawStringInRect(temporary(ui::DrawContext(m_renderArea->m_dc)), text, strlen(text),
                         ui::Rect(right, y, m_rect.width - 3, line), 0x22);
    }
    SelectObject(m_renderArea->m_dc, oldFont);
    m_renderArea->ReleaseDC("tpnl_obj::draw_score");
}

// 0x718340
void TRIBE_Panel_Object::drawDebugValue(int line, const char *label, float value)
{
    if (line > 5)
        return;
    char number[20];
    formatText(number, "%6.2f", value);
    ui::DrawContext context(m_renderArea);
    SetBkMode(context.GetHDC(), TRANSPARENT);
    SetTextColor(m_renderArea->m_dc, ColorPreset::Get(ColorPreset::Black).ToColorRef());
    HGDIOBJ oldFont = SelectObject(context.GetHDC(), m_font.pointer->m_font);
    int y = (line + 2) * 0xd;
    DrawString(&context, label, strlen(label), ui::Position(m_rect.x + 0x7c, y + m_rect.y));
    DrawString(&context, number, strlen(number), ui::Position(m_rect.x + 0x96, y + m_rect.y));
    SelectObject(m_renderArea->m_dc, oldFont);
}

// 0x7184f0
void TRIBE_Panel_Object::drawDebugText(int line, const char *format, ...)
{
    if (line > 5)
        return;
    char text[1024];
    text[0] = '\0';
    va_list arguments;
    va_start(arguments, format);
    vsprintf(text, format, arguments);
    va_end(arguments);
    ui::DrawContext context(m_renderArea);
    context.SetFont(m_font);
    context.SetTextColor(ColorPreset::Get(ColorPreset::Black));
    DrawString(&context, text, strlen(text), ui::Position(m_rect.x + 0x7c, (line + 2) * 0xd + m_rect.y));
}

// 0x718640
// The help text under a point: the picture's and the hit points' (the
// advanced help's when asked), a button's (its name's number too), a line
// of numbers'; -2 for none. 0.89: the tests and returns are the
// executable's; the difference is in how the bounds are computed and the
// returns laid out. The hit points' second box from its own
// corner's locals, as the executable adds its sizes to them
// (0.900); this build drops the box's repeated first test.
int TRIBE_Panel_Object::help_id_at(int x, int y, int advanced, int *nameId)
{
    if (m_pictureDrawn != 0) {
        int left = m_rect.x + 0xf;
        int top = m_rect.y;
        if (x >= left && y >= top + 0x15 && x < left + 0x28 && y < top + 0x3d)
            return advanced ? 0xa80c : 0xa424;
        if (left <= x && y >= top + 0x3d && x < left + 0x27 && y < top + 0x41)
            return advanced ? 0xa80d : 0xa425;
        int left2 = m_rect.x + 0x39;
        int top2 = top + 0x38;
        if (x >= left2 && y >= top2 && x < left2 + 0x37 && y < top2 + 0xb)
            return advanced ? 0xa80d : 0xa425;
    }
    int index = button_at(x, y);
    if (index != -1) {
        *nameId = m_entries[index].m_nameId;
        if (advanced)
            return m_entries[index].m_helpId + 1000;
        return m_entries[index].m_helpId;
    }
    int top = m_rect.y + 0x48;
    for (int i = 0; i < m_itemCount; i++, top += 0x14) {
        int left = m_rect.x + 0xf;
        if (x >= left && y >= top && x < left + 0x64 && y < top + 0x12) {
            if (advanced)
                return m_itemHelpIds[i] + 1000;
            return m_itemHelpIds[i];
        }
    }
    return -2;
}

// 0x7187a0
char TRIBE_Panel_Object::getMode()
{
    return m_mode;
}

// 0x7187b0
// Every half second (two seconds for a large multiplayer selection, 1.5 s
// for a middling one: the game's turns' rate against its players'), while
// visible: in the mode 2 the players' victory numbers read again when one
// changed; else the selected object followed (shown anew when the player
// selected another; an enemy's one that went into the fog of war taken out
// of the selection), and its numbers compared with the shown ones: a
// change of what is shown reads them again; one that changes which lines
// and buttons there are (`rebuild`) also tells the game screen (action 1).
// TODO(decomp): the facing compared in the developer's mode is read from
// the object's master (+0xd8, the name's text), not from the object, as the
// executable does.
int TRIBE_Panel_Object::handle_update()
{
    Panel::handle_update();
    if (m_visible == 0 || TimeSystem::GetMilliseconds() - m_lastUpdate < (unsigned int)m_updateInterval)
        return 0;
    bool large = m_player != NULL && m_player->m_selectionCount > 1 && g_game->getGameOptions().pointer->mMultiPlayerKind == 0;
    if (large) {
        unsigned int players = g_game->getUpdateCount();
        if (players == 0)
            players = 1;
        unsigned int rate = g_game->getTimingLastSecond(1) / players;
        if (rate > 0x50)
            m_updateInterval = 2000;
        else
            m_updateInterval = (rate > 0x28 ? 1000 : 0) + 500;
    } else
        m_updateInterval = 500;
    m_lastUpdate = TimeSystem::GetMilliseconds();
    if (m_mode == 2) {
        CommPlayer *commPlayer = g_commPlayers.m_players.m_items.data();
        for (unsigned int i = 1; i < 9; i++, commPlayer++) {
            WorldPlayer *player = commPlayer->getWorldPlayer();
            if (player != NULL && unk_0xccc[player->m_index] != player->m_victoryConditions->getScore()) {
                readObjectValues();
                break;
            }
        }
        return 0;
    }
    WorldPlayer *player = m_player;
    if (player == NULL) {
        if (m_object != NULL) {
            setObject(NULL);
            return 0;
        }
    } else {
        if (player->m_selectedObject != m_object) {
            setObject(player->m_selectedObject);
            return 0;
        }
        RGE_Static_Object *object = m_object;
        if (object != NULL && object->m_owner != player && object->m_master->m_id != 0x2d &&
            object->m_master->m_id != 0x54 && player->m_world->m_map->m_fogFlag &&
            player->m_visibleMap->get_visible((int)object->m_x, (int)object->m_y) != 15) {
            RGE_Combat_Object *combat = static_cast<RGE_Combat_Object *>(m_object);
            if (combat->m_master->m_masterType < 50 || !combat->m_multiUnifiedPoints || (combat->m_visibility & g_viewVisibleMask) == 0) {
                m_player->removeFromSelection(combat);
                return 0;
            }
        }
    }
    int changed = 0;
    int rebuild = 0;
    RGE_Static_Object *object = m_object;
    if (object == NULL)
        return 0;
    if (object->m_owner != m_shownOwner || (int)object->getGroups() != m_shownGroups || m_object->m_master != m_shownMaster ||
        m_object->getCarriedCount() != m_shownCarriedCount) {
        changed = 1;
        rebuild = 1;
    } else if (m_object->m_heldAmount != m_shownHeldAmount) {
        changed = 1;
        if (m_object->m_heldAmount == 0.0f || m_shownHeldAmount == 0.0f)
            rebuild = 1;
    } else if (m_object->m_heldAttribute != m_shownHeldAttribute || m_object->m_hitPoints != m_shownHitPoints ||
               m_object->m_master->m_lineOfSight != m_shownLineOfSight)
        changed = 1;
    if (m_object->m_master->m_masterType >= 70) {
        if (!rebuild && m_object->isIdle() != m_shownIsIdle) {
            rebuild = 1;
            goto refresh;
        }
        if (!changed) {
            short value;
            short unused;
            float number;
            float unusedNumber;
            static_cast<RGE_Combat_Object *>(m_object)->getMeleeArmor(&value, &unused);
            if (value != m_shownMeleeArmor)
                changed = 1;
            else {
                static_cast<TRIBE_Combat_Object *>(m_object)->getPierceArmor(&value, &unused);
                if (value != m_shownPierceArmor)
                    changed = 1;
                else {
                    static_cast<RGE_Combat_Object *>(m_object)->getAttack(&value, &unused);
                    if (value != m_shownAttack)
                        changed = 1;
                    else {
                        static_cast<RGE_Combat_Object *>(m_object)->getRange(&number, &unusedNumber);
                        if (number != m_shownRange)
                            changed = 1;
                        else {
                            static_cast<RGE_Combat_Object *>(m_object)->getDisplayedReloadTime(&number, &unusedNumber);
                            if (number != m_shownReloadTime)
                                changed = 1;
                            else if (m_object->m_master->m_masterType == 80 &&
                                     static_cast<TRIBE_Building_Object *>(m_object)->m_actionCount != m_shownActionCount)
                                changed = 1;
                        }
                    }
                }
            }
        }
        if (!rebuild) {
            RGE_Static_Object *shown = m_object;
            if (shown->m_master->m_masterType == 80 &&
                (static_cast<TRIBE_Building_Object *>(shown)->m_unqueuedCount != m_shownUnqueuedCount ||
                 static_cast<TRIBE_Building_Object *>(shown)->m_queueWaitReason != m_shownQueueWaitReason)) {
                rebuild = 1;
                goto refresh;
            }
            if (shown->m_owner == m_player && shown->getUnitAI() != NULL &&
                m_shownUnitAIState != m_object->getUnitAI()->m_state) {
                rebuild = 1;
                goto refresh;
            }
            if (m_object->m_unitGroupId != m_shownUnitGroupId) {
                rebuild = 1;
                goto refresh;
            }
            if (m_object->m_master->m_objectClass != m_shownObjectClass) {
                rebuild = 1;
                goto refresh;
            }
        }
    }
    if (!changed) {
        RGE_Static_Object *shown = m_object;
        RGE_Master_Static_Object *master = shown->m_master;
        if (master->m_masterType >= 30 && g_game->game_mode == 0x14 && g_game->m_showObjectIds != 0 &&
            (shown->m_frame != m_shownFrame || reinterpret_cast<RGE_Moving_Object *>(master)->m_facing != m_shownFacing))
            changed = 1;
    }
    if (!changed || !rebuild) {
        TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(m_object);
        if (building->m_master->m_masterType == 80) {
            if (building->m_state != m_shownBuildingState) {
                rebuild = 1;
                goto refresh;
            }
            if (!changed || !rebuild) {
                float percent = (float)building->getBuiltPercent();
                if (percent != m_shownBuiltPercent) {
                    changed = 1;
                    if (percent > 99.0f) {
                        rebuild = 1;
                        goto refresh;
                    }
                }
            }
            if (!changed || !rebuild) {
                if (building->isGateLocked() != m_shownGateLocked) {
                    rebuild = 1;
                    goto refresh;
                }
            }
            if (!changed || !rebuild) {
                int task;
                short unit;
                short count;
                building->getCurrentActivity(reinterpret_cast<short *>(&task), &unit, &count, 0, 0);
                if ((short)task != 0x67 && (short)task != 0x66 && (short)task != 0x7b && (short)task != 0x7c &&
                    (short)task != 0x7d && building->getTrainingProgress(&unit, &count) != 0)
                    task = 0x66;
                if ((short)task != m_shownActivity || unit != m_shownActivityItem || count != m_shownProgressPercent) {
                    changed = 1;
                    if ((short)task != m_shownActivity || unit != m_shownActivityItem) {
                        rebuild = 1;
                        goto refresh;
                    }
                }
            }
            if (!changed || !rebuild) {
                if (m_object->m_owner == m_player) {
                    short id = m_object->m_master->m_id;
                    if (FUN_004aa9c0(id) || id == 199) {
                        RGE_Action *action = building->m_actions->getAction();
                        if (action != NULL && m_shownFoodLeft != (int)(m_object->m_heldAmount + action->m_timer + 0.5f))
                            changed = 1;
                    }
                }
            }
            if (!changed || !rebuild) {
                if (m_object->m_master->m_id == 0x52 && m_object->m_owner == m_player) {
                    float *attributes = m_player->m_attributes;
                    float stone = attributes[3];
                    float cost = attributes[197] > 0.0f ? 200.0f : 400.0f;
                    if (m_shownStone < cost && stone >= cost) {
                        rebuild = 1;
                        goto refresh;
                    }
                    if (m_shownStone >= cost && stone < cost) {
                        rebuild = 1;
                        goto refresh;
                    }
                }
            }
        }
    }
    if (!changed)
        return 0;
refresh:
    readObjectValues();
    if (g_game->prog_mode.pointer->m_mode != 4 &&
        is_inside(static_cast<GameScreen *>(m_parent)->m_helpMouseX, static_cast<GameScreen *>(m_parent)->m_helpMouseY, true))
        static_cast<GameScreen *>(m_parent)->resetHelp();
    if (rebuild)
        m_parent->action(this, 1, 0, 0);
    return 0;
}

// 0x718fd0
// The button drawn this time under a point (the last first), -1 for none.
// Exact: the buttons walked down by a pointer,
// the loop tested at its end on the number before it went down.
int TRIBE_Panel_Object::button_at(int x, int y)
{
    Entry *entry = &m_entries[60];
    int i = 60;
    int last;
    do {
        last = i;
        if (entry->m_used == true) {
            RECT box;
            box.left = entry->m_x + m_rect.x;
            box.top = entry->m_y + m_rect.y;
            box.right = entry->m_width - 1 + box.left;
            box.bottom = entry->m_height - 1 + box.top;
            if (x >= box.left && y >= box.top && x < box.right && y < box.bottom)
                return i;
        }
        i--;
        entry--;
    } while (last > 0);
    return -1;
}

// 0x719060
// In the game's modes 1, 3 and 4: a button pressed (its sound, the mouse
// held).
int TRIBE_Panel_Object::mouse_left_down_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4) {
        m_pressedEntry = button_at(x, y);
        if (m_pressedEntry != -1) {
            m_pressedInside = 1;
            g_gameSoundEffectsManager->cueSound(1, 0, 0);
            capture_mouse();
            return 1;
        }
    }
    return 0;
}

// 0x7190d0
int TRIBE_Panel_Object::mouse_left_move_action(int x, int y, int control, int shift)
{
    int over = button_at(x, y) == m_pressedEntry;
    if (m_pressedInside != over)
        m_pressedInside = over;
    return 1;
}

// 0x719110
// The button let go over: the farms queued at the mill (a command), a unit
// inside let out (a command: one, or with shift all, with control of its
// kind), a group member selected alone (with control taken out of the
// selection; with shift the members of other kinds taken out, or with
// control those of its kind), the victory numbers' mode switched; another
// kind of button is passed to the game screen (action 2).
int TRIBE_Panel_Object::mouse_left_up_action(int x, int y, int control, int shift)
{
    release_mouse();
    int mode = g_game->prog_mode.pointer->m_mode;
    if ((mode == 1 || mode == 3 || mode == 4) && m_pressedEntry != -1) {
        if (m_pressedInside != 0) {
            Entry *entry = &m_entries[m_pressedEntry];
            switch (entry->m_kind) {
            case -1:
                setMode(m_mode == 1 ? 3 : 1);
                break;
            case -2: {
                RGE_Static_Object *object = g_game->world->getObject(entry->m_objectId);
                if (object == NULL)
                    break;
                if (shift) {
                    Entry *other = m_entries;
                    if (control) {
                        for (int i = 60; i != 0; i--, other++) {
                            if (other->m_used && other->m_kind == -2) {
                                RGE_Static_Object *member = g_game->world->getObject(other->m_objectId);
                                if (member != NULL &&
                                    (member->m_master->m_id == object->m_master->m_id ||
                                     (object->m_master->m_unitLevel == 3 && member->m_master->m_unitLevel == 3)))
                                    m_player->removeFromSelection(member);
                            }
                        }
                    } else {
                        for (int i = 60; i != 0; i--, other++) {
                            if (other->m_used && other->m_kind == -2) {
                                RGE_Static_Object *member = g_game->world->getObject(other->m_objectId);
                                if (member != NULL && member->m_master->m_id != object->m_master->m_id &&
                                    (object->m_master->m_unitLevel != 3 || member->m_master->m_unitLevel != 3))
                                    m_player->removeFromSelection(member);
                            }
                        }
                    }
                } else if (control)
                    m_player->removeFromSelection(object);
                else {
                    m_player->deselectAll();
                    m_player->addToSelection(object, 0);
                }
                break;
            }
            case -3:
                if (!g_commPlayers.getLocalPlayer()->isSpectator()) {
                    char kind;
                    if (shift)
                        kind = control ? 6 : 4;
                    else
                        kind = control ? 5 : 3;
                    static_cast<TRIBE_Command *>(g_game->world->m_commands)
                        ->sendUnload(&m_object, 1, -1.0f, -1.0f, kind, m_entries[m_pressedEntry].m_objectId);
                }
                break;
            case -4:
                static_cast<TRIBE_Command *>(g_game->world->m_commands)->sendUnqueueFarms(WorldPlayerIndexIncludingGaia(m_player->m_index), 1);
                break;
            default:
                m_parent->action(this, 2, entry->m_kind, entry->m_objectId);
                break;
            }
            m_pressedInside = 0;
        }
        m_pressedEntry = -1;
    }
    return 1;
}

// 0x7193d0
// What the game screen's help asks of the panel under a point: its help
// text (0 for none; -2 kept in *id), the button's name, whether the advanced
// help is on (option 11); no text of its own.
int TRIBE_Panel_Object::pick_help_info(int x, int y, int *text, int *page, int *option, int *id, int *nameId,
                                       char *buffer, int size)
{
    if (!is_inside(x, y, true))
        return 0;
    int advanced = g_registryOptions->getNumberOption(0xb);
    *option = advanced;
    int help = help_id_at(x, y, advanced, nameId);
    *id = help;
    *text = help == -2 ? 0 : help;
    *page = *nameId;
    if (buffer != NULL)
        *buffer = '\0';
    return 1;
}

// 0x719450
// What it reads of an object: its master, what it holds, its hit points
// and slot 138, its master's line of sight and its owner; for a combat
// object (a master of class 70 and up) its slot 90, slots 213 (twice),
// 214, 215 and 216 (their second results dropped), its unit AI's +0x171
// and, for a building (80), +0x1e9, +0x224 and +0x226; for an object of
// class 30 and up its frame and facing; for a building its state, how much
// of it is built, slot 187, what it does (slot 225: a training,
// 0x66, when it trains anything and does none of 0x66, 0x67, 0x7b to 0x7d)
// and, for its owner's gate-like buildings (masters 0x32, 0x4a3, 0xc7),
// its held amount plus its action's timer. Then the player's attribute 3.
// TODO(decomp): slot 225's second and third results are shorts here, as
// in the building's (0x8c2b60); its declaration still takes ints.
void TRIBE_Panel_Object::readObjectValues()
{
    if (m_mode == 2) {
        for (int i = 0; i < 8; i++) {
            WorldPlayer *player = g_commPlayers.m_players.m_items[i].getWorldPlayer();
            if (player != NULL) {
                int index = player->m_index;
                unk_0xccc[index] = player->m_victoryConditions->getScore();
            }
        }
        return;
    }
    if (m_object == NULL)
        return;
    m_shownGroups = m_object->m_type >= 40 ? (short)static_cast<RGE_Action_Object *>(m_object)->m_selectedGroups : 0;
    RGE_Static_Object *object = m_object;
    m_shownMaster = object->m_master;
    m_shownHeldAttribute = object->m_heldAttribute;
    m_shownHeldAmount = object->m_heldAmount;
    m_shownHitPoints = object->m_hitPoints;
    m_shownCarriedCount = (short)object->getCarriedCount();
    object = m_object;
    m_shownLineOfSight = object->m_master->m_lineOfSight;
    m_shownOwner = object->m_owner;
    if (object->m_master->m_masterType >= 70) {
        m_shownIsIdle = object->isIdle();
        short unused;
        static_cast<RGE_Combat_Object *>(m_object)->getMeleeArmor(&m_shownMeleeArmor, &unused);
        // TODO(decomp): the original's doing: slot 213 (+0x354) again for the pierce
        // armour's field, 0x71956d then 0x719586; handle_update compares it with slot 221.
        static_cast<RGE_Combat_Object *>(m_object)->getMeleeArmor(&m_shownPierceArmor, &unused);
        static_cast<RGE_Combat_Object *>(m_object)->getAttack(&m_shownAttack, &unused);
        float unusedRange;
        static_cast<RGE_Combat_Object *>(m_object)->getRange(&m_shownRange, &unusedRange);
        static_cast<RGE_Combat_Object *>(m_object)->getDisplayedReloadTime(&m_shownReloadTime, &unusedRange);
        m_shownUnitAIState = m_object->getUnitAI() != NULL ? m_object->getUnitAI()->m_state : 0;
        object = m_object;
        if (object->m_master->m_masterType == 80) {
            TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(object);
            m_shownActionCount = building->m_actionCount;
            m_shownUnqueuedCount = building->m_unqueuedCount;
            m_shownQueueWaitReason = building->m_queueWaitReason;
        }
        m_shownUnitGroupId = object->m_unitGroupId;
        m_shownObjectClass = object->m_master->m_objectClass;
    }
    if (object->m_master->m_masterType >= 30) {
        m_shownFrame = object->m_frame;
        m_shownFacing = static_cast<RGE_Moving_Object *>(object)->m_facing;
    }
    if (object->m_master->m_masterType == 80) {
        TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(object);
        m_shownBuildingState = building->m_state;
        m_shownBuiltPercent = (float)building->getBuiltPercent();
        m_shownGateLocked = building->isGateLocked();
        building->getCurrentActivity(&m_shownActivity, &m_shownActivityItem, &m_shownProgressPercent, 0, 0);
        short task = m_shownActivity;
        if (task != 0x67 && task != 0x66 && task != 0x7b && task != 0x7c && task != 0x7d &&
            building->getTrainingProgress(&m_shownActivityItem, &m_shownProgressPercent) != 0)
            m_shownActivity = 0x66;
        WorldPlayer *player = m_player;
        m_shownPopulation = (int)player->m_attributes[11];
        m_shownPopulationHeadroom = (int)player->m_attributes[4];
        if (m_object->m_owner == player) {
            short id = m_object->m_master->m_id;
            if (id == 0x32 || id == 0x4a3 || id == 0xc7) {
                RGE_Action *action = building->m_actions->getAction();
                if (action != NULL)
                    m_shownFoodLeft = (int)(m_object->m_heldAmount + action->m_timer + 0.5f);
            }
        }
    }
    m_shownStone = m_player->m_attributes[3];
}

// 0x7197c0
void TRIBE_Panel_Object::setButton(int index, int x, int y, int width, int height, TShape *shape, int frame,
                                   WorldPlayerBase *owner, int kind, int objectId, int helpId, int nameId)
{
    Entry *entry = &m_entries[index];
    entry->m_width = width;
    entry->m_height = height;
    entry->m_x = x;
    entry->m_y = y;
    entry->m_used = true;
    m_entries[index].m_shape = shape;
    entry->m_frame = frame;
    entry->m_kind = kind;
    entry->m_objectId = objectId;
    entry->m_helpId = helpId;
    entry->m_nameId = nameId;
    int top = m_rect.y + y;
    int left = m_rect.x + x;
    m_renderArea->SetClipRect(left, top, width - 1 + left, height - 1 + top);
    m_buttonShape.pointer->shape_draw(m_renderArea, m_rect.x + (width - 0x36 + x), m_rect.y + y + (height - 0x36),
                                      (m_pressedEntry == index && m_pressedInside != 0) ? 0x25 : 0x24, NULL,
                                      &g_shapeDrawOptions);
    top = m_rect.y + y;
    left = m_rect.x + x;
    m_renderArea->SetClipRect(left, top, width - 3 + left, height - 3 + top);
    m_buttonShape.pointer->shape_draw(m_renderArea, m_rect.x + x, m_rect.y + y,
                                      (m_pressedEntry == index && m_pressedInside != 0) ? 0x25 : 0x24, NULL,
                                      &g_shapeDrawOptions);
    if (owner != NULL && owner->m_displayColor != NULL)
        g_shapeDrawOptions.m_playerColor = (unsigned char)owner->m_displayColor->m_playerColorBase;
    int pressed = (index == m_pressedEntry && m_pressedInside != 0) ? 1 : 0;
    int inset = (shape == m_unitShape.pointer) + 1;
    m_renderArea->SetClipRect(m_rect.x + pressed + (x + 2), m_rect.y + pressed + (y + 2),
                              x + m_rect.x + (width - 3), y + m_rect.y + (height - 3));
    shape->shape_draw(m_renderArea, inset + pressed + x + m_rect.x, m_rect.y + inset + pressed + y, frame, NULL,
                      &g_shapeDrawOptions);
}

// 0x7199f0
void TRIBE_Panel_Object::setMode(char mode)
{
    m_mode = mode;
    readObjectValues();
}

// 0x719a10
void TRIBE_Panel_Object::setObject(RGE_Static_Object *object)
{
    m_object = object;
    m_shownObjectId = object != NULL ? object->m_id : -1;
    m_mode = 1;
    if (g_game->prog_mode.pointer->m_mode != 4) {
        if (is_inside(static_cast<GameScreen *>(m_parent)->m_helpMouseX, static_cast<GameScreen *>(m_parent)->m_helpMouseY,
                      true))
            static_cast<GameScreen *>(m_parent)->resetHelp();
    }
    readObjectValues();
}

// 0x719a80
void TRIBE_Panel_Object::setPlayer(WorldPlayer *player)
{
    m_player = player;
    if (player != NULL)
        setObject(player->m_selectedObject);
    else
        setObject(NULL);
}

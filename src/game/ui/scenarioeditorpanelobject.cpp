// scenarioeditorpanelobject.cpp: the scenario editor's panel of the selected
// object (scenarioeditorpanelobject.h).
//
// Original path: not known; provisional. The class's code lies from 0x8d24d0
// to 0x8d3050, all of it written but 0x8d25d0, the deleting destructor
// (the compiler's). TRIBE_Master_Player's code lies in front, the C
// runtime after it.

#include "game/ui/scenarioeditorpanelobject.h"

#include <stddef.h>
#include <string.h>

#include <windows.h>

#include "colortable.h"
#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/render/sprite.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/uicolor.h"
#include "game/game.h"
#include "game/ui/tribepanelobject.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "tmasterobject.h"

// The formatting into a buffer the executable expands, with a size of 0x1000
// whatever the buffer's (as game/ui/tribepanelobject.cpp's).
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

// 0x8d24d0
// The units' shape is none.
TRIBE_Scenario_Editor_Panel_Object::TRIBE_Scenario_Editor_Panel_Object(TDrawArea *area, Panel *parent,
                                                                       const ui::Font *font, TShape *buttons,
                                                                       ref_ptr<TShape> *buildings,
                                                                       WorldPlayer *player)
    : TRIBE_Panel_Object(area, parent, font, ref_ptr<TShape>(buttons), ref_ptr<TShape>(), buildings, player),
      m_placedMaster(NULL), m_culture(0)
{
}

// 0x8d2580, 0x8d25d0 (deleting)
TRIBE_Scenario_Editor_Panel_Object::~TRIBE_Scenario_Editor_Panel_Object()
{
}

// 0x8d2600
// In the victory numbers' mode, those (draw_scores); else, for the master to
// place: its icon (a building's by the culture, +0xd10, and its angle, in
// the player's colour) or, without one, its standing sprite's first frame;
// the player's text of the civilizations' table ("Gaia" for "Unknown") and
// the master's name, in white; with an icon its hit points and the lines of
// numbers by its unit level (slot 53): attack, armour, pierce armour and
// range, a building's attack, armour and range, or the first resource a
// resource holds.
// TODO(decomp): the font is put back and the clip region dropped only when
// the master has an icon, and the player is not tested before the sprite
// is drawn in its colours, as the executable does.
// 0.896: the calls, their arguments, the tests and the stores follow the
// executable's; the rest is its frame (it zeroes the drawing context's
// 0x34 bytes before its constructor, keeps the flag of the icon in a slot)
// and its block order (two attempts made: the frame as an int, as a short).
void TRIBE_Scenario_Editor_Panel_Object::draw()
{
    int iconShown = 0;
    if (m_mode == 2) {
        draw_scores();
        return;
    }
    if (m_placedMaster == NULL)
        return;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.width + m_rect.x, m_rect.height + m_rect.y);
    m_renderArea->ClearIndex(&rect, 0, false);
    if (m_renderArea->Lock("object_panel::draw") != NULL) {
        RGE_Master_Static_Object *master = m_placedMaster;
        iconShown = 1;
        short frame = master->m_iconId;
        if (frame == -1) {
            if (master->m_standingSprite != NULL) {
                iconShown = 0;
                int left;
                int top;
                int right;
                int bottom;
                if (master->m_standingSprite->getFrameBounds(&left, &top, &right, &bottom, 0))
                    m_placedMaster->m_standingSprite->drawFrame(0, 0, m_rect.x - left + 10, m_rect.y - top + 0x28,
                                                           m_player->m_displayColor, m_renderArea, 0, -1, 0);
            }
        } else {
            TShape *shape;
            if (master->m_unitLevel == 2 || master->m_unitLevel == 10) {
                frame += static_cast<TRIBE_Master_Building_Object *>(master)->m_graphicsAngle;
                shape = m_buildingShapes[m_culture].pointer;
            } else
                shape = m_unitShape.pointer;
            if (m_player != NULL)
                g_shapeDrawOptions.m_playerColor = (unsigned char)m_player->m_displayColor->m_playerColorBase;
            shape->shape_draw(m_renderArea, m_rect.x + 2, m_rect.y + 0x21, frame, NULL, &g_shapeDrawOptions);
        }
        m_renderArea->Unlock("object_panel::draw");
    }
    if (m_renderArea->AcquireDC("object_panel::draw") != NULL) {
        {
            ui::DrawContext context(m_renderArea);
            SetBkMode(m_renderArea->m_dc, TRANSPARENT);
            SetTextColor(m_renderArea->m_dc, ui::Color(0xffffff, false).ToColorRef());
            HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, m_font.pointer->m_font);
            char text[100];
            if (m_player != NULL) {
                g_game->getTypedStringWithValue(0x69, m_player->m_index, 0, text, 100);
                if (strcmp(text, "Unknown") == 0)
                    strcpy_s(text, "Gaia");
                DrawString(&context, text, strlen(text), ui::Position(m_rect.x + 2, m_rect.y));
            }
            char name[100];
            if (m_placedMaster->m_nameStringId < 1)
                name[0] = '\0';
            else
                g_game->get_string(m_placedMaster->m_nameStringId, name, 100);
            if (name[0] == '\0')
                strcpy_s(name, m_placedMaster->m_name.cString());
            formatText(text, "%s", name);
            DrawString(&context, text, strlen(text), ui::Position(m_rect.x + 2, m_rect.y + 0xf));
            if (iconShown) {
                formatMessage(name, "%d/%d", (int)m_placedMaster->m_hitPoints, (int)m_placedMaster->m_hitPoints);
                DrawString(&context, name, strlen(name), ui::Position(m_rect.x + 5, m_rect.y + 0x55));
                SelectObject(m_renderArea->m_dc, oldFont);
                SelectClipRgn(m_renderArea->m_dc, NULL);
            }
        }
        m_renderArea->ReleaseDC("object_panel::draw");
    }
    if (!iconShown)
        return;
    RGE_Master_Combat_Object *combat = static_cast<RGE_Master_Combat_Object *>(m_placedMaster);
    int line = 0;
    unsigned char level = combat->m_unitLevel;
    if (level == 3 || level == 9 || level == 4 || level == 5 || level == 6 || level == 7 || level == 12) {
        if (level == 3 || level == 4) {
            draw_item_value(0, 7, 1, combat->m_displayedAttack, combat->m_displayedAttack);
            line = 1;
            combat = static_cast<RGE_Master_Combat_Object *>(m_placedMaster);
        }
        if (combat->m_unitLevel == 4 || combat->m_unitLevel == 6) {
            draw_item_value(line, 8, 1, combat->m_displayedArmor, combat->m_displayedArmor);
            combat = static_cast<RGE_Master_Combat_Object *>(m_placedMaster);
            line++;
        }
        short pierce = getMasterPierceArmor();
        if (combat->m_unitLevel == 4 || combat->m_unitLevel == 6) {
            draw_item_value(line, 10, 1, pierce, pierce);
            combat = static_cast<RGE_Master_Combat_Object *>(m_placedMaster);
            line++;
        }
        if (combat->m_unitLevel == 4 || combat->m_unitLevel == 6)
            draw_item_value(line, 6, 1, (short)(int)combat->m_displayedRange, pierce);
    } else if (level == 1) {
        short held = -1;
        int i;
        for (i = 0; i < 3; i++) {
            if (combat->m_attributeAmountHeld[i] > 0.0f) {
                held = combat->m_attributeTypeHeld[i];
                break;
            }
        }
        switch (held) {
        case 0:
        case 15:
        case 16:
        case 17:
            draw_item_value(0, 2, 0, (int)combat->m_attributeAmountHeld[i], 0);
            break;
        case 1:
            draw_item_value(0, 0, 0, (int)combat->m_attributeAmountHeld[i], 0);
            break;
        case 2:
            draw_item_value(0, 1, 0, (int)combat->m_attributeAmountHeld[i], 0);
            break;
        case 3:
            draw_item_value(0, 3, 0, (int)combat->m_attributeAmountHeld[i], 0);
            break;
        }
    } else if (level == 2 || level == 10) {
        draw_item_value(0, 7, 1, combat->m_displayedAttack, combat->m_displayedAttack);
        combat = static_cast<RGE_Master_Combat_Object *>(m_placedMaster);
        draw_item_value(1, 8, 1, combat->m_displayedArmor, combat->m_displayedArmor);
        int range = (int)static_cast<RGE_Master_Combat_Object *>(m_placedMaster)->m_maxRange;
        draw_item_value(2, 6, 1, range, range);
    }
}

// 0x8d2d30
// A line of numbers: the icon of an item (itemicon.shp's frame, none for
// -1) and a value by its format: 0 the value, 1 the value with "+" the
// excess of value2 over it (the value alone when value2 is not above it),
// 2 "value/value2", 3 "value%"; another format draws only the icon. The
// text in white, at the line's place.
void TRIBE_Scenario_Editor_Panel_Object::draw_item_value(int line, int icon, int format, int value, int value2)
{
    if (m_itemShape.pointer != NULL && icon != -1 && m_renderArea->Lock("object_panel::draw_item") != NULL) {
        m_itemShape.pointer->shape_draw(m_renderArea, m_rect.x + 0x3c, m_rect.y + line * 0x12 + 0x1e, icon, NULL,
                                        &g_shapeDrawOptions);
        m_renderArea->Unlock("object_panel::draw_item");
    }
    char text[20];
    switch (format) {
    case 0:
        formatText(text, "%d", value);
        break;
    case 1:
        if (value2 > value)
            formatMessage(text, "%d+%d", value, value2 - value);
        else
            formatText(text, "%d", value);
        break;
    case 2:
        formatText(text, "%d/%d", value, value2);
        break;
    case 3:
        formatText(text, "%d%%", value);
        break;
    default:
        return;
    }
    if (text[0] != '\0' && m_renderArea->AcquireDC("object_panel::draw_item") != NULL) {
        SetBkMode(m_renderArea->m_dc, TRANSPARENT);
        SetTextColor(m_renderArea->m_dc, ui::Color(0xffffff, false).ToColorRef());
        HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, m_font.pointer->m_font);
        {
            ui::DrawContext context(m_renderArea);
            DrawString(&context, text, strlen(text), ui::Position(m_rect.x + 100, m_rect.y + line * 0x12 + 0x20));
        }
        SelectObject(m_renderArea->m_dc, oldFont);
        SelectClipRgn(m_renderArea->m_dc, NULL);
        m_renderArea->ReleaseDC("object_panel::draw_item");
    }
}

// 0x8d2fd0
short TRIBE_Scenario_Editor_Panel_Object::getMasterPierceArmor()
{
    RGE_Master_Static_Object *master = m_placedMaster;
    if (master == NULL || master->m_masterType != 70)
        return 0;
    RGE_Master_Combat_Object *combat = static_cast<RGE_Master_Combat_Object *>(master);
    int armor = 0;
    for (int i = 0; i < combat->m_armorCount; i++) {
        if (combat->m_armors[i].type == 3)
            armor = combat->m_armors[i].amount;
    }
    return armor;
}

// 0x8d3010
// The mouse let go; handled (the base's object commands not run).
int TRIBE_Scenario_Editor_Panel_Object::mouse_left_up_action(int x, int y, int control, int shift)
{
    release_mouse();
    return 1;
}

// 0x8d3020
void TRIBE_Scenario_Editor_Panel_Object::setMaster(RGE_Master_Static_Object *master, WorldPlayer *player)
{
    m_placedMaster = master;
    m_player = player;
    if (player == NULL)
        m_culture = 0;
    else
        m_culture = player->m_culture;
}

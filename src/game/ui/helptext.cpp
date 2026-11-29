// helptext.cpp: the help texts of the game's buttons and screens
// (helptext.h): a text of the string tables with its tags filled in from a
// unit type or a technology, and its changes of font. Styled panels (their
// rollover help and their texts of a unit, engine/ui/styledpanel.cpp), the
// achievements screen and the game's screens call it.
//
// Original path: not known; game/ui/helptext.cpp is provisional (the code
// reads the game's world, so it is the game's, not the engine's). The file
// runs from 0x773dc0 to 0x774f80. terrain.cpp lies in front (its last
// function, Terrain::destroy, is at 0x773d00); the file behind
// starts at 0x774f80 with the instances of templates it is the first to need, which
// only its reading of the map's tile sets (0x775640) and the map's code call.
// The compiler emitted this file's functions in the order of their decorated
// names: the instance of std::vector's _Emplace_reallocate that the help text
// needs (0x773dc0, called from nowhere else), then the help text (0x773f70),
// then the comparison of a tag (0x774f60), which only the help text calls.
// The names are ours, chosen to sort in that order. Nothing in the file has
// a static initialiser.
//
// Not written here, as the compiler writes it:
//   0x773dc0   std::vector's _Emplace_reallocate, for the font changes

#include "game/ui/helptext.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/strformat.h"
#include "engine/localization/common/utf8.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/textpanel.h"
#include "game/game.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "masterplayer.h"
#include "tmasterobject.h"
#include "techtree.h"

// Defined here.

int TagCompare(const String &tag, const char *name);

namespace {

// The text of a string by number, "" when there is none. The executable
// expands it at each use, which the compiler does not do by itself in a
// function this long.
__forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    if (text == NULL)
        return "";
    return text;
}

// What the help text is reading: its text, or the name of a tag.
enum {
    READING_TEXT = 0,
    READING_TAG = 1,
};

// The font of a part of the text: the index of one of the four of the text
// panel's fonts (FontSet).
enum HelpFont {
    FONT_NORMAL = 0,
    FONT_BOLD = 1,
    FONT_ITALIC = 2,
    FONT_BOLD_ITALIC = 3,
};

// The formatting constructor of two arguments, expanded where the executable
// expands it (the <range> tag; lever y).
static __forceinline String formatString(const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return String(format, 2, arguments);
}

} // namespace

// 0x773f70
// The cost is found first: of the technology in the shown player's tree or
// the world's, or of the unit type in the shown player's types or the first
// template player's (a unit type only when it is a unit or a building, which
// the other tags then show). The text is then read a character at a time
// (UTF-8): a tag is gathered between < and >, and replaced at the >. A
// change of font is recorded where the text has got to.
//
// The compiler here inlines String's formatting constructor up to the tag
// <attack> and calls it from <range> on; the executable inlines <range>'s
// too (it stops at <armor>). <range>'s goes through a forced-inline helper
// (0.891); what is left is the frame: the order the
// temporaries are placed in (layout only).
FormattedText FormatHelpText(const char *text, int id, bool isTech)
{
    FormattedText result = FormattedText();
    TRIBE_Master_Combat_Object *unit = NULL;
    short food = 0;
    short wood = 0;
    short stone = 0;
    short gold = 0;
    RGE_Master_Static_Object *object = NULL;
    short types[3];
    short amounts[3];
    WorldPlayer *player;
    if (g_game->world.get() != NULL &&
        (player = g_game->getViewedPlayer()) != NULL) {
        if (isTech == true) {
            PlayerTechTree *techTree = player->m_techTree;
            if (techTree != NULL && id >= 0 && id < techTree->m_count) {
                techTree->getTechCost(id, &types[0], &amounts[0], &types[1], &amounts[1], &types[2], &amounts[2]);
                for (int i = 0; i < 3; i++) {
                    switch (types[i]) {
                    case 0:
                        food += amounts[i];
                        break;
                    case 1:
                        wood += amounts[i];
                        break;
                    case 2:
                        stone += amounts[i];
                        break;
                    case 3:
                        gold += amounts[i];
                        break;
                    }
                }
            }
        } else if (id >= 0 && id < player->m_masterObjectCount) {
            object = player->m_masterObjects[id];
        }
    } else if (isTech == true) {
        // Through World (TYPE_world's raw +0x204 misses it in the
        // browser, whose World lies 4 bytes on from +0x190).
        World *world = static_cast<World *>(g_game->world.get());
        if (world != NULL && world->m_techTree != NULL && id >= 0 && id < world->m_techTree->m_count) {
            world->m_techTree->getTechCost(id, &types[0], &amounts[0], &types[1], &amounts[1], &types[2], &amounts[2]);
            for (int i = 0; i < 3; i++) {
                switch (types[i]) {
                case 0:
                    food += amounts[i];
                    break;
                case 1:
                    wood += amounts[i];
                    break;
                case 2:
                    stone += amounts[i];
                    break;
                case 3:
                    gold += amounts[i];
                    break;
                }
            }
        }
    } else {
        BaseWorld *world = g_game->world.get();
        if (world != NULL) {
            RGE_Master_Player *masterPlayer = world->m_masterPlayers[0];
            if (id >= 0 && id < masterPlayer->m_masterObjectCount)
                object = masterPlayer->m_masterObjects[id];
        }
    }
    if (object != NULL && (object->m_masterType == 70 || object->m_masterType == 80)) {
        unit = static_cast<TRIBE_Master_Combat_Object *>(object);
        for (int i = 0; i < 3; i++) {
            switch (unit->m_resourceCosts[i].type) {
            case 0:
                food += unit->m_resourceCosts[i].amount;
                break;
            case 1:
                wood += unit->m_resourceCosts[i].amount;
                break;
            case 2:
                stone += unit->m_resourceCosts[i].amount;
                break;
            case 3:
                gold += unit->m_resourceCosts[i].amount;
                break;
            }
        }
    }

    String tag;
    String output;
    output.SetBufferSize(strlen(text) + 1);
    int reading = READING_TEXT;
    HelpFont font = FONT_NORMAL;
    const char *at = text;
    while (*at != '\0') {
        char c = *at;
        if (c == '<') {
            reading = READING_TAG;
            tag.Clear(false);
        } else if (c == '>') {
            if (TagCompare(tag, "cost") == 0) {
                output += localizedText(20200);
                bool any = false;
                if (food == 0 && wood == 0 && stone == 0 && gold == 0) {
                    output += String("%s", localizedText(20207));
                } else {
                    if (food > 0) {
                        output += String("%d %s", food, localizedText(4301));
                        any = true;
                    }
                    if (wood > 0) {
                        if (any)
                            output += ", ";
                        output += String("%d %s", wood, localizedText(4302));
                        any = true;
                    }
                    if (stone > 0) {
                        if (any)
                            output += ", ";
                        output += String("%d %s", stone, localizedText(4303));
                        any = true;
                    }
                    if (gold > 0) {
                        if (any)
                            output += ", ";
                        output += String("%d %s", gold, localizedText(4304));
                    }
                }
            } else if (TagCompare(tag, "hp") == 0) {
                if (!isTech && unit != NULL)
                    output += String("%s%d", localizedText(20201), unit->m_hitPoints);
                else
                    output += "<invalid tag>";
            } else if (TagCompare(tag, "attack") == 0) {
                if (!isTech && unit != NULL)
                    output += String("%s%d", localizedText(20202), unit->m_displayedAttack);
                else
                    output += "<invalid tag>";
            } else if (TagCompare(tag, "range") == 0) {
                if (!isTech && unit != NULL)
                    output += formatString("%s%.2f", localizedText(20203), unit->m_displayedRange);
                else
                    output += "<invalid tag>";
            } else if (TagCompare(tag, "armor") == 0) {
                if (!isTech && unit != NULL)
                    output += String("%s%d", localizedText(20204), unit->m_displayedArmor);
                else
                    output += "<invalid tag>";
            } else if (TagCompare(tag, "piercearmor") == 0) {
                if (!isTech && unit != NULL)
                    output += String("%s%d", localizedText(20205), unit->m_displayedPierceArmor);
                else
                    output += "<invalid tag>";
            } else if (TagCompare(tag, "garrison") == 0) {
                if (!isTech && unit != NULL)
                    output += String("%s%d", localizedText(20206), unit->m_garrisonCapacity);
                else
                    output += "<invalid tag>";
            } else {
                bool fontChanged = true;
                if (TagCompare(tag, "b") == 0) {
                    switch (font) {
                    case FONT_NORMAL:
                        font = FONT_BOLD;
                        break;
                    case FONT_BOLD:
                        font = FONT_NORMAL;
                        break;
                    case FONT_ITALIC:
                        font = FONT_BOLD_ITALIC;
                        break;
                    case FONT_BOLD_ITALIC:
                        font = FONT_ITALIC;
                        break;
                    }
                } else if (TagCompare(tag, "i") == 0) {
                    switch (font) {
                    case FONT_NORMAL:
                        font = FONT_ITALIC;
                        break;
                    case FONT_BOLD:
                        font = FONT_BOLD_ITALIC;
                        break;
                    case FONT_ITALIC:
                        font = FONT_NORMAL;
                        break;
                    case FONT_BOLD_ITALIC:
                        font = FONT_BOLD;
                        break;
                    }
                } else {
                    output += "<unknown tag>";
                    fontChanged = false;
                }
                if (fontChanged)
                    result.colors.emplace_back(output.Length(), static_cast<int>(font));
            }
            reading = READING_TEXT;
        } else if (reading == READING_TEXT) {
            const char *start = at;
            Utf8Skip(&at);
            for (const char *p = start; p < at; p++)
                output += *p;
            continue;
        } else if (reading == READING_TAG) {
            tag += c;
        }
        Utf8Skip(&at);
    }
    result.text = output;
    return result;
}

// 0x774f60
// 0 when a tag is a name, without regard to case (as _stricmp).
int TagCompare(const String &tag, const char *name)
{
    return _stricmp(tag.cString(), name);
}

// statusmessagescreen.cpp: see statusmessagescreen.h.
//
// The file runs from 0x701c50 to 0x7041d0: CopyText's instance for 500
// bytes (0x701c50, ucs2utf8.h's template), the constructor (0x701c70), two
// instances of the compiler's array destructor for the screen's handles
// (0x702210 for eight, 0x702260 for twenty-two), the deleting destructor
// (0x7022b0, the empty destructor with its body expanded), handle_user_command and setText. The code
// from 0x7041d0 on is the Steam store prompt's (game/ui/steamstoreprompt.cpp).

#include "game/ui/statusmessagescreen.h"

#include <stdlib.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/strformat.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commhandler/commplayerinfo.h"
#include "game/settings/difficulty.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gamespeed.h"
#include "game/settings/mapinfo.h"
#include "mapsize.h"
#include "ucs2utf8.h"
#include "keptoutofline.h"

// The text of a game text's number in the player's language, "" for none
// (-2) or when there is no such text. Inline: the binary expands it.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a key of the string tables, or "". Inline.
static inline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// A localized string as a text: its text, its number's (through the string
// tables, localizedText), its key's, or "". Inline.
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return localizedText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    return localizedString(text.m_keyOrText.cString());
}

// The same with a number's text taken from the interface's texts
// (StyledPanel::GetString). Inline.
static inline const char *interfaceText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return StyledPanel::GetString(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    return localizedString(text.m_keyOrText.cString());
}

// An empty text, made the first time it is asked for. Inline: the binary
// expands it (its static, 0xad13c8 with its guard 0xad13d4, is the one
// engine/json/json.h's emptySource returns, 0x442150).
static inline const String &emptyText()
{
    static const String empty;
    return empty;
}

// The formatting into a buffer the executable inlines everywhere, with a
// size of 0x1000 whatever the buffer's, taking its arguments by value (as
// engine/result.cpp's FormatPlace and engine/ui/styledpanel.cpp's
// FormatPath).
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

// A mode by its number as a counted copy (GameOptions::getGameMode's way,
// which the executable expands here with a flag on its result).
static __forceinline ref_ptr<const GameMode> gameModeOf(int mode)
{
    return g_gameModes[mode];
}

// 0x701c50
template
void CopyText<500>(char (&buffer)[500], const char *text);

// 0x701c70
// 0.92 (FontSet::fill as std::array::fill): the
// calls, the arguments and the stores match; the executable keeps its two
// arguments and the rows' pointer in other slots of its frame.
// The rows' y counted unsigned, the executable's jb (same
// values).
StatusMessageScreen::StatusMessageScreen(const char *text, GameOptions *options)
    : ScreenPanel("Status Message Screen"), m_pointerHider(true)
{
    setup("scr_stms", 0xc3a5, 0);
    SetLabelStyle(ui::TextStyle::Normal);
    set_background_mode(1);
    set_design_size(ui::Position(0x280, 0x1e0));
    m_text = create_text(this, "", 0, 0x28, 0x280, 400, FontSetOf(1), true, false, true, -1, false);
    m_rows[0] = create_text(this, "", 0x19a, 0x53, 0x78, 0x28, FontSetOf(11), false, false, false, -1, false);
    OwnedHandle<TextPanel> *row = &m_rows[1];
    for (unsigned int y = 0x67; y < 0x20b; y += 0x14) {
        *row = create_text(this, "", 0x19a, y, 0x78, 0x14, FontSetOf(FontSet::Expanded{11}), false, false, false, -1, false);
        row++;
    }
    OwnedHandle<TextPanel> *playerRow = &m_playerRows[0];
    for (unsigned int y = 0x64; y < 0x104; y += 0x14) {
        *playerRow = create_text(this, "", 0x8c, y, 0xdc, 0x14, FontSetOf(FontSet::Expanded{11}), false, false, false, -1, false);
        playerRow++;
    }
    setText(text, options);
}

// 0x702210
// The player lines' array's destructor (std::array's, the compiler's), kept
// out of line for the constructor's unwinding.
KEPT_OUT_OF_LINE_CALLED(std::array<OwnedHandle<TextPanel>, 8>::~array);

// 0x702260
// The setting lines' (the same).
KEPT_OUT_OF_LINE_CALLED(std::array<OwnedHandle<TextPanel>, 22>::~array);

// 0x7022b0 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(StatusMessageScreen::~StatusMessageScreen);

// 0x7023a0
int StatusMessageScreen::handle_user_command(WPARAM wParam, LPARAM lParam)
{
    if (ScreenPanel *previous = get_previous_screen())
        return previous->handle_user_command(wParam, lParam);
    return 0;
}

// 0x7023c0
// Every exception state matches the executable's; the gap is
// the frame's slots and block order (not chased further).
// 0.82: the calls, their arguments and the branches match; the executable
// keeps the line's number and the options in its frame where this build
// keeps them in registers, so its frame offsets and loads differ (the order
// of the three buffers changes nothing).
//
// The lines, in order: the game's mode (or the scenario's file), the map's
// style and place and the map's size for a random map, the victory for a
// game of the mode 0 or 2, the treaty, the starting and ending ages, the
// difficulty, the resources, the positions, the reveal of the map, all the
// techs, the cheats (multiplayer), the population, the speed (multiplayer)
// and the teams; then each player's name and state in its colour.
// The speed line formatted by a call per branch.
// The mode's counted copy through gameModeOf, the executable's
// flagged temporary. The difficulty's copy has a flag bit
// too (2), but neither getDifficulty() nor a copyOf helper raises it
// (0.850 both): left as a plain temporary.
// The players' count read once, into a local
// copy.
void StatusMessageScreen::setText(const char *text, GameOptions *options)
{
    m_text.get()->set_text(String(text));
    if (options == NULL || options->mGameMode == 5) {
        for (OwnedHandle<TextPanel> &row : m_rows)
            row.get()->set_text(emptyText());
        for (OwnedHandle<TextPanel> &row : m_playerRows)
            row.get()->set_text(emptyText());
        m_text.get()->set_alignment(0, 0, 0);
        return;
    }
    m_text.get()->set_alignment(0, 1, 0);
    for (int i = 0; i < 20; i++)
        m_rows[i].get()->set_visible(0);

    char value[500];
    char line[500];
    char speed[500];
    int row;

    // The game's mode, or the scenario or campaign it plays.
    int mode = options->mGameMode;
    if (mode == 5 || mode == 3 || mode == 4) {
        formatText(line, get_text(0x25ed), options->mCustomScenarioOrCampaignFile.m_filePath.m_fileName.cString());
        m_rows[0].get()->set_word_wrap(true);
        m_rows[0].get()->set_text(line, std::vector<TextFontChange>());
        m_rows[0].get()->set_visible(1);
        row = 2;
    } else {
        m_rows[0].get()->set_text(
            String("%s: %s", localizedText(0x34c6),
                   interfaceText(gameModeOf(options->mGameMode).pointer->m_name))
                .cString(),
            std::vector<TextFontChange>());
        m_rows[0].get()->set_visible(1);
        row = 1;
    }

    // The map, for a game on a random map: its style, its place, its size.
    if (options->isRandomMapMode()) {
        const char *style;
        if (options->mGameMode != 3 && options->getMapType() - 0x31U <= 9) {
            style = get_text(0x34e7);
        } else if (options->mGameMode != 3 && options->getMapType() == 0x3b) {
            style = get_text(0x34fa);
        } else {
            int type = options->getMapType();
            if (type == 0x41 || type - 0x60U <= 10 || type - 0x75U <= 4)
                style = localizedString("SPECIAL_MAPS_LABEL");
            else
                style = get_text(0x34f9);
        }
        CopyText(value, style);
        formatText(line, "%s: %s", get_text(0x34f8), value);
        m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
        m_rows[row].get()->set_visible(1);

        const char *place;
        if (options->mGameMode != 3 && options->getMapType() == 0x3b) {
            place = options->mCustomRandomMapFile.m_filePath.m_fileName.cString();
        } else {
            MapInfo *map = getMapInfo(options->getUserChosenMapType());
            place = map != NULL ? map->m_name.GetText() : "";
        }
        CopyText(value, place);
        formatText(line, "%s: %s", get_text(0x34c7), value);
        m_rows[row + 1].get()->set_text(line, std::vector<TextFontChange>());
        m_rows[row + 1].get()->set_visible(1);
        row += 2;

        if (options->mGameMode == 3 || options->getMapType() - 0x31U > 9) {
            int type = options->getMapType();
            if (type != 0x41 && type - 0x60U > 10 && type - 0x75U > 4) {
                CopyText(value, getMapSizeName(options->mMapSize).GetText());
                formatText(line, get_text(0x25da), value);
                m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
                m_rows[row].get()->set_visible(1);
                row++;
            }
        }
    }

    // The victory, for a game of the mode 0 or 2.
    if (options->mGameMode == 0 || options->mGameMode == 2) {
        switch (options->mVictory.m_type) {
        case 1:
            CopyText(value, get_text(0x10e1));
            formatText(line, get_text(0x25bc), value);
            m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
            m_rows[row].get()->set_visible(1);
            break;
        case 11:
            CopyText(value, get_text(0x10ed));
            formatText(line, get_text(0x25bc), value);
            m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
            m_rows[row].get()->set_visible(1);
            break;
        case 7:
            // TODO(decomp): the executable divides the kind of victory (7),
            // not its amount, by ten.
            CopyText(value, get_text(0x10e9));
            formatText(line, get_text(0x25be), value, options->mVictory.m_type / 10);
            m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
            m_rows[row].get()->set_visible(1);
            break;
        case 8:
            // TODO(decomp): the kind of victory again, where its amount (the
            // years) would be expected.
            CopyText(value, get_text(0x10ea));
            formatText(line, get_text(0x25be), value, options->mVictory.m_type);
            m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
            m_rows[row].get()->set_visible(1);
            break;
        case 9:
            CopyText(value, get_text(0x10ec));
            formatText(line, get_text(0x25bc), value);
            m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
            m_rows[row].get()->set_visible(1);
            break;
        default:
            CopyText(value, options->isRandomMapMode() ? get_text(0x10ec) : get_text(0x10e7));
            formatText(line, get_text(0x25bc), value);
            m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
            m_rows[row].get()->set_visible(1);
            break;
        }
        row++;
    }

    // The treaty, in minutes.
    formatText(line, "%s: %d %s", localizedString("TREATY_LENGTH"), options->mTreatyLength,
               localizedString("MINUTES"));
    m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row].get()->set_visible(1);

    // The starting and ending ages: "Standard", "Dark Age" (0x106e) or the
    // age's own.
    if (options->mStartingAge == 0)
        get_string(0x10e7, value, 500);
    else if (options->mStartingAge == 1)
        get_string(0x106e, value, 500);
    else
        get_string(options->mStartingAge + 0x1067, value, 500);
    formatText(line, "%s: %s", get_text(0x34cb), value);
    m_rows[row + 1].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row + 1].get()->set_visible(1);
    if (options->mEndingAge == 0)
        get_string(0x10e7, value, 500);
    else if (options->mEndingAge == 1)
        get_string(0x106e, value, 500);
    else
        get_string(options->mEndingAge + 0x1067, value, 500);
    formatText(line, "%s: %s", get_text(0x34fb), value);
    m_rows[row + 2].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row + 2].get()->set_visible(1);

    // The difficulty.
    formatText(line, get_text(0x25e0),
               localizedText(ref_ptr<const Difficulty>(options->mrefDifficulty).pointer->m_name));
    m_rows[row + 3].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row + 3].get()->set_visible(1);

    // The resources.
    if (options->mResourceLevel == 0)
        get_string(0x10e7, value, 500);
    else
        get_string(options->mResourceLevel + 0x25e5, value, 500);
    formatText(line, get_text(0x25e5), value);
    m_rows[row + 4].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row + 4].get()->set_visible(1);

    // The positions, the map's reveal and all the techs: yes (0xfa3) or no
    // (0xfa4).
    if (options->mRandomizePositions)
        get_string(0xfa4, value, 500);
    else
        get_string(0xfa3, value, 500);
    formatText(line, get_text(0x25e9), value);
    m_rows[row + 5].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row + 5].get()->set_visible(1);
    CopyText(value, options->mVisibility != 0 ? get_text(0xfa3) : get_text(0xfa4));
    formatText(line, get_text(0x25b8), value);
    m_rows[row + 6].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row + 6].get()->set_visible(1);
    if (options->mFullTechTreeEnabled)
        get_string(0xfa3, value, 500);
    else
        get_string(0xfa4, value, 500);
    formatText(line, get_text(0x25ec), value);
    m_rows[row + 7].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row + 7].get()->set_visible(1);
    row += 8;

    // The cheats, in a multiplayer game.
    if (options->mMultiPlayerKind == 1) {
        CopyText(value, options->mCheatsEnabled ? get_text(0xfa3) : get_text(0xfa4));
        formatText(line, get_text(0x25bb), value);
        m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
        m_rows[row].get()->set_visible(1);
        row++;
    }

    // The population.
    formatText(line, get_text(0x25f0), options->mPopulationLimit);
    m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row].get()->set_visible(1);
    row++;

    // The speed, in a multiplayer game, locked or not.
    if (options->mMultiPlayerKind == 1) {
        // TODO(decomp): the executable has no else after the first test: a
        // speed of the number 0 is then named by the third text.
        if (options->mGameSpeed == getGameSpeed(0))
            get_string(0x332d, speed, 500);
        if (options->mGameSpeed == getGameSpeed(1))
            get_string(0x332e, speed, 500);
        else
            get_string(0x332f, speed, 500);
        if (options->mSpeedLocked)
            formatText(line, get_text(0x2643), speed);
        else
            formatText(line, get_text(0x2644), speed);
        m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
        m_rows[row].get()->set_visible(1);
        row++;
    }

    // The teams, locked or not.
    if (options->mTeamsLocked)
        get_string(0xfa3, value, 500);
    else
        get_string(0xfa4, value, 500);
    formatText(line, get_text(0x2645), value);
    m_rows[row].get()->set_text(line, std::vector<TextFontChange>());
    m_rows[row].get()->set_visible(1);

    // Each player: its name (with its state and ping in a multiplayer game),
    // outlined in its colour.
    CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
    OwnedHandle<TextPanel> *playerRow = &m_playerRows[0];
    CommPlayer *player = &g_commPlayers.m_players.m_items[0];
    for (unsigned int i = 0, iCount = count.m_value; i < iCount; i++) {
        CommPlayerInfo info(player, true);
        String ping;
        if (options->mMultiPlayerKind == 1)
            ping = String(" : %s ms", info.m_text.cString());
        String name = player->getDisplayName(0).getText() + ping;
        playerRow->get()->set_text(name.cString(), std::vector<TextFontChange>());
        const ColorPlayerSet *colors = player->getColors();
        playerRow->get()->m_styles[0] = ui::TextStyle(colors->m_normal, colors->m_outline, ui::TextStyle::Outlined);
        playerRow++;
        player++;
    }
}

// gamesetupscreen_setup.cpp: the game setup screen's factory: the panels and
// controls the screen is made of, which the executable keeps in
// game/ui/gamesetupscreen/gamesetupscreen.cpp (0x64f0e0; its own file is a
// split the reconstruction makes, beside gamesetupscreen.cpp, as
// playernamedropdowndata.cpp and gamesetupplayerlist.cpp are).
//
// Original path: game/ui/gamesetupscreen/gamesetupscreen.cpp (the path the
// file's check at 0x64f28b passes). The functions of this unit are the
// whole-screen factory 0x64f0e0, and the helpers of its file the other
// parts of the screen share (0x648790, 0x655a50, 0x658340).
//
// 0x64f0e0 is one long flat creation sequence: ScreenPanel::setup, then the
// Game tab's five controls (+0x27c, +0x288, +0x294, +0x2a0, +0x2ac), the
// lobby's list (the column titles and the eight player slots +0x2d0), the
// chat, the two input fields and the eight buttons, and then
// createGameTab (the Game tab, another unit's) and onSettingsChanged (the refresh
// hub, another unit's). It is the function that makes the screen exist.
//
// The member numbers are the header's (gamesetupscreen.h). The two button
// rectangles the executable reads from .data (0xaae048, 0xaae058) are the
// screen's globals (gamesetupscreen.h, defined in gamesetupscreen.cpp).
//
// tools/compare.py: the whole function is written, at 0.693 (3,654
// instructions against the executable's 3,695, every call matched). The
// difference is the stack layout: the executable's locals and its exception
// states are numbered as its source declared them, and this translation
// declares them in another order, so ebp-relative slots and the unwind state
// byte `mov byte ptr [ebp - 4], N` differ (0x34 against 0x32) although the
// instructions are the same otherwise. Its behaviour is the same.
// The options are asked
// of the screen again at the 11 places the executable calls 0x655d70 (the
// local kept for the others, as the executable keeps it at -0x198), and
// the 17 rollover helps built from a String and copied in (copyAssign;
// PanelHelp's constructor copies, engine/ui/panel.h). Left: the frame, the
// layout constants read from .data, and the title's id pushed from two
// branches where this build selects it (layout only).
// FontSet(int) is out of line as the executable
// calls it (engine/ui/textpanel.h, 0x472500), the local player's index kept
// as the typed index the call returns (read again at each use), the two
// button rectangles read from the file's data (gamesetupscreen.h) and the
// statistics' rating setter taking the typed index by value (lever w).
// Left: the frame (0x350 against 0x330 here) and the title's two pushes.
// Rule 61's levers change nothing: no make_unique, RESULT_CHECK or
// ref_ptr getter here; the 17 rollover helps' copies written member by
// member, through a pointer, or by a plain inline all compile the same.
// The executable keeps the help's own address (panel + 0xcc) and stores
// its number at +0xc, where this build keeps the panel and stores at
// +0xd8, and it spills about 45 more values to the frame (3,695
// instructions against 3,630): register allocation, layout only.
//
// Not reconstructed yet (placeholders below, declared, not defined): the
// methods of other units' classes the factory calls (GameSetupRows',
// CommHandler's, GameOptions', GameDataSet's, ModManager's, the mod's,
// CommPacketPreGameClientState's, the chat's, DropDownPanel's, the input
// field's, the screen's own handlers) and the constructor of a class whose
// file is not in the tree (ProgressBarPanel 0x719ad0).

#include "game/ui/gamesetupscreen/gamesetupscreen.h"

#include <stddef.h>

#include <functional>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/callback.h"
#include "engine/core/errors.h"
#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/progressbarpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/textstyle.h"
#include "engine/ui/uicolor.h"
#include "game/basegame.h"
#include "engine/ui/picturepanel.h"
#include "game/ai/aiscripts.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commpregameclientstate.h"
#include "game/comm/commpregamehoststate.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/gameversionmanager.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/settings/rankedgamestatus.h"
#include "game/ui/gamesetupscreen/playernamedropdowndata.h"
#include "tchat.h"

// The title of the lobby's column of mod files (gamesetupscreen.cpp's
// static, 0xaadff4): the setup copies it.
extern LocalizedString g_modManagerHeaderFilesText;


// What a function of a panel is set with (the panels' headers do not declare
// their setters; the assignment is std::function's copy, 0x4667c0).
template <class Function>
struct FunctionType {
    typedef Function type;
};
template <class Function>
static inline void setFunction(Function &member, const typename FunctionType<Function>::type &function)
{
    member = function;
}

// A rollover help assigned as the executable assigns it: made, then copied
// in (String's copy assignment, 0x432970), never moved.
template <class T>
static __forceinline void copyAssign(T &to, const T &from)
{
    to = from;
}


// The text of a game text's number in the player's language, "" for none
// (-2) or when there is no such text. Inline: the binary expands it at every
// use.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// A localized text as a text: its own text, its number's, its key's, or "".
// (The key was passed back to this function before: a const char * made a
// LocalizedString of it again, and the browser's stack overflowed.)
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return localizedText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *localized = g_localization->GetString(text.m_keyOrText.cString());
    return localized != NULL ? localized : "";
}

// 0x64f0e0, 0x653750 (lambda), 0x653890 (lambda), 0x6540d0 (lambda), 0x6538e0 (lambda), 0x653730 (lambda),
// 0x653cc0 (lambda), 0x653b50 (lambda), 0x653fb0 (lambda), 0x6538a0 (lambda), 0x653b80 (lambda),
// 0x654150 (lambda), 0x653cd0 (lambda), 0x653820 (lambda)
// The lobby title's help is put on its label and the lobby name's
// button hidden from a guest, as the executable does (the two
// statements' frame slots and states differ).
// The four lambdas of a player's line (0x653b80 the name's list, 0x654150
// the civilization's, 0x653cd0 the place's button, 0x653820 the team's)
// are exact: the executable passes the player's number to
// the handlers as a typed index by value (built in the argument's slot,
// `push ecx; mov ecx, esp; mov [ecx], eax`), which the handlers now take
// (0.55 to 0.83 with an int; checked in the browser:
// teams and civilizations chosen by clicks). The
// chat's destinations take the player as the index
// it is (pushed by value, as here).
// The computers' choices' constructor is declared noinline for
// addAiNames and expanded here (its Expanded tag, below).
// 0.782 by first divergence of the exception states:
// the font set temporaries and the name's font set are FontSetOf
// (textpanel.h; the name's expanded, FontSet::Expanded{11}), and the
// computers' choices' constructor expanded here (its Expanded tag). Every
// state of the executable now matches. Left: the frame's slots, and the
// inliner's budget (this build is 131 instructions shorter).
void GameSetupScreen::createControls()
{
    setup("scr3", 0xc385, 0);

    GameOptions *options = getGameOptions().pointer;
    if (m_comm->IsHost() && m_comm->isMultiplayer())
        options->resetOtherPlayers();

    // The state this computer has of the game: the data file's CRC (the
    // mod's, when one replaces it), this build's version, and the player.
    GameDataSet *dataSet = const_cast<GameDataSet *>(options->mrefDlcOptions.pointer->m_dataSet.pointer);
    unsigned int crc = dataSet->GetDataFileChecksum();
    if (ModPackage *mod = g_modManager->getDataMod())
        crc = mod->getDataChecksum();
    GameVersion version = g_gameVersionManager->getVersion();
    CommPlayerIndexExcludingGaia playerIndex = m_comm->getLocalPlayerIndex();
    // A saved game to restore keeps the player's choices.
    bool restoring = m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0;
    m_clientState.fill(&options->mPlayerInfo[playerIndex.m_value], version, crc, restoring);

    m_countdownStartTime = 0;
    m_countdownSecondShown = 0;
    m_inviteButton = NULL;
    m_techTreeButton = NULL;

    debug_srand(__FILE__, __LINE__, TimeSystem::GetMilliseconds()); // :341
    if (m_comm->IsHost())
        m_comm->m_hostState2.m_randomSeed = TimeSystem::GetMilliseconds();

    // The players' CRCs and versions: this player's in a multiplayer game
    // (when it is in the lobby), every player's in a single player one.
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        if (isMultiplayerHost()) {
            options->mPlayerInfo[playerIndex.m_value].mMultiPlayerGameVersion = version;
            options->mPlayerInfo[playerIndex.m_value].mDatFileCrc = crc;
        }
    } else {
        for (int i = 0; i < 8; i++) {
            options->mPlayerInfo[i].mMultiPlayerGameVersion = version;
            options->mPlayerInfo[i].mDatFileCrc = crc;
        }
    }

    // The statistics of the eight players, with their ratings of the two
    // leaderboards.
    for (unsigned int i = 0; i < 8; i++) {
        m_comm->m_provider->m_stats->setPlayerRating(CommPlayerIndexExcludingGaia(i), options->mPlayerInfo[i].mPlayer_RM_ELO,
                                                     options->mPlayerInfo[i].mPlayer_DM_ELO);
    }

    m_comm->m_commandLog.init();
    g_chat->ClearLines();
    for (unsigned int i = 1; i < 9; i++) {
        g_chat->setDestination(CommPlayerIndexIncludingGaia(i), true);
        g_chat->setOtherDestination(CommPlayerIndexIncludingGaia(i), false);
    }

    set_design_size(ui::Position(800, 600));
    m_labelStyle = ui::TextStyle(ui::Color(g_uiColors[ColorPreset::Black]),
                                 ui::Color(g_uiColors[ColorPreset::Black]), ui::TextStyle::Normal);
    set_margins(true, 210, 50, 210, 20);

    // The Game tab's main text (its rollover help) and, over it, the game
    // type's own title.
    m_rolloverText = create_text(this, "", 390, 506, 393, 94, FontSetOf(11), false, false, true, -1, false);
    apply_text_colors(static_cast<TextPanel *>(m_rolloverText.get()));
    set_help_text(static_cast<TextPanel *>(m_rolloverText.get()), true);

    m_gameTitleText = create_text(this, localizedText(getGameOptions().pointer->mMultiPlayerKind == 1 ? 0x25ce : 0x240a),
                            g_setupLobbyNameButtonRect.x + g_setupLobbyNameButtonRect.width, -15,
                            g_setupResetButtonRect.x - g_setupLobbyNameButtonRect.width - g_setupLobbyNameButtonRect.x, 37,
                            FontSetOf(1), true, false, false, -1, false);

    if (options->mMultiPlayerKind == 0)
        options->mGameTitle = String(localizedText(0x240a));

    // The tech tree's icon, as a button without a text: the portrait of the
    // type of game's help.
    m_techTreeButton = create_button(this, -2, 0, 237, 490, 37, 37, 0, 0, 0, std::function<void()>());
    ref_ptr<ui::Drawable> image;
    FatalOnFailure(ui::g_imageFactoryManager->CreateImage(
        FilePath(StoragePoint::TEXTURES, String("ui\\tech-tree-icon.png")).Resolve().cString(), image));
    static_cast<ButtonPanel *>(m_techTreeButton.get())->SetDrawable(image.pointer);
    copyAssign<PanelHelp>(m_techTreeButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(30214)), 35));
    static_cast<ButtonPanel *>(m_techTreeButton.get())->set_on_click([this] { showTechTree(); });

    // The lobby's list: the columns of the hourglass, the names, the pings,
    // the civilizations, the players' numbers (the colours), the teams and
    // the files, each with its title and its width.
    GameSetupRows *rows = &m_playerRows;
    rows->setColumnTitle(0, LocalizedString(), 0x12);
    rows->setColumnTitle(1, LocalizedString(0x25d0), 0xb4);
    rows->setColumnTitle(6,
                       getGameOptions().pointer->mMultiPlayerKind == 0 ? LocalizedString() : g_modManagerHeaderFilesText,
                       0x32);
    rows->setColumnTitle(2, LocalizedString(0x2641), 0x28);
    rows->setColumnTitle(3, LocalizedString(0x25d1), 0x8c);
    rows->setColumnTitle(4, LocalizedString(0x25ae), 0x28);
    rows->setColumnTitle(5, LocalizedString(0x25af), 0x23);

    // The computer players the game offers, as the player-name drop-down
    // lists' choices.
    std::vector<AiScript> scripts = getAiScripts(getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer);
    m_aiNames.clear();
    for (std::vector<AiScript>::iterator script = scripts.begin(); script != scripts.end(); ++script) {
        m_aiNames.push_back(ref_ptr<PlayerNameDropDownDataAi>(
            new PlayerNameDropDownDataAi(PlayerNameDropDownDataAi::Expanded(), String(localizedText(script->m_name)), String(script->m_fileName))));
    }

    // The eight players' lines: the picture that turns behind the chosen
    // player (the hourglass), the name's drop-down list, the civilization's,
    // the colour's button and text, the team's button and text, the ping's
    // text and the progress bar of the player's files.
    for (int i = 0; i < 8; i++) {
        GameSetupPlayerSlot &slot = m_slots[i];

        slot.m_hourglassPicture =
            new PicturePanel(m_renderArea, this, ui::Rect(0, 0, 20, 20), "hourglas.slp", 0xcf09, 1);
        rows->setPanel(i, 0, slot.m_hourglassPicture.get());
        slot.m_hourglassPicture.get()->set_visible(0);

        // The player's name: a list of the people and computer players the
        // game knows. m_onChange passes the old line first.
        slot.m_nameDropDown = create_drop_down(this, 0, 0, 1, 1, 11, NULL);
        setFunction(static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->m_onChange,
                    [this, i](int previousLine, int newLine) { onPlayerNameChosen(ScenarioPlayerIndexNoGaia(i), previousLine, newLine); });
        copyAssign<PanelHelp>(slot.m_nameDropDown.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x75f9)), 35));
        rows->setPanel(i, 1, slot.m_nameDropDown.get());
        static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->ClearChoice();

        // The civilization: closed, then listed.
        slot.m_civilizationDropDown = create_drop_down(this, 0, 0, 1, 1, 11, NULL);
        copyAssign<PanelHelp>(slot.m_civilizationDropDown.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x75fa)), 35));
        rows->setPanel(i, 3, slot.m_civilizationDropDown.get());
        static_cast<DropDownPanel *>(slot.m_civilizationDropDown.get())->SetColumn(0, 0x18);
        setFunction(static_cast<DropDownPanel *>(slot.m_civilizationDropDown.get())->m_onChange,
                    [this, i](int previousLine, int newLine) { setPlayerCivilization(ScenarioPlayerIndexNoGaia(i), previousLine, newLine); });

        // The colour: the player's number, its faces set by the refresh.
        slot.m_colorButton = create_button(this, "", NULL, 0, 0, 1, 1, 11, 0, 1);
        copyAssign<PanelHelp>(slot.m_colorButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x7604)), 35));
        static_cast<ButtonPanel *>(slot.m_colorButton.get())->m_rightButtonEnabled = true;
        static_cast<ButtonPanel *>(slot.m_colorButton.get())->set_on_click([this, i] { setPlayerColor(ScenarioPlayerIndexNoGaia(i)); });
        rows->setPanel(i, 4, slot.m_colorButton.get());

        // The colour's text, shown instead of the button when the number is
        // not this player's to change; hidden first.
        {
            FontSetOf fonts(FontSet::Expanded{11});
            slot.m_colorText = create_text(this, "", 0, 0, 1, 1, fonts, true, true, false, -1, false);
        }
        m_playerRows.addPanel(i, 4, slot.m_colorText.get());
        static_cast<TextPanel *>(slot.m_colorText.get())->set_alignment(0, 0, 0);
        slot.m_colorText.get()->set_visible(0);

        // The team: a button of six faces, "-", 1 to 4 and "?", each with its
        // team's number as its id (1 to 6).
        slot.m_teamButton = create_button(this, "", NULL, 0, 0, 1, 1, 11, 0, 1);
        rows->setPanel(i, 5, slot.m_teamButton.get());
        copyAssign<PanelHelp>(slot.m_teamButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x7603)), 35));
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_face_count(6);
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->m_rightButtonEnabled = true;
        static_cast<ButtonPanel *>(slot.m_teamButton.get())
            ->SetTextColors(1, m_textColor, m_textBackgroundColor);
        static_cast<ButtonPanel *>(slot.m_teamButton.get())
            ->SetHighlightColors(1, m_focusColor, m_focusBackgroundColor);
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_text(0, "-");
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_notify_info(0, 1, 0);
        for (int face = 1; face < 5; face++) {
            char buffer[0x100];
            FormatArgument argument(face);
            FormatArgument *arguments[1] = {&argument};
            FormatToBuffer(buffer, 0x1000, "%d", 1, arguments);
            static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_text(face, buffer);
            static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_notify_info(face, face + 1, 0);
        }
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_text(5, "?");
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_notify_info(5, 6, 0);
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_on_click([this, i, &slot] {
            setPlayerTeam(ScenarioPlayerIndexNoGaia(i), static_cast<ButtonPanel *>(slot.m_teamButton.get())->m_state);
        });

        // The team's text; then a font-11 text in column 5 put in +0x24, which
        // the ping's text replaces below. TODO(decomp): the original's own
        // doing: the font-11 text made at 0x65113c is stored at the slot's
        // +0x24 (this+0x2f4), and the font-6 one made at 0x651266 replaces it
        // there; no other member holds it.
        {
            FontSetOf fonts(11);
            slot.m_teamText = create_text(this, "", 0, 0, 1, 1, fonts, true, true, false, -1, false);
        }
        static_cast<TextPanel *>(slot.m_teamText.get())->set_alignment(0, 0, 0);
        m_playerRows.addPanel(i, 5, slot.m_teamText.get());

        {
            FontSetOf fonts(11);
            slot.m_pingText = create_text(this, "", 0, 0, 1, 1, fonts, true, true, false, -1, false);
        }
        static_cast<TextPanel *>(slot.m_pingText.get())->set_alignment(0, 0, 0);
        m_playerRows.addPanel(i, 5, slot.m_pingText.get());

        {
            FontSetOf fonts(6);
            // Its second flag false: the executable pushes 0, -1, 0, 0, 1
            // (0x65124b to 0x651253).
            slot.m_pingText = create_text(this, "", 0, 0, 1, 1, fonts, true, false, false, -1, false);
        }
        rows->setPanel(i, 2, slot.m_pingText.get());
        apply_text_colors(static_cast<TextPanel *>(slot.m_pingText.get()));
        static_cast<TextPanel *>(slot.m_pingText.get())->set_text("", std::vector<TextFontChange>());
        slot.m_pingText.get()->set_visible(1);

        // How far the player's files got.
        slot.m_fileProgressBar = new ProgressBarPanel(this, ui::Rect(0, 0, 1, 1), g_uiColors[ColorPreset::Black50],
                                             m_focusBackgroundColor, m_focusColor, ui::Rect(2, 2, 6, 6));
        rows->setPanel(i, 6, slot.m_fileProgressBar.get());
    }

    if (getGameOptions().pointer->mMultiPlayerKind == 0) {
        rows->setColumnVisible(2, 0);
        rows->setColumnVisible(6, 0);
    }
    rows->layout(-8, 0x2e);

    // The lobby's chat, its input field, the name the lobby is given, and
    // the buttons that invite, reset, start or cancel.
    if (options->mMultiPlayerKind == 1) {
        m_chatLabel = create_text(this, 0x25d7, -8, 0x11b, 0x64, 0x14, FontSetOf(0), false, true, false, -1, false);
        m_chatText = create_text(this, "", -8, 0x12f, 0x1e0, 0x88, FontSetOf(10), false, false, false, -1, false);
        m_chatScrollBar = reinterpret_cast<int>(create_auto_scrollbar(static_cast<TextPanel *>(m_chatText.get())));
        m_chatEdit = create_input(this, reinterpret_cast<int>(static_cast<const char *>("")), 0xf7, 0,
                                 ui::Rect(-8, 0x1bd, 0x1e0, 0x17), true, false, true, false);
        copyAssign<PanelHelp>(m_chatEdit.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x75fe)), 35));
        apply_text_colors(static_cast<TextPanel *>(m_chatText.get()));
        copyAssign<PanelHelp>(m_chatText.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x75fd)), 35));
        static_cast<TextPanel *>(m_chatText.get())->remove_all_lines();
        static_cast<TextPanel *>(m_chatText.get())
            ->set_background(new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
        static_cast<TextPanel *>(m_chatText.get())->m_reservedWidth = 0x14;
        setFunction(static_cast<EditPanel *>(m_chatEdit.get())->m_onEnter, [this] { sendChatLine(); });

        m_changeLobbyNameButton = create_button(this, 0x29819, 0, g_setupLobbyNameButtonRect.x, g_setupLobbyNameButtonRect.y,
                                  g_setupLobbyNameButtonRect.width, g_setupLobbyNameButtonRect.height, 4, 0, 1,
                                  std::function<void()>()); // notifyId 1: `push 1` at 0x6519c2
        static_cast<ButtonPanel *>(m_changeLobbyNameButton.get())->set_on_click([this] { editGameTitle(); });

        // The lobby name takes 63 characters (`push 0x3f` at 0x651a7d,
        // not 300, the field's width; argsrcscan.py).
        m_gameTitleEdit = create_input(this, reinterpret_cast<int>(static_cast<const char *>("")), 0x3f, 0,
                                 ui::Rect(150, -15, 300, 23), true, false, true, false);
        // The help goes to the game title's label (+0x288, `push [edi + 0x288]`
        // at 0x651b3f), and a guest does not see the lobby name's button
        // (0x651bbd; fieldscan: the help is on the label, not the
        // input, and the button hidden).
        copyAssign<PanelHelp>(m_gameTitleText.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x2981a)), 35));
        static_cast<EditPanel *>(m_gameTitleEdit.get())->setText(options->mGameTitle.cString());
        m_gameTitleEdit.get()->set_visible(0);
        if (!m_comm->IsHost())
            m_changeLobbyNameButton.get()->set_visible(0);
    }

    // The reset button, in every game: the game's settings back to their
    // defaults and every row of the Game tab shown again. A lobby's guest
    // does not see it.
    m_resetButton = create_button(this, 0x2660, 0, g_setupResetButtonRect.x, g_setupResetButtonRect.y, g_setupResetButtonRect.width,
                              g_setupResetButtonRect.height, 4, 0, 1, std::function<void()>()); // notifyId 1: `push 1` at 0x651c16
    static_cast<ButtonPanel *>(m_resetButton.get())->set_on_click([this] {
        getGameOptions().pointer->resetGame();
        m_startingAgeVisible = 1;
        m_endingAgeVisible = 1;
        m_resourcesVisible = 1;
        m_mapSizeVisible = 1;
        m_victoryListNeedsRebuild = 1;
        m_victoryAmountListNeedsRebuild = 0;
    });
    copyAssign<PanelHelp>(m_resetButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x7647)), 35));
    if (options->mMultiPlayerKind == 1 && !m_comm->IsHost())
        m_resetButton.get()->set_visible(0);

    m_clientState.m_isReady = false;

    // The lobby's invite button and the lobby's name's text.
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        m_inviteButton = create_button(this, g_localization->GetString("INVITE"), NULL, 0x118, 0x1ea, 0x64, 0x25, 11, 0,
                                  0);
        copyAssign<PanelHelp>(m_inviteButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x7601)), 35));
        static_cast<ButtonPanel *>(m_inviteButton.get())->set_on_click([this] { inviteFriend(); });
        m_rankedStatusText = create_text(this, "", -8, 0x16, 0x1e0, 0x18, FontSetOf(11), false, true, false, -1, false);
        static_cast<TextPanel *>(m_rankedStatusText.get())->set_word_wrap(true);
        static_cast<TextPanel *>(m_rankedStatusText.get())->set_alignment(1, 0, 0);
        showRankedGameStatus(getGameOptions().pointer, static_cast<TextPanel *>(m_rankedStatusText.get()));
    }

    if (getGameOptions().pointer->mMultiPlayerKind == 0) {
        // A single player game: start it, or go back.
        m_startGameButton = create_button(this, 0x25ee, 0, 0x25, 0x226, 0xa4, 0x25, 0, 0, 0, std::function<void()>());
        copyAssign<PanelHelp>(m_startGameButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x75ff)), 35));
        static_cast<ButtonPanel *>(m_startGameButton.get())->set_on_click([this] { onStartClicked(); });
        set_focus_child(m_startGameButton.get());
        m_cancelButton = create_button(this, 0xfa2, 0, 0xd8, 0x226, 0xa4, 0x25, 0, 0, 0, std::function<void()>());
        copyAssign<PanelHelp>(m_cancelButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0xfa2)), 35));
    } else if (isMultiplayerHost()) {
        // The host of a lobby whose slot is open: ready, and the game's
        // settings are made valid, or leave.
        m_readyCheckBox = create_check_box(this, 0x25, 0x1e0, 0x25, 0x25, 0, 0);
        m_readyLabel = create_text(this, 0x25bf, 0x4f, 0x1e0, 0x96, 0x25, FontSetOf(0), false, true, false, -1, false);
        copyAssign<PanelHelp>(m_readyCheckBox.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x7602)), 35));
        setFunction(static_cast<ButtonPanel *>(m_readyCheckBox.get())->m_onToggle, [this](bool state) { setReady(state); });
        m_startGameButton = create_button(this, 0x25ee, 0, 0x25, 0x226, 0xa4, 0x25, 0, 0, 0, std::function<void()>());
        copyAssign<PanelHelp>(m_startGameButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x7605)), 35));
        m_startGameButton.get()->set_enabled(false);
        static_cast<ButtonPanel *>(m_startGameButton.get())->set_on_click([this] { onStartClicked(); });
        m_cancelButton = create_button(this, 0xfa2, 0, 0xd8, 0x226, 0xa4, 0x25, 0, 0, 0, std::function<void()>());
        copyAssign<PanelHelp>(m_cancelButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0xfa2)), 35));
        getGameOptions().pointer->makeValid();
        sendClientState();
    } else {
        // A player of a lobby whose slot is closed: the slot is opened or
        // closed, or leave.
        m_readyCheckBox = create_check_box(this, 0x25, 0x1e0, 0x25, 0x25, 0, 0);
        m_readyLabel = create_text(this, 0x25bf, 0x4f, 0x1e0, 0x96, 0x25, FontSetOf(0), false, true, false, -1, false);
        copyAssign<PanelHelp>(m_readyCheckBox.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x7602)), 35));
        setFunction(static_cast<ButtonPanel *>(m_readyCheckBox.get())->m_onToggle, [this](bool state) { setReady(state); });
        m_cancelButton = create_button(this, 0xfa2, 0, 0x7e, 0x226, 0xa4, 0x25, 0, 0, 0, std::function<void()>());
        copyAssign<PanelHelp>(m_cancelButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0xfa2)), 35));
    }

    // Escape leaves the game: the button is its hot key's.
    {
        ButtonPanel *leave = static_cast<ButtonPanel *>(m_cancelButton.get());
        leave->m_hotKey = 0x1b;
        leave->m_hotKeyShift = 0;
        leave->m_hotKeyControl = 0;
        leave->m_hotKeyAlt = 0;
        leave->set_on_click([this] { this->leave(); });
    }

    setupTabOrder();
    createGameTab();
    updateClientCivilization();
    onSettingsChanged();
    if (isNewMultiplayerGame()
        && options->mrefDlcOptions.pointer->m_dataSet.pointer->m_id == 1)
        announceCivilizationPool();

    // In a lobby, the screen listens to the lobby's own state.
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        m_lobbyStateChanged.connect(&m_comm->m_lobbyStateChanged, [this] { onLobbyStateChanged(); });
    }
}

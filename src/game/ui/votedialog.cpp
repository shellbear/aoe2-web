// votedialog.cpp: the vote dialog over the game's screen (votedialog.h).
//
// Original path: game/ui/votedialog.cpp, the path its checks pass (the
// constructor's log at line 355, commUpdate's at 496 to 566, logStatus's at
// 833 to 859). The unit runs from 0x6ae7c0 to 0x6b1ef0, behind
// TRIBE_Dialog_Sed_Menu's file (its slot 49 ends at 0x6ae7c0) and in front of
// forgottenslideshowscreen.cpp (0x6b1ef0):
// - 0x6ae7c0 and 0x6ae9f0: std::vector<Voter>'s push_back past its capacity
//   and the compiler's copy of a Voter, instances that sort first;
// - 0x6aeae0 and 0x6aecb0: the instances of SyncLogger's log template this
//   file logs with (a player and a text, a text and a player; declared in
//   Decomp/Placeholders.h);
// - the constructor (0x6aee80, with 0x6b0800, std::vector<Voter>'s range
//   destruction for its unwinding), std::vector<Voter>'s destructor
//   (0x6b0830), the compiler's destructor of a Voter (0x6b08e0) and of the
//   dialog (0x6b0980, 0x6b0c60 the deleting one), Handle<TextPanel>'s
//   assignment kept out of line (0x6b0c10), the members of the six lambdas'
//   std::functions (0x6b0c90 to 0x6b0e40; the calls, 0x6b0d80 to 0x6b0de0,
//   are jumps to the methods: the lambdas' bodies are those methods' calls),
//   three more of std::vector<Voter>'s (0x6b0d50, 0x6b0e50, 0x6b0ee0);
// - the methods, 0x6b1020 to 0x6b1e90.
//
// Not written here, as the compiler or the standard library writes them,
// or as SyncLogger's log template does (declared): the functions at 0x6ae7c0,
// at 0x6ae9f0, 0x6aeae0, 0x6aecb0, 0x6b0800, 0x6b0830, 0x6b08e0, 0x6b0980,
// at 0x6b0c10, 0x6b0c60, 0x6b0c90 to 0x6b0e40, 0x6b0d50, 0x6b0e50 and
// at 0x6b0ee0. The dialog's close (`delete this`) is folded with another
// file's at 0x5c79a0.

#include "game/ui/votedialog.h"

#include <stdlib.h>
#include <windows.h>

#include <algorithm>
#include <functional>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/callback.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "colortable.h"
#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commhandlervotecontroller.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commhandler/commplayerinfo.h"
#include "game/comm/commhandler/commplayertimer.h"
#include "game/comm/commpackets.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "tchat.h"
#include "ucs2utf8.h"

// A text of the string tables, "" when there is none. Inline: the binary
// expands it at every use.
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// What a function of a panel is set with (as game/ui/mainmenuscreen.cpp's):
// the panels' setters are inline, take the function the caller makes of a
// lambda, and copy it (std::function's copy assignment, 0x4667c0).
template <class Function>
struct FunctionType {
    typedef Function type;
};
template <class Function>
static inline void setFunction(Function &member, const typename FunctionType<Function>::type &function)
{
    member = function;
}

inline void VoteDialog::appendChatLine(int line)
{
    char buffer[0x200];
    char *text = buffer;
    const char *chatLine = g_chat->GetLine(line);
    if (chatLine != NULL) {
        CopyText(buffer, 0x200, chatLine);
        unsigned char color;
        bool flag;
        stripChatPrefix(&text, &color, &flag);
    } else {
        buffer[0] = 0;
    }
    std::vector<TextFontChange> colors;
    m_chat.get()->wrap_text(text, &colors, 0);
}

// 0x6aee80
// The dialog listens to the players dropping out, counts the players and
// loads the colours' shape; set up in its parent's look, it shows a title
// (0x23c5 for a drop, 0x23c7 for a save) and, for a drop, the seconds left
// (45 at first); the columns' titles; a line for each person in the game
// (a person with a place in the world, a connection, not resigned): the
// name, "--" and the text 0x3330; the three radio buttons of this
// computer's vote, and for a drop a button to leave the game; the chat's
// lines so far, its title, its field (not for a spectator) and its title
// of the vote. A player who left or a spectator cannot vote (the first two
// buttons disabled; the third is "Exit" for one who left). Every line
// shows a wait; when this computer's connection is not steady it is logged.
// Same 0.83: the calls, their arguments, the tests and the stores are the
// executable's in its order; the frame differs (the slots of the
// temporaries, which the executable shares), and the executable expands the
// chat lines' std::vector destructors where this build calls them.
VoteDialog::VoteDialog(ScreenPanel *parent, int kind, CommHandlerVoteController *controller)
    : DialogPanel("Vote System Dialog", parent, ui::Position(0x208, 0x212)), m_kind((unsigned char)kind),
      m_controller(controller), m_connected(true)
{
    m_playerDropped.connect(&g_commHandler->m_playerDropped,
                            [this](const CommPlayerDroppedMessage &message) { onPlayerDropped(message.m_player); });
    m_playerCount = countPlayers();
    m_infoTime = 0;
    m_startTime = TimeSystem::GetMilliseconds();
    m_playerButtonShape = TShape::LoadShared("dlg_plbn.shp", 0xc63a, StoragePoint(0x12));
    if (setup(parent->get_popup_info_name(), parent->get_popup_info_id()) == 0)
        return;

    char text[200];
    FormatToBuffer(text, 0x1000, get_text(m_kind == 1 ? 0x23c5 : 0x23c7), 0, NULL);
    m_title = create_text(this, text, 0xa, 3, m_rect.width - 0x14, 0x28, FontSetOf(1), true, true, false, -1, false);
    m_nameTitle = create_text(this, 0x333d, 0x32, 0x25, 0xbe, 0x1e, FontSetOf(4), false, true, false, -1, false);
    m_infoTitle = create_text(this, 0x333e, 0xf0, 0x25, 0xbe, 0x1e, FontSetOf(4), false, true, false, -1, false);
    m_voteTitle = create_text(this, 0x333f, 0x140, 0x25, 0xbe, 0x1e, FontSetOf(4), false, true, false, -1, false);
    if (m_kind == 1) {
        FormatArgument seconds(45u);
        FormatArgument *arguments[] = {&seconds};
        FormatToBuffer(text, 0x1000, "%d", 1, arguments);
        m_timeLeft =
            create_text(this, text, m_rect.width - 0x50, 3, 0x50, 0x28, FontSetOf(1), true, true, false, -1, false);
    }

    CommPlayer *player = &g_commPlayers.m_players.m_items[0];
    for (int i = 8; i != 0; i--) {
        if (player->getWorldPlayer() != NULL && player->isPerson() && player->m_channel.pointer != NULL
            && !player->getWorldPlayer()->isResigned()) {
            Voter voter = Voter();
            voter.m_player = player;
            voter.m_status = CommPacketVote::WAIT_VOTE;
            int y = 0x41 + (int)m_voters.size() * 0x1e;
            voter.m_name = create_text(this, player->getDisplayName(0).m_name.cString(), 0x32, y, 0xbe, 0x1e,
                                       FontSetOf(0xb), false, true, false, -1, false);
            voter.m_info = create_text(this, "--", 0xf0, y, 0xbe, 0x1e, FontSetOf(0xb), false, true, false, -1, false);
            voter.m_vote = create_text(this, 0x3330, 0x140, y, 0xbe, 0x1e, FontSetOf(0xb), false, true, false, -1, false);
            voter.m_status = CommPacketVote::WAIT_VOTE;
            m_voters.push_back(voter);
        }
        player++;
    }

    m_yourVoteTitle = create_text(this, 0x333b, 0, 0x140, 0x5a, 0x1e, FontSetOf(4), true, true, false, -1, false);
    CommPlayer *local = g_commPlayers.getLocalPlayer();
    m_waitButton = create_button(this, 0x23bf, 0, 0x64, 0x140, 0x82, 0x1e, 0xa, 0, 0, std::function<void()>());
    setFunction(m_waitButton.get()->m_onClick, [this] { vote(CommPacketVote::WAIT_VOTE); });
    m_continueButton = create_button(this, 0x3331, 0, 0xf0, 0x140, 0x82, 0x1e, 0xa, 0, 0, std::function<void()>());
    setFunction(m_continueButton.get()->m_onClick, [this] { vote(CommPacketVote::CONTINUE_VOTE); });
    m_saveButton = create_button(this, 0x23c1, 0, 0x17c, 0x140, 0x82, 0x1e, 0xa, 0, 0, std::function<void()>());
    setFunction(m_saveButton.get()->m_onClick, [this] { vote(CommPacketVote::SAVE_AND_EXIT_VOTE); });
    ButtonPanel *buttons[3] = {m_waitButton.get(), m_continueButton.get(), m_saveButton.get()};
    m_waitButton.get()->set_radio_info(buttons, 3);
    m_continueButton.get()->set_radio_info(buttons, 3);
    m_saveButton.get()->set_radio_info(buttons, 3);
    m_waitButton.get()->set_radio_button();
    if (m_kind == 1) {
        m_quitButton = create_button(this, 0x333c, 0, 0xb4, 0x1ef, 0xb4, 0x1e, 0xa, 0, 0, std::function<void()>());
        setFunction(m_quitButton.get()->m_onClick, [this] { quit(); });
    }

    m_chat = create_text(this, "", 0xa, 0x165, 0x1f4, 0x60, FontSetOf(0xa), false, false, false, -1, false);
    m_chatScrollBar = create_auto_scrollbar(m_chat.get());
    m_chat.get()->m_look.SetBorder(new ui::BevelledBorder(ui::BevelledBorder::Type(1), GetBevelColors()));
    m_chat.get()->remove_all_lines();
    m_chatTitle = create_text(this, 0x2668, 0, 0x1c9, 0x4b, 0x1e, FontSetOf(4), true, true, false, -1, false);
    if (!local->isSpectator()) {
        m_chatInput = static_cast<EditPanel *>(create_input(this, reinterpret_cast<int>(static_cast<const char *>("")),
                                                            100, 0, ui::Rect(0x42, 0x1ce, 0x1bb, 0x17), true, false,
                                                            true, false));
        m_chatInput.get()->set_help_info(PanelHelp(localizedText(0x7850), -1));
        setFunction(m_chatInput.get()->m_onEnter, [this] { sendChat(); });
    }

    if (g_chat->hasWrapped()) {
        int last = g_chat->GetLineCount();
        for (int line = last + 1; line < 50; line++)
            appendChatLine(line);
        for (int line = 0; line <= last; line++)
            appendChatLine(line);
    } else {
        int last = g_chat->GetLineCount();
        for (int line = 0; line <= last; line++)
            appendChatLine(line);
    }
    m_chat.get()->scroll(7, 0, true);
    if (!local->isSpectator())
        set_focus_child(m_chatInput.get());
    m_shownTime = TimeSystem::GetMilliseconds();
    if (local->isHumanLeft() || local->isSpectator()) {
        m_waitButton.get()->set_enabled(false);
        m_continueButton.get()->set_enabled(false);
        if (local->isHumanLeft())
            m_saveButton.get()->set_text(0, "Exit");
        else
            m_saveButton.get()->set_enabled(false);
    }
    for (unsigned int i = 1; i < 9; i++)
        setPlayerStatus(CommPlayerIndexIncludingGaia(i), CommPacketVote::WAIT_VOTE);
    if (!m_controller->isConnectionSteady()) {
        m_connected = false;
        if (g_syncLogger->FUN_0076bc60(6))
            g_syncLogger->FUN_0056b100(__FILE__, 355, 6, "--- VoteDialog: local player %d has bad connection.",
                                       (unsigned long)(local->m_index.m_value + 1));
    }
}

// 0x6b1020
// The connections first: another player's silent for 15 seconds while it
// is behind the comm handler's turn is voted a PROBLEM (while this
// computer's connection holds); this computer's own line shows a PROBLEM
// while its connection is not steady, and its PROBLEM is taken back (a
// wait sent) once it is. Then the votes: a save asked is called off by
// one vote to go on; everyone left voting to save saves; with one player
// or none left the game goes on; while a vote is awaited, for 45 seconds,
// nothing; else the players with a PROBLEM are dropped.
// Same 0.88: the calls, arguments, tests and stores match in order; the
// executable shares two slots for the logs' arguments across the three logs
// of the connections (their calls tail-merged), this build gives each its
// own, which moves the frame.
int VoteDialog::commUpdate(std::vector<CommPlayer *> *dropped)
{
    updateInfo();
    bool steady = true;
    unsigned int elapsed = TimeSystem::GetMilliseconds() - m_startTime;
    if (m_timeLeft.m_object != NULL) {
        unsigned int seconds = elapsed < 45000 ? (45000 - elapsed) / 1000 : 0;
        String text;
        FormatArgument argument(seconds);
        FormatArgument *arguments[] = {&argument};
        text.Format("%d", 1, arguments);
        m_timeLeft.get()->set_text(text);
    }
    if (!m_controller->isConnectionSteady()) {
        steady = false;
        m_connected = false;
    }
    unsigned int counts[5] = {};
    for (Voter &voter : m_voters) {
        if (voter.m_status != CommPacketVote::PROBLEM) {
            if (!voter.m_player->isLocal() && m_connected) {
                if (CommHandler::get() != NULL && CommHandler::get()->m_turn > voter.m_player->unk_0x4
                    && voter.m_player->hasTimedOut(15000)) {
                    if (g_syncLogger->FUN_0076bc60(6))
                        g_syncLogger->FUN_00578400(__FILE__, 496, 6,
                                                   "--- VoteDialog::commUpdate: player %d hasTimedOut %d ms ",
                                                   voter.m_player->m_index.m_value + 1,
                                                   voter.m_player->getTimeSinceHeard());
                    sendStatus(CommPlayerIndexIncludingGaia(voter.m_player->m_index.m_value + 1),
                               CommPacketVote::PROBLEM);
                }
            } else if (voter.m_player->isLocal() && !m_connected) {
                if (!steady) {
                    setPlayerStatus(CommPlayerIndexIncludingGaia(voter.m_player->m_index.m_value + 1),
                                 CommPacketVote::PROBLEM);
                    if (g_syncLogger->FUN_0076bc60(6))
                        g_syncLogger->FUN_00578400(__FILE__, 510, 6,
                                                   "--- VoteDialog::commUpdate:local player %d got connection "
                                                   "problem. TimeSinceLastCommunication:%d. ",
                                                   voter.m_player->m_index.m_value + 1,
                                                   voter.m_player->getTimeSinceHeard());
                } else if (voter.m_status == CommPacketVote::PROBLEM) {
                    sendStatus(CommPlayerIndexIncludingGaia(voter.m_player->m_index.m_value + 1),
                               CommPacketVote::WAIT_VOTE);
                    if (g_syncLogger->FUN_0076bc60(6))
                        g_syncLogger->FUN_00578400(__FILE__, 517, 6,
                                                   "--- VoteDialog::commUpdate:local player %d recovered from "
                                                   "connection problem. TimeSinceLastCommunication:%d. ",
                                                   voter.m_player->m_index.m_value + 1,
                                                   voter.m_player->getTimeSinceHeard());
                }
            }
        }
        if (voter.m_status == CommPacketVote::PROBLEM)
            dropped->push_back(voter.m_player);
        counts[voter.m_status]++;
    }
    unsigned int count = m_voters.size();
    if (m_kind == 0 && counts[CommPacketVote::CONTINUE_VOTE] != 0)
        return 1;
    if (counts[CommPacketVote::SAVE_AND_EXIT_VOTE]
        == count - counts[CommPacketVote::PROBLEM] - counts[CommPacketVote::DROPPED])
        return 3;
    if (count - counts[CommPacketVote::DROPPED] <= 1)
        return 1;
    if (counts[CommPacketVote::WAIT_VOTE] != 0 && elapsed < 45000)
        return 0;
    if (g_syncLogger->FUN_0076bc60(6))
        g_syncLogger->FUN_0053ce20(__FILE__, 566, 6, "--- ContinueGameAndDropUnresponsivePlayers.");
    return 2;
}

// 0x6b13d0
void VoteDialog::stripChatPrefix(char **text, unsigned char *color, bool *flag)
{
    *color = 0xff;
    *flag = false;
    if (text != NULL && (*text)[0] == '@' && (*text)[1] == '#')
        *text += 3;
}

// 0x6b1400
void VoteDialog::updateInfo()
{
    unsigned int now = TimeSystem::GetMilliseconds();
    if (now - m_infoTime <= 200)
        return;
    m_infoTime = now;
    for (Voter &voter : m_voters) {
        CommPlayerInfo info(voter.m_player, false);
        voter.m_info.get()->m_styles[0] = info.m_textStyle;
        voter.m_info.get()->set_text(info.m_text.cString(), std::vector<TextFontChange>());
    }
}

// 0x6b1520
void VoteDialog::draw()
{
    Panel::draw();
    if (m_renderArea->Lock("_FUNCTION_NAME_") == NULL)
        return;
    int y = 0;
    for (unsigned int i = 0; i < m_voters.size(); i++) {
        WorldPlayer *player = m_voters[i].m_player->getWorldPlayer();
        if (player != NULL) {
            ShapeDrawOptions options;
            options.m_playerColor = (unsigned char)player->m_displayColor->m_playerColorBase;
            m_playerButtonShape.pointer->shape_draw(m_renderArea, m_rect.x + 0x32, m_rect.y + y + 0x43, 0, NULL,
                                                    &options);
        }
        y += 0x1e;
    }
    m_renderArea->Unlock("_FUNCTION_NAME_");
}

// 0x6b1650
// Same 0.89: the calls, tests and stores match in order; the empty
// std::vector of colours is zeroed once more by this build, and the frame's
// slots differ.
void VoteDialog::onChatLineAdded(int line)
{
    char buffer[0x200];
    char *text = buffer;
    if (g_game->getGameOptions().pointer->mMultiPlayerKind == 0)
        return;
    TextPanel *chat = m_chat.get();
    int lines = (int)chat->m_lines.size();
    int atEnd;
    if (lines > 0 && (chat->m_firstLine != -1 ? chat->m_firstLine - 1 + chat->m_shownLines : -1) == lines - 1)
        atEnd = 1;
    else
        atEnd = 0;
    if (lines >= 100)
        chat->remove_line(0);
    const char *chatLine = g_chat->GetLine(line);
    if (chatLine != NULL) {
        CopyText(buffer, 0x200, chatLine);
        unsigned char color;
        bool flag;
        stripChatPrefix(&text, &color, &flag);
    } else {
        buffer[0] = 0;
    }
    {
        std::vector<TextFontChange> colors;
        m_chat.get()->wrap_text(text, &colors, 0);
    }
    if (atEnd)
        m_chat.get()->scroll(7, 0, true);
}

// 0x6b1820
unsigned char VoteDialog::getLocalVote()
{
    for (Voter &voter : m_voters) {
        if (voter.m_player->isLocal())
            return voter.m_status;
    }
    return CommPacketVote::PROBLEM;
}

// 0x6b1850
unsigned int VoteDialog::getLowestVoterTurn()
{
    unsigned int turn = CommHandler::get()->m_turn;
    for (Voter &voter : m_voters) {
        if (voter.m_status != CommPacketVote::PROBLEM && voter.m_status != CommPacketVote::DROPPED
            && (unsigned int)voter.m_player->unk_0x4 < turn)
            turn = voter.m_player->unk_0x4;
    }
    return turn;
}

// 0x6b18a0
// Same 0.915 (the logged player's number is
// a temporary: no stack cookie, as the executable): the calls, their
// arguments and the tests match in order; the executable keeps each number
// in the category's argument slot (the category in a register) and merges
// the tails of three cases where this build merges all six (layout only).
void VoteDialog::logStatus(int category)
{
    for (Voter &voter : m_voters) {
        if (!voter.m_player->isLocal() && voter.m_player->m_channel.pointer != NULL
            && g_syncLogger->FUN_0076bc60(category)) {
            g_syncLogger->FUN_006aecb0(__FILE__, 833, category,
                                       "--- VoteDialog::logStatus: local had a %s connection to player %d.",
                                       voter.m_player->getChannel()->isConnectionGood() ? "Good" : "Bad",
                                       voter.m_player->m_index.m_value + 1);
        }
    }
    if (g_syncLogger->FUN_0076bc60(category))
        g_syncLogger->FUN_0053ce20(__FILE__, 837, category, "--- VoteDialog::logStatus: player ID      status .");
    for (Voter &voter : m_voters) {
        switch (voter.m_status) {
        case CommPacketVote::WAIT_VOTE:
            if (g_syncLogger->FUN_0076bc60(category))
                g_syncLogger->FUN_006aeae0(__FILE__, 844, category, "--- VoteDialog::logStatus:  %d      %s .",
                                           voter.m_player->m_index.m_value + 1, "WAIT_VOTE");
            break;
        case CommPacketVote::CONTINUE_VOTE:
            if (g_syncLogger->FUN_0076bc60(category))
                g_syncLogger->FUN_006aeae0(__FILE__, 847, category, "--- VoteDialog::logStatus:  %d      %s .",
                                           voter.m_player->m_index.m_value + 1, "CONTINUE_VOTE");
            break;
        case CommPacketVote::SAVE_AND_EXIT_VOTE:
            if (g_syncLogger->FUN_0076bc60(category))
                g_syncLogger->FUN_006aeae0(__FILE__, 850, category, "--- VoteDialog::logStatus:  %d      %s .",
                                           voter.m_player->m_index.m_value + 1, "SAVE_AND_EXIT_VOTE");
            break;
        case CommPacketVote::PROBLEM:
            if (g_syncLogger->FUN_0076bc60(category))
                g_syncLogger->FUN_006aeae0(__FILE__, 853, category, "--- VoteDialog::logStatus:  %d      %s .",
                                           voter.m_player->m_index.m_value + 1, "PROBLEM");
            break;
        case CommPacketVote::DROPPED:
            if (g_syncLogger->FUN_0076bc60(category))
                g_syncLogger->FUN_006aeae0(__FILE__, 856, category, "--- VoteDialog::logStatus:  %d      %s .",
                                           voter.m_player->m_index.m_value + 1, "DROPPED");
            break;
        default:
            if (g_syncLogger->FUN_0076bc60(category))
                g_syncLogger->FUN_006aeae0(__FILE__, 859, category, "--- VoteDialog::logStatus:  %d      %s .",
                                           voter.m_player->m_index.m_value + 1, "UNKNOWN");
            break;
        }
    }
}

// 0x6b1b40
// Same 0.88: the calls, their arguments and the tests match in order; the
// executable has a stack cookie and counts its loop up to 9, this build none,
// counting down. A layout-only gap after two tries. (Tried: the returned
// index kept in a named local or a const reference brings the cookie but
// keeps the down count, 0.865: not kept.)
int VoteDialog::countPlayers()
{
    int count = 0;
    for (unsigned int i = 1; i < 9; i++) {
        int index = g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i)).m_value;
        if (index > 0
            && (g_commPlayers.m_players.m_items[i - 1].isHumanPlaying()
                || (!g_game->world->m_players[index]->isComputer() && g_game->player_resigned[i] == 0
                    && g_commPlayers.m_players.m_items[i - 1].unk_0x0 == 0)))
            count++;
    }
    return count;
}

// 0x6b1be0
void VoteDialog::sendChat()
{
    if (m_chatInput.m_object == NULL)
        return;
    const char *text = m_chatInput.get()->currentText();
    if (text == NULL || *text == 0)
        return;
    if (g_game->tryCommandOrCheat(WorldPlayerIndexIncludingGaia(g_game->world->m_localPlayerIndex), text) == 0
        && g_game->prog_mode.pointer->m_mode != 2)
        g_commHandler->sayToAll(text);
    m_chatInput.get()->setText("");
}

// 0x6b1c70
void VoteDialog::onPlayerDropped(CommPlayer *player)
{
    std::vector<Voter>::iterator voter =
        std::find_if(m_voters.begin(), m_voters.end(), [player](const Voter &candidate) {
            return player->m_index.m_value == candidate.m_player->m_index.m_value;
        });
    if (voter != m_voters.end())
        setStatus(&*voter, CommPacketVote::DROPPED);
}

// 0x6b1cd0
void VoteDialog::quit()
{
    g_commPlayers.getLocalPlayer()->setFinalState(2);
    g_game->startGameOverSequence();
}

// 0x6b1cf0
void VoteDialog::vote(unsigned char status)
{
    sendStatus(g_commPlayers.getLocalPlayer()->getIndexIncludingGaia(), status);
}

// 0x6b1d20
void VoteDialog::sendStatus(CommPlayerIndexIncludingGaia player, unsigned char status)
{
    g_commHandler->sendToEveryone(CommPacketVote(static_cast<CommPacketVote::Status>(status),
                                                 static_cast<CommPacketVote::Type>(m_kind), player),
                                  false);
}

// 0x6b1d70
void VoteDialog::setStatus(Voter *voter, unsigned char status)
{
    CommPlayer *player = voter->m_player;
    switch (status) {
    case CommPacketVote::WAIT_VOTE:
        voter->m_vote.get()->set_text(0x23bf);
        break;
    case CommPacketVote::CONTINUE_VOTE:
        voter->m_vote.get()->set_text(0x3331);
        break;
    case CommPacketVote::SAVE_AND_EXIT_VOTE:
        voter->m_vote.get()->set_text(0x23c1);
        break;
    case CommPacketVote::DROPPED:
        player->setFinalState(3);
        voter->m_vote.get()->set_text(0x3333);
        break;
    default:
        voter->m_vote.get()->set_text(0x23c4);
        break;
    }
    voter->m_status = status;
    if (player->isLocal()) {
        switch (status) {
        case CommPacketVote::WAIT_VOTE:
        case CommPacketVote::PROBLEM:
            m_waitButton.get()->set_radio_button();
            break;
        case CommPacketVote::CONTINUE_VOTE:
            if (m_kind == 0)
                g_commHandler->sayToAll(g_game->getStringText(0x3342));
            m_continueButton.get()->set_radio_button();
            break;
        case CommPacketVote::SAVE_AND_EXIT_VOTE:
            m_saveButton.get()->set_radio_button();
            break;
        }
    }
}

// 0x6b1e90
void VoteDialog::setPlayerStatus(CommPlayerIndexIncludingGaia player, int status)
{
    std::vector<Voter>::iterator voter =
        std::find_if(m_voters.begin(), m_voters.end(), [player](const Voter &candidate) {
            return player.m_value == candidate.m_player->m_index.m_value + 1;
        });
    if (voter != m_voters.end())
        setStatus(&*voter, (unsigned char)status);
}

// Folded with another file's `delete this` at 0x5c79a0 (the identical code
// kept once), so it has no address of its own to compare.
void VoteDialog::close()
{
    delete this;
}

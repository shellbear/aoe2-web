// ingamemenudialog.cpp: the menu over the game's screen
// (ingamemenudialog.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x662580 to 0x663b20, behind maplocationdropdowndatacustom.cpp and
// in front of messagepanel.cpp: an inline function of another class kept out
// of line (0x662580), the constructor (0x662680), AchievementsSequenceItem's
// inline destructor kept out of line (0x662c50), the deleting destructor
// (0x662cb0), the members of the lambdas' std::functions (0x662d30 to
// 0x6630e0), the lambdas' bodies and addButton (0x6630f0 to 0x663840), and
// instances of ucs2utf8.h's CopyText templates for messagepanel.cpp's
// buffers (0x663a30 to 0x663a70, claimed at the end).
//
// Each button's lambda deletes the dialog first. The ones that ask first
// ask with the screen on top's yes-or-no question, whose "no" is one
// lambda that does nothing (one closure type for all four questions: its
// std::function's table is 0x9d1800).
//
// Not written here, as the compiler writes them: 0x662580, 0x662c50,
// 0x662d30 to 0x6630e0, 0x663a90 (the deleting destructor 0x662cb0 is
// claimed, the destructor left implicit). The bodies of three
// lambdas are folded with others': the cancel's with a `delete this`
// elsewhere (0x5c79a0), the two restarts' with each other (0x662ef0), and
// the ones that only call a method of the game's screen are tail jumps into
// it.

#include "game/ui/ingamemenudialog.h"

#include "game/ui/configdialog.h"

#include "game/ui/achievementsscreen.h"

#include <stdlib.h>

#include <functional>
#include <vector>

#include "command.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/styledpanel.h"
#include "game/baseworld.h"
#include "game/campaign/achievementssequenceitem.h"
#include "game/comm/commcommandlog.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/ui/aboutdialog.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "pauserequest.h"
#include "ucs2utf8.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// The size of the interface's buttons (0xaace80, 30).
extern int g_buttonHeight;
// Set once the window's close has been asked for (0xaf3d94).
extern int g_quitRequested;
extern char DAT_00ada368[100];

// A text of the string tables, "" when there is none. Inline: the binary
// expands it at every use.
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The questions' "no".
static auto s_doNothing = [] {};

// 0x662680
// The buttons, in order: quit (always), resign (a multiplayer game this
// computer's player still plays), achievements, save, save and quit, load
// (a single-player game), a chapter of the game being recorded, options,
// about, restart (not in a multiplayer game) and cancel (Escape). A
// single-player game shows quit, save, load, options, about, restart and
// cancel. Each button's lambda calls a method of the dialog (its
// std::function's call is a jump there); cancel's is folded with another
// file's `delete this` (0x5c79a0).
InGameMenuDialog::InGameMenuDialog(GameScreen *parent)
    : DialogPanel("Menu Dialog", parent, ui::Position(0x13c, 0x146)), m_pause(1, 0)
{
    setup("dlg_men", 0xc35f);
    WorldPlayer *player = g_game->getViewedPlayer();
    int gameKind = g_game->getGameOptions().pointer->mMultiPlayerKind;
    BaseWorld *world = g_game->world.get();
    int watching = world->isWatching();
    bool canResign = gameKind == 1 && !player->m_gameStatus && !watching;
    bool canShowAchievements = gameKind == 1 &&
                               (g_game->world->m_gameState != 0 || g_game->getViewedPlayer()->m_gameStatus ||
                                world->isWatching());
    bool canSaveAndQuit = gameKind == 1 && !player->m_gameStatus && !watching;
    bool canSave = !(gameKind == 1 && (player->m_gameStatus || watching));
    std::vector<Panel *> buttons;
    addButton(buttons, 0x2439, [this] { quit(); });
    if (canResign)
        addButton(buttons, 0x2440, [this] { resign(); });
    if (canShowAchievements)
        addButton(buttons, 0x2437, [this] { showAchievements(); });
    if (canSave)
        addButton(buttons, 0x2438, [this] { save(); });
    if (canSaveAndQuit)
        addButton(buttons, 0x2448, [this] { saveAndQuit(); });
    if (g_game->getGameOptions().pointer->mMultiPlayerKind == 0)
        addButton(buttons, 0x243c, [this] { loadGame(); });
    if (g_commHandler->m_commandLog.m_recording)
        addButton(buttons, 0x2449, [this] { saveChapter(); });
    addButton(buttons, 0x243a, [this] { showOptions(); });
    addButton(buttons, 0x23f9, [this] { showAbout(); });
    if (gameKind != 1)
        addButton(buttons, 0x243f, [this] { restart(); });
    ButtonPanel *cancel = addButton(buttons, 0x243b, [this] { close(); });
    cancel->m_hotKey = 0x1b;
    cancel->m_hotKeyShift = 0;
    cancel->m_hotKeyControl = 0;
    cancel->m_hotKeyAlt = 0;

    int step = g_buttonHeight + 2;
    int y = (300 - buttons.size() * step) / 2;
    for (unsigned int i = 0; i < buttons.size(); i++) {
        buttons[i]->set_fixed_position(ui::Rect(0x26, y, 0xdc, g_buttonHeight));
        y += step;
    }
    set_focus_child(buttons[0]);
    set_tab_order(buttons);
    set_use_bevels(false);
}

// 0x662cb0 (deleting)
// The compiler's destructor, left implicit (no declaration in the class): the
// executable has only the deleting one, with no virtual table store, scored
// against it.
KEPT_OUT_OF_LINE_CALLED(InGameMenuDialog::~InGameMenuDialog);

// 0x6630f0
void InGameMenuDialog::showAbout()
{
    delete this;
    new AboutDialog(g_screenStack->getTop());
}

// 0x663180
void InGameMenuDialog::saveChapter()
{
    delete this;
    g_game->world->m_commands->commandChapter();
}

// 0x6631a0
ButtonPanel *InGameMenuDialog::addButton(std::vector<Panel *> &buttons, int textId, std::function<void()> pressed)
{
    ButtonPanel *button = create_button(this, textId, 0, 0, 0, 0, 0, 0, 0, 0, pressed);
    buttons.push_back(button);
    return button;
}

// 0x663280
// The text a temporary argument, not a named local, as the
// executable has it: no stack cookie (0.971; quit, resign alike).
void InGameMenuDialog::loadGame()
{
    delete this;
    g_screenStack->getTop()->popupYesNoDialog(String(localizedText(0xc1c)), [] { g_gameScreen->openLoadScreen(); }, s_doNothing);
}

// 0x663390
void InGameMenuDialog::showOptions()
{
    delete this;
    new ConfigDialog(g_screenStack->getTop());
}

// 0x663420
void InGameMenuDialog::quit()
{
    g_quitRequested = 1;
    delete this;
    g_screenStack->getTop()->popupYesNoDialog(String(localizedText(0xc1d)), [] { g_gameScreen->quitGame(); }, s_doNothing);
}

// 0x663530
void InGameMenuDialog::resign()
{
    delete this;
    g_screenStack->getTop()->popupYesNoDialog(String(localizedText(0xc1f)), [] { g_gameScreen->resignGame(); }, s_doNothing);
}

// 0x663640
// The two answers' lambdas are of two types whose calls are folded
// (0x662ef0). Each text is a temporary bound to a reference, which
// the executable builds before the answers (0.948).
void InGameMenuDialog::restart()
{
    delete this;
    if (g_gameScreen->isRestartButtonShown()) {
        const String &text = String(localizedText(0x2f44));
        g_screenStack->getTop()->popupYesNoDialog(text, [] { g_gameScreen->restartGame(); }, s_doNothing);
    } else {
        const String &text = String(localizedText(0xc1e));
        g_screenStack->getTop()->popupYesNoDialog(text, [] { g_gameScreen->restartGame(); }, s_doNothing);
    }
}

// 0x663800
void InGameMenuDialog::saveAndQuit()
{
    delete this;
    g_gameScreen->openSaveScreen(true);
}

// 0x663820
void InGameMenuDialog::save()
{
    delete this;
    g_gameScreen->openSaveScreen(false);
}

// 0x663840
void InGameMenuDialog::showAchievements()
{
    String title;
    bool flag;
    if (g_game->world->getGameState()) {
        title = localizedText(0x269e);
        flag = true;
    } else {
        title = localizedText(0x269e);
        flag = false;
    }
    delete this;
    g_screenStack->push(new AchievementsScreen(AchievementsSequenceItem(title, flag), std::function<void()>()));
}

// Folded with another file's `delete this` at 0x5c79a0 (the identical code
// kept once), so it has no address of its own to compare.
void InGameMenuDialog::close()
{
    delete this;
}

// 0x663a30
template
void CopyText<512>(char (&buffer)[512], const char *text);

// 0x663a50
template
void CopyText<32>(char (&buffer)[32], const char *text, unsigned int count);

// 0x663a70
template
void CopyText<512>(char (&buffer)[512], const char *text, unsigned int count);

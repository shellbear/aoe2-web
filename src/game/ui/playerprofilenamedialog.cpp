// playerprofilenamedialog.cpp: the dialog for a player's name
// (playerprofilenamedialog.h).
//
// Original path: not known (provisional). The unit runs from 0x6f8e40 to
// about 0x6f9c70, where a file screen's functions follow; its lambdas'
// std::function implementations lie between its methods (0x6f97e0 to
// 0x6f98e0, the compiler's). Two bodies are shared with other files by the
// linker: 0x6a5390 (the cancel lambdas: delete a captured panel) and those of
// the confirm lambdas (0x6f9880, 0x6f9890).
//
// Checked in the browser: the three modes from the main menu's options.

#include "game/ui/playerprofilenamedialog.h"

#include <string.h>

#include <functional>
#include <utility>
#include <vector>

#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "game/game.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"

// 0x6f8e40, 0x6a5390 (lambda), 0x6f9890 (lambda), 0x6f9880 (lambda)
// Below the screens' bar (same 0.80): the calls and their arguments follow the
// executable's in order; the rest is where the frame keeps the temporaries.
// The callback is copied into m_done (vslotscan.py), as the
// executable calls the function object's copy (slot 0, 0x6f8f99) where
// a move calls slot 1 (0.798).
PlayerProfileNameDialog::PlayerProfileNameDialog(StyledPanel *parent, int mode, const char *title,
                                                 std::function<void()> done)
    : DialogPanel("PlayerName Dialog", parent, ui::Position(0x16f, 0xa4)), m_mode(mode),
      m_done(done)
{
    setup(parent->get_popup_info_name(), parent->get_popup_info_id());
    m_title = create_text(this, title, 5, 10, 0x165, 0x1e, FontSetOf(1), true, false, false, -1, false);

    m_cancel = create_button(this, 0xfa2, 0, 0xbd, 0x78, 0x90, 0x1e, 0, 0, 0, std::function<void()>());
    m_cancel.get()->m_hotKey = 0x1b;
    m_cancel.get()->m_hotKeyShift = 0;
    m_cancel.get()->m_hotKeyControl = 0;
    m_cancel.get()->m_hotKeyAlt = 0;
    m_cancel.get()->set_on_click([this] { delete this; });

    m_ok = create_button(this, 0xfa1, 0, 0x23, 0x78, 0x90, 0x1e, 0, 0, 0, std::function<void()>());
    if (m_mode == MODE_DELETE) {
        m_question = create_text(this, 0xc353, 0x23, 0x46, 0x129, 0x16, FontSetOf(0xb), true, false, false, -1, false);
        m_ok.get()->set_on_click([this] { deleteProfile(); });
        std::vector<Panel *> tabOrder = {m_ok.get(), m_cancel.get()};
        set_tab_order(tabOrder);
        set_focus_child(m_ok.get());
    } else {
        PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
        PlayerProfile *profile = profiles->m_profiles[profiles->m_current].pointer;
        m_nameLabel = create_text(this, 0xc354, 0x41, 0x46, 0x3c, 0x16, FontSetOf(0xb), false, false, false, -1, false);
        m_nameEdit = static_cast<EditPanel *>(create_input(this, reinterpret_cast<int>(static_cast<const char *>("")),
                                                           0xf, 0, ui::Rect(0x7d, 0x46, 0xa0, 0x16), true, false,
                                                           true, false));
        m_nameEdit.get()->setText(profile->m_name.cString());
        m_nameEdit.get()->m_onEscape = [this] { delete this; };
        m_nameEdit.get()->m_onEnter = [this] { confirm(); };
        m_ok.get()->set_on_click([this] { confirm(); });
        std::vector<Panel *> tabOrder = {m_nameEdit.get(), m_ok.get(), m_cancel.get()};
        set_tab_order(tabOrder);
        set_focus_child(m_nameEdit.get());
    }
}

// 0x6f9670, 0x6f97b0 (deleting)
PlayerProfileNameDialog::~PlayerProfileNameDialog()
{
}

// 0x6f98f0
void PlayerProfileNameDialog::deleteProfile()
{
    ref_ptr<PlayerProfiles> profiles = g_playerProfileManager->m_profiles;
    profiles.pointer->removeProfile(profiles.pointer->getCurrent());
    std::function<void()> done = m_done;
    delete this;
    done();
}

// 0x6f99f0
void PlayerProfileNameDialog::confirm()
{
    String name = m_nameEdit.get()->getText();
    if (name.Length() == 0) {
        set_focus_child(m_nameEdit.get());
        return;
    }
    PlayerProfileManager *manager = g_playerProfileManager;
    std::vector<ref_ptr<PlayerProfile>> &profiles = manager->m_profiles.pointer->m_profiles;
    unsigned int count = profiles.size();
    for (unsigned int i = 0; i < count; i++) {
        if (strcmp(profiles[i].pointer->m_name.cString(), name.cString()) == 0) {
            if (profiles[i].pointer != NULL) {
                delete this;
                return;
            }
            break;
        }
    }
    if (m_mode == MODE_NEW) {
        manager->m_profiles.pointer->addProfile(name.cString());
        g_game->setup_hotkeys();
    } else {
        PlayerProfiles *current = manager->m_profiles.pointer;
        current->m_profiles[current->m_current].pointer->m_name = name;
    }
    Result result = manager->m_profiles.pointer->save();
    if (!result) {
        g_screenStack->getTop()->popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
    } else {
        std::function<void()> done = m_done;
        delete this;
        done();
    }
}

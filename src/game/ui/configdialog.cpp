// configdialog.cpp: the in-game options dialog (configdialog.h).
//
// Original path: not known (provisional). The unit runs from 0x6ac3b0 to
// about 0x6ad610, where THelpDialog's functions begin: the constructor, the
// deleting destructor (0x6ace90), the array's helpers (0x6acf20 to 0x6acf60)
// and the action. The scroll speed's scale is the file's own copy (0xaf3d80);
// its static initialiser is not written, the constants are the class's.
//
// Checked in the browser: opened from the in-game menu, its OK and the hotkeys'
// button.

#include "game/ui/configdialog.h"

#include "Decomp/Placeholders.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawsystem.h"
#include "engine/render/mousepointer.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/scrollbarpanel.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/settings/gamespeed.h"
#include "game/settings/gameoptions.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/hotkeyscreen.h"
#include "tcommand.h"
#include "map.h"
#include "scrollspeedscale.h"
#include "taunts.h"
#include "tchat.h"
#include "game/world/worldplayer.h"
#include "keptoutofline.h"

// 0x422c90 (static initialiser 431)
// The file's scale of the scroll speed (0xaf3d80).
static ScrollSpeedScale s_scrollSpeed;

// The check boxes' texts, in the order of m_checkBoxes (0xaae0d8; the second
// of each pair is the rollover, which the dialog does not use. The
// executable's table holds the rollover keys (datascan2.py checks
// them).
static const char *const s_checkBoxTexts[][2] = {
    {"OPTIONS_TAUNT", "OPTIONS_TAUNT_ROLLOVER"},
    {"OPTIONS_GARRISONING", "OPTIONS_GARRISONING_ROLLOVER"},
    {"OPTIONS_TWO_BUTTON_MOUSE", "OPTIONS_TWO_BUTTON_MOUSE_ROLLOVER"},
    {"OPTIONS_PLAYER_COLORS", "OPTIONS_PLAYER_COLORS_ROLLOVER"},
    {"OPTIONS_VSYNC", "OPTIONS_VSYNC_ROLLOVER"},
    {"OPTIONS_MOUSECLAMP", "OPTIONS_MOUSECLAMP_ROLLOVER"},
    {"OPTIONS_SHADOWAA", "OPTIONS_SHADOWAA_ROLLOVER"},
    {"OPTIONS_RMBSCROLL", "OPTIONS_RMBSCROLL_ROLLOVER"},
    {"OPTIONS_RENDER3DWATER", "OPTIONS_RENDER3DWATER_ROLLOVER"},
};

// A text of a key in the language, or "". Inline.
static __forceinline const char *localizedKey(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// A button's hot key, without Shift, Control or Alt. Inline: the
// executable expands it, through one load of the button.
static inline void setHotKey(ButtonPanel *button, int key)
{
    button->m_hotKey = key;
    button->m_hotKeyShift = 0;
    button->m_hotKeyControl = 0;
    button->m_hotKeyAlt = 0;
}

// 0x6ac3b0
// The speeds' texts by a switch with case 0 and the default apart
// (the executable's subtraction ladder). 0.895 with
// the members set to null in the body after the arrays and the
// pause are made, in the executable's order; the key's text expanded
// (localizedKey __forceinline: the compiler called it); the speed's lock as
// one || (the executable's flag on the options' counted temporary); each
// volume read into a float before (1 - v) * 100, which the executable
// works out in single precision (the call's x87 result in the expression
// would keep extended precision). With
// TArray::Assign defined out of the class, it is called as in
// the executable (0x6acf60, the copy in this unit, below). Left: the frame.
ConfigDialog::ConfigDialog(Panel *parent)
    : DialogPanel("Config Dialog", parent, ui::Position(0x31f, 0x211)), m_pause(1, 0)
{
    m_title = NULL;
    m_speedTitle = NULL;
    for (int i = 0; i < 3; i++) {
        m_speedTexts[i] = NULL;
        m_speedButtons[i] = NULL;
    }
    m_musicTitle = NULL;
    m_musicHigh = NULL;
    m_musicOff = NULL;
    m_musicSlider = NULL;
    m_masterTitle = NULL;
    m_masterHigh = NULL;
    m_masterOff = NULL;
    m_masterSlider = NULL;
    m_scrollTitle = NULL;
    m_scrollFast = NULL;
    m_scrollSlow = NULL;
    m_scrollSlider = NULL;
    m_inertiaTitle = NULL;
    m_inertiaHigh = NULL;
    m_inertiaOff = NULL;
    m_inertiaSlider = NULL;
    ButtonPanel *noButton = NULL;
    m_checkBoxes.Assign(9, noButton);
    Panel *noPanel = NULL;
    m_checkBoxTexts.Assign(9, noPanel);
    m_okButton = NULL;
    m_hotkeysButton = NULL;

    if (setup("dlg_dip", 0xc35e) == 0)
        return;
    if (!create_text(this, &m_title, 0x24d7, 0xd9, 0x17, 0x165, 0x2c, 1, true, true, false))
        return;
    if (!create_text(this, &m_speedTitle, 0x24df, 0x46, 0x55, 0x6e, 0x1e, 0xb, false, true, false))
        return;
    for (int i = 0; i < 3; i++) {
        int text;
        switch (i) {
        case 0:
            text = 0x24d8;
            break;
        case 1:
            text = 0x24d9;
            break;
        case 2:
            text = 0x24da;
            break;
        default:
            text = 0x24d8;
            break;
        }
        int y = i * 0x23 + 0x78;
        if (!create_text(this, &m_speedTexts[i], text, 0x69, y, 0x6e, 0x1e, 0xb, false, true, false))
            return;
        m_speedButtons[i] = create_picture_button(this, 0, 0x46, y, 0x1e, 0x1e, 0, 0);
    }
    for (int i = 0; i < 3; i++)
        m_speedButtons[i]->set_radio_info(m_speedButtons, 3);
    // In a multiplayer game's waiting (program mode 2), or with the speed
    // locked by the game's options, the speed cannot be changed.
    bool speedLocked = g_game->prog_mode.pointer->m_mode == 2 || g_game->getGameOptions().pointer->mSpeedLocked != 0;
    if (speedLocked) {
        for (int i = 0; i < 3; i++)
            m_speedButtons[i]->set_enabled(false);
    }
    m_gameSpeed = g_game->world->getSpeed();
    if (m_gameSpeed == getGameSpeed(2))
        m_speedButtons[2]->set_radio_button();
    else if (m_gameSpeed == getGameSpeed(1))
        m_speedButtons[1]->set_radio_button();
    else if (m_gameSpeed == getGameSpeed(0))
        m_speedButtons[0]->set_radio_button();

    if (!create_text(this, &m_masterTitle, 0x24de, 0xd7, 0x50, 0x6e, 0x28, 0xb, false, true, true))
        return;
    if (!create_text(this, &m_masterHigh, 0x24dc, 0xf0, 0x78, 0x6e, 0x14, 0xb, false, true, false))
        return;
    if (!create_text(this, &m_masterOff, 0x24dd, 0xf0, 0xc8, 0x6e, 0x14, 0xb, false, true, false))
        return;
    if (!create_vert_slider(this, reinterpret_cast<Panel **>(&m_masterSlider), 0x65, 0xa, 0x14, 0xdc, 0x78, 0x14, 0x64))
        return;
    float masterVolume = sound::Mixer::get()->getMasterVolume();
    m_masterSlider->set_position((int)((1.0f - masterVolume) * 100.0f));

    if (!create_text(this, &m_musicTitle, 0x24db, 0x159, 0x50, 0x6e, 0x28, 0xb, false, true, true))
        return;
    if (!create_text(this, &m_musicHigh, 0x24dc, 0x172, 0x78, 0x6e, 0x14, 0xb, false, true, false))
        return;
    if (!create_text(this, &m_musicOff, 0x24dd, 0x172, 0xc8, 0x6e, 0x14, 0xb, false, true, false))
        return;
    if (!create_vert_slider(this, reinterpret_cast<Panel **>(&m_musicSlider), 0x65, 0xa, 0x14, 0x15e, 0x78, 0x14, 0x64))
        return;
    float musicVolume = sound::Mixer::get()->getKindVolume(0);
    m_musicSlider->set_position((int)((1.0f - musicVolume) * 100.0f));

    if (!create_text(this, &m_scrollTitle, 0x24f0, 0x1db, 0x50, 0x6e, 0x28, 0xb, false, true, true))
        return;
    if (!create_text(this, &m_scrollFast, 0x24f1, 0x1f4, 0x78, 0x6e, 0x14, 0xb, false, true, false))
        return;
    if (!create_text(this, &m_scrollSlow, 0x24f2, 0x1f4, 0xc8, 0x6e, 0x14, 0xb, false, true, false))
        return;
    if (!create_vert_slider(this, reinterpret_cast<Panel **>(&m_scrollSlider), s_scrollSpeed.positions(), 1, 5, 0x1e0,
                            0x78, 0x14, 0x64))
        return;
    m_scrollSpeed = g_registryOptions->getNumberOption(12);
    m_scrollSlider->set_position(s_scrollSpeed.getPosition(m_scrollSpeed));

    if (!create_text(this, &m_inertiaTitle, localizedKey("OPTIONS_SCROLL_INERTIA"), 0x25d, 0x50, 0x6e, 0x28, 0xb, false,
                     true, true))
        return;
    if (!create_text(this, &m_inertiaHigh, localizedKey("OPTIONS_SCROLL_INERTIA_HIGH"), 0x276, 0x78, 0x6e, 0x14, 0xb,
                     false, true, false))
        return;
    if (!create_text(this, &m_inertiaOff, localizedKey("OPTIONS_SCROLL_INERTIA_OFF"), 0x276, 0xc8, 0x6e, 0x14, 0xb,
                     false, true, false))
        return;
    if (!create_vert_slider(this, reinterpret_cast<Panel **>(&m_inertiaSlider), 0xff, 1, 5, 0x262, 0x78, 0x14, 0x64))
        return;
    m_scrollInertia = 0xff - g_registryOptions->getNumberOption(18);
    m_inertiaSlider->set_position(m_scrollInertia);

    // The check boxes, in columns of four.
    for (int i = 0; i < 9; i++) {
        int x = i / 4 * 0xe1 + 0x3c;
        int y = i % 4 * 0x1c + 0xf0;
        const char *text = g_game->getStringTextByKey(s_checkBoxTexts[i][0]);
        m_checkBoxes[i] = create_check_box(this, x, y, 0x18, 0x18, 0, 0);
        if (!create_text(this, &m_checkBoxTexts[i], text, x + 0x1e, y, 0xc8, 0x18, 0xb, false, true, false))
            return;
    }
    if (g_chat != NULL && g_chat->getTaunts() != NULL)
        m_checkBoxes[0]->set_state(!g_chat->getTaunts()->m_disabled);
    m_checkBoxes[1]->set_state(g_registryOptions->getNumberOption(7) != 0);
    m_checkBoxes[2]->set_state(g_registryOptions->getNumberOption(3) != 0);
    m_checkBoxes[3]->set_state(g_registryOptions->getNumberOption(8) != 0);
    m_checkBoxes[4]->set_state(g_registryOptions->getNumberOption(14) != 0);
    m_checkBoxes[5]->set_state(g_registryOptions->getNumberOption(4) != 0);
    m_checkBoxes[6]->set_state(g_registryOptions->getNumberOption(13) != 0);
    m_checkBoxes[7]->set_state(g_registryOptions->getNumberOption(10) != 0);
    m_checkBoxes[8]->set_state(g_registryOptions->getNumberOption(9) != 0);

    m_hotkeysButton = create_button(this, 0x2454, 0, 0x38, 0x168, 0xa0, 0x1e, 0, 0, 0, std::function<void()>());
    m_okButton = create_button(this, 0xfa1, 0, 0x117, 0x199, 0xc8, 0x28, 0, 0, 0, std::function<void()>());
    setHotKey(m_okButton, 0x1b);
    set_focus_child(m_okButton);
    Panel *tabOrder[2] = {m_okButton, m_hotkeysButton};
    set_tab_order(tabOrder, 2);
    set_use_bevels(false);
}

// 0x6ace90 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(ConfigDialog::~ConfigDialog);

// 0x6acf40
// The room Assign makes (engine/core/tarray.h): the capacity compared with
// the count and the block resized to it exactly (Resize, 0x4550f0 folded),
// not CheckSize's rounded growth (callscan: CheckSize is the wrong
// callee).
template
bool TArray<ButtonPanel *>::Reserve(unsigned int capacity);

// 0x6acf60
// The arrays' Assign (engine/core/tarray.h), the check boxes' instance; the
// linker folded the texts' (TArray<Panel *>) into it.
template
void TArray<ButtonPanel *>::Assign(unsigned int count, ButtonPanel *const &value);

// 0x6acfc0
int ConfigDialog::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL) {
        if (from == m_okButton && action == 1) {
            int taunts = g_registryOptions->getNumberOption(15);
            if (taunts != m_checkBoxes[0]->m_state) {
                bool on = taunts == 0;
                g_registryOptions->setNumberOption(15, on);
                if (g_chat != NULL) {
                    TauntPlayer *chatTaunts = g_chat->getTaunts();
                    if (chatTaunts != NULL)
                        chatTaunts->setDisabled(on ^ 1);
                }
            }
            g_registryOptions->setNumberOption(7, m_checkBoxes[1]->m_state != 0);
            g_registryOptions->setNumberOption(3, m_checkBoxes[2]->m_state != 0);
            g_game->set_interface_messages();
            int colors = g_registryOptions->getNumberOption(8);
            short colorsState = m_checkBoxes[3]->m_state;
            if (colors != (colorsState != 0))
                g_game->setUniquePlayerColors(colorsState == 0);
            int verticalSync = g_registryOptions->getNumberOption(14);
            if (verticalSync != m_checkBoxes[4]->m_state) {
                g_registryOptions->setNumberOption(14, verticalSync == 0);
                g_game->draw_system->SetVSync(verticalSync == 0);
            }
            int mouseClamp = g_registryOptions->getNumberOption(4);
            if (mouseClamp != m_checkBoxes[5]->m_state) {
                g_registryOptions->setNumberOption(4, mouseClamp == 0);
                if (mouseClamp == 0)
                    g_mousePointer->clipCursor();
                else
                    g_mousePointer->unclipCursor();
            }
            int shadows = g_registryOptions->getNumberOption(13);
            if (shadows != m_checkBoxes[6]->m_state) {
                g_registryOptions->setNumberOption(13, shadows == 0);
                g_game->draw_system->SetShadowAA(shadows == 0);
            }
            g_registryOptions->setNumberOption(10, m_checkBoxes[7]->m_state != 0);
            g_registryOptions->setNumberOption(9, m_checkBoxes[8]->m_state != 0);
            if (g_game->world->m_map != NULL)
                g_game->world->m_map->clearTileCache();
            float speed = m_gameSpeed;
            if (speed != g_game->world->getSpeed())
                static_cast<TRIBE_Command *>(g_game->world->m_commands)->sendGameSpeed(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index), speed);
            release_resources();
            delete this;
            return 1;
        }
        if (from == m_speedButtons[0] && action == 1) {
            m_gameSpeed = getGameSpeed(0);
            return 1;
        }
        if (from == m_speedButtons[1] && action == 1) {
            m_gameSpeed = getGameSpeed(1);
            return 1;
        }
        if (from == m_speedButtons[2] && action == 1) {
            m_gameSpeed = getGameSpeed(2);
            return 1;
        }
        if (from == m_musicSlider && action == 4) {
            sound::Mixer::get()->setKindVolume(0, 1.0f - (float)value1 / 100.0f);
            return 1;
        }
        if (from == m_masterSlider && action == 4) {
            sound::Mixer::get()->setMasterVolume(1.0f - (float)value1 / 100.0f);
            g_gameSoundEffectsManager->cueSound(4, 0, 0);
            return 1;
        }
        if (from == m_scrollSlider && action == 4) {
            g_registryOptions->setNumberOption(12, s_scrollSpeed.getSpeed(value1));
        } else if (from == m_inertiaSlider && action == 4) {
            g_registryOptions->setNumberOption(18, value1 == 0xfe ? 0 : 0xff - value1);
        } else if (from == m_hotkeysButton && action == 1) {
            g_screenStack->push(new HotkeyScreen(0));
            return 1;
        }
    }
    return Panel::action(from, action, value1, value2);
}

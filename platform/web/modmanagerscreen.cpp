// modmanagerscreen.cpp: the browser's mods' screen (game/ui/modmanagerscreen.h):
// the executable's offline title and a back button; no lists, there are no mods.

#include "game/ui/modmanagerscreen.h"

#include "engine/ui/buttonpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/game.h"

ModManagerScreen::ModManagerScreen(Panel *parent) : ScreenPanel("Mod Manager Dialog")
{
    setup("scr2p", 0xc3a4, 0);
    set_design_size(ui::Position(0x556, 0x300));
    m_labelStyle = ui::TextStyle(g_uiColors[ColorPreset::Black], ui::Color(), ui::TextStyle::Normal);
    Panel *title = NULL;
    create_text(this, &title, g_game->getStringTextByKey("MODMGR_TITLE_OFFLINE"), 0, 0xf, 0x556, 0x28, 1, true, true, true);
    // The executable's main menu button (at 0x6eea45 in its ctor 0x6ee030).
    ButtonPanel *back = create_button(this, g_game->getStringTextByKey("MODMGR_BUTTON_MAINMENU"), NULL, 0x100, 0x2a0, 0xba, 0x28, 0, 0, 0);
    back->m_hotKey = 0x1b;
    back->set_on_click([this] { delete this; });
}

ModManagerScreen::~ModManagerScreen()
{
}

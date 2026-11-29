// statusmessage.cpp: see statusmessage.h. Its data are the holders' count
// (0xaf3ecc) and the screen's handle (0xaf3ed0, destroyed at exit by
// 0x9aa350).

#include "game/ui/statusmessage.h"

#include "engine/ui/screenstack.h"
#include "game/game.h"
#include "game/ui/statusmessagescreen.h"

int StatusMessage::s_holders;
// 0x422eb0 (static initialiser 436)
// Made empty in the image; the initialiser only registers its destructor.
Handle<StatusMessageScreen> StatusMessage::s_screen;

// 0x6d5fc0
StatusMessage::StatusMessage(const char *text, GameOptions *options) : StatusMessage()
{
    show(text, options);
}

// 0x6d6020
StatusMessage::StatusMessage() : m_shown(false)
{
}

// 0x6d6030
StatusMessage::~StatusMessage()
{
    if (m_shown && --s_holders == 0)
        delete s_screen.m_object;
}

// 0x6d6050
void StatusMessage::show(const char *text, GameOptions *options)
{
    if (s_holders != 0 && s_screen.m_object != NULL)
        s_screen.get()->setText(text, options);
    else
        s_screen = new StatusMessageScreen(text, options);
    g_screenStack->push(s_screen.get());
    if (!m_shown) {
        s_holders++;
        m_shown = true;
    }
    g_game->repaint();
}

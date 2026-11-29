// statusmessage.h: a status message on the screen while it lives (class name
// not known; one byte: whether it shows the message). It shows the one
// StatusMessageScreen there is (s_screen, 0xaf3ed0), counting its holders
// (s_holders, 0xaf3ecc); the last holder to go deletes the screen.
// Game::startGame holds one while the world is made; CommStateJoinGame's
// requestLobby shows the text 1220 with one.
//
// Original path: not known; game/ui/statusmessage.cpp is provisional, and
// the class name is ours. Its code (0x6d5fc0 to 0x6d6180) lies in front of
// the code from 0x6d6180 on (another class's constructor, virtual table
// 0x9d6604); the screen itself is game/ui/statusmessagescreen.cpp.

#pragma once

#include "engine/core/handleobject.h"

class GameOptions;
class StatusMessageScreen;

class StatusMessage {
public:
    // Nothing shown yet.
    StatusMessage();                                                // 0x6d6020
    // Shows the text, with a summary of the options when it is given some.
    StatusMessage(const char *text, GameOptions *options);          // 0x6d5fc0
    // The last holder to go deletes the screen.
    ~StatusMessage();                                               // 0x6d6030

    // Shows the text (and the options' summary) on the screen, making the
    // screen when no holder has one yet, puts the screen on top of the
    // stack and has the game repaint.
    void show(const char *text, GameOptions *options);              // 0x6d6050

    // The holders that show the message (0xaf3ecc), and the screen
    // (0xaf3ed0).
    static int s_holders;
    static Handle<StatusMessageScreen> s_screen;

    bool m_shown;                                                   // +0x0
};

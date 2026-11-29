// ihookkeyandcommands.h: the interface of the objects that see the game's
// keys and commands before the game does (IHookKeyAndCommands, by RTTI;
// 4 bytes, the virtual table). The game keeps them in
// BaseGame::m_messageHandlers: the constructor adds the object there and the
// destructor takes it out, while the game exists.
//
// Original path: not known; ihookkeyandcommands.cpp, directly in the source
// directory, is provisional. Its two functions, the constructor and the
// destructor, lie between the world's player files and another unit
// (0x759890 to 0x759900): the decorated-name order starts over at 0x759900.
// The draw system (engine/render/drawsystem.h) is one. The names of the
// slots are ours: their copies lie among the draw system's methods, kept out
// of line with its table, between HWCopyFrom and HookResize, slot 1 first
// (0x453b60, 0x453b70).

#pragma once

#include <windows.h>

class String;

class IHookKeyAndCommands {
public:
    IHookKeyAndCommands();                                          // 0x759890
    ~IHookKeyAndCommands();                                         // 0x7598b0
    // A key with four more arguments. False: not taken.
    virtual bool HookKey(int key, int unk1, int unk2, int unk3, int unk4) { return false; }  // slot 0, 0x453b70
    // A command typed in the chat (BaseGame asks each hook in turn,
    // 0x53f630, from 0x634560). False: not taken.
    virtual bool HookCommand(const String &command) { return false; }  // slot 1, 0x453b60
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(IHookKeyAndCommands) == 0x4, "");
#endif

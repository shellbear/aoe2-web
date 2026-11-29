// hotkeyhandler.h: the game's hotkeys (HotKeyHandler, by RTTI, derived from
// HotKeyHandlerBase, game/settings/hotkeyhandlerbase.h): the fifteen groups
// of the game's commands, their names and their default keys, then the keys
// of the player's hotkey file. The game makes one for the profile in use
// (Game::setup_hotkeys) and deletes it with itself. Partly reconstructed:
// hotkeyhandler.cpp says what is written.
//
// Original path: not known; game/settings/hotkeyhandler.h is provisional.
// The class name is from RTTI; the names of the methods are ours.

#pragma once

#include "engine/result.h"
#include "game/settings/hotkeyhandlerbase.h"

class FilePath;
class Stream;

class HotKeyHandler : public HotKeyHandlerBase {
public:
    // Sets up the game's groups, commands and default keys, then reads the
    // hotkey file; `result` says whether the file was read.
    HotKeyHandler(Result &result, const FilePath &file);               // 0x623440
    ~HotKeyHandler() override;                                          // 0x623520; slot 0 (0x623570 deleting)

    // Slot 1: the second group (the units' commands) of a file of version
    // 2.0 is read in its old format.
    int hasOldGroup(float version, int group) override;                // 0x6252f0
    // Slot 2: reads that group: 66 commands, of which the file has 86 with
    // two runs of ten that this version dropped.
    Result importGroup(float version, int group, Stream *pS) override; // 0x625320

    // Gives every command its default key.
    void assignDefaultKeys();                                           // 0x6235a0
    // The command that has a key with these keys held: in the group *group,
    // then among the first 66 of the group 1 and the first 16 of the group 2
    // (in the group 1 first for the group 1 itself), whose number *group then
    // takes; -1 for none. Only the low byte of a command's key is compared.
    int findKeyUser(int *group, int key, unsigned int alt, unsigned int ctrl, unsigned int shift); // 0x623c60
    // The default key of a command, its own key left as it was.
    void getDefaultKey(int group, int index, int *key, bool *alt, bool *ctrl, bool *shift); // 0x623e60
    // Names the commands.
    void initKeyNames();                                                // 0x625690
    // Gives a command its default key: some from the string table, so that
    // a language has its own.
    void initKeyValue(int group, int index);                            // 0x626060
    // The groups, their names, the commands' names and default keys.
    void initialize();                                                  // 0x627360

    // The key of a command, as GameScreen's 0x6c14c0 asks (with the flags
    // of control, alt and shift): of a building's command (0x623ef0, its
    // group 0x13), of a unit's (0x624450, 0x12), and of a command of
    // another group, by the group (0x624c70). Their names sort between
    // assignDefaultKeys and hasOldGroup.
    unsigned int getBuildingCommandKey(unsigned int command);
    unsigned int getUnitCommandKey(unsigned int command);
    unsigned int getButtonCommandKey(int group);
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(HotKeyHandler) == 0x1c, "");
#endif

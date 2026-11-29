// hotkeyhandlerbase.h: the hotkeys (HotKeyHandlerBase, by RTTI). The commands
// that have a hotkey come in groups (the menus of the hotkey options); for
// each command the handler keeps its key, the keys held with it (Ctrl, Alt,
// Shift) and the text that names it, and for each group the text that names
// the group. A hotkey file holds them; the game's own handler
// (HotKeyHandler, game/settings/hotkeyhandler.h) sets up the commands and
// their default keys first. Partly reconstructed: hotkeyhandlerbase.cpp says
// what is written.
//
// Original path: not known; game/settings/hotkeyhandlerbase.h is
// provisional. The class name is from RTTI; every other name is ours. The
// code is the old engine's (arrays from calloc, counts as ints), kept in a
// class of the newer code's naming.

#pragma once

#include "engine/strings/strings.h"

#include <stddef.h>

#include "engine/result.h"

class FilePath;
class Stream;

class HotKeyHandlerBase {
public:
    // The key of a command (0xc bytes): its virtual-key code, the text that
    // names the command and the keys held with it. The hotkey file holds
    // these as they are.
    struct HotKey {
        int key;                // +0x0
        int nameId;             // +0x4, the string's number; -1 for none
        bool ctrl;              // +0x8
        bool alt;               // +0x9
        bool shift;             // +0xa
    };

    HotKeyHandlerBase();                                                // 0x616610
    virtual ~HotKeyHandlerBase();                                       // 0x616630; slot 0 (0x616670 deleting)
    // Slot 1: whether a group of a file of an older version is read by
    // importGroup rather than as it is; none is here. Inline: the linker
    // folded its copy with other code that returns 0 (0x4773c0).
    virtual int hasOldGroup(float version, int group) { return 0; }
    // Slot 2: reads a group of a file of an older version; nothing here.
    virtual Result importGroup(float version, int group, Stream *pS);  // 0x616a20

    // Frees the arrays (and leaves the members as they are).
    void deleteAll();                                                   // 0x6166a0
    // Reads the hotkeys from a hotkey file.
    Result load(const FilePath &path);                                  // 0x616b80
    // Reads the hotkeys from a stream: the version (at least 2.0), the
    // number of groups and each group's keys.
    Result read(Stream *pS);                                            // 0x616e20
    // Writes the hotkeys to a hotkey file, and to a stream: load's and
    // read's other side, version 3.0.
    Result save(const FilePath &path);                                  // 0x617200
    Result write(Stream *pS);                                           // 0x6174a0
    // The key of a command and the keys held with it, by pointers.
    void getKeyAndHeld(int group, int index, int *key, bool *ctrl, bool *alt, bool *shift); // 0x6167c0
    // The number of commands of a group, 0 for no such group.
    int getCommandCount(int group);                                     // 0x616820
    // The text that names a group; and a command ("" for none).
    String getGroupName(int group);                                     // 0x616850
    String getCommandName(int group, int index);                        // 0x616930
    // Whether a command has this key with these keys held.
    int hasKey(int group, int index, int key, char alt, char ctrl, char shift); // 0x616b10
    // The number of groups (the linker's one getter of a member at +0x8,
    // 0x4c8a90).
    int getGroupCount();
    // Sets the key of a command and the keys held with it. With a text
    // number, the key is the text's: its number, or else its first letter.
    void setKey(int group, int index, int key, bool ctrl, bool alt, bool shift, int keyTextId); // 0x6177e0
    // The key of a command packed with its keys held (0x40000000 Ctrl,
    // 0x20000000 Alt, 0x10000000 Shift), and those keys into the flags; 0
    // for a command that is not there (the main view's scroll keys and the
    // game screen's buttons read it).
    unsigned int getKey(int group, int index, bool *ctrl, bool *alt, bool *shift); // 0x616710
    // Makes room for `count` commands in a group that exists (a new command
    // has no name).
    bool setKeyCount(int group, int count);                             // 0x6178a0
    // The command of a group that has a key and the keys held with it, -1
    // for none.
    int resolveKey(int group, int key, char ctrl, char alt, char shift); // 0x617190
    // A packed key (getKey's) unpacked into a key the class keeps, with no
    // name, which it returns.
    HotKey *keyFromPacked(unsigned int packed);                         // 0x616aa0
    // The same, making the groups up to `group` first.
    bool setKeyGroup(int group, int count);                             // 0x617970
    // The text that names a group, and the one that names a command.
    bool setKeyGroupName(int group, int textId);                        // 0x617a60
    bool setKeyName(int group, int index, int textId);                  // 0x617a90
    // The number of groups that have a name; set once.
    void setNameCount(int count);                                       // 0x617ae0
    // Clears the members (the constructor).
    void zeroMembers();                                                 // 0x617b20

    int m_nameCount;            // +0x4, the groups' names
    int m_groupCount;           // +0x8
    HotKey **m_keys;            // +0xc, each group's commands
    int *m_keyCounts;           // +0x10, each group's number of commands
    void *unk_0x14;             // +0x14, freed with the others
    int *m_groupNames;          // +0x18, each group's text
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(HotKeyHandlerBase::HotKey) == 0xc, "");
static_assert(offsetof(HotKeyHandlerBase, m_nameCount) == 0x4, "");
static_assert(offsetof(HotKeyHandlerBase, m_groupNames) == 0x18, "");
static_assert(sizeof(HotKeyHandlerBase) == 0x1c, "");
#endif

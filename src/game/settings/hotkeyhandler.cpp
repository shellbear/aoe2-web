// hotkeyhandler.cpp: the game's hotkeys (hotkeyhandler.h). Partly
// reconstructed: what Game::setup_hotkeys reaches (the constructor and what it
// sets up, the destructor) and the reading of the old format of a group.
//
// Original path: not known; game/settings/hotkeyhandler.cpp is provisional
// and is not the original name. The directory's files lie in the order of
// their names (difficulty.cpp from 0x607ed0, gamemode.cpp, gameoptions.cpp,
// hotkeyhandlerbase.cpp from 0x616610, lobbybrowsersettings.cpp
// from 0x617b50, mapinfo.cpp, playerprofilemanager.cpp, playerprofiles.cpp,
// randommapgroupmanager.cpp to 0x622b80, team.cpp from 0x6274f0), and this
// file lies behind randommapgroupmanager.cpp and the file from 0x622b80 to
// 0x623440 (whose functions include ScenarioCreateOptions' slot 3, 0x622de0)
// and in front of team.cpp: its name sorts after that file's and before
// "team", where "hotkeyhandler" cannot. The file runs from 0x623440
// to 0x6274f0. It starts with the constructor, the destructor and the deleting
// destructor (0x623570, the compiler's); then come the methods in the order
// of their decorated names. Their names are ours, chosen to sort where the
// functions lie.
//
// The bodies of assignDefaultKeys, initKeyNames and initKeyValue (one call
// for each command, 156 of them, in the original's order) were generated from
// the executable's instructions: the switch's cases lie in the code in the
// order written here, which is the order of the commands in initKeyNames.
// Keys are virtual-key codes, written as characters for letters and digits;
// the last argument of setKey, when not -1, is the string whose text gives
// the key instead.

#include "game/settings/hotkeyhandler.h"

#include "Decomp/Placeholders.h"
#include "engine/filesystem/filepath.h"
#include "engine/result.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x623440
// tools/compare.py: same 0.74, for one inlining decision only: in the
// inlined Result::operator= the binary calls the out-of-line copy of
// std::shared_ptr<Result::FailureInfo>::operator= (0x452250), as it does in
// most of the executable, where this compiler inlines it (see Engine::create,
// engine/engine.cpp); the inlined copy's temporary also moves the locals.
HotKeyHandler::HotKeyHandler(Result &result, const FilePath &file)
{
    initialize();
    result = load(file);
}

// 0x623520, 0x623570 (deleting)
HotKeyHandler::~HotKeyHandler()
{
}

// 0x6235a0
void HotKeyHandler::assignDefaultKeys()
{
    initKeyValue(1, 0);
    initKeyValue(1, 1);
    initKeyValue(1, 2);
    initKeyValue(1, 3);
    initKeyValue(1, 4);
    initKeyValue(1, 5);
    initKeyValue(1, 6);
    initKeyValue(1, 7);
    initKeyValue(1, 8);
    initKeyValue(1, 9);
    initKeyValue(1, 10);
    initKeyValue(1, 11);
    initKeyValue(1, 12);
    initKeyValue(1, 13);
    initKeyValue(1, 14);
    initKeyValue(1, 15);
    initKeyValue(1, 16);
    initKeyValue(1, 17);
    initKeyValue(1, 18);
    initKeyValue(1, 19);
    initKeyValue(1, 20);
    initKeyValue(1, 21);
    initKeyValue(1, 22);
    initKeyValue(1, 23);
    initKeyValue(1, 24);
    initKeyValue(1, 46);
    initKeyValue(1, 47);
    initKeyValue(1, 25);
    initKeyValue(1, 26);
    initKeyValue(1, 27);
    initKeyValue(1, 28);
    initKeyValue(1, 29);
    initKeyValue(1, 30);
    initKeyValue(1, 31);
    initKeyValue(1, 32);
    initKeyValue(1, 33);
    initKeyValue(1, 45);
    initKeyValue(1, 43);
    initKeyValue(1, 34);
    initKeyValue(1, 35);
    initKeyValue(1, 36);
    initKeyValue(1, 37);
    initKeyValue(1, 38);
    initKeyValue(1, 39);
    initKeyValue(1, 40);
    initKeyValue(1, 41);
    initKeyValue(1, 42);
    initKeyValue(1, 48);
    initKeyValue(1, 49);
    initKeyValue(1, 50);
    initKeyValue(1, 51);
    initKeyValue(1, 52);
    initKeyValue(1, 53);
    initKeyValue(1, 54);
    initKeyValue(1, 57);
    initKeyValue(1, 59);
    initKeyValue(1, 60);
    initKeyValue(1, 61);
    initKeyValue(1, 62);
    initKeyValue(1, 63);
    initKeyValue(1, 64);
    initKeyValue(1, 65);
    initKeyValue(0, 0);
    initKeyValue(0, 1);
    initKeyValue(0, 2);
    initKeyValue(0, 5);
    initKeyValue(0, 6);
    initKeyValue(0, 7);
    initKeyValue(0, 8);
    initKeyValue(0, 48);
    initKeyValue(0, 9);
    initKeyValue(0, 10);
    initKeyValue(0, 11);
    initKeyValue(0, 12);
    initKeyValue(0, 13);
    initKeyValue(0, 14);
    initKeyValue(2, 0);
    initKeyValue(2, 1);
    initKeyValue(2, 2);
    initKeyValue(2, 3);
    initKeyValue(3, 0);
    initKeyValue(3, 1);
    initKeyValue(3, 2);
    initKeyValue(3, 3);
    initKeyValue(3, 4);
    initKeyValue(3, 5);
    initKeyValue(3, 6);
    initKeyValue(3, 7);
    initKeyValue(3, 8);
    initKeyValue(3, 9);
    initKeyValue(3, 20);
    initKeyValue(3, 10);
    initKeyValue(3, 12);
    initKeyValue(3, 13);
    initKeyValue(3, 14);
    initKeyValue(3, 15);
    initKeyValue(3, 16);
    initKeyValue(3, 17);
    initKeyValue(3, 18);
    initKeyValue(3, 19);
    initKeyValue(3, 23);
    initKeyValue(3, 24);
    initKeyValue(3, 25);
    initKeyValue(3, 26);
    initKeyValue(3, 27);
    initKeyValue(3, 28);
    initKeyValue(3, 29);
    initKeyValue(4, 0);
    initKeyValue(4, 6);
    initKeyValue(4, 7);
    initKeyValue(5, 0);
    initKeyValue(5, 1);
    initKeyValue(5, 2);
    initKeyValue(5, 3);
    initKeyValue(5, 4);
    initKeyValue(5, 5);
    initKeyValue(5, 7);
    initKeyValue(5, 8);
    initKeyValue(5, 9);
    initKeyValue(6, 0);
    initKeyValue(6, 1);
    initKeyValue(6, 2);
    initKeyValue(6, 3);
    initKeyValue(7, 0);
    initKeyValue(7, 1);
    initKeyValue(7, 2);
    initKeyValue(7, 3);
    initKeyValue(7, 4);
    initKeyValue(8, 0);
    initKeyValue(8, 1);
    initKeyValue(8, 2);
    initKeyValue(8, 3);
    initKeyValue(9, 0);
    initKeyValue(9, 2);
    initKeyValue(9, 3);
    initKeyValue(9, 1);
    initKeyValue(9, 4);
    initKeyValue(10, 0);
    initKeyValue(10, 1);
    initKeyValue(11, 0);
    initKeyValue(12, 5);
    initKeyValue(12, 12);
    initKeyValue(12, 6);
    initKeyValue(12, 7);
    initKeyValue(12, 8);
    initKeyValue(12, 9);
    initKeyValue(12, 10);
    initKeyValue(12, 11);
    initKeyValue(12, 1);
    initKeyValue(12, 2);
    initKeyValue(12, 3);
    initKeyValue(12, 4);
    initKeyValue(13, 0);
    initKeyValue(13, 1);
    initKeyValue(13, 2);
    initKeyValue(14, 0);
}

// 0x623c60
// Each search written twice, as the executable has them. Exact, scored
// whole (functions.tsv gives it 512 bytes; a second address on
// this line, at its first return, cut it in two: 0.17 and 0.95).
int HotKeyHandler::findKeyUser(int *group, int key, unsigned int alt, unsigned int ctrl, unsigned int shift)
{
    if (group == NULL)
        return 0;
    int count = getCommandCount(*group);
    bool ctrlDown;
    bool altDown;
    bool shiftDown;
    if (*group != 1) {
        for (int i = 0; i < count; i++) {
            unsigned int packed = getKey(*group, i, &ctrlDown, &altDown, &shiftDown);
            if ((packed & 0xff) == (unsigned int)key && alt == altDown && ctrlDown == ctrl && shift == shiftDown)
                return i;
        }
        for (int i = 0; i < 0x42; i++) {
            unsigned int packed = getKey(1, i, &ctrlDown, &altDown, &shiftDown);
            if ((packed & 0xff) == (unsigned int)key && alt == altDown && ctrlDown == ctrl && shift == shiftDown) {
                *group = 1;
                return i;
            }
        }
        for (int i = 0; i < 0x10; i++) {
            unsigned int packed = getKey(2, i, &ctrlDown, &altDown, &shiftDown);
            if ((packed & 0xff) == (unsigned int)key && alt == altDown && ctrlDown == ctrl && shift == shiftDown) {
                *group = 2;
                return i;
            }
        }
    } else {
        for (int i = 0; i < 0x42; i++) {
            unsigned int packed = getKey(1, i, &ctrlDown, &altDown, &shiftDown);
            if ((packed & 0xff) == (unsigned int)key && alt == altDown && ctrlDown == ctrl && shift == shiftDown) {
                *group = 1;
                return i;
            }
        }
        for (int i = 0; i < 0x10; i++) {
            unsigned int packed = getKey(2, i, &ctrlDown, &altDown, &shiftDown);
            if ((packed & 0xff) == (unsigned int)key && alt == altDown && ctrlDown == ctrl && shift == shiftDown) {
                *group = 2;
                return i;
            }
        }
    }
    return -1;
}

// 0x623e60
void HotKeyHandler::getDefaultKey(int group, int index, int *key, bool *alt, bool *ctrl, bool *shift)
{
    int oldKey;
    bool oldCtrl;
    bool oldAlt;
    bool oldShift;
    getKeyAndHeld(group, index, &oldKey, &oldCtrl, &oldAlt, &oldShift);
    initKeyValue(group, index);
    getKeyAndHeld(group, index, key, ctrl, alt, shift);
    setKey(group, index, oldKey, oldCtrl, oldAlt, oldShift, -1);
}

// 0x623ef0
// The key of a building's command (the game screen's group 0x13), by the
// command's string number: the key of group 3 it stands for, 0 for none.
// The cases were generated from the executable's jump tables.
unsigned int HotKeyHandler::getBuildingCommandKey(unsigned int command)
{
    bool held = false;
    // The executable searches the cases with
    // signed tests (jg); the same cases match either way.
    switch ((int)command) {
    case 0x3f00:
    case 0x3f01:
    case 0x3f02:
        return getKey(3, 13, &held, &held, &held);
    case 0x3f03:
    case 0x3f04:
    case 0x3f05:
    case 0x3f06:
        return getKey(3, 2, &held, &held, &held);
    case 0x3f07:
    case 0x3f08:
    case 0x3f09:
        return getKey(3, 4, &held, &held, &held);
    case 0x3f0a:
    case 0x3f0b:
    case 0x3f0c:
    case 0x3f0d:
        return getKey(3, 15, &held, &held, &held);
    case 0x3f0e:
    case 0x3f0f:
        return getKey(3, 20, &held, &held, &held);
    case 0x3f10:
    case 0x3f11:
    case 0x3f12:
    case 0x3f13:
    case 0x3f14:
        return getKey(3, 3, &held, &held, &held);
    case 0x3f15:
        return getKey(3, 12, &held, &held, &held);
    case 0x3f1a:
    case 0x3f1b:
    case 0x3f32:
        return getKey(3, 8, &held, &held, &held);
    case 0x3f1c:
        return getKey(3, 9, &held, &held, &held);
    case 0x3f1d:
    case 0x3f1e:
    case 0x3f20:
        return getKey(3, 1, &held, &held, &held);
    case 0x3f1f:
        return getKey(3, 29, &held, &held, &held);
    case 0x3f21:
    case 0x3f22:
    case 0x3f23:
        return getKey(3, 6, &held, &held, &held);
    case 0x3f24:
    case 0x3f25:
    case 0x3f26:
    case 0x3f27:
    case 0x3f28:
        return getKey(3, 16, &held, &held, &held);
    case 0x3f29:
    case 0x3f2a:
        return getKey(3, 17, &held, &held, &held);
    case 0x3f2b:
    case 0x3f2c:
    case 0x3f2d:
        return getKey(3, 14, &held, &held, &held);
    case 0x3f2e:
    case 0x3f2f:
        return getKey(3, 21, &held, &held, &held);
    case 0x3f30:
    case 0x3f31:
        return getKey(3, 18, &held, &held, &held);
    case 0x3f36:
        return getKey(3, 19, &held, &held, &held);
    case 0x3f37:
    case 0x3f38:
    case 0x3f39:
    case 0x401d:
        return getKey(3, 10, &held, &held, &held);
    case 0x3f3a:
        return getKey(3, 28, &held, &held, &held);
    case 0x3f4a:
        return getKey(3, 5, &held, &held, &held);
    case 0x3f4b:
    case 0x3f4c:
        return getKey(3, 7, &held, &held, &held);
    case 0x3fb7:
        return getKey(3, 22, &held, &held, &held);
    case 0x3fd8:
    case 0x3fd9:
    case 0x3fda:
    case 0x3fdb:
        return getKey(3, 0, &held, &held, &held);
    case 0x4050:
        return getKey(3, 23, &held, &held, &held);
    case 0x4067:
        return getKey(3, 24, &held, &held, &held);
    case 0x406f:
        return getKey(3, 25, &held, &held, &held);
    case 0x4078:
        return getKey(3, 26, &held, &held, &held);
    }
    return 0;
}

// 0x624450
// The key of a unit's command (the game screen's group 0x12), by the
// command's string number: the key of groups 4 to 13 it stands for, 0 for
// none. The cases were generated from the executable's jump tables.
unsigned int HotKeyHandler::getUnitCommandKey(unsigned int command)
{
    bool held = false;
    // The executable searches the cases with
    // signed tests (jg); the same cases match either way.
    switch ((int)command) {
    case 0x3ec4:
    case 0x3ec6:
    case 0x4057:
        return getKey(8, 2, &held, &held, &held);
    case 0x3ece:
    case 0x4018:
    case 0x4019:
        return getKey(6, 1, &held, &held, &held);
    case 0x3ecf:
    case 0x3ed0:
    case 0x3ed1:
    case 0x401b:
    case 0x4055:
        return getKey(6, 0, &held, &held, &held);
    case 0x3ed3:
    case 0x3ed4:
    case 0x4022:
        return getKey(7, 0, &held, &held, &held);
    case 0x3ed5:
    case 0x401c:
        return getKey(7, 2, &held, &held, &held);
    case 0x3ed6:
        return getKey(7, 3, &held, &held, &held);
    case 0x3ed7:
    case 0x3ed8:
        return getKey(7, 1, &held, &held, &held);
    case 0x3ed9:
        return getKey(5, 1, &held, &held, &held);
    case 0x3eda:
        return getKey(5, 0, &held, &held, &held);
    case 0x3edb:
    case 0x3fb5:
    case 0x4034:
        return getKey(5, 2, &held, &held, &held);
    case 0x3edd:
        return getKey(9, 3, &held, &held, &held);
    case 0x3ede:
    case 0x3fa1:
    case 0x403e:
        return getKey(9, 0, &held, &held, &held);
    case 0x3edf:
    case 0x4040:
    case 0x406d:
        return getKey(9, 2, &held, &held, &held);
    case 0x3ee0:
    case 0x4037:
        return getKey(9, 1, &held, &held, &held);
    case 0x3ee3:
        return getKey(10, 0, &held, &held, &held);
    case 0x3ee4:
        return getKey(11, 0, &held, &held, &held);
    case 0x3ee5:
    case 0x3ee6:
    case 0x3ee7:
    case 0x3ee8:
    case 0x3ee9:
    case 0x3eeb:
    case 0x3eec:
    case 0x3eed:
    case 0x3eee:
    case 0x3eef:
    case 0x3ef0:
    case 0x3ef1:
    case 0x40be:
    case 0x411b:
    case 0x4123:
    case 0x412b:
    case 0x412f:
    case 0x4157:
        return getKey(13, 1, &held, &held, &held);
    case 0x3eea:
    case 0x4049:
        return getKey(5, 8, &held, &held, &held);
    case 0x3ef9:
        return getKey(4, 0, &held, &held, &held);
    case 0x3f9f:
        return getKey(5, 3, &held, &held, &held);
    case 0x3fc6:
    case 0x403c:
    case 0x4115:
        return getKey(8, 0, &held, &held, &held);
    case 0x3ffd:
        return getKey(13, 0, &held, &held, &held);
    case 0x4020:
        return getKey(8, 1, &held, &held, &held);
    case 0x4021:
        return getKey(7, 4, &held, &held, &held);
    case 0x4028:
    case 0x4029:
        return getKey(5, 5, &held, &held, &held);
    case 0x402a:
    case 0x402d:
        return getKey(5, 4, &held, &held, &held);
    case 0x403b:
        return getKey(5, 7, &held, &held, &held);
    case 0x403d:
        return getKey(9, 4, &held, &held, &held);
    case 0x405a:
        return getKey(4, 2, &held, &held, &held);
    case 0x405c:
        return getKey(4, 3, &held, &held, &held);
    case 0x405e:
        return getKey(4, 4, &held, &held, &held);
    case 0x4060:
        return getKey(4, 5, &held, &held, &held);
    case 0x4114:
        return getKey(13, 2, &held, &held, &held);
    case 0x411f:
    case 0x4121:
        return getKey(6, 2, &held, &held, &held);
    case 0x4127:
        return getKey(6, 3, &held, &held, &held);
    case 0x4133:
        return getKey(10, 1, &held, &held, &held);
    case 0x415b:
    case 0x415c:
        return getKey(5, 9, &held, &held, &held);
    case 0x415d:
        return getKey(8, 3, &held, &held, &held);
    }
    return 0;
}

// 0x624c70
// The key of a command of the game screen's other buttons, by the button's
// id: the command of a group it stands for (0 for an id without one). The
// keys held with it are read into one flag and not used.
unsigned int HotKeyHandler::getButtonCommandKey(int id)
{
    bool held = false;
    switch (id) {
    case 23:
        return getKey(0, 14, &held, &held, &held);
    case 116:
        return getKey(0, 0, &held, &held, &held);
    case 115:
        return getKey(0, 1, &held, &held, &held);
    case 31:
        return getKey(0, 2, &held, &held, &held);
    case 5:
        return getKey(0, 5, &held, &held, &held);
    case 110:
        return getKey(0, 7, &held, &held, &held);
    case 111:
        return getKey(0, 8, &held, &held, &held);
    case 7:
    case 78:
    case 172:
    case 183:
        return getKey(0, 6, &held, &held, &held);
    case 12:
    case 170:
        return getKey(3, 27, &held, &held, &held);
    case 51:
        return getKey(0, 13, &held, &held, &held);
    case 28:
        return getKey(0, 9, &held, &held, &held);
    case 29:
        return getKey(0, 10, &held, &held, &held);
    case 123:
        return getKey(0, 11, &held, &held, &held);
    case 49:
    case 167:
        return getKey(0, 12, &held, &held, &held);
    case 161:
        return getKey(1, 23, &held, &held, &held);
    case 50:
        return getKey(1, 48, &held, &held, &held);
    case 40:
        return getKey(1, 54, &held, &held, &held);
    case 41:
        return getKey(1, 52, &held, &held, &held);
    case 42:
        return getKey(1, 53, &held, &held, &held);
    case 149:
        return getKey(1, 43, &held, &held, &held);
    case 14:
        return getKey(1, 57, &held, &held, &held);
    case 24:
        return getKey(1, 33, &held, &held, &held);
    case 168:
        return getKey(1, 59, &held, &held, &held);
    case 13:
        return getKey(1, 60, &held, &held, &held);
    case 10:
        return getKey(12, 0, &held, &held, &held);
    case 84:
        return getKey(12, 1, &held, &held, &held);
    case 85:
        return getKey(12, 2, &held, &held, &held);
    case 86:
        return getKey(12, 3, &held, &held, &held);
    case 87:
        return getKey(12, 4, &held, &held, &held);
    case 38:
        return getKey(12, 5, &held, &held, &held);
    case 90:
        return getKey(12, 12, &held, &held, &held);
    case 36:
        return getKey(12, 6, &held, &held, &held);
    case 37:
        return getKey(12, 7, &held, &held, &held);
    case 33:
        return getKey(12, 8, &held, &held, &held);
    case 34:
        return getKey(12, 9, &held, &held, &held);
    case 22:
        return getKey(12, 10, &held, &held, &held);
    case 35:
        return getKey(12, 11, &held, &held, &held);
    case 163:
        return getKey(4, 6, &held, &held, &held);
    case 171:
        return getKey(4, 7, &held, &held, &held);
    case 173:
        return getKey(14, 0, &held, &held, &held);
    default:
        return 0;
    }
}

// 0x6252f0
int HotKeyHandler::hasOldGroup(float version, int group)
{
    if (version == 2.0f && group == 1)
        return 1;
    return 0;
}

// 0x625320
// Version 2.0 had 86 commands in the second group: the file's first ten, a
// run of ten this version drops, ten more, ten dropped, and the last 46. The
// number of commands the file gives is not used.
Result HotKeyHandler::importGroup(float version, int group, Stream *pS)
{
    if (version == 2.0f && group == 1) {
        setKeyCount(1, 66);
        HotKey *keys = m_keys[1];
        int count;
        HotKey dropped[10];
        RESULT_CHECK(pS->Read(&count, sizeof(count)));
        RESULT_CHECK(pS->Read(keys, 10 * sizeof(HotKey)));
        RESULT_CHECK(pS->Read(dropped, sizeof(dropped)));
        RESULT_CHECK(pS->Read(keys + 10, 10 * sizeof(HotKey)));
        RESULT_CHECK(pS->Read(dropped, sizeof(dropped)));
        RESULT_CHECK(pS->Read(keys + 20, 46 * sizeof(HotKey)));
    }
    return Result();
}

// 0x625690
void HotKeyHandler::initKeyNames()
{
    setKeyName(1, 1, 19244);
    setKeyName(1, 2, 19245);
    setKeyName(1, 3, 19246);
    setKeyName(1, 4, 19247);
    setKeyName(1, 5, 19248);
    setKeyName(1, 6, 19249);
    setKeyName(1, 7, 19250);
    setKeyName(1, 8, 19251);
    setKeyName(1, 9, 19252);
    setKeyName(1, 0, 181037);
    setKeyName(1, 11, 19254);
    setKeyName(1, 12, 19255);
    setKeyName(1, 13, 19256);
    setKeyName(1, 14, 19257);
    setKeyName(1, 15, 19258);
    setKeyName(1, 16, 19259);
    setKeyName(1, 17, 19260);
    setKeyName(1, 18, 19261);
    setKeyName(1, 19, 19262);
    setKeyName(1, 10, 181048);
    setKeyName(1, 20, 19001);
    setKeyName(1, 21, 19004);
    setKeyName(1, 22, 19005);
    setKeyName(1, 23, 19023);
    setKeyName(1, 24, 19023);
    setKeyName(1, 46, 19068);
    setKeyName(1, 47, 19068);
    setKeyName(1, 25, 19024);
    setKeyName(1, 26, 19024);
    setKeyName(1, 27, 19025);
    setKeyName(1, 28, 19026);
    setKeyName(1, 29, 19026);
    setKeyName(1, 30, 19027);
    setKeyName(1, 31, 19028);
    setKeyName(1, 32, 19029);
    setKeyName(1, 33, 19268);
    setKeyName(1, 45, 19010);
    setKeyName(1, 43, 19282);
    setKeyName(1, 34, 19269);
    setKeyName(1, 35, 19270);
    setKeyName(1, 36, 19271);
    setKeyName(1, 37, 19272);
    setKeyName(1, 38, 19273);
    setKeyName(1, 39, 19274);
    setKeyName(1, 40, 19275);
    setKeyName(1, 41, 19276);
    setKeyName(1, 42, 19277);
    setKeyName(1, 48, 19289);
    setKeyName(1, 49, 19290);
    setKeyName(1, 50, 19291);
    setKeyName(1, 51, 19292);
    setKeyName(1, 52, 19293);
    setKeyName(1, 53, 19294);
    setKeyName(1, 54, 19295);
    setKeyName(1, 57, 19298);
    setKeyName(1, 59, 19300);
    setKeyName(1, 60, 19301);
    setKeyName(1, 61, 19323);
    setKeyName(1, 62, 19325);
    setKeyName(1, 63, 19327);
    setKeyName(1, 64, 19326);
    setKeyName(1, 65, 19328);
    setKeyName(0, 0, 19214);
    setKeyName(0, 1, 19215);
    setKeyName(0, 2, 19224);
    setKeyName(0, 5, 19216);
    setKeyName(0, 6, 19225);
    setKeyName(0, 7, 19241);
    setKeyName(0, 8, 19242);
    setKeyName(0, 48, 19235);
    setKeyName(0, 9, 19221);
    setKeyName(0, 10, 19222);
    setKeyName(0, 11, 19012);
    setKeyName(0, 12, 19000);
    setKeyName(0, 13, 19002);
    setKeyName(0, 14, 19220);
    setKeyName(2, 0, 19006);
    setKeyName(2, 1, 19007);
    setKeyName(2, 2, 19008);
    setKeyName(2, 3, 19009);
    setKeyName(3, 0, 19213);
    setKeyName(3, 1, 19236);
    setKeyName(3, 2, 19063);
    setKeyName(3, 3, 19067);
    setKeyName(3, 4, 19064);
    setKeyName(3, 5, 19210);
    setKeyName(3, 6, 19237);
    setKeyName(3, 7, 19211);
    setKeyName(3, 8, 19201);
    setKeyName(3, 9, 19204);
    setKeyName(3, 20, 19066);
    setKeyName(3, 10, 19264);
    setKeyName(3, 12, 19200);
    setKeyName(3, 13, 19062);
    setKeyName(3, 14, 19206);
    setKeyName(3, 15, 19065);
    setKeyName(3, 16, 19238);
    setKeyName(3, 17, 19205);
    setKeyName(3, 18, 19208);
    setKeyName(3, 19, 19209);
    setKeyName(3, 23, 19283);
    setKeyName(3, 24, 19288);
    setKeyName(3, 25, 19202);
    setKeyName(3, 26, 19203);
    setKeyName(3, 27, 19243);
    setKeyName(3, 28, 19212);
    setKeyName(3, 29, 19075);
    setKeyName(4, 0, 19054);
    setKeyName(4, 6, 19319);
    setKeyName(4, 7, 19324);
    setKeyName(5, 0, 19045);
    setKeyName(5, 1, 19044);
    setKeyName(5, 2, 19059);
    setKeyName(5, 3, 19055);
    setKeyName(5, 5, 19280);
    setKeyName(5, 4, 19279);
    setKeyName(5, 7, 19284);
    setKeyName(5, 8, 19053);
    setKeyName(5, 9, 19072);
    setKeyName(6, 0, 19035);
    setKeyName(6, 1, 19034);
    setKeyName(6, 2, 19070);
    setKeyName(6, 3, 19073);
    setKeyName(7, 0, 19038);
    setKeyName(7, 1, 19043);
    setKeyName(7, 2, 19040);
    setKeyName(7, 3, 19041);
    setKeyName(7, 4, 19032);
    setKeyName(8, 0, 19060);
    setKeyName(8, 1, 19031);
    setKeyName(8, 2, 19030);
    setKeyName(8, 3, 19033);
    setKeyName(9, 0, 19056);
    setKeyName(9, 2, 19285);
    setKeyName(9, 3, 19047);
    setKeyName(9, 1, 19049);
    setKeyName(9, 4, 19048);
    setKeyName(10, 0, 19051);
    setKeyName(10, 1, 19071);
    setKeyName(11, 0, 19286);
    setKeyName(12, 5, 19312);
    setKeyName(12, 12, 200008);
    setKeyName(12, 6, 19313);
    setKeyName(12, 7, 19314);
    setKeyName(12, 8, 19315);
    setKeyName(12, 9, 19316);
    setKeyName(12, 10, 19317);
    setKeyName(12, 11, 19318);
    setKeyName(12, 1, 19303);
    setKeyName(12, 2, 19304);
    setKeyName(12, 3, 19305);
    setKeyName(12, 4, 19306);
    setKeyName(13, 0, 19321);
    setKeyName(13, 1, 19322);
    setKeyName(13, 2, 19069);
    setKeyName(14, 0, 19074);
}

// 0x626060
void HotKeyHandler::initKeyValue(int group, int index)
{
    switch (group) {
    case 1:
        switch (index) {
        case 1:
            setKey(1, 1, '1', true, false, false, -1);
            return;
        case 2:
            setKey(1, 2, '2', true, false, false, -1);
            return;
        case 3:
            setKey(1, 3, '3', true, false, false, -1);
            return;
        case 4:
            setKey(1, 4, '4', true, false, false, -1);
            return;
        case 5:
            setKey(1, 5, '5', true, false, false, -1);
            return;
        case 6:
            setKey(1, 6, '6', true, false, false, -1);
            return;
        case 7:
            setKey(1, 7, '7', true, false, false, -1);
            return;
        case 8:
            setKey(1, 8, '8', true, false, false, -1);
            return;
        case 9:
            setKey(1, 9, '9', true, false, false, -1);
            return;
        case 0:
            setKey(1, 0, '0', true, false, false, -1);
            return;
        case 11:
            setKey(1, 11, '1', false, false, false, -1);
            return;
        case 12:
            setKey(1, 12, '2', false, false, false, -1);
            return;
        case 13:
            setKey(1, 13, '3', false, false, false, -1);
            return;
        case 14:
            setKey(1, 14, '4', false, false, false, -1);
            return;
        case 15:
            setKey(1, 15, '5', false, false, false, -1);
            return;
        case 16:
            setKey(1, 16, '6', false, false, false, -1);
            return;
        case 17:
            setKey(1, 17, '7', false, false, false, -1);
            return;
        case 18:
            setKey(1, 18, '8', false, false, false, -1);
            return;
        case 19:
            setKey(1, 19, '9', false, false, false, -1);
            return;
        case 10:
            setKey(1, 10, '0', false, false, false, -1);
            return;
        case 20:
            setKey(1, 20, 0xd, false, false, false, -1);
            return;
        case 21:
            setKey(1, 21, 0x6b, false, false, false, -1);
            return;
        case 22:
            setKey(1, 22, 0x6d, false, false, false, -1);
            return;
        case 23:
            setKey(1, 23, 0xbe, false, false, false, -1);
            return;
        case 24:
            setKey(1, 24, 0xfb, false, false, false, -1);
            return;
        case 46:
            setKey(1, 46, 0xbc, false, false, false, -1);
            return;
        case 47:
            setKey(1, 47, 0x0, false, false, false, -1);
            return;
        case 25:
            setKey(1, 25, 0x24, false, false, false, -1);
            return;
        case 26:
            setKey(1, 26, 0xfd, false, false, false, -1);
            return;
        case 27:
            setKey(1, 27, 0x20, false, false, false, -1);
            return;
        case 28:
            setKey(1, 28, 'H', false, false, false, 4159);
            return;
        case 29:
            setKey(1, 29, 0xfc, false, false, false, -1);
            return;
        case 30:
            setKey(1, 30, 'M', true, false, false, 4163);
            return;
        case 31:
            setKey(1, 31, 0x21, false, false, false, -1);
            return;
        case 32:
            setKey(1, 32, 0x22, false, false, false, -1);
            return;
        case 33:
            setKey(1, 33, 0x73, false, false, false, -1);
            return;
        case 45:
            setKey(1, 45, 0x7a, false, false, false, -1);
            return;
        case 43:
            setKey(1, 43, 0x71, false, false, false, -1);
            return;
        case 34:
            setKey(1, 34, 'B', true, false, false, 4161);
            return;
        case 35:
            setKey(1, 35, 'A', true, false, false, 4153);
            return;
        case 36:
            setKey(1, 36, 'L', true, false, false, 4165);
            return;
        case 37:
            setKey(1, 37, 'K', true, false, false, 4164);
            return;
        case 38:
            setKey(1, 38, 'D', true, false, false, 4162);
            return;
        case 39:
            setKey(1, 39, 'Y', true, false, false, 4166);
            return;
        case 40:
            setKey(1, 40, 'S', true, false, false, 4184);
            return;
        case 41:
            setKey(1, 41, 'I', true, false, false, 4185);
            return;
        case 42:
            setKey(1, 42, 'U', true, false, false, 4167);
            return;
        case 48:
            setKey(1, 48, 'F', false, true, false, 4170);
            return;
        case 49:
            setKey(1, 49, 'V', true, false, false, 4183);
            return;
        case 50:
            setKey(1, 50, 'G', true, false, false, 4187);
            return;
        case 51:
            setKey(1, 51, 'Z', true, false, false, 4189);
            return;
        case 52:
            setKey(1, 52, 'C', false, true, false, 4192);
            return;
        case 53:
            setKey(1, 53, 'R', false, true, false, 4193);
            return;
        case 54:
            setKey(1, 54, 'N', false, true, false, 4194);
            return;
        case 57:
            setKey(1, 57, 'D', false, true, false, 4195);
            return;
        case 59:
            setKey(1, 59, 'O', false, true, false, 4196);
            return;
        case 60:
            setKey(1, 60, 'T', false, true, false, 4197);
            return;
        case 61:
            setKey(1, 61, 0x72, false, false, false, -1);
            return;
        case 62:
            setKey(1, 62, 0x7b, false, false, false, -1);
            return;
        case 63:
            setKey(1, 63, 'G', false, true, false, -1);
            return;
        case 64:
            setKey(1, 64, 0x8, false, false, false, -1);
            return;
        case 65:
            setKey(1, 65, 0x78, false, false, false, -1);
            return;
        }
        break;
    case 0:
        switch (index) {
        case 0:
            setKey(0, 0, 'B', false, false, false, 4151);
            return;
        case 1:
            setKey(0, 1, 'V', false, false, false, 4154);
            return;
        case 2:
            setKey(0, 2, 'R', false, false, false, 4173);
            return;
        case 5:
            setKey(0, 5, 'S', false, false, false, 4152);
            return;
        case 6:
            setKey(0, 6, 'L', false, false, false, 4174);
            return;
        case 7:
            setKey(0, 7, 'P', false, false, false, 4171);
            return;
        case 8:
            setKey(0, 8, 'U', false, false, false, 4172);
            return;
        case 9:
            setKey(0, 9, 'E', false, false, false, 4168);
            return;
        case 10:
            setKey(0, 10, 'C', false, false, false, 4169);
            return;
        case 11:
            setKey(0, 11, 'G', false, false, false, 4188);
            return;
        case 12:
            setKey(0, 12, 0x2e, false, false, false, -1);
            return;
        case 13:
            setKey(0, 13, 'I', false, false, false, 4156);
            return;
        case 14:
            setKey(0, 14, 'T', false, false, false, 4158);
            return;
        }
        break;
    case 2:
        switch (index) {
        case 0:
            setKey(2, 0, 0x25, false, false, false, -1);
            return;
        case 1:
            setKey(2, 1, 0x27, false, false, false, -1);
            return;
        case 2:
            setKey(2, 2, 0x26, false, false, false, -1);
            return;
        case 3:
            setKey(2, 3, 0x28, false, false, false, -1);
            return;
        }
        break;
    case 3:
        switch (index) {
        case 0:
            setKey(3, 0, 'E', false, false, false, 16344);
            return;
        case 1:
            setKey(3, 1, 'I', false, false, false, 16157);
            return;
        case 2:
            setKey(3, 2, 'S', false, false, false, 16131);
            return;
        case 3:
            setKey(3, 3, 'D', false, false, false, 16144);
            return;
        case 4:
            setKey(3, 4, 'B', false, false, false, 16135);
            return;
        case 5:
            setKey(3, 5, 'P', false, false, false, 16202);
            return;
        case 6:
            setKey(3, 6, 'M', false, false, false, 16161);
            return;
        case 7:
            setKey(3, 7, 'W', false, false, false, 16203);
            return;
        case 8:
            setKey(3, 8, 'T', false, false, false, 16178);
            return;
        case 9:
            setKey(3, 9, 'J', false, false, false, 16156);
            return;
        case 20:
            setKey(3, 20, 'V', false, false, false, 16142);
            return;
        case 10:
            setKey(3, 10, 0xbf, false, false, false, 16185);
            return;
        case 12:
            setKey(3, 12, 'F', false, false, false, 16149);
            return;
        case 13:
            setKey(3, 13, 'A', false, false, false, 16128);
            return;
        case 14:
            setKey(3, 14, 'L', false, false, false, 16171);
            return;
        case 15:
            setKey(3, 15, 'Y', false, false, false, 16138);
            return;
        case 16:
            setKey(3, 16, 'N', false, false, false, 16164);
            return;
        case 17:
            setKey(3, 17, 'K', false, false, false, 16169);
            return;
        case 18:
            setKey(3, 18, 'U', false, false, false, 16176);
            return;
        case 19:
            setKey(3, 19, 'O', false, false, false, 16182);
            return;
        case 23:
            setKey(3, 23, 'Z', false, false, false, 16464);
            return;
        case 24:
            setKey(3, 24, 'G', false, false, false, 16487);
            return;
        case 25:
            setKey(3, 25, 'R', false, false, false, 16495);
            return;
        case 26:
            setKey(3, 26, 'Q', false, false, false, 16504);
            return;
        case 27:
            setKey(3, 27, 'X', false, false, false, 4155);
            return;
        case 28:
            setKey(3, 28, 'X', false, false, false, 16186);
            return;
        case 29:
            setKey(3, 29, 'B', false, false, false, 16159);
            return;
        }
        break;
    case 4:
        switch (index) {
        case 7:
            setKey(4, 7, 'W', false, false, false, 4709);
            return;
        case 6:
            setKey(4, 6, 'B', false, false, false, 4191);
            return;
        case 0:
            setKey(4, 0, 'C', false, false, false, 16121);
            return;
        }
        break;
    case 5:
        switch (index) {
        case 0:
            setKey(5, 0, 'F', false, false, false, 16090);
            return;
        case 1:
            setKey(5, 1, 'T', false, false, false, 16089);
            return;
        case 2:
            setKey(5, 2, 'A', false, false, false, 16436);
            return;
        case 3:
            setKey(5, 3, 'C', false, false, false, 16287);
            return;
        case 4:
            setKey(5, 4, 'R', false, false, false, 16426);
            return;
        case 5:
            setKey(5, 5, 'D', false, false, false, 16424);
            return;
        case 7:
            setKey(5, 7, 'P', false, false, false, 16443);
            return;
        case 8:
            setKey(5, 8, 'G', false, false, false, 16106);
            return;
        case 9:
            setKey(5, 9, 'E', false, false, false, 16731);
            return;
        }
        break;
    case 6:
        switch (index) {
        case 0:
            setKey(6, 0, 'S', false, false, false, 16079);
            return;
        case 1:
            setKey(6, 1, 'E', false, false, false, 16078);
            return;
        case 2:
            setKey(6, 2, 'G', false, false, false, 16671);
            return;
        case 3:
            setKey(6, 3, 'R', false, false, false, 16679);
            return;
        }
        break;
    case 7:
        switch (index) {
        case 0:
            setKey(7, 0, 'A', false, false, false, 16083);
            return;
        case 1:
            setKey(7, 1, 'R', false, false, false, 16087);
            return;
        case 2:
            setKey(7, 2, 'C', false, false, false, 16085);
            return;
        case 3:
            setKey(7, 3, 'E', false, false, false, 16086);
            return;
        case 4:
            setKey(7, 4, 'V', false, false, false, 16417);
            return;
        }
        break;
    case 8:
        switch (index) {
        case 0:
            setKey(8, 0, 'S', false, false, false, 16326);
            return;
        case 1:
            setKey(8, 1, 'C', false, false, false, 16416);
            return;
        case 2:
            setKey(8, 2, 'N', false, false, false, 16068);
            return;
        case 3:
            setKey(8, 3, 'F', false, false, false, 16733);
            return;
        }
        break;
    case 9:
        switch (index) {
        case 0:
            setKey(9, 0, 'R', false, false, false, 16094);
            return;
        case 2:
            setKey(9, 2, 'A', false, false, false, 16095);
            return;
        case 3:
            setKey(9, 3, 'C', false, false, false, 16093);
            return;
        case 1:
            setKey(9, 1, 'N', false, false, false, 16096);
            return;
        case 4:
            setKey(9, 4, 'V', false, false, false, 16445);
            return;
        }
        break;
    case 10:
        switch (index) {
        case 1:
            setKey(10, 1, 'S', false, false, false, 16691);
            return;
        case 0:
            setKey(10, 0, 'T', false, false, false, 16099);
            return;
        }
        break;
    case 11:
        switch (index) {
        case 0:
            setKey(11, 0, 'T', false, false, false, 16100);
            return;
        }
        break;
    case 12:
        switch (index) {
        case 5:
            setKey(12, 5, 'Z', false, false, false, 4180);
            return;
        case 12:
            setKey(12, 12, 0x9, false, false, false, -1);
            return;
        case 6:
            setKey(12, 6, 'X', false, false, false, 4178);
            return;
        case 7:
            setKey(12, 7, 'C', false, false, false, 4179);
            return;
        case 8:
            setKey(12, 8, 'A', false, false, false, 4175);
            return;
        case 9:
            setKey(12, 9, 'D', false, false, false, 4176);
            return;
        case 10:
            setKey(12, 10, 'N', false, false, false, 4157);
            return;
        case 11:
            setKey(12, 11, 'O', false, false, false, 4177);
            return;
        case 1:
            setKey(12, 1, 'W', false, false, false, 4701);
            return;
        case 2:
            setKey(12, 2, 'Q', false, false, false, 4702);
            return;
        case 3:
            setKey(12, 3, 'E', false, false, false, 4703);
            return;
        case 4:
            setKey(12, 4, 'F', false, false, false, 4704);
            return;
        }
        break;
    case 13:
        switch (index) {
        case 2:
            setKey(13, 2, 'P', false, false, false, 16660);
            return;
        case 1:
            setKey(13, 1, 'T', false, false, false, 16101);
            return;
        case 0:
            setKey(13, 0, 'R', false, false, false, 16097);
            return;
        }
        break;
    case 14:
        switch (index) {
        case 0:
            setKey(14, 0, 'F', false, false, false, 4710);
            return;
        }
        break;
    }
}

// 0x627360
// Fifteen groups: their numbers of commands and the strings that name them.
void HotKeyHandler::initialize()
{
    setNameCount(15);
    setKeyGroup(0, 15);
    setKeyGroup(1, 66);
    setKeyGroup(2, 16);
    setKeyGroup(3, 30);
    setKeyGroup(4, 8);
    setKeyGroup(5, 10);
    setKeyGroup(6, 4);
    setKeyGroup(7, 5);
    setKeyGroup(8, 4);
    setKeyGroup(9, 5);
    setKeyGroup(10, 2);
    setKeyGroup(11, 1);
    setKeyGroup(12, 13);
    setKeyGroup(13, 3);
    setKeyGroup(14, 1);
    setKeyGroupName(0, 20000);
    setKeyGroupName(1, 20001);
    setKeyGroupName(2, 20002);
    setKeyGroupName(3, 20003);
    setKeyGroupName(4, 20004);
    setKeyGroupName(5, 20007);
    setKeyGroupName(6, 20008);
    setKeyGroupName(7, 20009);
    setKeyGroupName(8, 20010);
    setKeyGroupName(9, 20011);
    setKeyGroupName(10, 20012);
    setKeyGroupName(11, 20013);
    setKeyGroupName(12, 20014);
    setKeyGroupName(13, 20015);
    setKeyGroupName(14, 20017);
    initKeyNames();
    assignDefaultKeys();
}

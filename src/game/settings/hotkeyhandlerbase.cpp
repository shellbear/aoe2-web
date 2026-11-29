// hotkeyhandlerbase.cpp: the hotkeys (hotkeyhandlerbase.h). Partly
// reconstructed: what the game's handler reaches when it is made (the
// constructor, the destructor, the reading of a hotkey file and the setters
// the game's defaults use).
//
// Original path: not known (provisional). The file runs from 0x616610
// to 0x617b50: in front of it lie two functions of a table of pairs of a number
// and a float at 0xaf290c (0x6165b0, 0x6165f0), of the file before;
// at 0x617b50 LobbyBrowserSettings' constructor starts the next file. The
// functions lie in the order of their decorated names: the constructor, the
// destructor, the deleting destructor (0x616670, the compiler's), then the
// methods. Their names are ours, chosen to sort where the functions lie; the
// directory's files lie in the order of their names, and this one lies
// between gameoptions.cpp's and lobbybrowsersettings.cpp's (a file of the
// table above comes between).
//

#include "game/settings/hotkeyhandlerbase.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/result.h"
#include "engine/ui/styledpanel.h"
#include "game/game.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// A copy of `size` bytes, byte by byte, where the arrays grow. The
// executable has the loop in place at each use.
static __forceinline void copyArray(void *destination, const void *source, unsigned int size)
{
    for (unsigned int i = 0; i != size; i++)
        ((char *)destination)[i] = ((const char *)source)[i];
}

// 0x616610
HotKeyHandlerBase::HotKeyHandlerBase()
{
    zeroMembers();
}

// 0x616630, 0x616670 (deleting)
HotKeyHandlerBase::~HotKeyHandlerBase()
{
    deleteAll();
}

// 0x6166a0
void HotKeyHandlerBase::deleteAll()
{
    if (m_keys != NULL) {
        for (int i = 0; i < m_groupCount; i++) {
            if (m_keys[i] != NULL)
                free(m_keys[i]);
        }
        free(m_keys);
    }
    if (m_keyCounts != NULL)
        free(m_keyCounts);
    if (unk_0x14 != NULL)
        free(unk_0x14);
    if (m_groupNames != NULL)
        free(m_groupNames);
}

// 0x616710
// 0 for a group or a command that is not there (the flags left as they are).
// 0.909 with Ctrl's constant chosen in the
// executable's sense (ifflip): the tests, the stores and the result match; this compiler folds
// Ctrl and Alt into one choice of constants (0x20000000 or 0x60000000)
// where the executable tests each in turn (an if for each, tried, gives
// the same).
unsigned int HotKeyHandlerBase::getKey(int group, int index, bool *ctrl, bool *alt, bool *shift)
{
    if (group < 0 || group >= m_groupCount || index < 0 || index >= m_keyCounts[group])
        return 0;
    *ctrl = m_keys[group][index].ctrl;
    *alt = m_keys[group][index].alt;
    *shift = m_keys[group][index].shift;
    HotKey &key = m_keys[group][index];
    unsigned int held = !key.ctrl ? 0 : 0x40000000;
    held = key.alt ? held | 0x20000000 : held;
    held = key.shift ? held | 0x10000000 : held;
    return held | key.key;
}

// 0x6167c0
void HotKeyHandlerBase::getKeyAndHeld(int group, int index, int *key, bool *ctrl, bool *alt, bool *shift)
{
    *key = m_keys[group][index].key;
    *ctrl = m_keys[group][index].ctrl;
    *alt = m_keys[group][index].alt;
    *shift = m_keys[group][index].shift;
}

// 0x616820
int HotKeyHandlerBase::getCommandCount(int group)
{
    if (group >= 0 && group < m_groupCount && m_keyCounts != NULL)
        return m_keyCounts[group];
    return 0;
}

// 0x616850
String HotKeyHandlerBase::getGroupName(int group)
{
    if (group >= 0 && group < m_nameCount) {
        int id = m_groupNames[group];
        if (id >= 0)
            return String(StyledPanel::GetString(id));
        return String();
    }
    return String();
}

// 0x616930
String HotKeyHandlerBase::getCommandName(int group, int index)
{
    if (group >= 0 && group < m_groupCount && index >= 0 && index < m_keyCounts[group]) {
        int id = m_keys[group][index].nameId;
        if (id >= 0)
            return String(StyledPanel::GetString(id));
        return String();
    }
    return String();
}

// 0x616a20
Result HotKeyHandlerBase::importGroup(float version, int group, Stream *pS)
{
    return Result();
}

// 0x616aa0
// The table is the class's one static key (0xaf2918); no name, and the keys
// held cleared as one word before they are set.
HotKeyHandlerBase::HotKey *HotKeyHandlerBase::keyFromPacked(unsigned int packed)
{
    static HotKey unpacked;
    unpacked.key = packed;
    unpacked.nameId = -1;
    *reinterpret_cast<unsigned int *>(&unpacked.ctrl) = 0;
    if (unpacked.key & 0x40000000) {
        unpacked.key &= ~0x40000000;
        unpacked.ctrl = true;
    }
    if (unpacked.key & 0x20000000) {
        unpacked.key &= ~0x20000000;
        unpacked.alt = true;
    }
    if (unpacked.key & 0x10000000) {
        unpacked.key &= ~0x10000000;
        unpacked.shift = true;
    }
    return &unpacked;
}

// 0x616b10
int HotKeyHandlerBase::hasKey(int group, int index, int key, char alt, char ctrl, char shift)
{
    if (group >= 0 && group < m_groupCount && index >= 0 && index < m_keyCounts[group]) {
        HotKey &hotKey = m_keys[group][index];
        if (hotKey.key == key && *(char *)&hotKey.alt == alt && *(char *)&hotKey.ctrl == ctrl &&
            *(char *)&hotKey.shift == shift)
            return 1;
    }
    return 0;
}

// 0x616b80
Result HotKeyHandlerBase::load(const FilePath &path)
{
    ref_ptr<RgeFile> file;
    RESULT_CHECK(RgeFile::openRead(&file, path));
    RgeStream stream(file, 0);
    RESULT_CHECK(read(&stream));
    return Result();
}

// 0x616e20
// A group the handler reads in an older format goes to importGroup, whose
// result is not looked at; the others are read as they are.
Result HotKeyHandlerBase::read(Stream *pS)
{
    float version;
    RESULT_CHECK(pS->Read(&version, sizeof(version)));
    if (version >= 2.0f) {
        int groupCount;
        RESULT_CHECK(pS->Read(&groupCount, sizeof(groupCount)));
        setKeyGroup(groupCount - 1, 0);
        setNameCount(groupCount);
        for (int group = 0; group < groupCount; group++) {
            if (!hasOldGroup(version, group)) {
                int count;
                RESULT_CHECK(pS->Read(&count, sizeof(count)));
                setKeyCount(group, count);
                if (count > 0)
                    RESULT_CHECK(pS->Read(m_keys[group], count * sizeof(HotKey)));
            } else {
                importGroup(version, group, pS);
            }
        }
        return Result();
    }
    return Result("", 0, "Invalid version");
}

// 0x617190
// 0.894, addressing only: the executable walks the keys by a pointer to
// their second flag (+9) and reaches the others from it; the tests and their
// order match. The flags are taken as chars: the callers push their ints as
// they are, with no test against zero (the keys' flags compared as
// the same bytes).
int HotKeyHandlerBase::resolveKey(int group, int key, char ctrl, char alt, char shift)
{
    if (group >= 0 && group < m_groupCount) {
        int count = m_keyCounts[group];
        for (int index = 0; index < count; index++) {
            HotKey &hotKey = m_keys[group][index];
            if (hotKey.key == key && static_cast<char>(hotKey.ctrl) == ctrl && static_cast<char>(hotKey.alt) == alt
                && static_cast<char>(hotKey.shift) == shift)
                return index;
        }
    }
    return -1;
}

// 0x617200
Result HotKeyHandlerBase::save(const FilePath &path)
{
    ref_ptr<RgeFile> file;
    RESULT_CHECK(RgeFile::openWrite(&file, path));
    RgeStream stream(file, 0);
    RESULT_CHECK(write(&stream));
    return Result();
}

// 0x6174a0
// Read back by read (0x616e20): the version, the groups' number, and for each
// group its commands' number and, when there are some, their keys as they are.
Result HotKeyHandlerBase::write(Stream *pS)
{
    int groupCount = m_groupCount;
    float version = 3.0f;
    RESULT_CHECK(pS->Write(&version, sizeof(version)));
    RESULT_CHECK(pS->Write(&groupCount, sizeof(groupCount)));
    for (int group = 0; group < groupCount; group++) {
        RESULT_CHECK(pS->Write(&m_keyCounts[group], sizeof(int)));
        int count = m_keyCounts[group];
        if (count > 0)
            RESULT_CHECK(pS->Write(m_keys[group], count * sizeof(HotKey)));
    }
    return Result();
}

// 0x6177e0
void HotKeyHandlerBase::setKey(int group, int index, int key, bool ctrl, bool alt, bool shift, int keyTextId)
{
    if (group >= 0 && group < m_groupCount && index >= 0 && index < m_keyCounts[group]) {
        char text[32];
        if (keyTextId > -1) {
            g_game->get_string(keyTextId, text, sizeof(text));
            if (text[0] != '\0') {
                key = atoi(text);
                if (key == 0)
                    key = text[0];
            }
        }
        m_keys[group][index].key = key;
        m_keys[group][index].ctrl = ctrl;
        m_keys[group][index].alt = alt;
        m_keys[group][index].shift = shift;
    }
}

// 0x6178a0
bool HotKeyHandlerBase::setKeyCount(int group, int count)
{
    if (group < 0 || group >= m_groupCount)
        return false;
    if (m_keyCounts[group] < count) {
        HotKey *keys = (HotKey *)calloc(count, sizeof(HotKey));
        if (m_keyCounts[group] > 0) {
            copyArray(keys, m_keys[group], m_keyCounts[group] * sizeof(HotKey));
            free(m_keys[group]);
        }
        for (int i = m_keyCounts[group]; i < count; i++)
            keys[i].nameId = -1;
        m_keyCounts[group] = count;
        m_keys[group] = keys;
    }
    return true;
}

// 0x617970
bool HotKeyHandlerBase::setKeyGroup(int group, int count)
{
    if (group < 0)
        return false;
    if (m_groupCount <= group) {
        int *counts = (int *)calloc(group + 1, sizeof(int));
        HotKey **keys = (HotKey **)calloc(group + 1, sizeof(HotKey *));
        if (m_groupCount > 0) {
            copyArray(counts, m_keyCounts, m_groupCount * sizeof(int));
            free(m_keyCounts);
            copyArray(keys, m_keys, m_groupCount * sizeof(HotKey *));
            free(m_keys);
        }
        m_groupCount = group + 1;
        m_keyCounts = counts;
        m_keys = keys;
    }
    setKeyCount(group, count);
    return true;
}

// 0x617a60
bool HotKeyHandlerBase::setKeyGroupName(int group, int textId)
{
    if (group < 0 || group >= m_nameCount)
        return false;
    m_groupNames[group] = textId;
    return true;
}

// 0x617a90
bool HotKeyHandlerBase::setKeyName(int group, int index, int textId)
{
    if (group < 0 || group >= m_groupCount || index < 0 || index >= m_keyCounts[group])
        return false;
    m_keys[group][index].nameId = textId;
    return true;
}

// 0x617ae0
void HotKeyHandlerBase::setNameCount(int count)
{
    if (m_nameCount == 0) {
        m_nameCount = count;
        m_groupNames = (int *)calloc(count + 1, sizeof(int));
    }
}

// 0x617b20
void HotKeyHandlerBase::zeroMembers()
{
    m_groupCount = 0;
    m_keys = NULL;
    m_keyCounts = NULL;
    unk_0x14 = NULL;
    m_groupNames = NULL;
    m_nameCount = 0;
}

// (0x4c8a90: the linker's one getter of a member at +0x8.)
int HotKeyHandlerBase::getGroupCount()
{
    return m_groupCount;
}

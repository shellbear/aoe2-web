// keyname.cpp: the names of the keys (keyname.h).
//
// Original path: not known (provisional). The file lies from 0x75a550 to
// 0x75c440, in address order below. In it but not written here: the
// standard library's instances it calls (std::string's move assignment,
// 0x75a4e0, and its assign(const char *), 0x75a7d0; the table's vector
// from an initializer list, 0x664e50, and its entries' destructor,
// 0x604af0, kept among other files' code).

#include "keyname.h"

#include <stdlib.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/localization/common/utf8conversion.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/styledpanel.h"

namespace {

// A LocalizedString's text (LocalizedString::GetText, inline; 0x5970a0 is
// the copy kept out of line, game/comm/commhandler/commplayer.cpp). The
// functions here expand it.
inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return StyledPanel::GetString(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *found = g_localization->GetString(text.m_keyOrText.cString());
    return found != NULL ? found : "";
}

// Whether a text says something: shown as it is, or looked up by a number
// or a key.
inline bool hasText(const LocalizedString &text)
{
    return !text.m_isLocalized || text.m_id != -2 || text.m_keyOrText.Length() != 0;
}

// Whether a key is a digit or a letter, whose name is its character.
inline bool isDigitOrLetter(int key)
{
    return (key >= '0' && key <= '9') || (key >= 'A' && key <= 'Z');
}

// A key and its text, an entry of getKeyText's table (0x18 bytes).
struct KeyText {
    int m_key;                  // +0x0
    LocalizedString m_text;     // +0x4
};

} // namespace

// 0x75a550
std::string withModifiers(const std::string &key, bool control, bool alt, bool shift)
{
    std::string name("");
    if (control)
        name += getControlKeyName() + "-";
    if (alt)
        name += getAltKeyName() + "-";
    if (shift)
        name += getShiftKeyName() + "-";
    name += key;
    return name;
}

// 0x75a8e0
std::string getAltKeyName()
{
    return getKeyName(VK_MENU, LocalizedString(19701));
}

// 0x75a970
std::string getControlKeyName()
{
    return getKeyName(VK_CONTROL, LocalizedString(19700));
}

// 0x75aa00
// 0.78: the calls, their arguments and the tests match in order; what
// differs is the compiler's inlining of std::string's members (this build
// expands assign(const char *) and the move assignments the executable
// calls, 0x75a7d0 and 0x75a4e0, and it does not merge the test of the text
// with LocalizedString::GetText's own tests as the executable does), and
// the letters' range test (two compares there, one here).
// The keys 0xfb to 0xff and F1 to F24 always take the language's names;
// a key without a text in the table takes them too, and with none there it
// is named by its character when it is a digit or a letter, else not at
// all. ToAscii's result goes into the key itself (as the executable has
// it) and is not used; its key state is not filled in.
std::string getKeyName(int key, bool control, bool alt, bool shift)
{
    LocalizedString text = getKeyText(key);
    std::string name;
    if (!useLocalizedKeyNames() && hasText(text) && !(key >= 0xfb && key <= 0xff) && !(key >= 0x70 && key <= 0x87)) {
        if (hasText(text) || isDigitOrLetter(key)) {
            unsigned int extended = 0;
            UINT scanCode = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
            if (scanCode != 0) {
                switch (key) {
                case VK_PRIOR:
                case VK_NEXT:
                case VK_END:
                case VK_HOME:
                case VK_LEFT:
                case VK_UP:
                case VK_RIGHT:
                case VK_DOWN:
                case VK_INSERT:
                case VK_DELETE:
                case VK_DIVIDE:
                    extended = 0x1000000;
                }
                if (key > VK_SPACE && key != VK_DIVIDE) {
                    BYTE keyState[256];
                    ToAscii(key, scanCode, keyState, reinterpret_cast<LPWORD>(&key), 1);
                }
                LONG keyData = (scanCode | 0x200) << 16;
                name = getKeyNameText(extended | keyData);
                if (name.size() == 0) {
                    name = getKeyNameText(keyData);
                    if (name.size() == 0)
                        name = "?UnknownKey?";
                }
            }
        }
        return withModifiers(name, control, alt, shift);
    }
    if (hasText(text)) {
        name = withModifiers(std::string(localizedText(text)), control, alt, shift);
    } else if (isDigitOrLetter(key)) {
        char character[2] = {static_cast<char>(key), '\0'};
        name = withModifiers(std::string(character), control, alt, shift);
    }
    return name;
}

// 0x75af30
// 0.96: this build expands std::string's assign(const char *), which the
// executable calls (0x75a7d0).
std::string getKeyName(UINT key, const LocalizedString &text)
{
    std::string name;
    if (!useLocalizedKeyNames())
        name = getKeyNameText(MapVirtualKeyW(key, MAPVK_VK_TO_VSC) << 16);
    if (name.size() == 0)
        name = localizedText(text);
    return name;
}

// 0x75b060
std::string getShiftKeyName()
{
    return getKeyName(VK_SHIFT, LocalizedString(19702));
}

// 0x75b0f0
bool useLocalizedKeyNames()
{
    _itoa_s(99, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    if (text != NULL && text[0] == '0')
        return false;
    return true;
}

// 0x75b130
// The table is made the first time (69 keys; F11, 0x7a, has no text of its
// own; '/' on the keypad and F1 share 19545, as the executable has it).
LocalizedString getKeyText(int key)
{
    static const std::vector<KeyText> table = {
        {0x08, 19500}, {0x09, 19501}, {0x0d, 19503}, {0x20, 19510}, {0x21, 19511}, {0x22, 19512},
        {0x23, 19513}, {0x24, 19514}, {0x25, 19515}, {0x26, 19516}, {0x27, 19517}, {0x28, 19518},
        {0x2d, 19523}, {0x2e, 19524}, {0x60, 19529}, {0x61, 19530}, {0x62, 19531}, {0x63, 19532},
        {0x64, 19533}, {0x65, 19534}, {0x66, 19535}, {0x67, 19536}, {0x68, 19537}, {0x69, 19538},
        {0x6a, 19539}, {0x6b, 19540}, {0x6c, 19541}, {0x6d, 19542}, {0xbe, 19602}, {0x6e, 19543},
        {0x6f, 19545}, {0x70, 19545}, {0x71, 19546}, {0x72, 19547}, {0x73, 19548}, {0x74, 19549},
        {0x75, 19550}, {0x76, 19551}, {0x77, 19552}, {0x78, 19553}, {0x7a, 19555}, {0x7b, 19556},
        {0x7c, 19557}, {0x7d, 19558}, {0x7e, 19559}, {0x7f, 19560}, {0x80, 19561}, {0x81, 19562},
        {0x82, 19563}, {0x83, 19564}, {0x84, 19565}, {0x85, 19566}, {0x86, 19567}, {0x87, 19568},
        {0xbd, 19601}, {0xbb, 19600}, {0xc0, 19721}, {0xdb, 19703}, {0xdd, 19704}, {0xdc, 19705},
        {0xba, 19706}, {0xde, 19707}, {0xbc, 19708}, {0xbf, 19603}, {0xff, 19710}, {0xfe, 19711},
        {0xfd, 19712}, {0xfc, 19719}, {0xfb, 19720},
    };
    for (KeyText entry : table) {
        if (entry.m_key == key)
            return entry.m_text;
    }
    return LocalizedString();
}

// 0x75c390
// The buffer's size is given in bytes (0x200), not in characters (256),
// as the executable has it.
std::string getKeyNameText(LONG keyData)
{
    std::string name;
    WCHAR text[256];
    if (GetKeyNameTextW(keyData, text, 0x200) > 0)
        WideToUtf8(text, &name);
    return name;
}

// utf8conversion.cpp: the conversions between UTF-8 and wide text
// (utf8conversion.h). Partly reconstructed: the two conversions from UTF-8
// into a std::wstring, which the game's window and its texts need, and the
// two from wide text into a std::string (the texts of the interface, the
// JSON files' sources).
//
// Original path: not known; engine/localization/common/utf8conversion.cpp is
// provisional. The unit runs from 0x444d20 to 0x446240: behind
// engine/localization/common/keyvaluestringtable.cpp, whose last functions
// are instances of the standard library's templates, and in front of
// engine/localization/gamefilesystemproxy.cpp, where the files of
// engine\localization\ follow one another in the order of their names,
// those of common\ first. Its functions lie in the order of their decorated
// names: the instances of templates first, those of utf8.h's (0x444d20 to
// 0x445070, written there) and then the standard library's; then the
// functions of the file, which sort as EscapeString, MultiByteToWide,
// NativeToUtf8, Utf8ToWide (two) and WideToUtf8 (two) would; then the members
// of the standard library whose names start with '_' and lower case. Its
// data are the table of the characters EscapeString writes as '\' and a
// letter (0xaac9c8: '\', tab as 't', newline as 'n', '"').
//
// The instances of utf8.h's templates for char (0x444d20 to 0x445070) are
// claimed below by explicit instantiation. Not written here, as they come
// from the standard library's templates:
//   0x4450e0               std::wstring's _Reallocate_grow_by
//   0x445260               std::vector<wchar_t>'s constructor of a size
//   0x445320               std::wstring's move assignment
//   0x445dd0               std::vector<wchar_t>'s _Tidy
//   0x445e30, 0x445e80     std::string's and std::wstring's _Tidy_deallocate
//   0x445ee0               std::_String_val's _Xran
//   0x445ef0               std::wstring::append(count, character), which
//                          resize calls
//   0x4460a0               std::wstring's insertion of a range
//
// Utf8ToWide of a text up to its 0 (tools/compare.py: same 0.82) is the
// executable's but for its two failures, which empty the text in the same
// way: the executable keeps the two pieces of code apart (and the text in a
// register), where this compiler shares one. Nesting the tests, one failure
// path, a flag and wstring::data() all compile the same or further away.

#include "engine/localization/common/utf8conversion.h"

#include <windows.h>

#include <string>
#include <vector>

#include "engine/localization/common/utf8.h"
#include "ucs2utf8.h"

// The characters EscapeString writes as a backslash and a letter: the letter, then
// the character (0xaac9c8).
struct EscapedCharacter {
    char letter;
    char character;
};
static EscapedCharacter s_escapedCharacters[] = {
    {'\\', '\\'},
    {'t', '\t'},
    {'n', '\n'},
    {'"', '"'},
};

// 0x444d20
template
bool Utf8Count<char>(const char *text, unsigned int length, unsigned int *count);

// 0x444d90
template
bool Utf8Count<char>(const char *text, unsigned int *count);

// 0x444e00
template
bool Utf8Expect<char>(const char **text, unsigned int length);

// 0x444e40
template
bool Utf8Read<char>(const char **text, wchar_t *character);

// 0x444f60
template
bool Utf8Skip<char>(const char **text);

// 0x445000
template
bool Utf8ToUcs2<char>(wchar_t *characters, const char *text);

// 0x445070
template
bool Utf8ToUcs2<char>(wchar_t *characters, const char *text, unsigned int length);

// 0x445390
// A text without any of those characters is given back as it is.
// Same 0.73: the calls of the function itself, its tests and stores are the
// executable's in order. The executable expands the std::string copy of the
// text and the construction from the buffer (the allocation, the memcpy)
// where this build's library calls them, and its loops test the end by
// pointer where this compiler counts (the library's code and the compiler's,
// not the source's).
std::string EscapeString(const std::string &text)
{
    bool found = false;
    for (char c : text) {
        for (const EscapedCharacter &escaped : s_escapedCharacters) {
            if (escaped.character == c) {
                found = true;
                break;
            }
        }
    }
    if (!found)
        return text;
    std::vector<char> buffer;
    buffer.resize(text.size() * 2 + 1);
    char *out = buffer.data();
    for (char c : text) {
        for (EscapedCharacter escaped : s_escapedCharacters) {
            if (escaped.character == c) {
                c = escaped.letter;
                *out++ = '\\';
                break;
            }
        }
        *out++ = c;
    }
    *out = 0;
    std::string escapedText(buffer.data());
    return escapedText;
}

// 0x445740
bool MultiByteToWide(unsigned int codePage, const char *text, std::wstring *wide)
{
    int count = MultiByteToWideChar(codePage, 0, text, -1, NULL, 0);
    if (count > 0) {
        std::vector<wchar_t> buffer(count);
        if (MultiByteToWideChar(codePage, 0, text, -1, buffer.data(), count) != 0) {
            wide->assign(buffer.begin(), buffer.end() - 1);
            return true;
        }
    }
    return false;
}

// 0x4458e0
bool NativeToUtf8(unsigned int codePage, const char *text, std::string *utf8)
{
    std::wstring wide;
    return MultiByteToWide(codePage, text, &wide) && WideToUtf8(wide.c_str(), utf8);
}

// 0x4459a0
bool Utf8ToWide(const char *text, unsigned int length, std::wstring *wide)
{
    *wide = std::wstring();
    if (text != NULL && length != 0) {
        unsigned int count = 0;
        if (!Utf8Count(text, length, &count))
            return false;
        wide->resize(count);
        if (!Utf8ToUcs2(&(*wide)[0], text, length)) {
            *wide = std::wstring();
            return false;
        }
    }
    return true;
}

// 0x445b20
// 0.822: this build merges the two failures' clears into one tail, the
// executable keeps a tail for each (and the text in a register); the calls
// and tests are the same. The second test turned round (0.806)
// does not part them; layout only.
bool Utf8ToWide(const char *text, std::wstring *wide)
{
    unsigned int count = 0;
    if (!Utf8Count(text, &count)) {
        wide->clear();
        return false;
    }
    wide->resize(count);
    if (!Utf8ToUcs2(&(*wide)[0], text)) {
        wide->clear();
        return false;
    }
    return true;
}

// 0x445bd0
bool WideToUtf8(const wchar_t *text, unsigned int length, std::string *utf8)
{
    if (text != NULL && length != 0) {
        utf8->resize(GetUtf8Length(text, length));
        Ucs2ToUtf8(&(*utf8)[0], text, length);
        return true;
    }
    *utf8 = std::string();
    return true;
}

// 0x445ce0
bool WideToUtf8(const wchar_t *text, std::string *utf8)
{
    if (text == NULL) {
        *utf8 = std::string();
        return true;
    }
    utf8->resize(GetUtf8Length(text));
    Ucs2ToUtf8(&(*utf8)[0], text);
    return true;
}

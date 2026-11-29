// keyvaluefileparser.h: the reader of the game's key-value text files, the
// tables of texts: a key, then its text between quotation marks, one pair to
// a line, and lines of comments behind "//". It reads the whole file into
// memory and hands out one line at a time, cut in place: the key and the
// text point into its buffer, which the caller can take over.
//
// Original path: not known; engine/localization/common/keyvaluefileparser.h
// is provisional, after the Definitive Edition's
// Engine/Localization/Common/KeyValueFileParser.cpp, the same reader five
// years later. The class has no virtual table and no text names it: its name
// is the Definitive Edition's, from the text of a checked call there
// ("keyValueFileParser.Open(pFilename, language)"), as is Open's. The other
// names are ours, chosen to sort as the compiler emitted the functions
// (keyvaluefileparser.cpp).
//
// The users are KeyValueStringTable (keyvaluestringtable.h) and the
// developers' tools (KeyValueFile and CheckLocalization, from 0x7c6820, not
// reconstructed), which also use formatString.

#pragma once

#include <stddef.h>
#include <stdio.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "engine/result.h"

class FileSystemProxy;
class LogProxy;

// A text formatted as printf does, measured first. Its instances are
// 0x4442a0 (no argument, in keyvaluestringtable.cpp's span), 0x443200 (one
// unsigned number) and 0x4432d0 (an unsigned and a signed number, both in
// keyvaluefileparser.cpp's); the developers' tools call the same three. Not
// declared inline: the executable calls it everywhere. Its header and its
// name are not known: the name is ours, chosen so that the instances sort
// where the executable has them (behind std::_Hash::erase in
// keyvaluestringtable.cpp's span, in front of the constructors). A file that
// instantiates it defines _CRT_SECURE_NO_WARNINGS, or the secure C runtime
// warns about _snprintf.
template <typename... Arguments>
std::string formatString(const char *format, Arguments... arguments)
{
    int length = _snprintf(NULL, 0, format, arguments...);
    std::string text;
    text.reserve(length + 1);
    text.resize(length);
    _snprintf(&text[0], length + 1, format, arguments...);
    return text;
}

class KeyValueFileParser {
public:
    // Reads through `fileSystem` and reports to `log`. With `mode` 1 a text
    // without its closing quotation mark fails the line, with any other it
    // ends where the line does. KeyValueStringTable::Load passes 1.
    KeyValueFileParser(FileSystemProxy *fileSystem, LogProxy *log, int mode);   // 0x4433b0
    // Inline: KeyValueStringTable::Load expands it, and its unwinding calls
    // the copy kept out of line in keyvaluestringtable.cpp's span (0x444370).
    ~KeyValueFileParser() {}

    // Reads the next line and cuts it in place: `*key` is its key, `*value`
    // its text with the escapes resolved, `*comment` what stands behind a
    // "//" (at the start of the line or behind the text); each stays null
    // when the line has none, as both do for an empty line. The letters of
    // the text's format specifiers (behind a '%') go to `formats`, and
    // `*formatsValid` becomes false when one is not %, c, d, i or s. False
    // (after the error is reported) when the line is malformed. `comment`,
    // `formats` and `formatsValid` may be null.
    bool GetNextLine(char **key, char **value, char **comment, std::vector<char> *formats,
                     bool *formatsValid);                                         // 0x4434d0
    // Reads the file into a buffer of its own with a 0 behind it, and starts
    // at its first line. A failure of the file proxy is returned as it is.
    Result Open(const char *path);                                                // 0x4439a0

    // Whether every line has been read.
    bool IsAtEnd() const { return m_cursor >= m_text + m_size; }
    // Hands over the buffer the lines were cut in, which the keys and texts
    // read point into.
    std::unique_ptr<char[]> TakeBuffer() { return std::move(m_buffer); }

    std::unique_ptr<char[]> m_buffer;   // +0x0, the file and a 0 (new[] and delete[])
    char *m_text;                       // +0x4, the file
    unsigned int m_size;                // +0x8, the file's size and 1
    char *m_cursor;                     // +0xc, where the next line starts
    unsigned int m_line;                // +0x10, the number of the line last read, from 1
    int m_mode;                         // +0x14, see the constructor
    LogProxy *m_log;                    // +0x18
    FileSystemProxy *m_fileSystem;      // +0x1c
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(KeyValueFileParser, m_text) == 0x4, "");
static_assert(offsetof(KeyValueFileParser, m_size) == 0x8, "");
static_assert(offsetof(KeyValueFileParser, m_cursor) == 0xc, "");
static_assert(offsetof(KeyValueFileParser, m_line) == 0x10, "");
static_assert(offsetof(KeyValueFileParser, m_mode) == 0x14, "");
static_assert(offsetof(KeyValueFileParser, m_log) == 0x18, "");
static_assert(offsetof(KeyValueFileParser, m_fileSystem) == 0x1c, "");
static_assert(sizeof(KeyValueFileParser) == 0x20, "");
#endif

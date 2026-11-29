// stringlist.h: the engine's list of strings. The lines of a text file, the
// words of a line, the folders a search went through.
//
// Original path: engine/strings/stringlist.cpp, the path the Definitive
// Edition's binary passes in this file's file functions (Engine/Strings/
// stringlist.cpp there; the header's name is assumed). That edition keeps
// the strings in an array of its own; this build keeps them in a
// std::vector<String>, with a second vector beside it. No name of the class
// or of its functions is recovered (the Definitive Edition knows the class
// as TYPE_102db25b8): StringList is named after its file, m_Strings is the
// Definitive Edition's name from the texts of its checked calls, the rest are
// ours, chosen to fall in the order the compiler put the functions in
// (engine/strings/stringlist.cpp).
//
// A class: /sdl clears one before its constructor runs (TDrawSystem's loader
// of palettes, 0x454550, clears two).

#pragma once

#include <vector>

#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class StringList {
public:
    StringList();                                                   // 0x430bf0
    ~StringList();                                                  // 0x430eb0

    // Appends a string, with a second one beside it; returns its index.
    int Add(const String &text, const String &other);               // 0x430f50
    // Appends a string (with an empty one beside it); returns its index.
    int Add(const String &text);                                    // 0x430fe0
    int Add(const char *text);                                      // 0x431060
    // The same, returning nothing.
    void Append(const String &text);                                // 0x431120
    void Append(const char *text);                                  // 0x431130
    // Empties the list.
    void Clear();                                                   // 0x431140
    // Appends the words of a text, after emptying the list unless `append`
    // is set. With `quotes` a word that starts with '"' runs to the next '"'
    // that no '\' precedes, without the two. True when it found a word.
    bool ExtractWords(const String &text, bool append, bool quotes);   // 0x431200
    // The index of the first string equal to a text (null and empty are
    // never found), or of the first equal to another without regard to
    // case; -1 when there is none.
    int Find(const char *text) const;                               // 0x4313d0
    int FindNoCase(const String &text) const;                       // 0x431460
    // Makes the list the lines of a file. A line that cannot be read ends
    // the list without a failure.
    Result Load(const char *path, StoragePoint point);              // 0x4314e0
    // Removes the string at an index.
    void Remove(unsigned int index);                                // 0x431750
    // Makes the list the lines of a text; the lines end in '\r', '\n' or
    // "\r\n", and an empty line at the end is not counted.
    void SetLines(const char *text);                                // 0x431790
    // The string at an index, or null.
    const String *get(unsigned int index) const;                    // 0x431d20

    std::vector<String> m_Strings;  // +0x0
    std::vector<String> unk_0xc;    // +0xc, one beside each string, empty in all this file does
    int unk_0x18;                   // +0x18, 0 here (the Definitive Edition keeps the size of the
                                    // last text it joined the strings into there)
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(StringList) == 0x1c, "");
#endif

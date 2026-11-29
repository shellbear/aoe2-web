// stringtokenizer.h: a text read piece by piece, between the characters of a
// set (the class's name is not known; 8 bytes). The campaigns' position files
// are read with it: lines, then numbers.
//
// Original path: not known; engine/strings/stringtokenizer.cpp is
// provisional. Its code lies from 0x470360 to 0x4706c0, the names are ours.

#pragma once

#include <vector>

#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"

class StringTokenizer {
public:
    StringTokenizer(const char *text, const char *delimiters);  // 0x470360

    // Whether a character is one of the set.
    bool isDelimiter(char c);                                   // 0x4704c0
    // The next piece, false when there is none left.
    bool next(String *piece);                                   // 0x4705a0
    // The next piece as a number. The number is left as it is without one.
    bool nextInt(int *value);                                   // 0x4704f0
    // The next four as a rectangle.
    bool nextRect(ui::Rect *rect);                              // 0x470640

    const char *m_text;                                         // +0x0
    const char *m_delimiters;                                   // +0x4
};

// All the pieces of a text (__cdecl).
std::vector<String> splitString(const char *text, const char *delimiters);  // 0x470380

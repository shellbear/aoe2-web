// stringtokenizer.cpp: a text read piece by piece (stringtokenizer.h).

#include "engine/strings/stringtokenizer.h"

#include <stdlib.h>
#include <string.h>

// 0x470360
StringTokenizer::StringTokenizer(const char *text, const char *delimiters) : m_text(text), m_delimiters(delimiters)
{
}

// 0x470380
std::vector<String> splitString(const char *text, const char *delimiters)
{
    std::vector<String> pieces;
    StringTokenizer tokenizer(text, delimiters);
    String piece;
    while (tokenizer.next(&piece))
        pieces.push_back(static_cast<String &&>(piece));
    return pieces;
}

// 0x4704c0
bool StringTokenizer::isDelimiter(char c)
{
    for (const char *delimiter = m_delimiters; *delimiter != 0; delimiter++) {
        if (c == *delimiter)
            return true;
    }
    return false;
}

// 0x4704f0
bool StringTokenizer::nextInt(int *value)
{
    String piece;
    if (!next(&piece))
        return false;
    *value = atoi(piece.cString());
    return true;
}

// 0x4705a0
bool StringTokenizer::next(String *piece)
{
    while (*m_text != 0 && isDelimiter(*m_text))
        m_text++;
    if (*m_text != 0) {
        const char *start = m_text;
        while (*m_text != 0 && !isDelimiter(*m_text))
            m_text++;
        if (start != m_text) {
            piece->Assign(start, m_text - start);
            return true;
        }
    }
    return false;
}

// 0x470640
bool StringTokenizer::nextRect(ui::Rect *rect)
{
    int value;
    if (!nextInt(&value))
        return false;
    rect->x = value;
    if (!nextInt(&value))
        return false;
    rect->y = value;
    if (!nextInt(&value))
        return false;
    rect->width = value;
    if (!nextInt(&value))
        return false;
    rect->height = value;
    return true;
}

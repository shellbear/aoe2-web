// ucs2utf8.cpp: the writing of wide text as UTF-8 (ucs2utf8.h). Partly
// reconstructed: the lengths and the encodings, which the conversions of
// engine/localization/common/utf8conversion.cpp call, the test of a UTF-8
// text, which engine/filesystem/utf8repair.cpp calls, and the copy of a text
// into a buffer, which BaseGame's texts of the string tables call.
//
// Original path: not known; ucs2utf8.cpp is provisional. The file lies among
// the files directly under the source tree: the developer tools' file
// (ToolManager's) ends in front of it with ToolManager::destroy (0x7cbaa0),
// and modmanager.cpp begins behind it with its instances of templates
// (0x7cbd50). It runs from 0x7cbb40 to 0x7cbd50; its functions lie in the
// order of their decorated names (the overloads of a name by their
// parameters: a text, a text and a length, a character).

#include "ucs2utf8.h"

#include <stddef.h>

#include "engine/localization/common/utf8.h"

// 0x7cbb40
void CopyText(char *buffer, unsigned int size, const char *text)
{
    if (size == 0 || buffer == NULL)
        return;
    if (text != NULL) {
        char *end = buffer + size - 1;
        for (; *text != 0 && buffer < end; text++)
            *buffer++ = *text;
    }
    *buffer = 0;
}

// 0x7cbb80
unsigned int GetUtf8Length(const wchar_t *text)
{
    unsigned int length = 0;
    for (; *text != 0; text++)
        length += GetUtf8Length(*text);
    return length;
}

// 0x7cbbc0
unsigned int GetUtf8Length(const wchar_t *text, unsigned int length)
{
    unsigned int utf8Length = 0;
    for (unsigned int i = 0; i < length; i++)
        utf8Length += GetUtf8Length(text[i]);
    return utf8Length;
}

// 0x7cbbf0
unsigned int GetUtf8Length(wchar_t character)
{
    if (character <= 0x7f)
        return 1;
    return character <= 0x7ff ? 2 : 3;
}

// 0x7cbc20
bool IsUtf8(const char *text)
{
    unsigned int count = 0;
    return Utf8Count(text, &count);
}

// 0x7cbc40
void SafeCopyText(char *buffer, unsigned int size, const char *text, unsigned int count)
{
    if (size == 0 || buffer == NULL)
        return;
    if (text != NULL) {
        unsigned int limit = size - 1;
        if (count > limit)
            count = limit;
        for (unsigned int i = 0; i < count && *text != 0; i++)
            *buffer++ = *text++;
    }
    *buffer = 0;
}

// 0x7cbc90
void Ucs2ToUtf8(char *utf8, const wchar_t *text)
{
    for (; *text != 0; text++)
        utf8 = Ucs2ToUtf8Character(utf8, *text);
}

// 0x7cbcc0
void Ucs2ToUtf8(char *utf8, const wchar_t *text, unsigned int length)
{
    for (; length != 0; length--) {
        utf8 = Ucs2ToUtf8Character(utf8, *text);
        text++;
    }
}

// 0x7cbcf0
// Same 0.944: the tests and stores in order; the executable holds 0x7ff in a
// register for its 16-bit compare and makes the low byte before the second
// test. Lever ds (`(wchar_t)0x7ff >= character`, 0.921) and the
// low byte and the shifted value made before the test (0.818 to 0.899) all
// lower it; layout only.
char *Ucs2ToUtf8Character(char *utf8, wchar_t character)
{
    char *end;
    if (character <= 0x7f) {
        end = utf8 + 1;
        utf8[0] = (char)character;
    } else if (character <= 0x7ff) {
        end = utf8 + 2;
        utf8[0] = (char)(0xc0 | character >> 6);
        utf8[1] = (char)(0x80 | character & 0x3f);
    } else {
        end = utf8 + 3;
        utf8[0] = (char)(0xe0 | character >> 12);
        utf8[1] = (char)(0x80 | character >> 6 & 0x3f);
        utf8[2] = (char)(0x80 | character & 0x3f);
    }
    return end;
}

// utf8.h: the reading of UTF-8 text: counting its characters, stepping over
// one, and decoding it into 16-bit characters. A character of four bytes or
// more (outside the 16 bits) becomes '?'. Each function says whether the text
// was well formed; a byte 0 inside a character, or a byte of a character
// that does not continue it (10xxxxxx), is not.
//
// Original path: not known; engine/localization/common/utf8.h is
// provisional. The functions are templates on the type of the text's
// characters (the game reads char): their instances for char lie at the
// start of engine/localization/common/utf8conversion.cpp's span, the first
// file to need them, in front of the standard library's templates, which is
// where the decorated names of templates named Utf8... sort ("??$Utf8" before
// "??$_"). That file also calls them without a stack cookie, as only a
// caller that sees their code does; they are not declared inline and are not
// inlined. The names are ours, chosen to sort as the compiler emitted the
// instances.
//
// The counts and decodings step through the text in their parameter itself,
// whose address they pass on: /GS copies such a parameter into a local of its
// own, behind a stack cookie, as the executable does.

#pragma once

template <typename Char>
bool Utf8Skip(const Char **text);
template <typename Char>
bool Utf8Read(const Char **text, wchar_t *character);

// 0x444d20
// The number of characters of `length` bytes of text; 0 on a malformed one.
template <typename Char>
bool Utf8Count(const Char *text, unsigned int length, unsigned int *count)
{
    const Char *end = text + length;
    unsigned int found = 0;
    while (text < end) {
        if (!Utf8Skip(&text)) {
            *count = 0;
            return false;
        }
        found++;
    }
    *count = found;
    return true;
}

// 0x444d90
// The number of characters of a text up to its byte 0; on a malformed one,
// the count of those before it.
template <typename Char>
bool Utf8Count(const Char *text, unsigned int *count)
{
    *count = 0;
    while (*text != 0) {
        if (!Utf8Skip(&text))
            return false;
        (*count)++;
    }
    return true;
}

// 0x444e00
// Steps over `length` bytes that are not 0, all but the first a
// continuation byte; the text is left where it was when they are not.
template <typename Char>
bool Utf8Expect(const Char **text, unsigned int length)
{
    const Char *at = *text;
    for (unsigned int i = 0; i < length; i++, at++) {
        if (*at == 0 || (i != 0 && (*at & 0xc0) != 0x80))
            return false;
    }
    *text = at;
    return true;
}

// 0x444e40
// Decodes the character at the text and steps over it. The byte after the
// first is read once the first is stepped over, and the last step checks
// only that the last byte is not 0.
template <typename Char>
bool Utf8Read(const Char **text, wchar_t *character)
{
    Char first = **text;
    if (first == 0)
        return false;
    if ((first & 0x80) == 0) {
        *character = first & 0x7f;
        (*text)++;
        return true;
    }
    if ((first & 0xe0) == 0xc0) {
        *character = (first & 0x1f) << 6;
        if (!Utf8Expect(text, 1))
            return false;
        *character |= **text & 0x3f;
        return Utf8Expect(text, 1);
    }
    if ((first & 0xf0) == 0xe0) {
        *character = first << 12;
        if (!Utf8Expect(text, 1))
            return false;
        *character |= (**text & 0x3f) << 6;
        if (!Utf8Expect(text, 1))
            return false;
        *character |= **text & 0x3f;
        return Utf8Expect(text, 1);
    }
    if ((first & 0xf8) == 0xf0) {
        *character = '?';
        return Utf8Expect(text, 4);
    }
    if ((first & 0xfc) == 0xf8) {
        *character = '?';
        return Utf8Expect(text, 5);
    }
    if ((first & 0xfe) == 0xfc) {
        *character = '?';
        return Utf8Expect(text, 6);
    }
    return false;
}

// 0x444f60
// Steps over the character at the text, by the length its first byte gives;
// a byte that starts no character is stepped over and fails.
template <typename Char>
bool Utf8Skip(const Char **text)
{
    Char first = **text;
    if ((first & 0x80) == 0)
        return Utf8Expect(text, 1);
    if ((first & 0xe0) == 0xc0)
        return Utf8Expect(text, 2);
    if ((first & 0xf0) == 0xe0)
        return Utf8Expect(text, 3);
    if ((first & 0xf8) == 0xf0)
        return Utf8Expect(text, 4);
    if ((first & 0xfc) == 0xf8)
        return Utf8Expect(text, 5);
    if ((first & 0xfe) == 0xfc)
        return Utf8Expect(text, 6);
    Utf8Expect(text, 1);
    return false;
}

// 0x445000
// Decodes a text up to its byte 0 into characters ending in a 0, which ends
// them too where a character is malformed.
template <typename Char>
bool Utf8ToUcs2(wchar_t *characters, const Char *text)
{
    while (*text != 0) {
        if (!Utf8Read(&text, characters)) {
            *characters = 0;
            return false;
        }
        characters++;
    }
    *characters = 0;
    return true;
}

// 0x445070
// The same for `length` bytes of text.
template <typename Char>
bool Utf8ToUcs2(wchar_t *characters, const Char *text, unsigned int length)
{
    const Char *end = text + length;
    while (text < end) {
        if (!Utf8Read(&text, characters)) {
            *characters = 0;
            return false;
        }
        characters++;
    }
    *characters = 0;
    return true;
}

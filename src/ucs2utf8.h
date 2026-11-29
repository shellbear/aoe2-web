// ucs2utf8.h: the writing of 16-bit wide text as UTF-8: the number of bytes
// it takes and its encoding. A character takes one, two or three bytes; the
// text is not checked (a surrogate is encoded as it is).
//
// Original path: not known; ucs2utf8.h is provisional (ucs2utf8.cpp says
// where the file lies). The names are ours, chosen to sort as the compiler
// emitted the functions; engine/localization/common/utf8.h has the reading
// the other way.

#pragma once

// Copies a text into a buffer of `size` bytes, as much of it as fits with
// its 0; nothing for no buffer or a size of 0, an empty text for no text.
void CopyText(char *buffer, unsigned int size, const char *text);       // 0x7cbb40
// The same into an array, of its size. Its instances lie in the files that
// use them (0x701c50 for 500 bytes, statusmessagescreen.cpp; 0x488530 for
// 256).
template <unsigned int Size>
void CopyText(char (&buffer)[Size], const char *text)
{
    CopyText(buffer, Size, text);
}
// Copies at most `count` characters of a text into a buffer of `size`
// bytes, as many as fit with its 0; nothing for no buffer or a size of 0,
// an empty text for no text. The name is ours, chosen to sort where the
// compiler emitted it.
void SafeCopyText(char *buffer, unsigned int size, const char *text, unsigned int count); // 0x7cbc40
// The same into an array, of its size (instances in the AI's files:
// 0x4c88d0 for 64 bytes, 0x4ea440 for 257, 0x4fa090 for 256).
template <unsigned int Size>
void CopyText(char (&buffer)[Size], const char *text, unsigned int count)
{
    SafeCopyText(buffer, Size, text, count);
}
// The number of bytes of the UTF-8 of a wide text up to its 0, of `length`
// characters, and of one character.
unsigned int GetUtf8Length(const wchar_t *text);                        // 0x7cbb80
unsigned int GetUtf8Length(const wchar_t *text, unsigned int length);   // 0x7cbbc0
unsigned int GetUtf8Length(wchar_t character);                          // 0x7cbbf0
// Whether a text up to its 0 is well-formed UTF-8 (utf8.h's Utf8Count).
bool IsUtf8(const char *text);                                           // 0x7cbc20
// Writes the UTF-8 of a wide text up to its 0 (without the 0), or of
// `length` characters. The buffer must have the room GetUtf8Length gives.
void Ucs2ToUtf8(char *utf8, const wchar_t *text);                        // 0x7cbc90
void Ucs2ToUtf8(char *utf8, const wchar_t *text, unsigned int length);   // 0x7cbcc0
// Writes the UTF-8 of one character and returns the place behind it.
char *Ucs2ToUtf8Character(char *utf8, wchar_t character);               // 0x7cbcf0

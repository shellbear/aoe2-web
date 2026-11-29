// utf8conversion.h: the conversions of the game's texts, which are UTF-8,
// into the wide text Windows takes (window titles and class names, the
// texts drawn), and back. Partly reconstructed: the conversions from UTF-8
// into wide text and from wide text into UTF-8 are declared.
//
// Original path: not known; engine/localization/common/utf8conversion.h is
// provisional (utf8conversion.cpp says where the file lies). The names are
// ours, chosen to sort as the compiler emitted the functions.

#pragma once

#include <string>

// The text with each backslash, tab, line feed and '"' written as a
// backslash and a letter (t for the tab, n for the line feed).
std::string EscapeString(const std::string &text);                            // 0x445390

// A text of a code page (up to its 0) into the wide text (MultiByteToWideChar),
// the 0 left out; false when the code page does not take it.
bool MultiByteToWide(unsigned int codePage, const char *text, std::wstring *wide); // 0x445740
// A text of a code page into UTF-8, through the wide text; false when the
// code page does not take it.
bool NativeToUtf8(unsigned int codePage, const char *text, std::string *utf8);     // 0x4458e0
// Converts `length` bytes of UTF-8 into the wide text. The text is emptied
// first; no text or a length of 0 leaves it empty and succeeds. A malformed
// text empties it and fails.
bool Utf8ToWide(const char *text, unsigned int length, std::wstring *wide);    // 0x4459a0
// Converts a UTF-8 text up to its byte 0 into the wide text; a malformed text
// empties it and fails.
bool Utf8ToWide(const char *text, std::wstring *wide);                         // 0x445b20
// Converts `length` wide characters into UTF-8; no text or a length of 0
// gives an empty one. Always succeeds (ucs2utf8.h encodes every character).
bool WideToUtf8(const wchar_t *text, unsigned int length, std::string *utf8);  // 0x445bd0
// Converts a wide text up to its 0 into UTF-8; no text gives an empty one.
// Always succeeds.
bool WideToUtf8(const wchar_t *text, std::string *utf8);                       // 0x445ce0

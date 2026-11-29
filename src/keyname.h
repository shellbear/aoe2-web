// keyname.h: the names of the keys, as the game shows them in its help
// texts and hot keys ("Ctrl-Alt-F1"): the language's text of a key when
// the language has one (or when its string 99 is not "0"), else Windows'
// name of the key from its scan code.
//
// Original path: not known; keyname.cpp is provisional, after what it does.
// Its code lies from 0x75a550 to 0x75c440, behind pauserequest.cpp's and in
// front of the standard library's instances launchlevel.cpp uses.

#pragma once

#include <string>

#include <windows.h>

#include "engine/reflect/pending.h"

// The name of a key (a virtual key code) with the modifiers held,
// "Ctrl-Alt-Shift-<key>"; empty for a key without a name.
std::string getKeyName(int key, bool control, bool alt, bool shift);  // 0x75aa00

// The modifiers' names, each with a '-', in front of a key's name.
std::string withModifiers(const std::string &key, bool control, bool alt, bool shift);  // 0x75a550
// The names of Alt and Ctrl (their texts 19701 and 19700 when Windows has
// none or the language's are used).
std::string getAltKeyName();                                                    // 0x75a8e0
std::string getControlKeyName();                                                // 0x75a970
// Windows' name of a key, else its text.
std::string getKeyName(UINT key, const LocalizedString &text);                  // 0x75af30
// The name of Shift (text 19702).
std::string getShiftKeyName();                                                  // 0x75b060
// Whether the language's names of the keys are used: its string 99 is not
// "0".
bool useLocalizedKeyNames();                                                    // 0x75b0f0
// The text of a key in the language (the key's text number), or none
// (false, -2) for a key the table does not have.
LocalizedString getKeyText(int key);                                            // 0x75b130
// Windows' name of a key (GetKeyNameText, its scan code and flags in the
// form of a key message's lParam), "" for none.
std::string getKeyNameText(LONG keyData);                                       // 0x75c390

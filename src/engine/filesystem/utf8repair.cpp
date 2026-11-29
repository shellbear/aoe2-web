// utf8repair.cpp: the repair of a text that is not UTF-8 (utf8repair.h).
//
// Original path: not known; engine/filesystem/utf8repair.cpp is provisional.
// The file runs from 0x46a730 to about 0x46aa90, behind
// engine/filesystem/storagepoint.cpp, which ends with the reflection's
// instances for an enumeration: an instance of std::vector<int>'s
// constructor of a list (0x46a730, which the static initialiser 141 calls),
// RepairUtf8 and std::vector<int>'s _Tidy (0x46aa30). Its data is the list
// of code pages (0xada1e8, the static initialiser 141).

#include "engine/filesystem/utf8repair.h"

#include <string>
#include <vector>

#include "engine/localization/common/utf8conversion.h"
#include "ucs2utf8.h"

// 0x4109c0 (static initialiser 141)
// Same 0.85: the compiler copies the list with one SSE move where the
// executable stores each number; same five numbers (read from its stores).
// A brace initialisation and an explicit std::initializer_list compile the
// same. Layout only.
// The code pages of the old files, in the order they are tried (0xada1e8):
// Western, Japanese, Korean, Cyrillic and simplified Chinese.
static std::vector<int> s_codePages = {1252, 932, 949, 1251, 936};

// 0x46a840
Result RepairUtf8(std::string &text)
{
    if (IsUtf8(text.c_str()))
        return Result();
    for (int codePage : s_codePages) {
        std::string utf8;
        if (NativeToUtf8(codePage, text.c_str(), &utf8)) {
            text = utf8;
            return Result();
        }
    }
    return Result(0, "", 0, "Failed to repair corrupted utf8 string.");
}

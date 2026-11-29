// keyvaluestringtable.cpp: a table of texts read from a key-value file
// (keyvaluestringtable.h).
//
// The unit runs from 0x443dd0 to 0x444d20: behind keyvaluefileparser.cpp,
// whose last function (_snprintf) sorts behind this file's first, and in
// front of a file of UTF-8 conversions (0x444d20 on). Its functions lie in
// the order of their decorated names. Not written here, as they come from
// templates or from the compiler:
//   0x443dd0, 0x443e60     std::list's _Buynode for the table's elements
//                          (from a key alone, and from a pair)
//   0x443ef0               std::_Hash::_Insert
//   0x444080               std::unordered_map::_Try_emplace (operator[])
//   0x4441f0               std::_Hash::erase(iterator), for _Insert's
//                          unwinding
//   0x4442a0               formatString<> (keyvaluefileparser.h)
//   0x444370               KeyValueFileParser's destructor, kept out of line
//                          for Load's unwinding
//   0x4443c0               std::_Uhash_compare's comparison of two keys
//   0x444b40 to 0x444ce0   std::list's _Buynode0 and _Freenode (or a
//                          member that frees a node), std::_Hash's
//                          _Check_size and _Hashval, std::allocator's
//                          deallocate of the nodes
// Its data are "Broken localization string.File: %s, Line %d\n" (0x9af430)
// and an empty text (0x9af42c).
//
// Differences from the executable that are understood (tools/compare.py):
// formatString<> (same 0.53) inlines std::string::reserve, which the
// executable calls: this file has one call of it, and the compiler keeps it
// out of line with two (another instance of formatString in the file makes
// the function the same bytes as the executable's), so the original file
// had another user that the linker dropped. Load (0.71) calls Result's copy
// constructor where the executable inlines it (engine/result.h explains why
// it is out of line here); with the copy constructor inline it is 0.90, the
// rest being the order of its locals on the stack.

// _snprintf in formatString, as the original calls it (the secure C runtime
// would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "engine/localization/common/keyvaluestringtable.h"

#include <string>
#include <unordered_map>
#include <utility>

#include "engine/core/log.h"
#include "engine/localization/common/filesystemproxy.h"
#include "engine/localization/common/keyvaluefileparser.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "libraryinstances.h"

// The executable calls std::string::reserve out of line (0x443c10) where
// formatString reserves its text (lever aj): exact.
LIBRARY_INSTANCE(void std::basic_string<char, std::char_traits<char>, std::allocator<char> >::reserve(size_t))

// 0x4442a0
template
std::string formatString<>(const char *format);

// 0x444410
void KeyValueStringTable::Clear()
{
    m_strings.clear();
    m_text.reset();
}

// 0x444470
const char *KeyValueStringTable::Find(const char *key) const
{
    Strings::const_iterator found = m_strings.find(key);
    return found != m_strings.end() ? found->second : NULL;
}

// 0x444580
// A line the parser cannot read ends the table there: the failure names the
// file and the line. The texts read before it stay in the table, pointing
// into the file's text, which the parser frees (LocalizationManager drops a
// table that fails).
Result KeyValueStringTable::Load(const char *path, FileSystemProxy *fileSystem, LogProxy *log)
{
    Clear();
    KeyValueFileParser parser(fileSystem, log, 1);
    {
        Result result = parser.Open(path);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    while (!parser.IsAtEnd()) {
        char *key = NULL;
        char *value = NULL;
        if (!parser.GetNextLine(&key, &value, NULL, NULL, NULL)) {
            String message("Broken localization string.File: %s, Line %d\n", path, parser.m_line);
            // The message is the format of the text logged: a '%' in the
            // path is read as a specifier.
            log->log(formatString(message.cString()).c_str());
            return Result("", 0, message.cString());
        }
        if (key != NULL) {
            // TODO(decomp): neither this text nor the previous text of a key
            // read twice is used.
            std::wstring unused;
            std::pair<Strings::iterator, bool> inserted = m_strings.insert(std::make_pair(key, value));
            if (!inserted.second) {
                std::string previous = inserted.first->second;
                m_strings[key] = value;
            }
        }
    }
    m_text = parser.TakeBuffer();
    return Result();
}

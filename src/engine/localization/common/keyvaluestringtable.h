// keyvaluestringtable.h: a table of texts read from a key-value file
// (keyvaluefileparser.h): the texts by their keys. Both point into the text
// of the file, which the table keeps. LocalizationManager holds the tables of
// the common texts, the English ones and the chosen language's.
//
// Original path: not known; engine/localization/common/keyvaluestringtable.h
// is provisional, after the Definitive Edition's
// Engine/Localization/Common/KeyValueStringTable.cpp. The class name is from
// RTTI (std::_Ref_count_obj<KeyValueStringTable>); Load is the Definitive
// Edition's name, and Clear and Find are ours, capitalised as Load is: the
// three sort in front of the library's members whose names start with '_'
// (keyvaluestringtable.cpp). The names of the hash and of the comparison are
// ours.

#pragma once

#include <stddef.h>
#include <string.h>

#include <memory>
#include <unordered_map>

#include "engine/localization/common/keyvaluefileparser.h"
#include "engine/result.h"

class FileSystemProxy;
class LogProxy;

class KeyValueStringTable {
public:
    // The hash of a key: 5381, times 33 and xor every character (a null key
    // hashes to 5381).
    struct KeyHash {
        size_t operator()(const char *key) const
        {
            size_t hash = 5381;
            if (key != NULL) {
                for (; *key != '\0'; ++key)
                    hash = hash * 33 ^ *key;
            }
            return hash;
        }
    };
    // Two keys are the same when their texts are.
    struct KeyEqual {
        bool operator()(const char *key, const char *other) const { return strcmp(key, other) == 0; }
    };
    typedef std::unordered_map<const char *, const char *, KeyHash, KeyEqual> Strings;

    // Inline: std::make_shared<KeyValueStringTable> (0x447190) expands it.
    KeyValueStringTable() {}

    // Empties the table and lets go of the file's text.
    void Clear();                                                               // 0x444410
    // The text of a key, or null. Const: it calls the const std::_Hash::find,
    // which the compiler inlines here as it inlines the other find into
    // _Try_emplace; a Find that is not const shares that find with
    // _Try_emplace, and the compiler then inlines it into neither.
    const char *Find(const char *key) const;                                    // 0x444470
    // Empties the table and reads a key-value file into it, through
    // `fileSystem`, reporting to `log`. A key the file has twice gets its
    // last text.
    Result Load(const char *path, FileSystemProxy *fileSystem, LogProxy *log);  // 0x444580

    Strings m_strings;              // +0x0
    std::unique_ptr<char[]> m_text; // +0x20, the file's text, which the keys and texts point into
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(KeyValueStringTable, m_text) == 0x20, "");
static_assert(sizeof(KeyValueStringTable) == 0x24, "");
#endif

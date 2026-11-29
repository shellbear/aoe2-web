// stringmap.h: a table of texts by key (a std::unordered_map of String to
// String, hashed with String::Hash), as the game setup screen keeps its
// lobby's texts and the matchmaking interface reads and writes them; and the
// entries one table changes against another.
//
// Original path: not known; engine/core/stringmap.h is provisional, and so
// are the names.

#pragma once

#include <stddef.h>

#include <unordered_map>

#include "engine/strings/strings.h"

// The hash of a key: String::Hash (0x433a10), inlined.
struct StringMapHash {
    size_t operator()(const String &key) const { return key.Hash(); }
};
typedef std::unordered_map<String, String, StringMapHash> StringMap;

// The entries of `after` that `before` lacks or holds with another text.
// 0x442b60.
StringMap getChangedEntries(const StringMap &before, const StringMap &after);

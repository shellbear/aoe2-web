// stringmap.cpp: the entries one table of texts changes against another
// (stringmap.h).
//
// Original path: not known (provisional). The unit runs from 0x4424e0, behind
// the JSON file's code (engine/json/json.cpp), to 0x4430a0, where the
// key-value parser's file starts. Apart from getChangedEntries it holds the
// instances of std::unordered_map<String, String>'s templates that the
// function and the tables' users need (0x4424e0 the list's _Buynode,
// 0x442570 _Insert, 0x4427b0 erase, 0x442e20 to 0x443060 the buckets'
// vector and the list's helpers), which the compiler writes.

#include "engine/core/stringmap.h"

#include <utility>

// 0x442b60
// Each entry of `after` is copied as the loop takes it, and a changed one
// copied again into a pair that is moved into the result.
StringMap getChangedEntries(const StringMap &before, const StringMap &after)
{
    StringMap changed;
    for (std::pair<String, String> entry : after) {
        StringMap::const_iterator found = before.find(entry.first);
        if (found == before.end() || found->second != entry.second)
            changed.insert(std::make_pair(entry.first, entry.second));
    }
    return changed;
}

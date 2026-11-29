// gamesetupmaps.h: the order of the maps in the Game tab's location list,
// which the refresh (0x65a640, gamesetupscreen_refresh.cpp) sets: the groups
// of random maps first (std::partition's instance 0x646850), the other maps
// after them by their names (std::sort's instance 0x646f10 and its helpers).
// The instances are written in gamesetuptab.cpp, where the executable has them.
//
// Original path: none of its own; the predicates were lambdas of 0x65a640.

#pragma once

#include <stdlib.h>

#include <iterator>
#include <utility>

#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "game/settings/mapinfo.h"

// The string tables' buffer for a number's key (0xada368).
extern char DAT_00ada368[100];

// Whether a map is a group of random maps: std::partition's predicate, a
// lambda taking the map by value (its copy counted, then released); its
// operator is gamesetuptab.cpp's.
struct IsRandomMapGroup {
    bool operator()(ref_ptr<MapInfo> map) const;
};

// The text of a number of the string tables, or "" (-2, or no such text).
inline const char *mapNumberText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *found = g_localization->GetString(DAT_00ada368);
    return found != NULL ? found : "";
}

// A map's name as the list shows it: LocalizedString's text, expanded.
__forceinline const char *mapNameText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return mapNumberText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *found = g_localization->GetString(text.m_keyOrText.cString());
    return found != NULL ? found : "";
}

// std::sort's predicate: the maps' names compared as Strings, both maps
// taken by value. A lambda, as in the executable (its body is 0x64a170): a
// closure type passed by value gets no stack cookie where a named struct
// does (/sdl), so the instances are written over the lambda's own type.
inline auto mapNameLess()
{
    return [](ref_ptr<MapInfo> left, ref_ptr<MapInfo> right) {
        return String(mapNameText(left.pointer->m_name)) < String(mapNameText(right.pointer->m_name));
    };
}
typedef decltype(mapNameLess()) MapNameLess;

// The vector's unwrapped pointers, which the instances take.
typedef ref_ptr<MapInfo> *MapIterator;

// 0x646850: the library's bidirectional partition, the groups first.
MapIterator FUN_00646850(MapIterator first, MapIterator last, IsRandomMapGroup isGroup,
                         std::bidirectional_iterator_tag);
// 0x646f10: the library's _Sort_unchecked over [first, last), `ideal` the
// count it starts from.
void FUN_00646f10(MapIterator first, MapIterator last, int ideal, MapNameLess less);

// hashmap.h: a hash table with a lookup that writes the value found
// (HashMap; class name ours). The campaigns' maps of the scenario rules
// (TYPE_5d8750, game/dlc/dlccampaign.h) have the same lookup, whose code
// the linker folded with this one's. Its instances come from the
// template: <int, int>'s tryGet is 0x741990, which the linker kept among
// the world player's code (game/world/worldplayer.cpp, its first user).

#pragma once

#include <stddef.h>

#include <unordered_map>

template <class Key, class Value>
class HashMap {
public:
    // Whether the table holds the key; its value written when asked for.
    // Defined outside the class: the executable calls it.
    bool tryGet(Key key, Value *value) const;

    std::unordered_map<Key, Value> m_map;
};

template <class Key, class Value>
bool HashMap<Key, Value>::tryGet(Key key, Value *value) const
{
    typename std::unordered_map<Key, Value>::const_iterator found = m_map.find(key);
    if (found == m_map.end())
        return false;
    if (value != NULL)
        *value = found->second;
    return true;
}

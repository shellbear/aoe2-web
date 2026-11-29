// cursorset.h: a set of cursors (CursorSet): a cursor (engine/render/
// cursor.h) for each frame of a shape of the game's data, made once for a
// shape and kept in a tree by the shape's name, so that loading it again
// gives the same set.
//
// Original path: not known; engine/render/cursorset.cpp is provisional. The
// class name is from RTTI; the member names are ours (Load chosen to sort
// where the executable has it, cursorset.cpp says how).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/render/cursor.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"

class Palette;
class TDrawSystem;

// A set of cursors (CursorSet, by RTTI; 0x3c bytes, a class /sdl zeroes
// before its constructor). It is in the tree of sets from its constructor to
// its destructor.
class CursorSet : public RefCounted {
public:
    // Puts the set into the tree.
    CursorSet(ResourceName name, const std::vector<ref_ptr<Cursor> > &cursors);    // 0x44da60
    // Takes it out again.
    ~CursorSet() override;                                                          // 0x44db90; slot 1 (0x44dc20)

    // The set of the shape `name`: the one in the tree, or else a new one, a
    // cursor for each of the shape's frames drawn with the palette. A failure
    // to read the shape is returned as it is.
    static Result Load(ref_ptr<CursorSet> *set, TDrawSystem *drawSystem, const ResourceName &name,
                       const ref_ptr<Palette> &palette);                            // 0x44e0c0
    // The cursor of a frame. Inline (StandardCursors::GetCursor expands it).
    ref_ptr<Cursor> GetCursor(int index) { return m_cursors[index]; }

    std::vector<ref_ptr<Cursor> > m_cursors;    // +0x8, by frame
    ResourceName m_name;                        // +0x14
    IntrusiveTreeLink m_link;                   // +0x2c, in the tree of sets
};

// The order of the sets: by the names of their shapes (compareResourceNames,
// engine/resource/resourcename.h).
struct CursorSetOrder {
    int operator()(const CursorSet &set, const CursorSet &other) const
    {
        return compareResourceNames(set.m_name, other.m_name);
    }
    int operator()(const CursorSet &set, const ResourceName &name) const
    {
        return compareResourceNames(set.m_name, name);
    }
    // The same, expanded: the order of the tree's loops (intrusivetree.h).
    struct InLoop {
        __forceinline int operator()(const CursorSet &set, const CursorSet &other) const
        {
            return compareResourceNamesExpanded(set.m_name, other.m_name);
        }
        __forceinline int operator()(const CursorSet &set, const ResourceName &name) const
        {
            return compareResourceNamesExpanded(set.m_name, name);
        }
    };
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CursorSet, m_cursors) == 0x8, "");
static_assert(offsetof(CursorSet, m_name) == 0x14, "");
static_assert(offsetof(CursorSet, m_link) == 0x2c, "");
static_assert(sizeof(CursorSet) == 0x3c, "");
#endif

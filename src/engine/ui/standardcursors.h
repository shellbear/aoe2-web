// standardcursors.h: the cursors of the interface (StandardCursors): the set
// of cursors (engine/render/cursorset.h) of the shape mcursors.slp, loaded
// once at the game's setup, of which the panels take theirs by number.
//
// Original path and names: not known; engine/ui/standardcursors.cpp and every
// name here are ours. The file lies between ScrollBarPanel's and
// StyledPanel's, which fits a name between theirs if the interface's files
// are in the order of their names.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/render/cursor.h"
#include "engine/render/cursorset.h"
#include "engine/result.h"

class Palette;
class TDrawSystem;

// The cursors of the interface (4 bytes, a class /sdl zeroes before its
// constructor). One object, made by Load (0xada4b8).
class StandardCursors {
public:
    // Takes over the set.
    StandardCursors(ref_ptr<CursorSet> &&cursors);                          // 0x48c2f0

    // The object, null before Load.
    static StandardCursors *Get();                                          // 0x48c340
    // The cursor of a number (a frame of the shape).
    ref_ptr<Cursor> GetCursor(int index);                                   // 0x48c350
    // Loads the set for the draw system and the palette and makes the object.
    // A failure to load the set is returned as it is.
    static Result Load(TDrawSystem *drawSystem, const ref_ptr<Palette> &palette);  // 0x48c3d0

    ref_ptr<CursorSet> m_cursors;       // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(StandardCursors) == 0x4, "");
#endif

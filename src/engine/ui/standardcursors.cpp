// standardcursors.cpp: the cursors of the interface (standardcursors.h).
//
// Original path: not known (provisional). The unit runs from 0x48c2f0 to
// 0x48c650, between ScrollBarPanel's file (VerticalSliderPanel's slot 0 at
// 0x48c230 and a method at 0x48c290 end it) and a file that starts at
// 0x48c650. Its four functions lie in the order of their decorated names:
// the constructor, Get, GetCursor, Load. Its statics are the name of the
// cursors' shape (0xada4bc, the 156th static initialiser, 0x411dc0) and the
// object (0xada4b8). Everything in the unit is written here.

#include "engine/ui/standardcursors.h"

#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/render/cursorset.h"
#include "engine/resource/resourcename.h"
#include "engine/strings/strings.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// Defined here.

// The object (0xada4b8).
static StandardCursors *s_standardCursors;

// 0x411dc0 (static initialiser 155)
// The shape of the cursors (0xada4bc): mcursors.slp among the shapes, the
// resource 51000 of the resources.
static ResourceName s_cursorsShape(51000, FilePath(StoragePoint::SLP, String("mcursors.slp")), 'slp ');

// 0x48c2f0
StandardCursors::StandardCursors(ref_ptr<CursorSet> &&cursors)
    : m_cursors(static_cast<ref_ptr<CursorSet> &&>(cursors))
{
}

// 0x48c340
StandardCursors *StandardCursors::Get()
{
    return s_standardCursors;
}

// 0x48c350
ref_ptr<Cursor> StandardCursors::GetCursor(int index)
{
    return m_cursors.pointer->GetCursor(index);
}

// 0x48c3d0
Result StandardCursors::Load(TDrawSystem *drawSystem, const ref_ptr<Palette> &palette)
{
    ref_ptr<CursorSet> cursors;
    RESULT_CHECK(CursorSet::Load(&cursors, drawSystem, s_cursorsShape, palette));
    s_standardCursors = new StandardCursors(static_cast<ref_ptr<CursorSet> &&>(cursors));
    return Result();
}

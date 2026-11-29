// cursorset.cpp: the sets of cursors (cursorset.h).
//
// Original path: not known (provisional). The unit runs from 0x44d9a0 to
// 0x44e820, where the templates in front of TDrawArea's file start
// (engine/render/drawarea.cpp). Its functions lie in the order of their
// decorated names, starting over from the cursors' file
// (engine/render/cursor.cpp): std::vector's copy constructor, CursorSet's
// constructor, the destructors (the tree's, the vector's, CursorSet's), the
// deleting destructor, then the methods: the tree's from Find to InsertHelp,
// Load, the tree's Remove, RemoveAll and ToLink, and std::vector's own (whose
// names start with '_'). The tree of sets is the file's global (0xad147c).
//
// Not written here, as they come from templates, from headers or from the
// compiler:
//   0x44d9a0   std::vector<ref_ptr<Cursor> >'s copy constructor
//   0x44db40   the tree's destructor (a jump to RemoveAll)
//   0x44db50   std::vector<ref_ptr<Cursor> >'s destructor, kept out of line
//   0x44dc20   CursorSet's deleting destructor (slot 1)
//   0x44dc50   compareResourceNames, kept out of line (resourcename.h)
//   0x44dcc0 to 0x44dfc0, 0x44e550 to 0x44e660
//              the tree's Find, FromLink, GetFirst, GetNext, Insert,
//              InsertHelp, Remove, RemoveAll and ToLink
//              (engine/core/intrusivetree.h), instantiated below
//   0x44e670, 0x44e6f0, 0x44e7a0
//              std::vector<ref_ptr<Cursor> >::_Change_array,
//              _Reallocate_exactly (reserve) and _Tidy

#include "engine/render/cursorset.h"

#include <functional>
#include <vector>

#include "engine/core/intrusivetree.h"
#include "engine/render/cursor.h"
#include "engine/render/shape.h"
#include "keptoutofline.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// Defined here.

// 0x410850 (static initialiser 135)
// The sets of cursors made so far, by the names of their shapes (0xad147c).
static IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder> s_cursorSets;

// 0x44db40
template
IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::~IntrusiveTree();

// 0x44da60
CursorSet::CursorSet(ResourceName name, const std::vector<ref_ptr<Cursor> > &cursors)
    : m_cursors(cursors), m_name(name)
{
    s_cursorSets.Insert(this);
}

// 0x44db90, 0x44dc20 (deleting)
CursorSet::~CursorSet()
{
    s_cursorSets.Remove(this);
}

// 0x44dc50
// compareResourceNames (inline in resourcename.h), kept out of line here.
KEPT_OUT_OF_LINE(compareResourceNames);

// 0x44dcc0
// The executable expands compareResourceNames (its strcmp too) at the
// descent's two sites in loops and calls it at the entry: the loops compare
// through CursorSetOrder::InLoop (intrusivetree.h: 0.997).
template
CursorSet *IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::Find<ResourceName>(const ResourceName &key);

// 0x44de40
template
CursorSet *IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::FromLink(IntrusiveTreeLink *link);

// 0x44de50
template
CursorSet *IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::GetFirst();

// 0x44de90
template
CursorSet *IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::GetNext(CursorSet *element);

// 0x44ded0
template
void IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::Insert(CursorSet *element);

// 0x44dfc0
// InsertHelp: its descent's comparison expanded, the one after the loop
// called (the order's InLoop, intrusivetree.h: 0.918).
// The executable reads the new element's place and number once before the
// loop, where this build reads them in it (the same calls of FromLink).
// Tried: the new element taken once before the descent (`const T &`,
// intrusivetree.h) gives 0.925 here and on the other resource-name trees
// but drops ReflectNameHashOrder's 0x43a1f0 from 1.0 to 0.916: not kept;
// the executable keeps the number in a register and the place in a frame
// slot, a register choice (two attempts).
template
void IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x44e0c0
Result CursorSet::Load(ref_ptr<CursorSet> *set, TDrawSystem *drawSystem, const ResourceName &name,
                       const ref_ptr<Palette> &palette)
{
    ref_ptr<CursorSet> found = s_cursorSets.Find(name);
    if (found.pointer != NULL) {
        *set = found;
        return Result();
    }
    ref_ptr<TShape> shape;
    RESULT_CHECK(TShape::LoadShared(std::ref(shape), name));
    unsigned int count = shape.pointer->m_frameCount;
    std::vector<ref_ptr<Cursor> > cursors;
    cursors.reserve(count);
    for (unsigned int frame = 0; frame < count; frame++) {
        ref_ptr<Cursor> cursor = new Cursor(drawSystem, name, frame, palette);
        cursors.push_back(cursor);
    }
    *set = new CursorSet(name, cursors);
    return Result();
}

// 0x44e550
template
void IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::Remove(CursorSet *element);

// 0x44e610
template
void IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::RemoveAll();

// 0x44e660
template
IntrusiveTreeLink *IntrusiveTree<CursorSet, &CursorSet::m_link, CursorSetOrder>::ToLink(CursorSet *element);

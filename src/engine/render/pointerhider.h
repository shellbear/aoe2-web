// pointerhider.h: a request that the mouse pointer be hidden, held for as
// long as the object lives (PointerHider): Hide adds one to a global count
// of requests, Show (and the destructor) takes it back. The intro movie
// (MovieProgramMode), the screen of a status message and the map's view
// while the mouse drags in it hold one.
//
// Original path and names: not known; engine/render/pointerhider.cpp and
// every name here are ours. The count's meaning is inferred: nothing in this
// build reads it (its only two references are Hide's increment and Show's
// decrement), and it lies in the data just in front of the mouse pointer
// (g_mousePointer, 0xad20c0), whose file follows this one.

#pragma once

#include <stddef.h>

// (8 bytes.)
class PointerHider {
public:
    // Hides the pointer at once when `hide` is set.
    PointerHider(bool hide);                // 0x4561b0
    ~PointerHider();                        // 0x4561d0, a jump to Show

    // Adds this request to the count, once.
    void Hide();                            // 0x4561e0
    // Takes this request back from the count; the request stays marked as
    // made.
    void Show();                            // 0x456200

    // The number of requests held (0xad20bc).
    static int s_count;

    int unk_0x0;                            // +0x0, not set
    bool m_hidden;                          // +0x4
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PointerHider, m_hidden) == 0x4, "");
static_assert(sizeof(PointerHider) == 0x8, "");
#endif

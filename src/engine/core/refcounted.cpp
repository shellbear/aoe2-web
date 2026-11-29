// refcounted.cpp: the engine's shared objects (refcounted.h).
//
// Original path: not known, as for the header. Only the one function the
// browser build needs is written so far: the rest of the file is not
// reconstructed yet.

#include "engine/core/refcounted.h"

// 0x437000
// Deletes the object (through its deleting destructor); the count calls it
// when it drops to 0.
void RefCounted::onLastReferenceReleased()
{
    delete this;
}

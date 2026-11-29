// comptr.h: the engine's counted pointer to a Direct3D (COM) interface,
// which releases the interface when it goes.
//
// Original path and names: not known; engine/render/comptr.h and com_ptr are
// provisional. Its code shows in the draw system (engine/render/
// drawsystem.cpp): the out-of-line copies of its destructor (0x451f10, used
// to unwind the draw system's array of two of them) and of its default
// constructor closure (0x452310, `??_F`, which the compiler makes for a
// default constructor with a default argument), and of the function that
// lets go of the interface before a creation fills it in (0x4560b0, kept out
// of line in Surface's constructor). Assigning a pointer
// counts the new interface first and then lets go of the old one, with no
// test that they differ (the draw system's constructor, 0x451940).

#pragma once

#include <stddef.h>

template <class T>
class com_ptr {
public:
    com_ptr(T *pointer = NULL) : p(pointer) {}
    com_ptr(const com_ptr &other) : p(other.p)
    {
        if (p != NULL)
            p->AddRef();
    }
    ~com_ptr()
    {
        if (p != NULL)
            p->Release();
    }

    com_ptr &operator=(T *pointer)
    {
        if (pointer != NULL)
            pointer->AddRef();
        if (p != NULL)
            p->Release();
        p = pointer;
        return *this;
    }
    com_ptr &operator=(const com_ptr &other) { return *this = other.p; }

    // Lets go of the interface and empties the pointer.
    void release()
    {
        if (p != NULL) {
            p->Release();
            p = NULL;
        }
    }
    // Lets go of the interface, and gives the address a creation fills in.
    // Inline; 0x4560b0 is the copy the compiler kept out of line, where it
    // stopped inlining it (Surface's constructor calls it for all but its
    // first creation).
    T **getFillAddress()
    {
        if (p != NULL) {
            p->Release();
            p = NULL;
        }
        return &p;
    }

    T *operator->() const { return p; }
    operator T *() const { return p; }

    T *p;
};


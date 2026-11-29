// refcounted.h: the engine's shared objects, which count the references to
// them, and the pointer that holds one.
//
// Original path: not known; engine/core/refcounted.h is provisional. The class
// name RefCounted is from RTTI; ref_ptr is the Definitive Edition's name for
// the pointer. Only what reconstructed code uses is declared so far.

#pragma once

#include <stddef.h>

// The intrusive count of the engine's shared objects (RefCounted, by RTTI).
// The count can change on a const object: a ref_ptr can point to one
// (ref_ptr<const ui::Font>).
class RefCounted {
public:
    // Inline: TFile's constructor and destructor expand both; the count
    // starts at 0 and the destructor is empty.
    RefCounted() : m_referenceCount(0) {}
    // A copy starts with a count of its own: ForgottenSlideShowScreen's
    // constructor (0x6b1f10) copies its ForgottenSlideShow and stores 0 at
    // +0x4 (the Definitive Edition's reconstruction finds the same).
    RefCounted(const RefCounted &) : m_referenceCount(0) {}
    // 0x437000: deletes the object; called when the count drops to 0.
    virtual void onLastReferenceReleased();
    virtual ~RefCounted() {}

    void addReference() const { ++m_referenceCount; }
    void removeReference() const
    {
        if (--m_referenceCount == 0)
            const_cast<RefCounted *>(this)->onLastReferenceReleased();
    }

    mutable int m_referenceCount;    // +0x4, the count
};

// The engine's counted pointer to a RefCounted object. 0x430cb0 is its
// destructor kept out of line. A copy counts one more reference; an
// assignment counts the new object's first, then lets go of the old one
// (0x480a20, the setters of reflected members that hold one).
template <class T>
class ref_ptr {
public:
    ref_ptr() : pointer(NULL) {}
    // From an object: the pointer is stored, then the object counted when it
    // is not null. Not explicit: Terrain::create makes its table of
    // ref_ptr<Terrain> of the objects it news (0x76f4a0); Difficulty::create
    // (0x608270) and GameSoundEffectsManager's lambda (0x62b370) hold a new
    // object in a local made of it.
    ref_ptr(T *object) : pointer(object)
    {
        if (pointer != NULL)
            pointer->addReference();
    }
    ref_ptr(const ref_ptr &other) : pointer(other.pointer)
    {
        if (pointer != NULL)
            pointer->addReference();
    }
    // Takes the other's object and leaves it empty (a temporary pushed onto
    // a std::vector: GameFileExtension's constructor, 0x5e03b0).
    ref_ptr(ref_ptr &&other) : pointer(other.pointer) { other.pointer = NULL; }
    ~ref_ptr()
    {
        if (pointer != NULL)
            pointer->removeReference();
    }
    ref_ptr &operator=(T *object)
    {
        if (object != NULL)
            object->addReference();
        if (pointer != NULL)
            pointer->removeReference();
        pointer = object;
        return *this;
    }
    ref_ptr &operator=(const ref_ptr &other) { return *this = other.pointer; }
    // Exchanges the objects with the other, which lets go of this one's old
    // object when it goes, and returns a copy by value that the caller
    // drops: one more reference counted and let go again
    // (GameFileType::setDefaultExtension, 0x5e1710).
    ref_ptr operator=(ref_ptr &&other)
    {
        T *object = pointer;
        pointer = other.pointer;
        other.pointer = object;
        return *this;
    }

    T *pointer;
};

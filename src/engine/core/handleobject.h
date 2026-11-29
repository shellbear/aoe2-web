// handleobject.h: objects that can be pointed at by handles, pointers that
// the object clears when it is destroyed. The interface's panels are such
// objects: a panel keeps handles to the panels it is placed against, a
// screen to its buttons, and a handle to a panel that is gone reads null.
//
// Original path: not known; engine/core/handleobject.h is provisional. The
// class name HandleObject is from RTTI (a class with one virtual function,
// its destructor); the handles have no virtual table, so their names are
// ours, and so are the members'. The object keeps its handles in an
// intrusive list (engine/core/intrusivelist.h) through a link in each
// handle; a handle is 12 bytes: the object, then the link.
//
// Where the executable's copies are:
//   0x43c010   the destructor of the object's list of handles (a jump to
//              RemoveAll)
//   0x43c020   HandleObject's destructor, 0x43c0a0 its deleting destructor
//   0x43c0d0   the list's GetFirst (folded), 0x43c0e0 Remove, 0x43c140
//              RemoveAll; 0x4728f0 its Append (first used by a panel's file)
//   0x426d40   handleCast, a function template outside a class, so called;
//              folded with the other functions that return their argument
//   0x63dd30   Handle's constructor and 0x4738d0 its destructor, the copies
//              the compiler kept for arrays of handles (both are inline)
// The file of 0x43c010 to 0x43c190 is engine/core/handleobject.cpp.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivelist.h"

class HandleObject;

// What a handle holds, whatever the class of its object: the object and the
// link in the object's list of handles. The base enters the list and leaves
// it, not Handle<T>: in the executable a handle's copy appends it to the
// list inside the base's construction (the unwind state of the base is only
// stored after the call to Append, and the test reads the argument), and
// with the removal in the base's destructor Panel's constructor, PanelPosition's
// and the main menu's code come out as the executable's.
class HandleBase {
public:
    // Enters the object's list (none for null).
    HandleBase(HandleObject *object = NULL);
    // Leaves the object's list.
    ~HandleBase();

    HandleObject *m_object;                     // +0x0, null once the object is gone
    IntrusiveListLink<HandleBase> m_link;       // +0x4, in m_object's m_handles
};

// An object that handles can point at. Destroying it clears every handle to
// it.
class HandleObject {
public:
    HandleObject() {}
    virtual ~HandleObject();                    // 0x43c020, slot 0 (0x43c0a0 deleting)

    IntrusiveList<HandleBase, &HandleBase::m_link> m_handles;    // +0x4
};

inline HandleBase::HandleBase(HandleObject *object) : m_object(object)
{
    if (object != NULL)
        object->m_handles.Append(this);
}

inline HandleBase::~HandleBase()
{
    if (m_object != NULL)
        m_object->m_handles.Remove(this);
}

// The object of a handle as the class the handle is for.
template <class T>
T *handleCast(HandleObject *object);

template <class T>
T *handleCast(HandleObject *object)
{
    return static_cast<T *>(object);
}

// A handle to an object of the class T (a HandleObject).
template <class T>
class Handle : public HandleBase {
public:
    Handle() {}
    Handle(T *object) : HandleBase(object) {}
    Handle(const Handle &other) : HandleBase(other.get()) {}

    Handle &operator=(const Handle &other)
    {
        reset(other.get());
        return *this;
    }
    Handle &operator=(T *object)
    {
        reset(object);
        return *this;
    }

    // Points the handle at another object (or none).
    void reset(T *object)
    {
        if (get() != object && m_object != object) {
            if (m_object != NULL)
                m_object->m_handles.Remove(this);
            m_object = object;
            if (m_object != NULL)
                m_object->m_handles.Append(this);
        }
    }

    // The object, null when there is none or it is gone.
    T *get() const { return handleCast<T>(m_object); }
};

// A handle that owns its object: a screen holds the panels it makes in
// these and deletes them when the handles go (the game setup screen and the
// status message screen). The name is ours. 0x64a0a0 is the assignment kept
// out of line, 0x474a00 the destructor (for arrays of them); elsewhere the
// destructor is expanded at every use (delete the panel first, then leave
// its list of handles).
template <class T>
class OwnedHandle : public HandleBase {
public:
    OwnedHandle() {}
    ~OwnedHandle()
    {
        if (T *object = get())
            delete object;
    }

    // The object, null when there is none or it is gone.
    T *get() const { return handleCast<T>(m_object); }

    OwnedHandle &operator=(T *object)
    {
        reset(object);
        return *this;
    }

    // Points the handle at another object, deleting the one it had.
    void reset(T *object)
    {
        if (get() != object) {
            if (get() != NULL)
                delete get();
            if (m_object != object) {
                if (m_object != NULL)
                    m_object->m_handles.Remove(this);
                m_object = object;
                if (m_object != NULL)
                    m_object->m_handles.Append(this);
            }
        }
    }
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(HandleBase, m_link) == 0x4, "");
static_assert(sizeof(HandleBase) == 0xc, "");
static_assert(offsetof(HandleObject, m_handles) == 0x4, "");
static_assert(sizeof(HandleObject) == 0xc, "");
#endif

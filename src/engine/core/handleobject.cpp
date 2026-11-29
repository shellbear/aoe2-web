// handleobject.cpp: objects that handles point at (handleobject.h).
//
// Original path: not known (provisional). The unit runs from 0x43c010 to
// 0x43c190: the destructor of the list of handles, HandleObject's
// destructors and the list's functions it is the first file to need, in
// the order of their decorated names; it lies between
// AppendToFilePathFileServer's functions and the JSON classes' file
// (engine/json/json.cpp).

#include "engine/core/handleobject.h"

#include <stddef.h>

#include "engine/core/intrusivelist.h"

// 0x43c010
// The list's destructor: a jump to RemoveAll.
template
IntrusiveList<HandleBase, &HandleBase::m_link>::~IntrusiveList();

// 0x43c020, 0x43c0a0 (deleting)
// Every handle to the object reads null from now on.
HandleObject::~HandleObject()
{
    HandleBase *handle;
    while ((handle = m_handles.GetFirst()) != NULL) {
        handle->m_object = NULL;
        m_handles.Remove(handle);
    }
}

// 0x43c0e0
template
void IntrusiveList<HandleBase, &HandleBase::m_link>::Remove(HandleBase *element);

// 0x43c140
template
void IntrusiveList<HandleBase, &HandleBase::m_link>::RemoveAll();

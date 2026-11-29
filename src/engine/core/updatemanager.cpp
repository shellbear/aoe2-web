// updatemanager.cpp: the objects updated once a frame (updatemanager.h).
//
// The unit runs from 0x4a2d90 to 0x4a30d0, between uniquefile.cpp and the
// CRC-32 code; its one global is the manager (0xadaa08). Updatable's
// deleting destructor (0x4a2e70) is the compiler's, claimed on the
// destructor's comment.

#include "engine/core/updatemanager.h"

#include <stddef.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/timesystem.h"
#include "engine/result.h"

UpdateManager *UpdateManager::s_instance;

// 0x4a2d90
Updatable::Updatable()
{
    UpdateManager::Instance()->m_updatables.Append(this);
}

// 0x4a2dc0
UpdateManager::UpdateManager()
{
    m_lastTime = TimeSystem::getSeconds();
}

// 0x4a2e50, 0x4a2e70 (deleting)
Updatable::~Updatable()
{
    UpdateManager::Instance()->m_updatables.Remove(this);
}

// 0x4a2ea0
// The list's GetNext: this file is the first to use it (the same code serves
// every list whose link is at +0x4).
template
Updatable *IntrusiveList<Updatable, &Updatable::m_link>::GetNext(Updatable *element);

// 0x4a2ec0
UpdateManager *UpdateManager::Instance()
{
    return s_instance;
}

// 0x4a2ed0
Result UpdateManager::create()
{
    s_instance = new UpdateManager();
    return Result();
}

// 0x4a2f80
Result UpdateManager::destroy()
{
    delete s_instance;
    s_instance = NULL;
    return Result();
}

// 0x4a3030
void UpdateManager::update()
{
    double now = TimeSystem::getSeconds();
    double elapsed = now - m_lastTime;
    m_lastTime = now;
    for (Updatable *updatable = m_updatables.GetFirst(); updatable != NULL;
         updatable = m_updatables.GetNext(updatable))
        updatable->update(elapsed);
}

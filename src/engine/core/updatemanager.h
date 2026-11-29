// updatemanager.h: the objects that are updated once a frame. Each Updatable
// puts itself in the one UpdateManager's list when it is made and takes itself
// out when it is destroyed; UpdateManager::update hands each the seconds since
// the last update. The game has the engine call it every frame
// (Engine::createContent).
//
// Original path: not known; engine/core/updatemanager.h is provisional. The
// class names are from RTTI (Updatable, Singleton<UpdateManager>); the
// member names are ours. Instance's name must sort between GetNext (the
// list's, 0x4a2ea0) and create, and so starts with a capital letter.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivelist.h"
#include "engine/result.h"

class Updatable {
public:
    // Puts the object in the update manager's list, which must exist.
    Updatable();                                // 0x4a2d90
    // Takes it out again.
    virtual ~Updatable();                       // 0x4a2e50; slot 0, 0x4a2e70 deleting

    // Called every update with the seconds since the last one.
    virtual void update(double elapsed) = 0;    // slot 1

    IntrusiveListLink<Updatable> m_link;        // +0x4, in UpdateManager::m_updatables
};

class UpdateManager {
public:
    // Starts the clock of the updates.
    UpdateManager();                            // 0x4a2dc0

    // The manager (0xadaa08), null while it is not created.
    static UpdateManager *Instance();           // 0x4a2ec0
    static Result create();                     // 0x4a2ed0
    static Result destroy();                    // 0x4a2f80
    // Updates every object in the list, first to last, with the seconds
    // since the last update.
    void update();                              // 0x4a3030

    IntrusiveList<Updatable, &Updatable::m_link> m_updatables;  // +0x0
    double m_lastTime;                          // +0x8, TimeSystem::getSeconds at the last update

    static UpdateManager *s_instance;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Updatable, m_link) == 0x4, "");
static_assert(sizeof(Updatable) == 0xc, "");
static_assert(offsetof(UpdateManager, m_lastTime) == 0x8, "");
static_assert(sizeof(UpdateManager) == 0x10, "");
#endif

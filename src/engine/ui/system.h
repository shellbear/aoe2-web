// system.h: the interface's system, which the engine creates once. It makes
// the manager of the image factories (engine/ui/imagefactory.h) and gives it
// the one that loads image files (engine/ui/imagefiledrawable.h).
//
// Original path: not known; engine/ui/system.h is provisional. The name
// ui::System is from RTTI (Singleton<ui::System>); the member names are ours.

#pragma once

#include "engine/result.h"

namespace ui {

class System;
// The system (0xada4e4).
extern System *g_system;

// A class without pointer members: /sdl does not zero it before its
// constructor.
class System {
public:
    // Creates the image factories and registers the loader of image files.
    System();                           // 0x4979a0
    // Deletes the image factories.
    ~System();                          // 0x497a80

    static Result create();             // 0x497ac0
    static Result destroy();            // 0x497b60

    int unk_0x0;                        // +0x0, 0; nothing else reads it
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(System) == 0x4, "");
#endif

}

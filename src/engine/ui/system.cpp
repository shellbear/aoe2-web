// system.cpp: the interface's system (system.h).
//
// The unit runs from 0x497960 to 0x497c00, between TextPanel's file and
// alignment.cpp; its global is the system (0xada4e4). In it but not written
// here: sprintf_s for a buffer of 256 characters (0x497960), the C runtime's
// template, whose use in this file the linker dropped with the function that
// used it.

#include "engine/ui/system.h"

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/imagefiledrawable.h"

// Defined here.

ui::System *ui::g_system;

// 0x4979a0
ui::System::System() : unk_0x0(0)
{
    g_system = this;
    ImageFactoryManager::Create();
    g_imageFactoryManager->m_factories.emplace_back(new ImageFileDrawableLoader());
}

// 0x497a80
ui::System::~System()
{
    ImageFactoryManager::Destroy();
    g_system = NULL;
}

// 0x497ac0
Result ui::System::create()
{
    new System();
    return Result();
}

// 0x497b60
Result ui::System::destroy()
{
    delete g_system;
    return Result();
}

// border.cpp: the registration of ui::Border (border.h) with the reflection,
// which Engine::createTypes calls seventh. Partly reconstructed.
//
// Original path: not known (provisional). The unit holds, from 0x49b070 to
// 0x49b190, ReflectClass<ui::Border>::getTypeInfo, its isAbstract (folded
// with other functions that return true, 0x49b080) and the registration.
// ReflectClass<ui::Border>::create is folded with the functions that return
// null (0x439d50): the class is abstract.

#include "engine/ui/border.h"

#include "engine/reflect/reflect.h"

// 0x49b070
template
const std::type_info &ReflectClass<ui::Border>::getTypeInfo() const;

// 0x49b090
void registerBorder()
{
    g_reflectRegistry->add(new ReflectClass<ui::Border>("ui::Border"));
}

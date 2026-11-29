// sequenceitem.cpp: the registration of SequenceItem (sequenceitem.h) with
// the reflection, which Engine::createTypes calls fourteenth. Partly
// reconstructed.
//
// Original path: not known (provisional). The unit starts at 0x55e8a0,
// behind the file of Sequence (game/campaign/sequence.cpp), with
// ReflectClass<SequenceItem>::getTypeInfo; ReflectClass<SequenceItem>'s
// create and isAbstract are folded with the functions that return null and
// true (0x439d50, 0x49b080): the class is abstract.

#include "game/campaign/sequenceitem.h"

#include "engine/reflect/reflect.h"

// 0x55e8a0
template
const std::type_info &ReflectClass<SequenceItem>::getTypeInfo() const;

// 0x55e8b0
void registerSequenceItem()
{
    g_reflectRegistry->add(new ReflectClass<SequenceItem>("SequenceItem"));
}

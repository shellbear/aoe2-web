// storagepoint.cpp: the registration of StoragePoint (storagepoint.h) with
// the reflection, which Engine::createTypes calls thirteenth. Partly
// reconstructed.
//
// Original path: not known (provisional; the Definitive Edition registers
// its storage points in Engine/FileSystem/storagepoint.cpp). The unit runs
// from 0x467e70 (behind FileStream's functions) to about 0x46aa30. Besides the
// registration it holds the instances of the reflection's enumeration
// templates, being the first file that registers an enumeration: every later
// file calls these. Not reconstructed yet among them: the destructor of
// ReflectEnum<E> (0x467f00), a template instance the compiler writes, and
// the helpers at 0x46a730 and 0x46a840. ReflectEnumBase's (0x467f80) is
// claimed. ReflectEnum<E>'s
// describe (0x468900) and write to JSON (0x46a2f0, which checks its value
// with reflect.h's path) are named at the end, with the values' Find by
// number and its const overload (0x468000, 0x4680d0) among the others.

#include "engine/filesystem/storagepoint.h"

#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "keptoutofline.h"

// 0x467e70 (also the registry's names, by the same code)
template
IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder, false>::~IntrusiveTree();

// 0x467e80
template
IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::~IntrusiveTree();

// 0x467f80 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ReflectEnumBase::~ReflectEnumBase);

// 0x468000
template
ReflectEnumValueBase *IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder, false>::Find<int>(const int &key);

// 0x4680d0
template
const ReflectEnumValueBase *IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder, false>::Find<int>(const int &key) const;

// 0x4680e0
template
ReflectEnumValueBase *IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::Find<String>(const String &key);

// 0x468210
template
const ReflectEnumValueBase *IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::Find<String>(const String &key) const;

// 0x468220
template
void IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder, false>::Insert(ReflectEnumValueBase *element);

// 0x468310
template
void IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::Insert(ReflectEnumValueBase *element);

// 0x468400
template
void IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder, false>::InsertHelp(IntrusiveTreeLink *z);

// 0x4684c0
template
void IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::InsertHelp(IntrusiveTreeLink *z);

// 0x4685b0
template
void IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder, false>::Remove(ReflectEnumValueBase *element);

// 0x468670
template
void IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::Remove(ReflectEnumValueBase *element);

// 0x468740
template
void IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_valueLink, ReflectEnumValueOrder, false>::RemoveAll();

// 0x468790
template
void IntrusiveTree<ReflectEnumValueBase, &ReflectEnumValueBase::m_nameLink, ReflectEnumNameOrder, true>::RemoveAll();

// 0x4687e0 (for every enumeration)
template
void ReflectEnum<StoragePoint>::addValue(String name, StoragePoint value);

// 0x4688e0 (for every enumeration)
template
void *ReflectEnum<StoragePoint>::create();

// 0x4689c0 (for every enumeration)
template
Result ReflectEnum<StoragePoint>::read(const OmJson &json, void *pObject) const;

// 0x468c70
void registerStoragePoint()
{
    g_reflectRegistry->add(new ReflectEnum<StoragePoint>("StoragePoint"));
    reflectValue("StoragePoint", "NONE", StoragePoint::NONE);
    reflectValue("StoragePoint", "ROOT", StoragePoint::ROOT);
    reflectValue("StoragePoint", "TEMP_FILES", StoragePoint::TEMP_FILES);
    reflectValue("StoragePoint", "LOG_FILES", StoragePoint::LOG_FILES);
    reflectValue("StoragePoint", "MODS", StoragePoint::MODS);
    reflectValue("StoragePoint", "SAVEGAMES", StoragePoint::SAVEGAMES);
    reflectValue("StoragePoint", "MP_SAVEGAMES", StoragePoint::MP_SAVEGAMES);
    reflectValue("StoragePoint", "REGRESSION_SAVES", StoragePoint::REGRESSION_SAVES);
    reflectValue("StoragePoint", "PROFILE", StoragePoint::PROFILE);
    reflectValue("StoragePoint", "AI", StoragePoint::AI);
    reflectValue("StoragePoint", "CREDITS", StoragePoint::CREDITS);
    reflectValue("StoragePoint", "CAMPAIGN", StoragePoint::CAMPAIGN);
    reflectValue("StoragePoint", "RETAIL_CAMPAIGNS", StoragePoint::RETAIL_CAMPAIGNS);
    reflectValue("StoragePoint", "DAT", StoragePoint::DAT);
    reflectValue("StoragePoint", "DRS", StoragePoint::DRS);
    reflectValue("StoragePoint", "FONTS", StoragePoint::FONTS);
    reflectValue("StoragePoint", "MOVIES", StoragePoint::MOVIES);
    reflectValue("StoragePoint", "SLP", StoragePoint::SLP);
    reflectValue("StoragePoint", "SOUND_CIV", StoragePoint::SOUND_CIV);
    reflectValue("StoragePoint", "SOUND_MUSIC", StoragePoint::SOUND_MUSIC);
    reflectValue("StoragePoint", "SOUND_STREAM", StoragePoint::SOUND_STREAM);
    reflectValue("StoragePoint", "SOUND_TERRAIN", StoragePoint::SOUND_TERRAIN);
    reflectValue("StoragePoint", "SCENARIO", StoragePoint::SCENARIO);
    reflectValue("StoragePoint", "TERRAIN", StoragePoint::TERRAIN);
    reflectValue("StoragePoint", "TEXTURES", StoragePoint::TEXTURES);
    reflectValue("StoragePoint", "RANDOM_MAP_SCRIPTS", StoragePoint::RANDOM_MAP_SCRIPTS);
    reflectValue("StoragePoint", "COMMON_STRINGS", StoragePoint::COMMON_STRINGS);
    reflectValue("StoragePoint", "SHADERS", StoragePoint::SHADERS);
    reflectValue("StoragePoint", "LOC_CAMPAIGN_MEDIA", StoragePoint::LOC_CAMPAIGN_MEDIA);
    reflectValue("StoragePoint", "LOC_CAMPAIGN_SOUND", StoragePoint::LOC_CAMPAIGN_SOUND);
    reflectValue("StoragePoint", "LOC_SCENARIO_SOUNDS", StoragePoint::LOC_SCENARIO_SOUNDS);
    reflectValue("StoragePoint", "LOC_TAUNT", StoragePoint::LOC_TAUNT);
    reflectValue("StoragePoint", "LOC_STRINGS", StoragePoint::LOC_STRINGS);
}

// 0x468af0 (for every enumeration)
template
Result ReflectEnum<StoragePoint>::read(Stream *pS, void *pObject) const;

// 0x46a5c0 (for every enumeration)
template
Result ReflectEnum<StoragePoint>::write(Stream *pS, void *pObject) const;

// 0x468900 (slots 6 and 8, for every enumeration)
template
String ReflectEnum<StoragePoint>::describe(void *pObject) const;

// 0x46a2f0 (same 0.74: the OmJsonString constructor called, not expanded; see reflect.h)
template
Result ReflectEnum<StoragePoint>::write(OmJson &json, void *pObject) const;

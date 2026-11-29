// randommapgroupmanager.cpp: see randommapgroupmanager.h. Partly
// reconstructed: what Engine::create reaches.
//
// The file runs from 0x621ab0 to 0x622b80, between the player profiles'
// file (to 0x621ab0) and one that starts with a constructor at 0x622b80. Its
// functions lie in the order of their decorated names: the instances of
// std::unordered_map<int, ref_ptr<RandomMapGroupContainer>>'s templates
// (0x621ab0 to 0x621cf0), the constructor (0x621df0), the destructors of the
// map's _Hash (0x621ea0) and list (0x621f00), the map's operator[]
// (0x622060), RandomMapGroupContainer's deleting destructor (0x622150), the
// map's _Check_size and the list's _Unchecked_erase (0x6221d0, 0x622270),
// then the functions with a lower-case name: 0x6222f0, isGroup,
// registerMap, 0x6224d0 and setup.
//
// Not written here:
//   0x621ab0 to 0x621f00,  instances of std::unordered_map's templates
//   0x622060, 0x6221d0,
//   0x622270               (decomp/replaced.tsv lists them)

#include "game/settings/randommapgroupmanager.h"

#include <unordered_map>
#include <vector>

#include "engine/core/refcounted.h"
#include "game/basegame.h"
#include "game/settings/gameoptions.h"
#include "game/settings/mapinfo.h"
#include "keptoutofline.h"

// Defined here.

RandomMapGroupManager *g_randomMapGroupManager;

// 0x621df0
RandomMapGroupManager::RandomMapGroupManager()
{
    setup();
}

// 0x622150 (deleting)
// RandomMapGroupContainer's, of its inline destructor (the header's).
KEPT_OUT_OF_LINE_CALLED(RandomMapGroupContainer::~RandomMapGroupContainer);

// 0x6222f0
bool RandomMapGroupManager::isGroupChosen(ref_ptr<GameOptions> options)
{
    return isGroup(options.pointer->getMapType());
}

// 0x622360
bool RandomMapGroupManager::isGroup(int map) const
{
    switch (map) {
    case 24:
    case 60:
    case 62:
    case 63:
    case 64:
    case 65:
    case 66:
        return true;
    default:
        return false;
    }
}

// 0x6223c0
void RandomMapGroupManager::registerMap(int group, int map)
{
    if (!isGroup(group))
        return;
    RandomMapGroupContainer *container = m_groups[group].pointer;
    if (container == NULL) {
        container = new RandomMapGroupContainer();
        m_groups[group] = container;
    }
    container->m_maps.push_back(map);
}

// The options' content, a counted copy (inline: its flag word is the
// caller's, lever ii).
static __forceinline ref_ptr<const DlcOptions> dlcOptionsOf(const ref_ptr<const DlcOptions> &options)
{
    return options;
}

// 0x6224d0
// 0.963 with the content's counted temporary made
// through dlcOptionsOf, whose returned copy has the executable's flag word,
// lever ii: the calls, their arguments, the tests and the random draw (line
// 280) are the executable's in order; the executable keeps the multiplayer
// test's byte in the frame and pushes it from there (layout only).
int RandomMapGroupManager::chooseMap(ref_ptr<GameOptions> options)
{
    int map = options.pointer->getMapType();
    if (!isGroup(map))
        return 13;
    std::vector<int> choices;
    std::vector<ref_ptr<MapInfo>> installed = dlcOptionsOf(options.pointer->mrefDlcOptions).pointer->getInstalledMaps();
    RandomMapGroupContainer *group = m_groups[map].pointer;
    if (group != NULL) {
        for (int member : group->m_maps) {
            MapInfo *info = getMapInfo(member);
            if (info == NULL)
                continue;
            std::vector<ref_ptr<MapInfo>>::iterator i = installed.begin();
            for (; i != installed.end(); ++i) {
                if (i->pointer->m_id == member)
                    break;
            }
            if (i != installed.end()
                && info->isChoosable(-1, options.pointer->mGameMode, options.pointer->mMultiPlayerKind == 1)
                && !isGroup(member))
                choices.push_back(member);
        }
    }
    map = choices[(unsigned int)debug_rand(__FILE__, __LINE__) % choices.size()]; // :280
    return map;
}

// 0x622760
void RandomMapGroupManager::setup()
{
    registerMap(24, 10);
    registerMap(24, 11);
    registerMap(24, 13);
    registerMap(24, 14);
    registerMap(24, 18);
    registerMap(24, 9);
    registerMap(24, 20);
    registerMap(24, 21);
    registerMap(24, 22);
    registerMap(24, 19);
    registerMap(24, 23);
    registerMap(24, 26);
    registerMap(24, 27);
    registerMap(24, 25);
    registerMap(24, 32);
    registerMap(24, 31);
    registerMap(24, 28);
    registerMap(24, 67);
    registerMap(24, 69);
    registerMap(24, 70);
    registerMap(24, 71);
    registerMap(24, 76);
    registerMap(60, 13);
    registerMap(60, 14);
    registerMap(60, 18);
    registerMap(60, 9);
    registerMap(60, 22);
    registerMap(60, 26);
    registerMap(60, 27);
    registerMap(60, 25);
    registerMap(60, 32);
    registerMap(60, 31);
    registerMap(60, 67);
    registerMap(60, 69);
    registerMap(60, 71);
    registerMap(60, 76);
    registerMap(63, 9);
    registerMap(63, 10);
    registerMap(63, 11);
    registerMap(63, 13);
    registerMap(63, 14);
    registerMap(63, 15);
    registerMap(63, 17);
    registerMap(63, 18);
    registerMap(63, 19);
    registerMap(63, 20);
    registerMap(63, 21);
    registerMap(63, 22);
    registerMap(63, 23);
    registerMap(63, 26);
    registerMap(63, 27);
    registerMap(63, 25);
    registerMap(63, 32);
    registerMap(63, 31);
    registerMap(63, 28);
    registerMap(63, 33);
    registerMap(62, 49);
    registerMap(62, 50);
    registerMap(62, 51);
    registerMap(62, 52);
    registerMap(62, 53);
    registerMap(62, 54);
    registerMap(62, 55);
    registerMap(62, 56);
    registerMap(62, 57);
    registerMap(62, 58);
    registerMap(62, 88);
    registerMap(62, 89);
    registerMap(62, 90);
    registerMap(62, 91);
    registerMap(62, 92);
    registerMap(62, 93);
    registerMap(62, 94);
    registerMap(62, 95);
    registerMap(62, 107);
    registerMap(62, 108);
    registerMap(62, 109);
    registerMap(62, 110);
    registerMap(62, 111);
    registerMap(65, 96);
    registerMap(65, 97);
    registerMap(65, 98);
    registerMap(65, 99);
    registerMap(65, 100);
    registerMap(65, 101);
    registerMap(65, 102);
    registerMap(65, 103);
    registerMap(65, 104);
    registerMap(65, 105);
    registerMap(65, 106);
    registerMap(65, 117);
    registerMap(65, 118);
    registerMap(65, 119);
    registerMap(65, 120);
    registerMap(65, 121);
}

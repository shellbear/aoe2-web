// worldplayerfactory.cpp: the factories of the players (worldplayerfactory.h).
// Reconstructed: their registration, which Engine::createTypes calls last
// (after the reflection's registrations, which this is not), the new
// players' and the saved players' factories, and the reading of a saved
// player (0x758030, the unit's last function, in front of
// game/world/worldplayergaia.cpp's 0x7581f0).
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it holds from about 0x755af0 the instances of the map of factories, the
// registration of each factory (0x755df0 to 0x756270, in the order of the
// decorated names: Computer, Gaia, HumanOrCoop, ScenarioEditorPhantom), the
// instances of std::make_shared and std::static_pointer_cast they use, and
// the factories' functions (0x756c00 to 0x757ca0), not reconstructed yet;
// the registration of them all lies at 0x7571d0. The map's static
// initialiser is in the initialisers' part of the executable (0x424632).

#include "game/world.h"
#include "game/world/worldplayerfactory.h"

#include <map>
#include <memory>
#include <utility>

#include "engine/core/errors.h"
#include "engine/serialize/streamserializer.h"
#include "game/world/worldplayercomputer.h"
#include "game/world/worldplayergaia.h"
#include "game/world/worldplayerhumanorcoop.h"
#include "game/world/worldplayerscenarioeditorphantom.h"

// 0x424610 (static initialiser 474)
// The factories by the kind of player they make (0xaf4f30): 0 the scenario
// editor's phantom, 1 a human (or co-op) player, 2 Gaia, 3 the computer.
static std::map<int, std::shared_ptr<WorldPlayerFactoryBase> > s_factories;

// Registers the factory of the players T under `type`. A function template:
// one instance per kind.
template <class T>
void registerWorldPlayerFactory(int type)
{
    std::shared_ptr<WorldPlayerFactoryT<T> > factory = std::make_shared<WorldPlayerFactoryT<T> >(type);
    std::shared_ptr<WorldPlayerFactoryBase> base = std::static_pointer_cast<WorldPlayerFactoryBase>(factory);
    s_factories.insert(std::make_pair(type, std::move(base)));
}

// 0x755df0
template
void registerWorldPlayerFactory<WorldPlayerComputer>(int type);

// 0x755f70
template
void registerWorldPlayerFactory<WorldPlayerGaia>(int type);

// 0x7560f0
template
void registerWorldPlayerFactory<WorldPlayerHumanOrCoop>(int type);

// 0x756270
template
void registerWorldPlayerFactory<WorldPlayerScenarioEditorPhantom>(int type);

template <class T>
std::shared_ptr<WorldPlayer> WorldPlayerFactoryT<T>::create(World *world, const WorldPlayerSettings &settings)
{
    return std::make_shared<T>(world, settings);
}

// 0x756c00
template
std::shared_ptr<WorldPlayer> WorldPlayerFactoryT<WorldPlayerComputer>::create(World *world, const WorldPlayerSettings &settings);

// 0x756cf0
template
std::shared_ptr<WorldPlayer> WorldPlayerFactoryT<WorldPlayerGaia>::create(World *world, const WorldPlayerSettings &settings);

// 0x756de0
template
std::shared_ptr<WorldPlayer> WorldPlayerFactoryT<WorldPlayerHumanOrCoop>::create(World *world, const WorldPlayerSettings &settings);

// 0x756ed0
template
std::shared_ptr<WorldPlayer> WorldPlayerFactoryT<WorldPlayerScenarioEditorPhantom>::create(World *world, const WorldPlayerSettings &settings);

// 0x756fc0
std::shared_ptr<WorldPlayer> createWorldPlayer(World *world, const WorldPlayerSettings &settings)
{
    WorldPlayerFactoryBase *factory = NULL;
    FatalOnFailure(getWorldPlayerFactory(settings.m_type, &factory));
    return factory->create(world, settings);
}

// What the factories' slot 0 checks (as the other files' RESULT_CHECK).
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

template <class T>
Result WorldPlayerFactoryT<T>::load(Stream *stream, std::shared_ptr<WorldPlayer> *player, World *world,
                                    WorldPlayerIndexIncludingGaia index)
{
    Result result;
    world->m_players[index.m_value] = std::make_shared<T>(&result, stream, world, index);
    RESULT_CHECK(result);
    std::shared_ptr<WorldPlayer> loaded = world->m_players[index.m_value];
    RESULT_CHECK(loaded->loadObjects(stream));
    return Result();
}

// 0x7571f0
template
Result WorldPlayerFactoryT<WorldPlayerComputer>::load(Stream *stream, std::shared_ptr<WorldPlayer> *player,
                                                      World *world, WorldPlayerIndexIncludingGaia index);

// 0x757580
template
Result WorldPlayerFactoryT<WorldPlayerGaia>::load(Stream *stream, std::shared_ptr<WorldPlayer> *player,
                                                  World *world, WorldPlayerIndexIncludingGaia index);

// 0x757910
template
Result WorldPlayerFactoryT<WorldPlayerHumanOrCoop>::load(Stream *stream, std::shared_ptr<WorldPlayer> *player,
                                                         World *world, WorldPlayerIndexIncludingGaia index);

// 0x757ca0
template
Result WorldPlayerFactoryT<WorldPlayerScenarioEditorPhantom>::load(Stream *stream,
                                                                   std::shared_ptr<WorldPlayer> *player,
                                                                   World *world,
                                                                   WorldPlayerIndexIncludingGaia index);

// 0x7570e0
Result getWorldPlayerFactory(int type, WorldPlayerFactoryBase **factory)
{
    std::map<int, std::shared_ptr<WorldPlayerFactoryBase> >::iterator found = s_factories.find(type);
    if (found != s_factories.end()) {
        *factory = found->second.get();
        return Result();
    }
    *factory = NULL;
    return Result(0, "", 0, "InvalidPlayerType: %d", type);
}

// 0x7571d0
void registerWorldPlayerFactories()
{
    registerWorldPlayerFactory<WorldPlayerGaia>(2);
    registerWorldPlayerFactory<WorldPlayerComputer>(3);
    registerWorldPlayerFactory<WorldPlayerHumanOrCoop>(1);
    registerWorldPlayerFactory<WorldPlayerScenarioEditorPhantom>(0);
}

// 0x758030
Result readWorldPlayer(Stream *stream, std::shared_ptr<WorldPlayer> *player, BaseWorld *world,
                       WorldPlayerIndexIncludingGaia index)
{
    int type;
    // Read as an unsigned byte (the executable calls the <unsigned char, int>
    // instance 0x613d00; callscan).
    RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "& type", stream, &type));
    WorldPlayerFactoryBase *factory = NULL;
    RESULT_CHECK(getWorldPlayerFactory(type, &factory));
    return factory->load(stream, player, static_cast<World *>(world), index);
}

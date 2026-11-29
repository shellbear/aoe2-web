// worldplayerfactory.h: the factories that make the players of a world, one
// per kind of player.
//
// Original path: not known; game/world/worldplayerfactory.h is provisional
// (the Definitive Edition has Game/World/WorldPlayerFactory.cpp). The class
// names are from RTTI (WorldPlayerFactoryBase, WorldPlayerFactoryT<T> for
// WorldPlayerGaia, WorldPlayerComputer, WorldPlayerHumanOrCoop and
// WorldPlayerScenarioEditorPhantom). Only what the registration uses is
// declared: the rest is not reconstructed yet.

#pragma once

#include <memory>

#include "engine/reflect/pending.h"
#include "engine/result.h"

class BaseWorld;
class Stream;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;
class World;
class WorldPlayer;
struct WorldPlayerSettings;
class WorldPlayerGaia;
class WorldPlayerComputer;
class WorldPlayerHumanOrCoop;
class WorldPlayerScenarioEditorPhantom;

class WorldPlayerFactoryBase {
public:
    // Slot 0: a player of a saved game made from the stream (T's
    // constructor from a stream, std::make_shared) into the world's
    // players at its index, then the rest of it read (its slot 23). The
    // shared pointer passed is not used. Slot 1: a new player of the
    // settings of a new game (std::make_shared<T>).
    virtual Result load(Stream *stream, std::shared_ptr<WorldPlayer> *player, World *world,
                        WorldPlayerIndexIncludingGaia index) = 0;     // slot 0
    virtual std::shared_ptr<WorldPlayer> create(World *world, const WorldPlayerSettings &settings) = 0; // slot 1
};

template <class T>
class WorldPlayerFactoryT : public WorldPlayerFactoryBase {
public:
    WorldPlayerFactoryT(int type) : m_type(type) {}

    Result load(Stream *stream, std::shared_ptr<WorldPlayer> *player, World *world,
                WorldPlayerIndexIncludingGaia index) override;  // 0x757580 for WorldPlayerGaia
    std::shared_ptr<WorldPlayer> create(World *world, const WorldPlayerSettings &settings) override; // 0x756cf0 for WorldPlayerGaia

    int m_type;                     // +0x4, the kind of player it makes
};

// 0x7570e0: the factory of a kind of player; "InvalidPlayerType: %d" for a
// kind without one (and no factory).
Result getWorldPlayerFactory(int type, WorldPlayerFactoryBase **factory);
// 0x756fc0: a new player of the settings, made by the factory of its kind
// (a failure to find one ends the program).
std::shared_ptr<WorldPlayer> createWorldPlayer(World *world, const WorldPlayerSettings &settings);

// 0x758030 (__cdecl): a player of a saved game: its kind (a byte), then
// its factory's load (slot 0) into the world's players at the index;
// "InvalidPlayerType: %d" for a kind without a factory. The name is ours
// (the Definitive Edition's code for it lies in WorldPlayerFactory.cpp).
Result readWorldPlayer(Stream *stream, std::shared_ptr<WorldPlayer> *player, BaseWorld *world,
                       WorldPlayerIndexIncludingGaia index);

// Registers the factory of each kind of player (0x7571d0).
void registerWorldPlayerFactories();

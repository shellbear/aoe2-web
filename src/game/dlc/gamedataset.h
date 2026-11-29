// gamedataset.h: the game's data sets. A data set is one state of the game's
// data: its data file (.dat), the folder of its graphics, the names of its
// AI's files, its tech tree, its icon and music, and the packages that sell it.
// The game has two (game/dlc/gameversionmanager.cpp makes them): The
// Conquerors' and the expansions'. Each puts itself in the tree of data sets
// by its number when it is made.
//
// Original path: game/dlc/gamedataset.cpp is the path its checks pass
// (0x5d67b0); the header's name is assumed from it. The class name
// GameDataSet is from RTTI; every other name is ours. Partly reconstructed
// (gamedataset.cpp says what is left).

#pragma once

#include <stddef.h>
#include <string.h>

#include <array>
#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/steam/steamapp.h"
#include "game/dlc/dlcpackage.h"

class LimitedCivPool;
class ModPackage;
namespace ui {
class Drawable;
}

// The names a data set gives the files of three kinds (the AI's scripts and
// personalities and the game's data: ".ai", ".per", ".dat"), and for each
// the other names it accepts (".ai" and ".per" for the expansions' ".ai2" and
// ".per2"). The class name is not known; 0x30 bytes. Its constructor and
// destructor are inline (0x5d5b40 is a copy of the destructor kept out of
// line for the unwinding of GameDataSet's constructor): the constructor makes
// the lists, then clears the names.
class DataSetFileExtensions {
public:
    enum Kind {
        AI_SCRIPT = 0,
        AI_PERSONALITY = 1,
        DATA = 2,
    };

    DataSetFileExtensions() { memset(m_names, 0, sizeof(m_names)); }

    // Adds another name a kind accepts (0x5d6ba0).
    void addExtension(int kind, const char *extension);
    // Sets a kind's name (0x5d6fb0).
    void defineExtension(int kind, const char *extension);
    // A kind's name (its code is 0x472020: the linker folded it with
    // FontManager::GetFont, which is the same code).
    const char *getExtension(int kind) const;
    // The other names a kind accepts (0x5d6cb0).
    const std::vector<const char *> &getAlternatives(int kind) const;
    // 0x5d6be0: every name a kind accepts: the other names, then its own
    // name (when it has one; the others are inserted in front of it).
    std::vector<const char *> getAllExtensions(int kind) const;

    const char *m_names[3];                             // +0x0
    // std::arrays, not arrays: the copy kept out of line of each one's
    // destructor lies in front of the class's (0x5d5aa0, 0x5d5af0).
    std::array<std::vector<const char *>, 3> m_alternatives;    // +0xc
};

class GameDataSet : public RefCounted {
public:
    // 0x5d5890. Puts the data set in the tree of data sets and loads its
    // icon.
    GameDataSet(int id, const char *dataFile, const char *dataFolder, const char *description,
                const FilePath &icon, const DataSetFileExtensions &extensions, int lastMapSize,
                const char *spriteEditsFile, const char *aiGame, const char *randomMapList, int unk11,
                const char *introMovie, int terrainTableSize);
    // Takes the data set out of the tree. Slot 1 (0x5d5d50 deleting).
    virtual ~GameDataSet();

    // 0x5d5d80: takes a mod that replaces the data set's data file; false
    // when it has it already (or for none).
    bool AddMod(ModPackage *mod);
    // 0x5d5e90: the data set's icon with the overlay of its subscription
    // state (makeIconWithOverlay). The name is ours, chosen to sort between
    // AddMod and GetDataFileChecksum.
    ref_ptr<ui::Drawable> GetDLCIcon(int markUninstalled, int markBonus);
    // 0x5d5f20: the CRC-32 of the data set's data file, computed the first
    // time it is asked for; a failure to read the file ends the program.
    unsigned int GetDataFileChecksum();
    // 0x5d5e20: what one of the data set's packages says of a civilization of
    // a number, null for none.
    DlcPackageCivilization *findCivilization(int id);
    // 0x5d6090: the civilizations the packages whose subscription state is
    // at least `minimum` bring (Gaia left out), sorted by their names in the
    // player's language; one a package shares with another is there twice.
    std::vector<ref_ptr<Civilization>> GetCivilizations(int minimum);
    // 0x5d6460 (not reconstructed yet): the civilizations of its packages a
    // player with these packages may play, sorted as GetCivilizations
    // sorts them: those of the packages the player has, and with a pool,
    // those the pool offers. The launch's list of a player's
    // civilizations asks it (launchlevel.cpp).
    std::vector<ref_ptr<Civilization>> GetCivilizationsOf(const std::vector<ref_ptr<DlcPackage>> &packages,
                                                          LimitedCivPool *pool);
    // 0x5d61c0: the packages of the data set whose subscription state is at
    // least `minimum` (the player's profiles ask for 3).
    std::vector<ref_ptr<DlcPackage>> GetPackages(int minimum);
    // 0x5d62c0: the data sets whose subscription state is at least
    // `minimum` (the name is ours, chosen to sort between GetPackages and
    // GetSubscriptionState).
    static std::vector<ref_ptr<GameDataSet>> GetSubscribed(int minimum);
    // 0x5d63a0: one of the mods that replace its data file, by its index
    // (the setup's tabs list them). The name is ours.
    ModPackage *GetMod(int index);
    // 0x5d65e0: the highest of the subscription states of its packages'
    // Steam applications (DlcPackage::GetSubscriptionState).
    SteamApp::SubscriptionState GetSubscriptionState();
    // 0x5d63e0: the number of the civilizations its packages bring, one a
    // package shares with another counted twice.
    int GetCivilizationCount();
    // 0x5d67b0: one of GetCivilizations(minimum) at random (the game's
    // random numbers).
    Civilization *RandomCivilization(int minimum);
    // 0x5d69b0: takes a mod out of every data set's mods (the mods'
    // manager, when one goes). The name is ours, chosen to sort behind
    // RemoveAll.
    static void RemoveMod(ModPackage *mod);
    // 0x5d6ae0: adds a number to the sorted list m_compatiblePackages (the expansions'
    // data set lists 0 to 6, the numbers of the seven packages).
    void addCompatiblePackage(int id);
    // 0x5d6df0: a file of the data set's folder (in the DRS storage point),
    // when it is there.
    Result findFile(const String &name, FilePath *path) const;
    // 0x5d6a40: whether a civilization is one of GetCivilizations(minimum).
    bool hasCivilization(const Civilization *civilization, int minimum) const;
    // 0x5d6cd0: whether a number is in that list (the game options give a
    // single player game spectators when the number 2 is).
    bool hasCompatiblePackage(int id) const;
    // 0x5d6d50: whether one of the packages whose subscription state is at
    // least 3 lists a number in its own sorted list (DlcPackage's m_width,
    // through 0x5d3e70); the game options ask it for the modes 10 and 11
    // (passing 0 and 2).
    bool hasGameMode(int value) const;

    // The music's setters, inline: the binary copies each path from the
    // temporary it is given (String::operator=(const String &)).
    void setVictoryMusic(const FilePath &value) { m_endMusic[0] = value; }
    void setSecondVictoryMusic(const FilePath &value) { m_endMusic[1] = value; }
    void setDefeatMusic(const FilePath &value) { m_endMusic[2] = value; }

    int m_id;                                   // +0x8, its number in the tree
    const char *m_dataFile;                     // +0xc, in the storage point DAT
    unsigned int m_dataFileChecksum;            // +0x10, 0 until computed (0x5d5f20)
    const char *m_dataFolder;                   // +0x14
    const char *m_description;                  // +0x18, the key of its text
    DataSetFileExtensions m_extensions;         // +0x1c
    ref_ptr<ui::Drawable> m_icon;               // +0x4c
    int m_largestMapSize;                               // +0x50, 5 and 6
    const char *m_spriteEditsFile;              // +0x54, "tr_spred.txt": the sprites' edits (BaseWorld::initSprites)
    const char *m_aiGame;                       // +0x58, the symbol of the game for the AI's scripts
    const char *m_randomMapList;                // +0x5c
    const char *unk_0x60;                       // +0x60, "AOEIIHD_x2" for both
    int unk_0x64;                               // +0x64, 500 for both
    std::vector<int> m_compatiblePackages;                  // +0x68, sorted
    // +0x74: the music of a victory ("won1.mp3", "won2.mp3") and of a
    // defeat ("lost.mp3").
    std::array<FilePath, 3> m_endMusic;
    std::vector<ModPackage *> m_mods;          // +0xa4, the mods that replace its data file
    int m_terrainTableSize;                               // +0xb0, 42 and 100
    IntrusiveTreeLink m_link;                   // +0xb4, in g_dataSets
    char unk_0xc4[0x10];                        // +0xc4, not set by the constructor
    // +0xd4, its packages (each puts itself in the list of its data set).
    IntrusiveList<DlcPackage, &DlcPackage::m_dataSetLink> m_packages;
};

// The order of the tree of data sets: by their number.
struct GameDataSetOrder {
    int operator()(const GameDataSet &dataSet, const GameDataSet &other) const
    {
        return dataSet.m_id - other.m_id;
    }
    int operator()(const GameDataSet &dataSet, const int &id) const { return dataSet.m_id - id; }
};

// 0x5d6fc0: an icon with the overlay of a subscription state: nothing (the
// null drawable) for hidden content; a bonus content's overlay (installed or
// not) when markBonus is 1; else, when markUninstalled is 1, the overlay of
// owned content that is not installed, or an empty one for content not
// owned; the icon itself otherwise. The name is ours.
ref_ptr<ui::Drawable> makeIconWithOverlay(ref_ptr<ui::Drawable> icon, int state, int markUninstalled, int markBonus);

// The data sets by their number (0xaf266c; the static initialiser 296).
extern IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder> g_dataSets;
// Its Find by a number is instantiated in DlcOptions' file (0x5d0fc0), not
// in the files that call it.
extern template GameDataSet *IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::Find<int>(
    const int &key);

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(DataSetFileExtensions) == 0x30, "");
static_assert(offsetof(DataSetFileExtensions, m_alternatives) == 0xc, "");
static_assert(offsetof(GameDataSet, m_id) == 0x8, "");
static_assert(offsetof(GameDataSet, m_dataFileChecksum) == 0x10, "");
static_assert(offsetof(GameDataSet, m_extensions) == 0x1c, "");
static_assert(offsetof(GameDataSet, m_icon) == 0x4c, "");
static_assert(offsetof(GameDataSet, m_compatiblePackages) == 0x68, "");
static_assert(offsetof(GameDataSet, m_endMusic) == 0x74, "");
static_assert(offsetof(GameDataSet, m_mods) == 0xa4, "");
static_assert(offsetof(GameDataSet, m_terrainTableSize) == 0xb0, "");
static_assert(offsetof(GameDataSet, m_link) == 0xb4, "");
static_assert(offsetof(GameDataSet, m_packages) == 0xd4, "");
static_assert(sizeof(GameDataSet) == 0xdc, "");
#endif

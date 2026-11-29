// randommapscriptcontrollerbase.h: what makes a random map from its script
// (RGE_RMM_Script_Controller, by RTTI): a module of the random map's making
// that reads the map's .rms file, makes the modules the script asks for (the
// lands, the elevation, the cliffs, the terrains, the shallows, the objects)
// and runs them, in the order of their priorities (RGE_Random_Map_Module's
// slot 1). TRIBE_Map's slot 11 makes one on its stack for each map.
//
// Original path: game/randommap/randommapscriptcontrollerbase.cpp, the path
// the file's checks pass (0x5f9500 and on). The header's name is assumed.
// The class name is from RTTI (vtable 0x9cb6b8); every other name is ours.
// Reconstructed (see the .cpp): the making of the map, the reading of the
// script's files and words, the tree of words, the commands and the dump.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/result.h"
#include "game/randommap/rmm_base.h"
#include "game/randommap/rmm_clif.h"
#include "game/randommap/rmm_elev.h"
#include "game/randommap/rmm_land.h"
#include "game/randommap/rmm_obj.h"
#include "game/randommap/rmm_shal.h"
#include "game/randommap/rmm_terr.h"

class BaseWorld;
class PlayerMapInfo;
class TFile;

// A word the script knows (class not known), 0x78 bytes, calloc'ed: a
// command or a name the script defines. They are kept sorted by their text
// (addName makes a list along the right links; 0x5fde60 balances it into a
// tree), the greater text on the left.
struct RMM_Script_Name {
    char m_name[100];                   // +0x0
    unsigned char m_kind;               // +0x64, 0 for a command (slot 5's)
    int m_id;                           // +0x68, the command's number
    // +0x6c: the kinds of the (at most four) arguments that follow it, the
    // first 0 ending them: 1 a text, 2 a number, 3 a name the script
    // defined (a constant: a terrain, an object), 4 a label (`if`), 5 a
    // file name (in quotes, perhaps of several words), 6 a number that may
    // be left out (processCommand, 0x5f9ee0).
    unsigned char m_argumentKinds[4];
    RMM_Script_Name *m_left;            // +0x70
    RMM_Script_Name *m_right;           // +0x74
};

// 0x40020 bytes: TRIBE_Map's slot 11 clears that much on its stack for one.
// Slot 0 is the deleting destructor (0x5f90f0).
class RGE_RMM_Script_Controller : public RGE_Random_Map_Module {
public:
    // 0x5f8f10: a controller of a script, no module yet and nothing read.
    RGE_RMM_Script_Controller(const FilePath &scriptFile);
    // 0x5f9040: the names' tree freed, then the members'.
    ~RGE_RMM_Script_Controller() override;
    String getName() override;          // 0x5fe4b0
    // Slot 3, 0x5fc410: the settings the script made written to the sync
    // log (channel 13), when it logs the map; called with the data set's
    // list of random maps (its +0x5c), which it does not read.
    virtual void logSettings(const char *randomMapList);
    // Slot 4, 0x5fba60: the players' lands placed (each team's together)
    // on a ring inside the lands' walls, in an order drawn at random; the
    // pathing system is told each start. `teams` holds each player's team
    // (prepareModules); always true.
    virtual bool doPlayerPositioning(int *teams, int teamCount);
    // Slot 5, 0x5ff4f0: the script's commands (96 of them), balanced into a
    // tree.
    virtual void addCommands();
    // Slots 6 to 12: what a command of each section sets, after
    // processCommand read its arguments; each returns 1. A command of
    // another section is logged ("not valid in this frame of reference");
    // in the sections that make things, the settings of the thing made
    // last are set between { and }.
    virtual bool readPlayerSetup(RMM_Script_Name *command);          // slot 6, 0x5fb970
    virtual bool readLandGeneration(RMM_Script_Name *command);       // slot 7, 0x5fab10
    virtual bool readTerrainGeneration(RMM_Script_Name *command);    // slot 8, 0x5fc120
    virtual bool readCliffGeneration(RMM_Script_Name *command);      // slot 9, 0x5f9df0
    virtual bool readObjectsGeneration(RMM_Script_Name *command);    // slot 10, 0x5fb3b0
    virtual bool readConnectionGeneration(RMM_Script_Name *command); // slot 11, 0x5fbed0
    virtual bool readElevationGeneration(RMM_Script_Name *command);  // slot 12, 0x5fa830
    // Slot 13, 0x5fe410: every module's settings cleared, the cliffs'
    // given their defaults.
    virtual void resetSettings();
    // Slot 14, 0x5ff430: a land (`index`) for a player (none for 0): the
    // objects' land of the player, and the land's defaults (all the map,
    // its base 3 tiles, its zone the player's number, its clumpiness 8, its
    // border's fade 20).
    virtual void addPlayerLand(int index, WorldPlayerIndexIncludingGaia player);

    // 0x5fdf00: reads the definitions (random_map.def) and the script,
    // makes the modules the script asks for (the terrains make the objects
    // run too, the lands both) and runs them for the players; the names the
    // script defined are freed after.
    Result generate(const ref_ptr<PlayerMapInfo> &players);
    // 0x5fea10: finds a script of the content by its name and reads it
    // (openScript); `custom` for a script that is not one of the game's maps.
    Result loadScript(const char *name, bool custom);
    // 0x5fe520: reads a script's file, unless it was read already: each
    // word the script knows, with what follows it (processCommand). A
    // failure of a command is logged, not returned.
    Result openScript(const FilePath &path, bool custom);
    // 0x5fef90: the next word of a file the script knows (a word read before
    // and kept, else the next one read; none for a word it does not know);
    // false at the file's end.
    bool readToken(TFile *file, unsigned int *line, RMM_Script_Name **token);
    // 0x5f9490: compares a word's text with a text (1 when the word's is
    // the greater, -1 when it is the smaller, 0 when they are the same or one
    // is missing); a byte at a time, as signed chars. It does not use the
    // controller.
    int compareNames(const char *name, const char *text);
    // 0x5fde10: the word of a text, or NULL.
    RMM_Script_Name *findName(const char *text);
    // 0x5f9330: adds a word (none for no text) in its place in the list.
    void addName(const char *name, unsigned char kind, int id, unsigned char kind0, unsigned char kind1,
                 unsigned char kind2, unsigned char kind3);
    // 0x5ffd50: defines a name (none for no text) in the tree; a name that
    // is there already is logged and left out (and its node not freed).
    void defineName(const char *name, unsigned char kind, int id, unsigned char kind0, unsigned char kind1,
                    unsigned char kind2, unsigned char kind3);
    // 0x5f92f0: adds a command by the text of a number (the game's
    // language's: the script's words are translated).
    void addCommand(int textId, int id, unsigned char kind0, unsigned char kind1, unsigned char kind2,
                    unsigned char kind3);
    // 0x5fde60: balances a list of `count` words along its links (the right
    // ones when `right`) into a tree; its root. It does not use the
    // controller.
    RMM_Script_Name *balanceNames(RMM_Script_Name *list, int count, bool right);
    // 0x5f9ee0: what a command does: its arguments read (by their kinds),
    // then, unless a comment, an `if` branch or a `percent_chance` that does
    // not hold leaves it out, its effect (the conditionals and random blocks
    // themselves, names defined, sections begun, braces, comments, the AI's
    // map type, other scripts read), or the section's slot. A failure names
    // what went wrong; a command left out reads what it can.
    Result processCommand(TFile *file, unsigned int *line, RMM_Script_Name *command);
    // 0x5f93d0: the arguments of the last command forgotten.
    void clearArguments();
    // 0x5fec20: a name the script defined (a constant), or a label of an
    // `if` (NULL when not defined); false for a command, which is read again
    // next (as for the others below). `word` is the text read.
    bool readConstant(TFile *file, unsigned int *line, RMM_Script_Name **name, String *word);
    // 0x5fed00: a file name, in quotes (perhaps of several words) or one
    // word.
    bool readFileName(TFile *file, unsigned int *line, char *name);
    // 0x5ff0e0: a number (atoi of the word).
    bool readNumber(TFile *file, unsigned int *line, int *number);
    // 0x5ff200: a text (the word).
    bool readText(TFile *file, unsigned int *line, char *text);
    // 0x5ff330: a section begins (its command's number); the sections that
    // make things are turned on, with none made yet.
    void beginSection(int section);
    // 0x5f9500: what the script set made ready for the modules, once it is
    // read: the players' teams and places (slot 4), the lands' places, the
    // lands handed to the objects, the cliffs, the terrains' and the
    // elevation's hot spots, the sizes scaled, the connections' places.
    void prepareModules();
    // 0x5f9440: frees a tree of names and its branches, and forgets it.
    void freeNames(RMM_Script_Name **tree);

    FilePath m_scriptFile;                          // +0x38
    ref_ptr<PlayerMapInfo> m_players;               // +0x48
    BaseWorld *m_world;                             // +0x4c, the game's world (generate)
    RGE_RMM_Elevation_Generator *m_elevation;       // +0x50
    RGE_RMM_Shallows_Generator *m_shallows;         // +0x54
    RGE_RMM_Terrain_Generator *m_terrain;           // +0x58
    RGE_RMM_Object_Generator *m_objects;            // +0x5c
    RGE_RMM_Cliffs_Generator *m_cliffs;             // +0x60
    RGE_RMM_Land_Generator *m_lands;                // +0x64
    // +0x68 to +0x3d888: what the script sets for each module, copied into
    // the module when it is made.
    RMM_Elevation_Info m_elevationInfo;             // +0x68
    RMM_Shallows_Info m_shallowsInfo;               // +0xfe8
    RMM_Terrain_Info m_terrainInfo;                 // +0x3a850
    RMM_Cliffs_Info m_cliffsInfo;                   // +0x3bf8c
    RMM_Land_Info m_landInfo;                       // +0x3c450
    // +0x3d888 to +0x3d88d: which modules the script asks for.
    bool m_useElevation;                            // +0x3d888
    bool m_useShallows;                             // +0x3d889
    bool m_useTerrain;                              // +0x3d88a
    bool m_useObjects;                              // +0x3d88b
    bool m_useCliffs;                               // +0x3d88c
    bool m_useLands;                                // +0x3d88d
    RMM_Script_Name *m_names;                       // +0x3d890
    RMM_Script_Name *m_pendingToken;                // +0x3d894, a word read and not handed out yet
    // +0x3d898: the section the commands read now (the command that opened
    // it: 11 <PLAYER_SETUP>, 17 <LAND_GENERATION>, 34 <CLIFF_GENERATION>, 42
    // <TERRAIN_GENERATION>, 47 <OBJECTS_GENERATION>, 62
    // <CONNECTION_GENERATION>, 79 <ELEVATION_GENERATION>), -1 before any.
    int m_section;
    int m_commentDepth;                             // +0x3d89c, the comments open
    int m_inBraces;                                 // +0x3d8a0, 1 between { and }
    // +0x3d8a4: the state of each `if` open (the first, the script's own,
    // 2): 1 while no branch has held yet, 2 in the branch that holds, 3
    // after it (and in an `if` inside a branch that does not hold).
    int m_ifStates[100];
    int m_ifDepth;                                  // +0x3da34
    std::vector<FilePath> m_openedScripts;          // +0x3da38, the files read (each once)
    // +0x3da44 to +0x3dd67: the `start_random` blocks open (at most 99), the
    // percent left to draw in each, and each one's state: 1 while no
    // `percent_chance` has been chosen yet, 2 in the one chosen, 3 after it.
    unsigned char m_randomDepth;                    // +0x3da44
    int m_randomPercent[100];                       // +0x3da48
    int m_randomStates[100];                        // +0x3dbd8
    // +0x3dd68: the lands the current `create_land` or
    // `create_player_lands` made, the first and the last (-1 before any).
    int m_firstLand;                                // +0x3dd68
    int m_lastLand;                                 // +0x3dd6c
    bool m_playerLands;                             // +0x3dd70, create_player_lands
    bool m_singleLand;                              // +0x3dd71, create_land
    int m_landPlacementDistance[99];                // +0x3dd74, min_placement_distance, -1 for none
    int m_currentTerrain;                           // +0x3df00, the last create_terrain
    // +0x3df04: each terrain's scaling, 1 by the map's size, 2 by its
    // number of players.
    unsigned char m_terrainScaling[100];
    int m_firstElevation;                           // +0x3df68, of the last create_elevation
    int m_lastElevation;                            // +0x3df6c
    int m_elevationScaling[99];                     // +0x3df70, as the terrains'
    int m_currentObject;                            // +0x3e0fc, the last create_object
    int m_currentConnection;                        // +0x3e100, the last create_connect_*
    int m_connectionKinds[99];                      // +0x3e104, the command that made each
    // +0x3e290: the arguments of the command read last (processCommand),
    // by their place: numbers, texts and names.
    int m_numbers[4];                               // +0x3e290
    char m_texts[4][100];                           // +0x3e2a0
    RMM_Script_Name *m_constants[4];                   // +0x3e430
    RMM_Object_Info m_objectInfo;                   // +0x3e440
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RMM_Script_Name) == 0x78, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_scriptFile) == 0x38, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_lands) == 0x64, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_useElevation) == 0x3d888, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_names) == 0x3d890, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_ifStates) == 0x3d8a4, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_ifDepth) == 0x3da34, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_randomDepth) == 0x3da44, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_firstLand) == 0x3dd68, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_landPlacementDistance) == 0x3dd74, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_currentTerrain) == 0x3df00, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_firstElevation) == 0x3df68, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_currentObject) == 0x3e0fc, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_numbers) == 0x3e290, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_texts) == 0x3e2a0, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_constants) == 0x3e430, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_shallowsInfo) == 0xfe8, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_terrainInfo) == 0x3a850, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_cliffsInfo) == 0x3bf8c, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_landInfo) == 0x3c450, "");
static_assert(offsetof(RGE_RMM_Script_Controller, m_objectInfo) == 0x3e440, "");
static_assert(sizeof(RGE_RMM_Script_Controller) == 0x40020, "");
#endif

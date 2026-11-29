// techtree.h: the technologies of the game's data (the Definitive Edition's
// world's "tech_tree", whose entries the players' trees point at): a table
// of records read from the data file, one for each technology.
//
// Original path: not known; techtree.cpp is provisional. The class has no
// virtual function, so no RTTI: its name and every member name are ours, the
// records' after the data file's fields in the community's description of its
// format. Partly reconstructed: the reading constructor and the destructor,
// and a player's table of the technologies' states (PlayerTechTree): its
// constructor and destructor, the enabling and disabling, the state, the
// age and its name's number, the effects' changes of a cost and a time, and
// the save and its reading constructor. Its first states (0x84cc80) and the
// researching (0x84d300, 0x84dee0) are declared only.

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "engine/result.h"

class Stream;
class World;
class WorldPlayer;

// A technology: 0x54 bytes of plain data in a calloc'd table (nothing is
// constructed or destroyed in it: its help text's String stays as the
// table's zeroes leave it until the reading sets the number).
struct Tech {
    char *m_name;                   // +0x0, calloc'd, null for none
    short m_requiredTechs[6];       // +0x4 (4 before version 9.72)
    short m_requiredTechCount;      // +0x10
    short m_civilization;           // +0x12 (from version 10.22; else -1)
    short m_fullTechMode;           // +0x14 (from version 10.77; else 0)
    short m_costTypes[3];           // +0x16
    short m_costAmounts[3];         // +0x1c
    unsigned char m_costPaid[3];    // +0x22
    short m_researchTime;           // +0x26
    short m_effectId;               // +0x28
    short m_type;                   // +0x2a
    short m_iconId;                 // +0x2c
    unsigned char m_buttonId;       // +0x2e
    short m_researchLocation;       // +0x30
    short m_nameId;                 // +0x32, the text of its name
    short m_descriptionId;          // +0x34
    LocalizedString m_help;         // +0x38, by its number
    int m_techTreeId;               // +0x4c
    int m_hotkey;                   // +0x50
};

// 0xc bytes, at World's +0x204.
class TechTree {
public:
    // 0x84be30: the table from the data file, for a world; the first failure
    // goes to `result`.
    TechTree(Result *result, Stream *stream, World *world);
    // 0x84cad0: frees the names and the table.
    ~TechTree();
    // 0x84d5f0: applies a technology's effect (if it has one) to a player;
    // whether the technology is one of the tree's (its last, one past the
    // count, too: the executable's test).
    bool applyTech(short tech, WorldPlayer *player);
    // 0x84da30: a technology's help text (a copy; the number is not
    // tested).
    LocalizedString getHelp(short tech);
    // 0x84daf0, 0x84db50: a technology's number in the tech tree screen
    // and its hot key (-1 out of range).
    int getTechTreeId(short tech);
    int getHotkey(short tech);
    // 0x84db80: the frame of a technology's icon (-1 out of range).
    int getIconId(short tech);
    // 0x84dbe0: a technology's name in the data ("" out of range).
    const char *getName(short tech);
    // 0x84dd00: the number of a technology's name (-1 out of range).
    short getNameId(short tech);
    // 0x84e870: the three costs of a technology as the data give them (the
    // types, -1 for none or for an amount below 1, and the amounts); the
    // help texts' (game/ui/helptext.cpp).
    void getTechCost(short tech, short *type1, short *amount1, short *type2, short *amount2, short *type3,
                     short *amount3);

    Tech *m_techs;                  // +0x0, calloc'd
    short m_count;                  // +0x4
    World *m_world;                 // +0x8
};

// A player's state of a technology: 0x10 bytes in a calloc'd table.
struct PlayerTech {
    float m_progress;               // +0x0, the research time spent
    short m_state;                  // +0x4: -1 disabled, 0 not available yet,
                                    // 1 available, 3 researched
    short m_costModifiers[3];       // +0x6, added to the costs (the effects' 101)
    short m_timeModifier;           // +0xc, added to the time (the effects' 103)
    short unk_0xe;                  // +0xe
};

// A player's technologies (class name not known; the Definitive Edition's
// player's "tech_tree"): one state for each of the world's. 0x10 bytes, at
// the world player's +0x1ae8.
class PlayerTechTree {
public:
    // 0x84bde0: a state for each of the world's technologies, set up at once
    // when `setUp` is.
    PlayerTechTree(TechTree *worldTree, WorldPlayer *player, bool setUp);
    // 0x84b8f0: the states read from a saved game (what save writes); the
    // first failure goes to `result`. With `setUp`, the researched ones are
    // researched again and the states that follow made.
    PlayerTechTree(Result *result, Stream *stream, TechTree *worldTree, WorldPlayer *player, bool setUp);
    // 0x84ca80
    ~PlayerTechTree();
    // 0x84cc80: the states that follow from the others: a technology not yet
    // researched that the player may not have (another civilization's; 0x276
    // without its package; 0x198 outside two game modes) is disabled, and
    // one is available once its required ones are researched, or researched
    // once its time is spent. With none being researched (state 2), the
    // player's attribute 39 becomes 1 if it is 0.
    void setFirstStates();
    // 0x84d230: disables a technology (all of them for a negative number),
    // unless it is researched.
    void disableTech(short tech);
    // 0x84d2a0: researches a technology after the required ones it lacks,
    // in turn.
    void researchWithRequired(short tech);
    // 0x84d300: researches a technology: its effect, the states that follow,
    // what it cost the player's statistics, an age's history and the time of
    // an age for the viewed player. False for a number out of range, a
    // disabled one, or one researched already (except for the first player
    // in game modes 3 to 5).
    bool research(short tech);
    // 0x84d040: whether the player can pay for a technology that is
    // available (state 1): each cost paid (its amount and the player's
    // modifier, times the player's research cost factor, attribute 85;
    // none for the techs 101 to 103; the spies, 408, times the enemies'
    // villagers, 1 to 150, halved with attribute 197), against its resources
    // less their pending debits and escrow when told to. The resource
    // missing into `missing` (-1 for a technology out of range or not
    // available).
    int canAffordTech(short tech, short *missing, int lessPending, int lessEscrow);
    // 0x84d640: makes a disabled technology (all of them for a negative
    // number) not available yet.
    void enableTech(short tech);
    // 0x84d6b0: how many technologies the player can come to research: not
    // disabled, its civilization's (or any of a full tech tree), with a place
    // and a button and enough required ones named; 1 without a table.
    int countResearchable();
    // 0x84d900: the player's age, the last of the ages' technologies it
    // researched (0x67, 0x66, 0x65), else the first (0x68).
    short getAge();
    // 0x84d950: the number of an age's name (0 for another technology).
    static int getAgeNameId(short age);
    // 0x84dd30: the state of a technology, -1 for a number out of range.
    short getTechState(short tech);
    // The world's data of a technology, for the game screen's buttons:
    // its button (0x84d9a0, 0 out of range), its help text (0x84d9d0, not
    // tested), its number in the tech tree screen (0x84dac0) and hot key
    // (0x84db20), and the numbers of its description (0x84dca0) and name
    // (0x84dcd0); -1 out of range.
    unsigned char getButtonId(short tech);
    LocalizedString getHelp(short tech);
    int getTechTreeId(short tech);
    int getHotkey(short tech);
    short getDescriptionId(short tech);
    short getNameId(short tech);
    // 0x84dbb0: a technology's name in the data ("" out of range).
    const char *getName(short tech);
    // 0x84dc10: how much of a technology's research is done, in percent:
    // 100 once researched, 0 when not being researched or out of range.
    unsigned short getResearchPercent(short tech);
    // 0x84e490: a technology's research started at a building of a master
    // (-1 for any), paid for when `pay` is set; 1 when it was, else -1 into
    // `reason`. TRIBE_Action_Make_Tech's slot 7 asks it with 1.
    char startResearch(short tech, char pay, short *reason, int building);
    // 0x84cb60: a technology's research cancelled, its cost given back when
    // told to; whether it was being researched.
    bool cancelResearch(short tech, char refund);
    // 0x84de40: research time spent on a technology being researched; it is
    // researched once its time is spent. True while it is still being
    // researched.
    bool advanceResearch(short tech, float amount);
    // 0x84e950: every technology's state back to 0 (the scenario editor's
    // change of a player's age); true.
    bool clearStates();
    // 0x84e980: a technology's state back to 0 when it is above, the
    // states that follow made again (setFirstStates); whether it was (a
    // building's technology when its last such building goes).
    bool resetTechState(short tech);
    // 0x84dd60, 0x84ddf0: TRIBE_Effects' commands 101 (`e`, a technology's
    // cost in a resource set, or changed by an amount) and 103 (`g`, its
    // research time). The cost's resource must be one the technology pays;
    // `set` is the command's flag byte (c).
    void modifyTechCost(short tech, short resource, short amount, unsigned char set);
    void modifyTechTime(short tech, short amount, unsigned char set);
    // 0x84dee0: researches a technology and then every one that requires it
    // (each after its own required ones), except 0x198.
    bool researchWithFollowing(short tech);
    // 0x84e670: the three costs of a technology for the player (the types,
    // -1 for none, and the amounts): the data's with the player's changes,
    // times its attribute 85 (not for the ages, 0x65 to 0x67). 0x198 costs
    // as much again for each of the player's count (0x73f490, 1 to 150),
    // half with its attribute 197.
    void getTechCost(short tech, short *type1, short *amount1, short *type2, short *amount2, short *type3,
                     short *amount3);
    // 0x84df80: the states into a saved game.
    Result save(Stream *outfile);

    PlayerTech *m_techs;            // +0x0, calloc'd
    short m_count;                  // +0x4
    TechTree *m_worldTree;          // +0x8
    WorldPlayer *m_player;          // +0xc
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Tech, m_requiredTechCount) == 0x10, "");
static_assert(offsetof(Tech, m_costPaid) == 0x22, "");
static_assert(offsetof(Tech, m_researchTime) == 0x26, "");
static_assert(offsetof(Tech, m_researchLocation) == 0x30, "");
static_assert(offsetof(Tech, m_help) == 0x38, "");
static_assert(offsetof(Tech, m_techTreeId) == 0x4c, "");
static_assert(sizeof(Tech) == 0x54, "");
static_assert(offsetof(TechTree, m_world) == 0x8, "");
static_assert(sizeof(TechTree) == 0xc, "");
static_assert(offsetof(PlayerTech, m_timeModifier) == 0xc, "");
static_assert(sizeof(PlayerTech) == 0x10, "");
static_assert(sizeof(PlayerTechTree) == 0x10, "");
#endif

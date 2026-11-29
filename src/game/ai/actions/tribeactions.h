// tribeactions.h: the game's own actions, on RGE_Action (action.h):
// TRIBE_Action_Artifact, TRIBE_Action_Build, TRIBE_Action_Capture,
// TRIBE_Action_Convert, TRIBE_Action_Discovery_Artifact, TRIBE_Action_Farm,
// TRIBE_Action_Gather, TRIBE_Action_Heal, TRIBE_Action_Hunt,
// TRIBE_Action_Housing, TRIBE_Action_Deliver_Relic, TRIBE_Action_Make_Obj,
// TRIBE_Action_Pickup_Relic, TRIBE_Action_Offboard_Trade,
// TRIBE_Action_Pack, TRIBE_Action_Repair, TRIBE_Action_Shepherd,
// TRIBE_Action_Trade, TRIBE_Action_Unpack, TRIBE_Action_Wonder,
// TRIBE_Action_Charge, TRIBE_Action_Unit_Transform (24 slots
// each). Partly reconstructed: their constructors, and the destructors (or
// another slot) the browser's virtual tables need; each class's file says
// what.
//
// Original path: not known; game/ai/actions/ holds the actions' files
// (tact_cnv.cpp, tact_gth.cpp, tact_mob.cpp, tact_obt.cpp by their source
// anchors: the converting, the gathering, the making of a unit and the
// offboard trade). The others are named here in the order of their code:
// tact_art.cpp (0x4b2210), tact_bld.cpp (0x4b3270), tact_cap.cpp
// (0x4b4ce0), tact_dart.cpp (0x4b7880), tact_farm.cpp (0x4b7fa0),
// tact_heal.cpp (0x4b9bd0), tact_hunt.cpp (0x4ba510), tact_hous.cpp
// (0x4bcc30), tact_drel.cpp (0x4be370, after tact_list.cpp's code),
// tact_prel.cpp (0x4bfb70), tact_pack.cpp (0x4c0ef0), tact_rep.cpp
// (0x4c1850), tact_shep.cpp (0x4c2ae0), tact_trd.cpp (0x4c5160),
// tact_unpk.cpp (0x4c66a0), tact_wndr.cpp (0x4c7990): those names and this
// header's are provisional. The class names are from RTTI; every other
// name is ours, after the Definitive Edition's where it has one.

#pragma once

#include <stddef.h>

#include "game/ai/actions/action.h"

// A unit packing up (action 0x7c, 0x48 bytes).
class TRIBE_Action_Pack : public RGE_Action {
public:
    // 0x4c0fa0: from a saved game (the action's read, its result copied
    // onto itself; then the type (0x7c), the unique number, the status and
    // the timer (from version 10.27, else 0); the unit's AI told as the
    // other constructor does).
    TRIBE_Action_Pack(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4c0ef0: not packed yet; the unit's AI told (0x2db, then 0x277).
    TRIBE_Action_Pack(RGE_Static_Object *unit, int uniqueId);
    // Slot 11 (0x4a7d80, the one body the linker kept for the actions whose
    // slot 11 does this): the state 1; 1. Declared first: the class's
    // virtual table is emitted with it.
    int stop() override;
    // 0x4c1200 (0x4c1360 deleting): unpacks the unit again when the action
    // is let go packed.
    ~TRIBE_Action_Pack() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4c13e0
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b7d30
    char update() override;                                           // slot 10, 0x4c16a0
    void setState(unsigned char state) override;                        // slot 23, 0x4c1640

    // 0x4c1390: how much of the packing (or unpacking: a building's slot
    // 225 calls it for both) is done, in percent: 100 in the state 1, else
    // the timer against the master's training time.
    void getProgress(short *percent);

    int m_uniqueId;                     // +0x40
    unsigned char m_packStatus;         // +0x44, 0; 1 once packed (state 6)
};

// A unit unpacking, at an object or a place (action 0x7d, 0x4c bytes).
class TRIBE_Action_Unpack : public RGE_Action {
public:
    // 0x4c6780: from a saved game (the action's read, its result copied
    // onto itself; then the type (0x7d), the unique number, the status, the
    // range (from version 9.4, else 0) and the timer (from 10.27, else 0)).
    TRIBE_Action_Unpack(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4c66a0: at the target or the place; with a target, the range is
    // that of the master the unit becomes (its +0x21e) less a tenth.
    TRIBE_Action_Unpack(RGE_Static_Object *unit, RGE_Static_Object *target, float x, float y, int uniqueId);
    // 0x4c69e0 (0x4c6a80 deleting): the unit becomes the master it
    // transforms into when the action is let go while the unit is unpacked
    // (+0x44), unless the world is gone.
    ~TRIBE_Action_Unpack() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4c6ad0
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4c6ab0
    char update() override;                                           // slot 10, 0x4c6f40
    int stop() override;                                            // slot 11, 0x4a7d80 (Pack's)
    void setState(unsigned char state) override;                        // slot 23, 0x4c6d70

    // How much of the unpacking is done, in percent (100 in the state 1,
    // else the timer against the master's training time): the linker kept
    // TRIBE_Action_Pack's identical body (0x4c1390) for it.
    void getProgress(short *percent);

    int m_uniqueId;                     // +0x40
    unsigned char m_unpackStatus;       // +0x44, 0
    float m_range;                      // +0x48
};

// A unit's transformation into another master (action 0x86, 0x44 bytes;
// the virtual table 0x9b5150): the unit command Unit_Transform's
// (TRIBE_Combat_Object 0x8ca3c0). Its code (0x4c72b0-0x4c798f) lies
// between tact_unpk.cpp's and tact_wndr.cpp's, in tact_utrn.cpp (a
// provisional name; the Definitive Edition's is TribeActionUnitTransform).
class TRIBE_Action_Unit_Transform : public RGE_Action {
public:
    // 0x4c72b0: into a master (+0x40); the unit's AI told (0x2db, then
    // 0x277).
    TRIBE_Action_Unit_Transform(RGE_Static_Object *unit, int master);
    // 0x4c7350: from a saved game (the action's read, its result copied
    // onto itself; then the type (0x86) and the master).
    TRIBE_Action_Unit_Transform(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4c74e0 (0x4c7560 deleting): the unit's AI told (slot 93: 0x1fa,
    // 0x277).
    ~TRIBE_Action_Unit_Transform() override;
    // Slot 5: the action's, then the master (0x4a9460, act_entr.cpp's body).
    Result save(Stream *stream) override;
    // Slot 7: TRIBE_Action_Build's body (0x4b3c70).
    void onMadeFirst(unsigned char first) override;
    char update() override;                                           // slot 10, 0x4c7800
    // Slot 11: the one body of 0x4a6200 (act_tow.cpp).
    int stop() override;
    void setState(unsigned char state) override;                        // slot 23, 0x4c7590

    int m_master;                       // +0x40, the master it becomes
};

// A unit housing (action 0x7b, 0x44 bytes).
class TRIBE_Action_Housing : public RGE_Action {
public:
    // 0x4bcca0: from a saved game (the action's read; then the type (0x7b) and
    // the unique number).
    TRIBE_Action_Housing(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4bcc30
    TRIBE_Action_Housing(RGE_Static_Object *unit, int uniqueId);
    // 0x4bcda0 (0x4bce10 deleting): slot 11 when the action is let go at
    // work (state 6) while a game is on.
    ~TRIBE_Action_Housing() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4a9460
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4bce40
    char update() override;                                           // slot 10, 0x4bcf40
    int stop() override;                                            // slot 11, 0x4bcf10
    void setState(unsigned char state) override;                        // slot 23, 0x4bcee0

    // 0x4bce90: how much of the housing is done, in percent: 100 in the
    // state 1, else the time left (the timer) against the owner's
    // attribute 62.
    void getProgress(short *percent);

    int m_uniqueId;                     // +0x40
};

class TRIBE_Building_Object;

// Carrying an artifact (action 0x6b, 0x40 bytes; the virtual table 0x9b45f0).
class TRIBE_Action_Artifact : public RGE_Action {
public:
    // 0x4b2320: from a saved game (the action's read; then its type (0x6b)).
    TRIBE_Action_Artifact(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b2210: to a place, for the task.
    TRIBE_Action_Artifact(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4b22a0: to an object.
    TRIBE_Action_Artifact(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // The compiler's (0x4a5a70 deleting, folded).
    ~TRIBE_Action_Artifact() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4b2c60
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b2ba0
    char update() override;                                           // slot 10, 0x4b30a0
    int stop() override;                                            // slot 11, 0x4b3050
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4b2c00
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4b3210
    void setState(unsigned char state) override;                        // slot 23, 0x4b2e60

    // 0x4b23a0: the artifact taken by a player (taken, 1).
    void giveTo(class WorldPlayer *player);
    // 0x4b23c0 (it does not read `this`, which it passes on to itself): an
    // object (a sheep, a relic...) given to a player (its slots 45 and 20);
    // a computer's information AI sees it. The player the world is seen
    // from has it flashed on the main view, and livestock (class 0x3a)
    // newly taken (`taken`) cues sound 0x25, shows on the minimap and, with
    // option 11, is told in the chat (a text by its kind). A computer sends
    // its livestock toward a town centre (master 0x6d, or a mill, 0x44,
    // unless it keeps livestock to town centres; then 0x26d). Gaia's
    // livestock alive on the tiles within 3 of it that the player sees goes
    // to the player too.
    void giveArtifact(RGE_Static_Object *artifact, class WorldPlayer *player, int taken);
    // 0x4b2720: the player that takes the artifact, NULL for none: of the
    // players with units about it (not Gaia's, not of a few classes),
    // the only one, else the nearest, else (a relic by a unit of a player
    // that can carry it) the one with the most.
    class WorldPlayer *findTaker();
};

// Building (action 0x65, 0x44 bytes; the virtual table 0x9b4658).
class TRIBE_Action_Build : public RGE_Action {
public:
    // 0x4b33b0: from a saved game (the action's read; then the type (0x65) and
    // whether it was counted among the builders (from version 10.47, else 0)).
    TRIBE_Action_Build(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b3270: at a place, for the task.
    TRIBE_Action_Build(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4b3300: an object of a player of the same index (the target, its
    // place), none otherwise.
    TRIBE_Action_Build(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4b34a0 (0x4b3510 deleting): the building's count of builders
    // (+0x1c8) less this one, when it was counted (+0x40).
    ~TRIBE_Action_Build() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4a9460 (folded)
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b3c70
    char update() override;                                           // slot 10, 0x4b4650
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4b3d00
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4b4c50
    void setTarget(RGE_Static_Object *target) override;                 // slot 21, 0x4b4610
    void setState(unsigned char state) override;                        // slot 23, 0x4b3d40

    // 0x4b3cb0: the target while a game is on and the world still has it
    // (by its number), an annex's head building in its place; NULL
    // otherwise.
    TRIBE_Building_Object *getBuilding();
    // 0x4b3540: the tiles of a grid reached from a place, in a map of
    // regions (a flood fill); the grid.
    char **markReachable(int x, int y, int width, int height, int originX, int originY,
                         class TerrainRegionMap *map, char **cells, bool first);
    // 0x4b3700 (the update's state 0xe0 for a player not a computer): what
    // a built drop site's builder gathers next around it, within a range;
    // NULL for none.
    RGE_Static_Object *findNextGatherTarget(RGE_Static_Object *building, int range);

    int m_counted;                      // +0x40, 0; counted among the building's builders
};

// Charging a target (action 0x85, 0x40 bytes; the virtual table 0x9b4850):
// a unit with the special ability 3 (TRIBE_Combat_Object::charge). Its
// code (0x4b7370-0x4b787f) lies between tact_cnv.cpp's and tact_dart.cpp's,
// in tact_chrg.cpp (a provisional name).
class TRIBE_Action_Charge : public RGE_Action {
public:
    // 0x4b7370: at the target (no place).
    TRIBE_Action_Charge(RGE_Static_Object *unit, RGE_Static_Object *target);
    // 0x4b7400: from a saved game (the action's read, then its type).
    TRIBE_Action_Charge(Result *result, Stream *stream, RGE_Static_Object *unit);
    // The compiler's (0x4a5a70 deleting, folded); out of line for the
    // browser's virtual table.
    ~TRIBE_Action_Charge() override;
    // Slot 5: the action's only (0x4b2c60, TRIBE_Action_Artifact's body).
    Result save(Stream *stream) override;
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b7470
    char update() override;                                           // slot 10, 0x4b7660
    void setState(unsigned char state) override;                        // slot 23, 0x4b74d0

    // 0x4b7490: the master's special graphic, else its walking sprite.
    RGE_Sprite *getChargeSprite();
    // 0x4b74c0: its walking sprite.
    RGE_Sprite *getWalkSprite();
};

// Capturing an object (action 0x87, 0x40 bytes; the virtual table
// 0x9b46e4): the unit goes to an object, takes it up (held attribute 0x39)
// and carries it to one of its owner's town centres (master 0x6d), where it
// becomes that owner's. Written whole in tact_cap.cpp.
class TRIBE_Action_Capture : public RGE_Action {
public:
    // 0x4b4d50: from a saved game (the action's read, then its type (0x87)).
    TRIBE_Action_Capture(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b4ce0
    TRIBE_Action_Capture(RGE_Static_Object *unit, RGE_Static_Object *target);
    // 0x4b4dc0 (0x4b4e10 deleting): empty.
    ~TRIBE_Action_Capture() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4b5120
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b4f60
    char update() override;                                           // slot 10, 0x4b5530
    int stop() override;                                            // slot 11, 0x4b54f0
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4b5080
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4b5890
    void setState(unsigned char state) override;                        // slot 23, 0x4b5180

    // 0x4b4e40: what the unit carries dropped, the held attribute given up.
    void dropCarried();
    // 0x439d50 (folded with the other bodies that return 0): none.
    RGE_Sprite *getOwnSprite();
    // 0x4b5030, 0x4b5050, 0x4b5070: the master's walking, standing and
    // attack sprites.
    RGE_Sprite *getMoveSprite();
    RGE_Sprite *getIdleSprite();
    RGE_Sprite *getTakeSprite();
};

// Converting an object (action 0x68, 0x60 bytes; the virtual table
// 0x9b4748).
class TRIBE_Action_Convert : public RGE_Action {
public:
    // 0x4b5ac0: from a saved game (the action's read; then the type (0x68)
    // and what the save writes, by the version: m_elapsed from 9.53, +0x4c
    // to +0x50 from 9.54, the target's last place and number from 10.33; the
    // other constructors' values otherwise).
    TRIBE_Action_Convert(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b5920: at a place, for the task.
    TRIBE_Action_Convert(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4b59e0: an object (its place kept twice).
    TRIBE_Action_Convert(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4b5de0 (0x4b5e40 deleting): releaseConverter first.
    ~TRIBE_Action_Convert() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4b64f0
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b6050
    char update() override;                                           // slot 10, 0x4b6c40
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4b7300
    void setState(unsigned char state) override;                        // slot 23, 0x4b68d0

    // 0x4b5e70: whether the target can still be converted from here (see
    // the function): 0 for none, 1 in range or taken again, 3 to its last
    // place, 4 to it, 5 out of range.
    int checkTarget();
    // 0x4b64c0 and 0x4b6c20: the target told of one monk more (slot 139, 0
    // with no target) or fewer (slot 140), once each (m_converterHeld).
    int holdConverter();
    void releaseConverter();

    unsigned char m_ownTarget;          // +0x40, 0; its target was the owner's own (slot 7)
    float m_range;                      // +0x44, 1
    float m_elapsed;                    // +0x48, -1; the time converting so far
    unsigned char m_converterHeld;      // +0x4c, 0
    unsigned char unk_0x4d;             // +0x4d, 0; no code here reads it but the save and the load
    float unk_0x50;                     // +0x50, 0; no code here reads it but the save and the load
    float m_lastTargetX;                // +0x54, 0 (the target's place when last seen)
    float m_lastTargetY;                // +0x58
    int m_lastTargetId;                 // +0x5c, -1; the number of the target lost from sight
};

// Finding a discovery or an artifact (action 0x6c, 0x44 bytes; the virtual
// table 0x9b48b4).
class TRIBE_Action_Discovery_Artifact : public RGE_Action {
public:
    // 0x4b79d0: from a saved game (the action's read, its result copied
    // onto itself; then the type (0x6c) and a byte for each of the world's
    // players).
    TRIBE_Action_Discovery_Artifact(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b7880: at a place, for the task.
    TRIBE_Action_Discovery_Artifact(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4b7930: an object.
    TRIBE_Action_Discovery_Artifact(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // The compiler's (0x4adc20 deleting, folded).
    ~TRIBE_Action_Discovery_Artifact() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4b7d50
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b7d30
    char update() override;                                           // slot 10, 0x4b7f40
    void setState(unsigned char state) override;                        // slot 23, 0x4b7f20

    // 0x4b7b80: each other player with an object on the tiles about it
    // marked once, and given an object of the master 0xa2 at that object's
    // place.
    void revealToNearby();

    unsigned char *m_players;           // +0x40, a byte per player of the world (calloc'd)
};

// Farming (action 0x79, 0x40 bytes; the virtual table 0x9b4918).
class TRIBE_Action_Farm : public RGE_Action {
public:
    // 0x4b8010: from a saved game (the action's read, then its type (0x79)).
    TRIBE_Action_Farm(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b7fa0
    TRIBE_Action_Farm(RGE_Static_Object *unit, RGE_Task *task);
    // The compiler's (0x4a5a70 deleting, folded).
    ~TRIBE_Action_Farm() override;
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b8080
    char update() override;                                           // slot 10, 0x4b80e0
    void setState(unsigned char state) override;                        // slot 23, 0x4b80b0
};

// Gathering (action 0x7a, 0x44 bytes; the virtual table 0x9b497c).
class TRIBE_Action_Gather : public RGE_Action {
public:
    // 0x4b8380: from a saved game (the action's read, its result copied onto
    // itself; then the type (0x7a) and the target's master).
    TRIBE_Action_Gather(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b82a0: an object (its place and its master's number); a task of
    // the gather type 1 tells the unit's AI (0x2db, then 0x277).
    TRIBE_Action_Gather(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4b8510 (0x4b85a0 deleting): dropHeld (1) first; the unit's AI told
    // (slot 93: 0x1fa, 0x277) for the gather type 1.
    ~TRIBE_Action_Gather() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4a9460 (folded)
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b8670
    char update() override;                                           // slot 10, 0x4b90f0
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4b8a80
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4b9a20
    void setState(unsigned char state) override;                        // slot 23, 0x4b8bf0

    // 0x4b85d0: what the unit holds let go, unless the target gives the same
    // (`always` clear).
    void dropHeld(int always);
    // 0x4b87c0: a villager's sprite for what it carries, NULL for none.
    RGE_Sprite *getCarryingSprite();
    // 0x4b8a40 and 0x4b8a60: the carrying sprite, else the master's walking
    // or standing one.
    RGE_Sprite *getMoveSprite();
    RGE_Sprite *getIdleSprite();

    int m_targetMasterId;               // +0x40
};

// Healing (action 0x69, 0x40 bytes; the virtual table 0x9b4a80).
class TRIBE_Action_Heal : public RGE_Action {
public:
    // 0x4b9cf0: from a saved game (the action's read, then its type (0x69)).
    TRIBE_Action_Heal(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b9bd0: at a place, for the task.
    TRIBE_Action_Heal(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4b9c60: an object (not tested for NULL), its place.
    TRIBE_Action_Heal(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4b9d60 (0x4b9dc0 deleting): the target let go (slot 21).
    ~TRIBE_Action_Heal() override;
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b9df0
    char update() override;                                           // slot 10, 0x4ba130
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4ba4b0
    void setTarget(RGE_Static_Object *target) override;                 // slot 21, 0x4ba0d0
    void setState(unsigned char state) override;                        // slot 23, 0x4b9e30
};

// Hunting (action 0x6e, 0x58 bytes; the virtual table 0x9b4ae4).
class TRIBE_Action_Hunt : public RGE_Action {
public:
    // 0x4ba6b0: from a saved game (the action's read, its result copied
    // onto itself; then the type (0x6e) and what the save writes, by the
    // version: +0x44 from 10.31, the rest from 10.53, else 0, -1).
    TRIBE_Action_Hunt(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4ba510: at a place, for the task.
    TRIBE_Action_Hunt(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4ba5d0: an object; its place and class while it is not gone (its
    // state below 7).
    TRIBE_Action_Hunt(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // The destructor is the compiler's (0x4baa20; claimed in tact_hunt.cpp).
    Result save(Stream *stream) override;                               // slot 5, 0x4bb080
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4bacf0
    char update() override;                                           // slot 10, 0x4bbe60
    int stop() override;                                            // slot 11, 0x4bbe30
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4aa9e0 (RGE_Action_Gather's, folded)
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4bcb40
    void setTarget(RGE_Static_Object *target) override;                 // slot 21, 0x4bbe00
    void setState(unsigned char state) override;                        // slot 23, 0x4bb3b0

    // 0x4bae20: a herdable animal (class 0x3a) sent to a drop site (its
    // slot 43) unless it is the target, and each of its owner's idle ones
    // in sight within 3 tiles of it after it, at most 16 in all
    // (g_ledAnimalCount and its list of ids).
    void leadHerd(RGE_Static_Object *animal, RGE_Static_Object *place);
    // 0x4baa80: when the unit's AI says the kind of target it hunts (its
    // slot 48 on its target's class, else its last one's, else this
    // action's) is 0, the next one its slot 16 finds near the drop site
    // taken (slot 13), if the unit is within a distance of the action's
    // place and of the new target (none when not above 0); 1 when it was.
    int findNextTarget(float fromPlace, float fromTarget);
    // 0x4bb010 and 0x4bb040: the task's carrying sprite while the unit
    // holds at least 1 of the task's resource, else the task's moving
    // sprite (0x4bb010) or the unit's standing one (0x4bb040).
    RGE_Sprite *getMoveSprite();
    RGE_Sprite *getIdleSprite();

    int m_targetType;                   // +0x40, the target's class, -1
    int m_hasLedHerd;                       // +0x44, 0; 1 once its herd was led (state 6)
    int m_herdDropSiteId;                       // +0x48, -1; the drop site a herd is led to
    short unk_0x4c;                     // +0x4c, 0
    float m_lastTargetX;                     // +0x50, -1
    float m_lastTargetY;                     // +0x54, -1
};

// Taking a relic to a monastery (action 0x88, 0x40 bytes; the virtual
// table 0x9b4be4).
class TRIBE_Action_Deliver_Relic : public RGE_Action {
public:
    // 0x4be440: from a saved game (the action's read, its result copied onto
    // itself; then the type (0x88) and the unit's AI told as the other
    // constructor does).
    TRIBE_Action_Deliver_Relic(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4be370: to an object (no place); the unit's AI told (0x2db, then
    // 0x277).
    TRIBE_Action_Deliver_Relic(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4be570 (0x4be5f0 deleting): the unit's AI told (slot 93: 0x1fa,
    // 0x277).
    ~TRIBE_Action_Deliver_Relic() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4be690
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4be620
    char update() override;                                           // slot 10, 0x4be8d0
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4be640
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4be640
    void setState(unsigned char state) override;                        // slot 23, 0x4be7e0

    // 0x4be630: the task's moving sprite (Pickup_Relic's update uses it too).
    RGE_Sprite *getMoveSprite();
};

// Picking up a relic (action 0x84, 0x40 bytes; the virtual table
// 0x9b4d50).
class TRIBE_Action_Pickup_Relic : public RGE_Action {
public:
    // 0x4bfc40: from a saved game (as TRIBE_Action_Deliver_Relic's (the type
    // 0x84)).
    TRIBE_Action_Pickup_Relic(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4bfb70: as TRIBE_Action_Deliver_Relic's.
    TRIBE_Action_Pickup_Relic(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4bfd70 (0x4bfdf0 deleting): the unit's AI told (slot 93: 0x1fa,
    // 0x277).
    ~TRIBE_Action_Pickup_Relic() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4be690 (folded)
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4be620 (folded)
    char update() override;                                           // slot 10, 0x4bff60
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4bfe20
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4bfe20
    void setState(unsigned char state) override;                        // slot 23, 0x4bfe70
};

// A trip off the map on a route the player draws or a command chooses
// (action 0x83, 0x48 bytes; the virtual table 0x9b4db4). Its update (slot 10)
// is the empty one: nothing but a new order moves its state on.
class TRIBE_Action_Offboard_Trade : public RGE_Action {
public:
    // 0x4c03a0: from a saved game (the action's read; then the type (0x83),
    // +0x40 and +0x44).
    TRIBE_Action_Offboard_Trade(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4c0310: at a place, for the task.
    TRIBE_Action_Offboard_Trade(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // The destructor is the compiler's (0x4c0500; claimed in tact_obt.cpp).
    Result save(Stream *stream) override;                               // slot 5, 0x4c06e0
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4c0560
    char update() override;                                           // slot 10, 0x428c50 (folded: 0)
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4c05f0
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4c0e30
    void setState(unsigned char state) override;                        // slot 23, 0x4c0900

    // 0x4c05c0: the task's moving sprite, its carrying one with a load.
    RGE_Sprite *getMoveSprite();
    // The task's carrying sprite with a load, else the master's standing
    // one (one body with TRIBE_Action_Hunt's, 0x4bb040).
    RGE_Sprite *getIdleSprite();
    // 0x4c08f0: the route to take (a player's command, 0x748d50).
    void setRoute(int route);

    int m_chosenRoute;                  // +0x40, -1: the player draws one
    int m_foundRoute;                   // +0x44, the one drawn
};

// Repairing (action 0x6a, 0x48 bytes; the virtual table 0x9b4f18).
class TRIBE_Action_Repair : public RGE_Action {
public:
    // 0x4c1990: from a saved game: not counted, then (when `load` is set)
    // the read of slot 2; the type (0x6a).
    TRIBE_Action_Repair(Result *result, Stream *stream, RGE_Static_Object *unit, int load);
    // 0x4c1850: at a place, for the task.
    TRIBE_Action_Repair(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4c18f0: an object, its place, then the place to repair it from.
    TRIBE_Action_Repair(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4c1ae0 (0x4c1b50 deleting): the building's count of builders
    // (+0x1c8) less this one, when it was counted (+0x44).
    ~TRIBE_Action_Repair() override;
    Result setup(Stream *stream, RGE_Static_Object *object) override;  // slot 2, 0x4c23b0
    Result save(Stream *stream) override;                               // slot 5, 0x4c1e10
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4c1b80
    char update() override;                                           // slot 10, 0x4c25e0
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4c1dd0
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4c2a50
    void setTarget(RGE_Static_Object *target) override;                 // slot 21, 0x4c2370
    void setState(unsigned char state) override;                        // slot 23, 0x4c2030

    // 0x4c1bb0: the target while the world still has it (by its number),
    // an annex's head building in its place; NULL otherwise.
    TRIBE_Building_Object *getBuilding();
    // 0x4c1bf0: for a siege weapon or ship, the place to repair it from
    // (the target told to stop there, its +0x155 kept in +0x40).
    void findRepairPlace();

    unsigned char unk_0x40;             // +0x40, 0; the target's +0x155 when told to stop
    int m_counted;                      // +0x44, 0; counted among the building's builders
};

// Herding: going to an animal, turning it to the unit's player, taking its
// food and carrying it to a drop site (action 0x95, 0x40 bytes; the virtual
// table 0x9b4f7c).
class TRIBE_Action_Shepherd : public RGE_Action {
public:
    // 0x4c2bb0: from a saved game (the action's read, its result copied onto
    // itself; then the type (0x95) and the unit's AI told (0x2dc, then
    // 0x278)).
    TRIBE_Action_Shepherd(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4c2ae0: an object, its place; the unit's AI told (0x2dc, then
    // 0x278).
    TRIBE_Action_Shepherd(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4c2ce0 (0x4c2d70 deleting): what it holds dropped (dropHeld (1))
    // first; the unit's AI told
    // (slot 93: 0x1fa, 0x278).
    ~TRIBE_Action_Shepherd() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4be690 (folded)
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4c2e40
    char update() override;                                           // slot 10, 0x4c3a40
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4c3130
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4c42c0
    void setState(unsigned char state) override;                        // slot 23, 0x4c3260

    // 0x4c2da0: the unit made to hold nothing (slot 35), but what it holds
    // of attribute 0x39; when not `always`, also not what its target holds.
    void dropHeld(int always);
    // 0x4c2f60: a loaded villager's carrying sprite, NULL for other units.
    RGE_Sprite *getCarryingSprite();
    // 0x4c2fb0, 0x4c2fd0: that sprite, else the master's walking and
    // standing sprites.
    RGE_Sprite *getMoveSprite();
    RGE_Sprite *getIdleSprite();
    // 0x4c2ff0: takeAnimal for each herdable animal in the unit's sight.
    void takeAnimalsInSight();
    // 0x4c37c0: an animal not near its own player's other units changes
    // hands; a computer's unit sends it to the drop site.
    void takeAnimal(RGE_Static_Object *animal);
    // The drop site's master for what the unit holds, besides the town
    // centre 0x6d (food 0x44, wood 0x232, stone, gold and 0x38 0x248); inlined
    // at its callers (tact_shep.cpp).
    int dropSiteOfHeld();
};

// Trading (action 0x6f, 0x54 bytes; the virtual table 0x9b5074).
class TRIBE_Action_Trade : public RGE_Action {
public:
    // 0x4c52d0: from a saved game (the action's read, its result copied
    // onto itself; then the type (0x6f) and what the save writes, by the
    // version: +0x48 to +0x50 from 10.04, else -1, 0, 0; the place it came
    // from from 10.07, else -1).
    TRIBE_Action_Trade(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4c5160: at a place, for the task.
    TRIBE_Action_Trade(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4c5200: an object at work (its state 2): its own player's the
    // second target (no place), another's the first (its place).
    TRIBE_Action_Trade(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4c5580 (0x4c55e0 deleting): the unit holds nothing any more.
    ~TRIBE_Action_Trade() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4c5840
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4c5610
    char update() override;                                           // slot 10, 0x4c6200
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4c57b0
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4c65e0
    void setState(unsigned char state) override;                        // slot 23, 0x4c5b20

    // 0x4c5660, 0x4c5710: the sprites by the load and the unit's culture.
    RGE_Sprite *getMoveSprite();
    RGE_Sprite *getIdleSprite();

    float m_fromX;                      // +0x40, -1; where the load comes from, the partner's place
    float m_fromY;                      // +0x44, -1
    char unk_0x48;                      // +0x48, a byte (-1 in a save before 10.04)
    int unk_0x4c;                       // +0x4c
    float m_gold;                       // +0x50, the last load's worth
};

// A wonder's countdown (action 0x78, 0x48 bytes; the virtual table
// 0x9b51b4).
class TRIBE_Action_Wonder : public RGE_Action {
public:
    // 0x4c7b80: from a saved game (the action's read, its result copied
    // onto itself; then the type (0x78), the time (from version 9.33, else
    // 2000) and the bonus flag (from 11.73, else 0); counting down (7), the
    // owner's countdown given to the game again).
    TRIBE_Action_Wonder(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4c7990: unless the world's victory is a custom one (+0x210): the
    // time by the map's size (2000 to 5000), the owner's attribute 196
    // added (+0x46 set), 500 more in the game mode 8, 1 in the mode 7; the
    // timer (+0x2c) starts from it.
    TRIBE_Action_Wonder(RGE_Static_Object *unit);
    // Slot 7 (0x4c80c0): made first, the state 1 in the game mode 6 or with
    // the world's +0x210 set, 2 otherwise. Declared first: the class's
    // virtual table is emitted with it.
    void onMadeFirst(unsigned char first) override;
    // 0x4c7d80 (0x4c8090 deleting).
    ~TRIBE_Action_Wonder() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4c8160
    char update() override;                                           // slot 10, 0x4c8570
    void setState(unsigned char state) override;                        // slot 23, 0x4c8380

    float m_wonderTime;                 // +0x40
    unsigned char m_hasWarnedAt1000;             // +0x44, 0
    unsigned char m_hasWarnedAt500;             // +0x45, 0
    unsigned char m_bonus;              // +0x46, the owner's attribute 196 added
};

// A building making a unit (action 0x66, 0x50 bytes; the virtual table
// 0x9b4c48). Not reconstructed yet: slots 5, 7, 10, 11 and 23.
class TRIBE_Action_Make_Obj : public RGE_Action {
public:
    // 0x4bec30: from a saved game (the action's read, its result copied onto
    // itself; then the type (0x66), +0x4c cleared, what the save writes, and
    // the unit's AI told as the other constructor does).
    TRIBE_Action_Make_Obj(Result *result, Stream *stream, RGE_Static_Object *building);
    // 0x4beb70: the building's updateTraining passes the master, -1 and 0;
    // +0x3c is whether the cost was paid (`unpaid` 0). The building's unit
    // AI is told it trains (order 0x2cf, action 0x26b).
    TRIBE_Action_Make_Obj(RGE_Static_Object *building, short master, int unk1, char unpaid);
    // 0x4beea0 (0x4befa0 deleting): unfinished while training (6) or
    // waiting (10) in a game not over, the unit's count taken back, the
    // population it was to take released (attribute 0x51), and its cost
    // given back when paid; the building's unit AI told (its slot 93).
    ~TRIBE_Action_Make_Obj() override;
    // Slot 5 (0x4bf200): the save (deferred).
    Result save(Stream *stream) override;
    // Slot 7 (0x4befd0): started (`start` set): the master paid for (unless
    // it was already), counted and its population taken, then training (6);
    // a master the owner lacks or cannot pay for told to the owner (its slot
    // 93), and an unpaid one ends the action (1).
    void onMadeFirst(unsigned char start) override;
    // Slot 10 (0x4bf8f0): the update. Training (6), the time spent grows by
    // the world's step by the master's work rate (1000 with the game's
    // +0x5d8 set), less for a computer player at the easier levels; once it
    // reaches the training time, or the wait (10) is over, the unit is made
    // (0x4bf580). 1 when done.
    char update() override;
    // Slot 11 (0x4bf4c0): cancelled: the count and the population given
    // back, done (1), the cost given back when paid, the game told (0x67),
    // and the building's unit AI (0x1f9, 0x26b). 1.
    int stop() override;
    // Slot 23 (0x4bf460): the state; training (6) only goes on while the
    // master is the owner's, the building is built (2) and is where the
    // master is trained, else it is done (1); waiting (10) for 5 seconds.
    void setState(unsigned char state) override;

    // 0x4bf0c0: the master into `master` and how much of it is made into
    // `percent` (100 in the states 1 and 10, else the time spent against
    // the master's training time). The last two are not read.
    void getProgress(short *master, short *percent, int unused1, int unused2);
    // 0x4bf130: the unit made at the building's exit (0x8bcd10) into
    // `unit`; false when there is no room. Master 0x53 (a villager) is
    // made a female one (0x125) half the time (a random draw).
    bool makeUnit(RGE_Static_Object **unit);
    // 0x4bf580: the training over: without room, waiting (10) and the game
    // told (0x68), false. Else counted, done (1), the game (0x66) and the
    // owner (slot 94) told, and the new unit sent to the building's gather
    // point: into the building itself when it is the point and has room, to
    // the object there (found again by its master within 3 of the place),
    // or to the place. True.
    bool finishTraining();

    short m_master;                     // +0x40
    float m_progress;                   // +0x44, the training time spent
    int unk_0x48;                       // +0x48
    int unk_0x4c;                       // +0x4c
};

// A building researching a technology (action 0x67, 0x48 bytes, by its
// deleting destructor 0x4c4790; the virtual table 0x9b4fe0). Not
// reconstructed yet: its constructor, its destructor (0x4c4620) and its
// slots (5 0x4c4c00, 7 0x4c4b10, 10 0x4c4eb0, 11 0x4c4e20, 24 0x4c47c0,
// 25 0x4c4a80).
class TRIBE_Action_Make_Tech : public RGE_Action {
public:
    // 0x4c44c0: from a saved game (the action's read; then the type (0x67),
    // the technology and +0x44).
    TRIBE_Action_Make_Tech(Result *result, Stream *stream, RGE_Static_Object *building);
    // 0x4c4440: the research of a technology at a building, the third
    // argument kept at +0x44 (the research command's).
    TRIBE_Action_Make_Tech(RGE_Static_Object *building, short tech, int unk);
    // Slot 7 (0x4c4b10): started (`start` set) with a technology: its
    // research begun in the owner's tech tree (researching, 6); refused,
    // the owner told (its slot 96, with the reason) and the building's
    // unit AI (0x1f9, 0x26c), and done (1). Declared first: the class's
    // virtual table is emitted with it.
    void onMadeFirst(unsigned char start) override;
    // 0x4c4620 (0x4c4790 deleting): the age panel given back (slot 25);
    // a research left unfinished in a game not over is cancelled and paid
    // back, the game (0x65), the owner (slot 96) and the building's unit AI
    // told.
    ~TRIBE_Action_Make_Tech() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4c4c00 (the save)
    // Slot 10 (0x4c4eb0), the update: while researching (6) the research
    // advanced by the world's time step times the building's work rate
    // (1000 with the cheat of +0x5d8), less for a computer on the hard
    // levels; once done, the game (100), the owner (slot 97) and the
    // building's unit AI (0x1fa) told. 1 when done.
    char update() override;
    // Slot 11 (0x4c4e20): the research stopped (1), cancelled and paid
    // back, the game (0x65), the owner (slot 96) and the building's unit AI
    // told, and the age panel given back. 1.
    int stop() override;
    // Slot 24 (0x4c47c0): for a technology of the type 2 (or an age, 101
    // to 104) researched by the viewed player, the game screen's age panel
    // shows the research's progress: a red bar with a black border, made
    // the first time (the next age's name set as its text).
    virtual void showAgeProgress();
    // Slot 25 (0x4c4a80): the same technologies: the age panel's text and
    // background put back (GameScreen::refreshAgePanel).
    virtual void clearAgeProgress();

    // 0x4c4bb0: the technology into `tech` and how much of it is done into
    // `percent` (100 once the action's state is 1, else the owner's tech
    // tree's percent). The last two are not read.
    void getProgress(short *tech, short *percent, int unused1, int unused2);

    short m_tech;                       // +0x40
    int unk_0x44;                       // +0x44
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TRIBE_Action_Make_Obj) == 0x50, "");
static_assert(sizeof(TRIBE_Action_Make_Tech) == 0x48, "");
static_assert(sizeof(TRIBE_Action_Artifact) == 0x40, "");
static_assert(sizeof(TRIBE_Action_Build) == 0x44, "");
static_assert(sizeof(TRIBE_Action_Capture) == 0x40, "");
static_assert(offsetof(TRIBE_Action_Convert, m_converterHeld) == 0x4c, "");
static_assert(offsetof(TRIBE_Action_Convert, m_lastTargetId) == 0x5c, "");
static_assert(sizeof(TRIBE_Action_Convert) == 0x60, "");
static_assert(sizeof(TRIBE_Action_Discovery_Artifact) == 0x44, "");
static_assert(sizeof(TRIBE_Action_Farm) == 0x40, "");
static_assert(sizeof(TRIBE_Action_Gather) == 0x44, "");
static_assert(sizeof(TRIBE_Action_Heal) == 0x40, "");
static_assert(offsetof(TRIBE_Action_Hunt, unk_0x4c) == 0x4c, "");
static_assert(sizeof(TRIBE_Action_Hunt) == 0x58, "");
static_assert(sizeof(TRIBE_Action_Deliver_Relic) == 0x40, "");
static_assert(sizeof(TRIBE_Action_Pickup_Relic) == 0x40, "");
static_assert(sizeof(TRIBE_Action_Offboard_Trade) == 0x48, "");
static_assert(offsetof(TRIBE_Action_Repair, m_counted) == 0x44, "");
static_assert(sizeof(TRIBE_Action_Repair) == 0x48, "");
static_assert(sizeof(TRIBE_Action_Shepherd) == 0x40, "");
static_assert(sizeof(TRIBE_Action_Trade) == 0x54, "");
static_assert(offsetof(TRIBE_Action_Wonder, m_bonus) == 0x46, "");
static_assert(sizeof(TRIBE_Action_Wonder) == 0x48, "");
static_assert(offsetof(TRIBE_Action_Pack, m_packStatus) == 0x44, "");
static_assert(sizeof(TRIBE_Action_Pack) == 0x48, "");
static_assert(offsetof(TRIBE_Action_Unpack, m_range) == 0x48, "");
static_assert(sizeof(TRIBE_Action_Unpack) == 0x4c, "");
static_assert(sizeof(TRIBE_Action_Housing) == 0x44, "");
static_assert(sizeof(TRIBE_Action_Charge) == 0x40, "");
static_assert(offsetof(TRIBE_Action_Unit_Transform, m_master) == 0x40, "");
static_assert(sizeof(TRIBE_Action_Unit_Transform) == 0x44, "");
#endif

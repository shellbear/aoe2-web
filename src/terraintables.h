// terraintables.h: the triggers of a scenario, an object of the world's
// (+0x2a4) that the world's new game makes once (TriggerSystem; class names not
// known, 0x30 bytes): its list of triggers (Trigger), each with its
// conditions (TriggerCondition) and effects (TriggerEffect). It keeps two tables of
// bytes, 21 rows of 18 and 37 rows of 24, filled with 0, 1 and 2 when it is
// made: for each kind of condition and of effect, what each of its settings is
// (0 not used, 1 needed, 2 one of several that may be given).
//
// Original path: not known; terraintables.h is provisional. Its code
// (0x8628e0 to 0x868d00) lies behind tmap.cpp's and passes the path
// trigger.cpp (at 0x867a5a in 0x8674e0), so this file is very likely part or
// all of the original's trigger.cpp. Every name but the classes' placeholders
// is ours; the settings' are the scenario format's. Reconstructed in
// terraintables.cpp: what a game reaches. Not reconstructed: what only the
// scenario editor calls (its setters, getters and the adding, moving and
// removing of triggers, conditions and effects).

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "engine/strings/strings.h"

class RGE_Static_Object;
class Stream;
class TriggerSystem;
class World;
class WorldPlayer;

// A condition of a trigger (class not known), 0x54 bytes: its kind and 18
// settings, which a saved game keeps as they are (0x865ab0, with their size
// 0x12 in words).
class TriggerCondition {
public:
    // The settings by their place (m_table's columns).
    enum Setting {
        kQuantity = 0,
        kAttribute = 1,
        kUnitObject = 2,
        kNextObject = 3,
        kObjectList = 4,
        kPlayer = 5,
        kTechnology = 6,
        kTimer = 7,
        kTrigger = 8,
        kAreaX1 = 9,
        kAreaY1 = 10,
        kAreaX2 = 11,
        kAreaY2 = 12,
        kObjectGroup = 13,
        kObjectType = 14,
        kAiSignal = 15,
        kInverted = 16,
    };

    // 0x863100: read back from a saved game, what save writes; a save
    // before 1.1 has 13 settings and no count, an older one with fewer
    // has the rest -1.
    TriggerCondition(Result *result, Stream *stream, unsigned char **table, int index);
    // 0x8630c0: a new one (the editor's): no kind, every setting -1.
    TriggerCondition(unsigned char **table, int index);
    // 0x8641b0: whether its settings can be used (see the tables): each
    // needed one is given, and with a world its objects and player found
    // and its area on the map; a setting the kind does not use is made -1.
    // The objects and the player into what is not NULL.
    bool resolve(World *world, RGE_Static_Object **unitObject, RGE_Static_Object **nextObject,
                 WorldPlayer **player);
    // 0x8647b0: back to no kind, every setting -1 (the editor's, on a
    // change of kind).
    void reset();
    // 0x864c50: a setting into *value, when its kind uses it; whether it
    // does.
    bool getSetting(int setting, int *value);
    // 0x8664c0: a setting set, when its kind uses it; whether it does.
    bool setSetting(int setting, int value);
    // Its kind (0x4833c0 and 0x4c8ac0, the linker's one getter and setter of
    // a member at +0x4) and its place (0x4c8a90, of a member at +0x8).
    int getType();
    void setType(int type);
    int getIndex();
    // 0x865ab0
    Result save(Stream *outfile);
    // 0x8674e0: 0 not met, 1 met, 2 can never be (its trigger is over), with
    // the turns its trigger has waited; the setting kInverted makes it 1 for
    // anything but 1.
    unsigned char evaluate(int turns, World *world);

    unsigned char **m_table;            // +0x0, the owner's first table
    int m_type;                         // +0x4
    int m_index;                        // +0x8, its place in the trigger
    int m_settings[18];                 // +0xc
};

// An effect of a trigger (class not known), 0x78 bytes: its kind, 24
// settings (kObjectCount the number of objects), the objects' list, a text
// and a sound's name; a saved game keeps them all (0x8660b0, the settings'
// size 0x18 in words, each text with its size and end).
class TriggerEffect {
public:
    enum Setting {
        kAiGoal = 0,
        kQuantity = 1,
        kResource = 2,
        kDiplomacy = 3,
        kObjectCount = 4,
        kLocationObject = 5,
        kUnitObject = 6,
        kSourcePlayer = 7,
        kTargetPlayer = 8,
        kTechnology = 9,
        kTextId = 10,
        kSound = 11,
        kDisplayTime = 12,
        kTrigger = 13,
        kLocationX = 14,
        kLocationY = 15,
        kAreaX1 = 16,
        kAreaY1 = 17,
        kAreaX2 = 18,
        kAreaY2 = 19,
        kObjectGroup = 20,
        kObjectType = 21,
        kLine = 22,
        kStance = 23,
    };

    // 0x863960: read back from a saved game, what save writes (a save
    // before 1.1 has 16 settings and no count; up to 1.1 one object, by
    // its number in place of the count).
    TriggerEffect(Result *result, Stream *stream, unsigned char **table, int index);
    // 0x863910: a new one (the editor's): no kind, no objects or texts,
    // every setting -1.
    TriggerEffect(unsigned char **table, int index);
    // 0x864090: the objects' list and the texts let go of.
    ~TriggerEffect();
    // 0x864110: an object (its number, of the game's world) added to its
    // list, when its kind has one and the object exists; whether it was.
    bool addObject(int id);
    // 0x864360: whether its settings can be used, as TriggerCondition::resolve,
    // with its list's objects and those of its area and kind in `objects`.
    bool resolve(World *world, RGE_Static_Object **objects, int *count, RGE_Static_Object **location,
                 WorldPlayer **source, WorldPlayer **target);
    // 0x8647e0: back to no kind, every setting -1, its texts and its
    // objects let go of.
    void reset();
    // 0x864840: its objects let go of, their count -1.
    void clearObjects();
    // The editor's getters, each of a setting or a group of them; each
    // false (and nothing given) when its kind does not use the first:
    // 0x864b70 its area, 0x864c80 a setting by its place (an int, not a
    // bool), 0x864cb0 its location, 0x864df0 its objects and their count,
    // 0x864e30 its sound's name and kSound, 0x864e70 its text and kTextId.
    bool getArea(int *x1, int *y1, int *x2, int *y2);
    int getSetting(int setting, int *value);
    bool getLocation(int *x, int *y);
    bool getObjects(int **objects, int *count);
    bool getSound(char **soundName, int *sound);
    bool getText(char **text, int *textId);
    // And their setters: 0x866460 its area, 0x8664f0 a setting by its
    // place (not the objects' count, the location, the area, the text's
    // or the sound's, which have their own), 0x866550 its location,
    // 0x866590 its sound, 0x866620 its text.
    bool setArea(int x1, int y1, int x2, int y2);
    bool setSetting(int setting, int value);
    bool setLocation(int x, int y);
    bool setSound(const char *soundName, int sound);
    bool setText(const char *text, int textId);
    // 0x8673c0: a trigger removed from the list at an index: an effect that
    // turns one on or off (kinds 8 and 9) forgets it, or follows its own
    // down a place.
    void triggerRemoved(int index);
    // Its kind and place, as TriggerCondition's (the same folded copies).
    int getType();
    void setType(int type);
    int getIndex();
    // 0x8660b0
    Result save(Stream *outfile);
    // 0x867b60: carried out, when its settings can be used; true always.
    bool execute(World *world);

    unsigned char **m_table;            // +0x0, the owner's second table
    int m_type;                         // +0x4
    int m_index;                        // +0x8, its place in the trigger
    int m_settings[24];                 // +0xc
    int *m_objects;                     // +0x6c
    char *m_text;                       // +0x70
    char *m_soundName;                  // +0x74
};

// A trigger, an entry of TriggerSystem's list at +0x10 (class not known), 0x50
// bytes.
class Trigger {
public:
    // 0x8628e0: read back from a saved game, what save writes, for its
    // owner.
    Trigger(Result *result, Stream *stream, class TriggerSystem *owner);
    // 0x862fe0: a new one of an owner's (the editor's): under way, with no
    // conditions or effects.
    explicit Trigger(class TriggerSystem *owner);
    // 0x863f50: its effects and conditions let go of.
    ~Trigger();
    // 0x864870: a condition deleted and its place taken out of the list and
    // the order; whether the place was on the list.
    bool removeCondition(int index);
    // 0x864940: the same of an effect.
    bool removeEffect(int index);
    // 0x864bc0 and 0x864c10: a condition and an effect by their place,
    // NULL out of range.
    TriggerCondition *getCondition(int index);
    TriggerEffect *getEffect(int index);
    // Its conditions' count (0x46af60, the linker's one getter of a member
    // at +0x30) and their order (0x42c680, the same at +0x2c).
    int getConditionCount();
    int *getConditionOrder();
    // 0x864c30 and 0x864c40: its effects' count and their order.
    int getEffectCount();
    int *getEffectOrder();
    // 0x864ee0 and 0x865040: a new condition and a new effect added at the
    // end of the list and of the order (the lists grown by 10 when full);
    // the int is not read (the editor passes 0).
    TriggerCondition *addCondition(int unused);
    TriggerEffect *addEffect(int unused);
    // 0x8652f0 and 0x865380: a condition's and an effect's place in the
    // order moved from one to another, those between shifted; whether both
    // are in range and differ (an int, not a bool).
    int moveCondition(int from, int to);
    int moveEffect(int from, int to);
    // 0x867390: a trigger removed from the list at an index, passed to each
    // effect.
    void triggerRemoved(int index);
    // 0x8665d0: its state set; on a change, the objectives' sound (0x8a,
    // once in a game) for one the objectives dialog lists.
    void setState(int state);
    // 0x8673f0: its turn of a number of whole steps: while its state is 1,
    // the steps added up and its conditions evaluated in turn; 2 from one of
    // them ends it (state 3), all met run its effects and end it (state 2)
    // unless it repeats.
    void update(int steps);
    // Its state (1 under way, 2 met; the linker's one getter of a member
    // at +0x0, 0x43c0d0).
    int getState();
    // 0x864be0: its description's text and string id.
    void getDescription(const char **text, int *textId);
    // 0x864c00: whether the objectives dialog lists it.
    bool isObjective();
    // Its place in the objectives' order (0x4c8a90, the linker's one
    // getter of a member at +0x8).
    int getOrder();
    // The scenario editor's setters: its description and string id
    // (0x8664a0) and its name (0x866580); and its order (0x4c8aa0), whether
    // it repeats (0x46b500) and whether the objectives dialog lists it
    // (0x802ff0), the linker's one copies of identical setters of other
    // classes.
    // 0x864cf0: its name's text; whether it repeats (0x864ed0, the linker's
    // one copy of an identical getter of charNode's).
    void getName(const char **name);
    bool getRepeats();
    // 0x864740: whether it has an effect or a condition and every effect's
    // and condition's settings can be used (resolve with its owner's
    // world).
    bool isValid();
    void setDescription(const char *text, int textId);
    void setName(const char *name);
    void setOrder(int order);
    void setRepeats(bool repeats);
    void setObjective(bool objective);

    // 0x8654c0: its part of a saved game: its numbers, its two texts (as
    // their size with the end), then its effects and their order, and its
    // conditions and theirs.
    Result save(Stream *outfile);

    int m_state;                        // +0x0
    bool m_repeats;                     // +0x4
    bool m_isObjective;                 // +0x5
    int m_order;                        // +0x8
    String m_description;               // +0xc
    int m_descriptionId;                // +0x18
    String m_name;                      // +0x1c
    TriggerCondition **m_conditions;         // +0x28
    int *m_conditionOrder;              // +0x2c
    int m_conditionCount;               // +0x30
    int m_conditionCapacity;            // +0x34
    TriggerEffect **m_effects;            // +0x38
    int *m_effectOrder;                 // +0x3c
    int m_effectCount;                  // +0x40
    int m_effectCapacity;               // +0x44
    int m_turns;                        // +0x48, the steps it has waited
    TriggerSystem *m_owner;               // +0x4c
};

class TriggerSystem {
public:
    // 0x8638b0: of a world; fills the tables and sets the global 0xab4b88
    // to 1.6.
    explicit TriggerSystem(World *world);
    // 0x863410: read back from a saved game, what save writes (World's
    // load calls it); the tables made anew as the other constructor does.
    TriggerSystem(Result *result, Stream *stream, World *world);
    // 0x864010: the tables' rows and the tables let go of, then the
    // entries (clearEntries) and, when it had room, the list.
    ~TriggerSystem();
    // 0x864b20: each entry deleted, the count back to 0.
    void clearEntries();
    // 0x866660: makes the two tables and fills them.
    void makeTables();
    // 0x865ce0: its part of a saved game: 1.6 (set again first), +0x4,
    // the count of entries, each entry's save, then each one's number.
    Result save(Stream *outfile);
    // 0x867b00: its turn: the world's time step added up (+0x20), and once
    // past 1 the whole steps taken off and passed to each trigger of the
    // list at +0x10.
    void update();
    // The objectives dialog's listing of the entries it lists
    // (game/ui/tribeobjectivesdialog.cpp), by their order and then their
    // place in the list, those under way or met only. 0x865410 starts it
    // (after the dialog clears +0x4); 0x864d00 gives the next one's text
    // (its string's, else its own), and in *done whether it is met; NULL
    // after the last.
    void startObjectives();
    const char *nextObjective(bool *done);
    // 0x864eb0: the entry at an index of the list, NULL out of range.
    Trigger *getEntry(int index);
    // 0x864a40: the entry at an index deleted and taken out of the list and
    // the numbers, the numbers above it one down, and each entry's effects
    // told (Trigger::triggerRemoved).
    void removeEntry(int index);
    // 0x8651a0: a new entry added at the end of the list and the numbers
    // (both grown by 10 when full); the entry.
    Trigger *addEntry();
    // 0x865430: an entry's number moved in the numbers, as
    // Trigger::moveCondition.
    int moveEntry(int from, int to);
    // The list's count and the entries' numbers (the scenario editor's;
    // 0x43eaf0 and 0x43e990, the linker's one getters of a member at +0x18
    // and at +0x14).
    int getEntryCount();
    int *getEntryNumbers();
    // The first table (0x4c8a90, the linker's one getter of a member at +0x8)
    // and the second (0x477430, the same at +0xc).
    unsigned char **getConditionTable();
    unsigned char **getEffectTable();

    World *m_world;                     // +0x0
    bool m_objectivesChanged;                       // +0x4, the objectives changed: the sound played, the game screen flashes the button (the dialog clears it)
    unsigned char **m_tableA;           // +0x8, 21 rows of 18 (made by makeTables)
    unsigned char **m_tableB;           // +0xc, 37 rows of 24
    Trigger **m_entries;             // +0x10, a list of entries
    int *m_entryNumbers;                      // +0x14, a number for each entry
    int m_entryCount;                       // +0x18, the list's count
    int m_entryCapacity;                       // +0x1c
    float m_elapsedTime;                     // +0x20, the time added up
    int m_listedOrder;                  // +0x24, the order the listing is at
    int m_listedIndex;                  // +0x28, the next entry it looks at
    int m_nextOrder;                    // +0x2c, the least order above it seen, 999999 for none
};

// 1.6 once the object is made (0xab4b88): the triggers' stream version, which every load tests.
extern double g_triggerVersion;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TriggerSystem, m_elapsedTime) == 0x20, "");
static_assert(offsetof(TriggerSystem, m_nextOrder) == 0x2c, "");
static_assert(offsetof(Trigger, m_descriptionId) == 0x18, "");
static_assert(offsetof(Trigger, m_turns) == 0x48, "");
static_assert(sizeof(Trigger) == 0x50, "");
static_assert(offsetof(TriggerEffect, m_objects) == 0x6c, "");
static_assert(sizeof(TriggerEffect) == 0x78, "");
static_assert(offsetof(TriggerCondition, m_settings) == 0xc, "");
static_assert(sizeof(TriggerCondition) == 0x54, "");
static_assert(sizeof(TriggerSystem) == 0x30, "");
#endif

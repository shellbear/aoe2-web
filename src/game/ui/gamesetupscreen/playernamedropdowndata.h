// playernamedropdowndata.h: the choices of the game setup screen's player-name
// drop-down lists: a person's name with its Steam id, a computer player with
// its AI script, and the open and the closed slot of a lobby.
//
// Original path: not known. The classes and their names are from RTTI
// (PlayerNameDropDownData, derived from RefCounted, and its four subclasses);
// their code lies in the game setup screen's file, game/ui/gamesetupscreen.cpp
// (0x644550 to 0x662330). This header and its .cpp are a split the
// reconstruction makes so that the classes can be written beside that file;
// the addresses of their functions are still the screen file's. The five
// virtual functions below are slots 2 to 6 of the seven the vtables have
// (0x9d0c70 for the base, 0x9d0c90, 0x9d0cb0, 0x9d0cd0 and 0x9d0cf0 for the
// four: slot 0 is RefCounted's vfunc_0, slot 1 the deleting destructor). Every
// name but the classes' is ours.

#pragma once

#include <stddef.h>

#include <utility>

#include "engine/core/refcounted.h"
#include "engine/strings/strings.h"

class GameOptionsPlayer;

// One choice of a player-name drop-down list. 8 bytes; the subclasses add what
// their kind of choice needs. Slots 2 to 5 are the interface's; slot 6 says
// whether the choice is a person.
class PlayerNameDropDownData : public RefCounted {
public:
    // The name the list shows (slot 2).
    virtual String getName() const = 0;
    // Whether the player of a game's options is this choice (slot 3).
    virtual bool matches(const GameOptionsPlayer *player) const = 0;
    // Makes the player of a game's options this choice (slot 4).
    virtual void setPlayer(GameOptionsPlayer *player) const = 0;
    // Whether the other choice is this one (slot 5).
    virtual bool equals(const PlayerNameDropDownData *other) const = 0;
    // Whether the choice is a person's name; false for the two slots (slot 6,
    // 0x428c50 in the executable, which the linker folded with the other
    // functions that return false).
    virtual bool isRealPerson() const { return false; }
};

// A person: the name the list shows, the name its player is given, and the
// Steam id that tells it from the other people. 0x28 bytes.
class PlayerNameDropDownDataRealPerson : public PlayerNameDropDownData {
public:
    // The screen makes both names the same (0x65ce4f and 0x65d3d4 expand it).
    PlayerNameDropDownDataRealPerson(String name, String playerName, unsigned long long steamId)
        : m_name(std::move(name)), m_playerName(std::move(playerName)), m_steamId(steamId)
    {
    }

    String getName() const override;                                 // slot 2, 0x605a70
    bool matches(const GameOptionsPlayer *player) const override;    // slot 3, 0x656eb0
    void setPlayer(GameOptionsPlayer *player) const override;        // slot 4, 0x655100
    bool equals(const PlayerNameDropDownData *other) const override; // slot 5, 0x655860
    // Slot 6, 0x49b080: `return true`, which the linker folded.
    bool isRealPerson() const override { return true; }

    String m_name;                  // +0x8, the name the list shows
    String m_playerName;            // +0x14, the name the player is given
    unsigned long long m_steamId;   // +0x20
};

// A computer player: the name the list shows and the AI script that tells it
// from the other computer players. 0x20 bytes.
class PlayerNameDropDownDataAi : public PlayerNameDropDownData {
public:
    // 0x6485a0 is the copy the compiler kept out of line, which 0x654d10
    // calls (giving it the same name twice); the screen also expands it
    // (0x64ffb6). Declared noinline: 0x654d10 0.990,
    // 0x64f0e0 0.743 (0.745 inline).
    __declspec(noinline) PlayerNameDropDownDataAi(String name, String aiScriptBaseName)
        : m_name(std::move(name)), m_aiScriptBaseName(std::move(aiScriptBaseName))
    {
    }
    // The same, expanded where the executable expands it (the screen's
    // 0x64ffb6). The tag's name is ours.
    struct Expanded {};
    __forceinline PlayerNameDropDownDataAi(Expanded, String name, String aiScriptBaseName)
        : m_name(std::move(name)), m_aiScriptBaseName(std::move(aiScriptBaseName))
    {
    }

    String getName() const override;                                 // slot 2, 0x605a70 (folded)
    bool matches(const GameOptionsPlayer *player) const override;    // slot 3, 0x656e40
    void setPlayer(GameOptionsPlayer *player) const override;        // slot 4, 0x655060
    bool equals(const PlayerNameDropDownData *other) const override; // slot 5, 0x6557c0

    String m_name;              // +0x8, the name the list shows
    String m_aiScriptBaseName;  // +0x14, the AI script the player is given
};

// The open slot of a lobby: no player yet. 8 bytes, no member of its own.
class PlayerNameDropDownDataOpen : public PlayerNameDropDownData {
public:
    PlayerNameDropDownDataOpen() {}

    String getName() const override;                                 // slot 2, 0x655c50 ("Open", 9685)
    bool matches(const GameOptionsPlayer *player) const override;    // slot 3, 0x656e90
    void setPlayer(GameOptionsPlayer *player) const override;        // slot 4, 0x6550f0
    bool equals(const PlayerNameDropDownData *other) const override; // slot 5, 0x655830
};

// The closed slot of a lobby: a person who is not known yet. 8 bytes, no
// member of its own.
class PlayerNameDropDownDataClosed : public PlayerNameDropDownData {
public:
    PlayerNameDropDownDataClosed() {}

    String getName() const override;                                 // slot 2, 0x655bb0 ("Closed", 9684)
    bool matches(const GameOptionsPlayer *player) const override;    // slot 3, 0x656e70
    void setPlayer(GameOptionsPlayer *player) const override;        // slot 4, 0x6550e0
    bool equals(const PlayerNameDropDownData *other) const override; // slot 5, 0x655800
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PlayerNameDropDownDataRealPerson, m_name) == 0x8, "");
static_assert(offsetof(PlayerNameDropDownDataRealPerson, m_playerName) == 0x14, "");
static_assert(offsetof(PlayerNameDropDownDataRealPerson, m_steamId) == 0x20, "");
static_assert(sizeof(PlayerNameDropDownDataRealPerson) == 0x28, "");
static_assert(offsetof(PlayerNameDropDownDataAi, m_name) == 0x8, "");
static_assert(offsetof(PlayerNameDropDownDataAi, m_aiScriptBaseName) == 0x14, "");
static_assert(sizeof(PlayerNameDropDownDataAi) == 0x20, "");
static_assert(sizeof(PlayerNameDropDownDataOpen) == 0x8, "");
static_assert(sizeof(PlayerNameDropDownDataClosed) == 0x8, "");
static_assert(sizeof(PlayerNameDropDownData) == 0x8, "");
#endif

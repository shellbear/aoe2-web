// commpregamehoststate.h: what the host of a game tells the players before
// it: the random seed, the options, the host, every player's state, and the
// saved game to restore.
//
// Original path: not known; game/comm/commpregamehoststate.h is
// provisional. The class name is from RTTI
// (ReflectClass<CommPreGameHostState>); the member names are the ones the
// reflection registers (game/comm/commpregamehoststate.cpp). Only what the
// registration uses is declared: the rest is not reconstructed yet.

#pragma once

#include <array>
#include <vector>

#include "engine/filesystem/uniquefile.h"
#include "engine/reflect/pending.h"
#include "game/comm/commpregameclientstate.h"
#include "game/settings/gameoptions.h"

class CommPreGameHostState {
public:
    // Cleared (0x5a1190). The comm handler holds two (+0xae8 and +0xd50);
    // ReflectClass<CommPreGameHostState>::create (0x5a1eb0) news one. The
    // destructor is the compiler's (0x57cf90, kept out of line by
    // game/comm/commhandler/commhandler.cpp).
    CommPreGameHostState();
    // A copy, member by member (0x5a10c0): defined in the file, so its
    // callers call it (the packet of the state, the comm handler's sending).
    CommPreGameHostState(const CommPreGameHostState &other);
    // A copy through the streams: the other written to a stream in memory
    // and read back into this one (0x5a1250); failures are ignored.
    CommPreGameHostState &operator=(const CommPreGameHostState &other);
    // The state read from a stream, in the order write writes it, the
    // options made anew (0x5a2e20); options read are made valid when asked.
    Result read(Stream *pS, bool validate);

    // Back to no host, no options, every player's state cleared and no saved
    // game to restore (0x5a1e50). The argument is not read; the comm
    // handler's reset and the constructor pass 0.
    void clear(int unused);
    // Whether two states are the same: each written to memory, the bytes
    // compared (0x5a1410).
    bool operator==(const CommPreGameHostState &other) const;
    // Whether they differ: not the same, as operator== tells (0x5a1640;
    // the comm handler's sending asks it).
    bool operator!=(const CommPreGameHostState &other) const;
    // The state written to a stream: the seed, the host, the saved game to
    // restore, the players' states and the options (0x5a3bb0).
    Result write(Stream *pS) const;
    // The players of the options (of the eight) of mHumanity 2, 4 or 6
    // whose state is in the lobby, and those of mHumanity 4 (0x5a2320), and
    // those of mHumanity 2, 0, 4 or 6 (0x5a2390). The comm handler's state
    // of a hosted game (0x5b65e2) asks both. The names are ours, chosen to
    // sort where the functions lie.
    int getJoinedPlayerCount() const;
    int getPlayerCount() const;
    // The files a player must have to play the game (0x5a23f0): the
    // options' (GameOptions' 0x60e7b0: the custom scenario and random map's)
    // and the saved game to restore, when there is one.
    std::vector<UniqueFile *> getRequiredFiles();
    // Whether every player may start (0x5a1e20): each of the eight is
    // ready, as isPlayerReady tells.
    bool isEveryoneReady() const;
    // Whether a player of a number (1 to 8) does not hold the start back
    // (0x5a2520): a player of mHumanity 2, 3 or 6 who is in the lobby and not
    // ready does; anyone else does not.
    bool isPlayerReady(CommPlayerIndexIncludingGaia number) const;

    void setRandomSeed(const unsigned int &value) { m_randomSeed = value; }
    unsigned int &getRandomSeed() { return m_randomSeed; }
    const unsigned int &getRandomSeed() const { return m_randomSeed; }
    void setGameOptions(const ref_ptr<GameOptions> &value) { m_gameOptions = value; }
    ref_ptr<GameOptions> &getGameOptions() { return m_gameOptions; }
    const ref_ptr<GameOptions> &getGameOptions() const { return m_gameOptions; }
    void setHostPlayerNumber(const CommPlayerIndexIncludingGaia &value) { m_hostPlayerNumber = value; }
    CommPlayerIndexIncludingGaia &getHostPlayerNumber() { return m_hostPlayerNumber; }
    const CommPlayerIndexIncludingGaia &getHostPlayerNumber() const { return m_hostPlayerNumber; }
    void setPreGameClientStates(const std::array<CommPacketPreGameClientState, 9> &value)
    {
        m_preGameClientStates = value;
    }
    std::array<CommPacketPreGameClientState, 9> &getPreGameClientStates() { return m_preGameClientStates; }
    const std::array<CommPacketPreGameClientState, 9> &getPreGameClientStates() const { return m_preGameClientStates; }
    void setRestoreGameUniqueFile(const UniqueFile &value) { m_restoreGameUniqueFile = value; }
    UniqueFile &getRestoreGameUniqueFile() { return m_restoreGameUniqueFile; }
    const UniqueFile &getRestoreGameUniqueFile() const { return m_restoreGameUniqueFile; }

    unsigned int m_randomSeed;                                         // +0x0, "RandomSeed"
    ref_ptr<GameOptions> m_gameOptions;                                // +0x4, "GameOptions"
    CommPlayerIndexIncludingGaia m_hostPlayerNumber;                   // +0x8, "HostPlayerNumber"
    int unk_0xc;                                                       // +0xc, not registered
    std::array<CommPacketPreGameClientState, 9> m_preGameClientStates; // +0x10, "PreGameClientStates"
    UniqueFile m_restoreGameUniqueFile;                                // +0x250, "RestoreGameUniqueFile"
    int unk_0x264;                                                     // +0x264, not registered
};

// Registers the class with the reflection (0x5a30e0).
void registerCommPreGameHostState();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommPreGameHostState, m_randomSeed) == 0x0, "");
static_assert(offsetof(CommPreGameHostState, m_gameOptions) == 0x4, "");
static_assert(offsetof(CommPreGameHostState, m_hostPlayerNumber) == 0x8, "");
static_assert(offsetof(CommPreGameHostState, unk_0xc) == 0xc, "");
static_assert(offsetof(CommPreGameHostState, m_preGameClientStates) == 0x10, "");
static_assert(offsetof(CommPreGameHostState, m_restoreGameUniqueFile) == 0x250, "");
static_assert(offsetof(CommPreGameHostState, unk_0x264) == 0x264, "");
static_assert(sizeof(CommPreGameHostState) == 0x268, "");
#endif

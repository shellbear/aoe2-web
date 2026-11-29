// commpregameclientstate.h: what a player's computer tells the host before
// a game: its civilization, team and readiness, and how far it got with the
// files and the workshop items the game needs.
//
// Original path: not known; game/comm/commpregameclientstate.h is
// provisional. The class names are from RTTI (ReflectClass<...>); the member
// names are the ones the reflection registers
// (game/comm/commpregameclientstate.cpp). Only what the registrations use is
// declared: the rest is not reconstructed yet.

#pragma once

#include <vector>

#include "engine/filesystem/uniquefile.h"
#include "engine/reflect/pending.h"
#include "game/comm/commpacket.h"
#include "game/dlc/civilization.h"
#include "game/settings/team.h"

class GameOptionsPlayer;

// How far the transfer of a file got.
class FileTransferStatus {
public:
    FileTransferStatus() = default;
    // A file and its progress (inline: the player lists' getFileStatuses,
    // 0x661680 and 0x661980, construct their statuses so, the progress
    // evaluated first).
    FileTransferStatus(const UniqueFile &uniqueFile, int progress)
        : m_uniqueFile(uniqueFile), m_progressOrNegative1IfError(progress)
    {
    }

    void setUniqueFile(const UniqueFile &value) { m_uniqueFile = value; }
    UniqueFile &getUniqueFile() { return m_uniqueFile; }
    const UniqueFile &getUniqueFile() const { return m_uniqueFile; }
    void setProgressOrNegative1IfError(const int &value) { m_progressOrNegative1IfError = value; }
    int &getProgressOrNegative1IfError() { return m_progressOrNegative1IfError; }
    const int &getProgressOrNegative1IfError() const { return m_progressOrNegative1IfError; }

    // Inline: the client state's operator== (0x59c860) expands it.
    bool operator==(const FileTransferStatus &other) const
    {
        return m_uniqueFile == other.m_uniqueFile && m_progressOrNegative1IfError == other.m_progressOrNegative1IfError;
    }

    UniqueFile m_uniqueFile;          // +0x0, "UniqueFile"
    int m_progressOrNegative1IfError; // +0x14, "ProgressOrNegative1IfError"
};

// How far the subscription to a workshop item got.
class WorkshopSubscribeStatus {
public:
    // None yet: no item, progress -1. Inline (ReflectClass<...>::create,
    // 0x59d4c0, and CommPacketPreGameClientState's constructor expand it).
    WorkshopSubscribeStatus() : m_workshopId(0), m_progressOrNegative1IfError(-1) {}

    // Inline, as FileTransferStatus's.
    bool operator==(const WorkshopSubscribeStatus &other) const
    {
        return m_workshopId == other.m_workshopId && m_progressOrNegative1IfError == other.m_progressOrNegative1IfError;
    }

    void setWorkshopId(const unsigned long long &value) { m_workshopId = value; }
    unsigned long long &getWorkshopId() { return m_workshopId; }
    const unsigned long long &getWorkshopId() const { return m_workshopId; }
    void setProgressOrNegative1IfError(const int &value) { m_progressOrNegative1IfError = value; }
    int &getProgressOrNegative1IfError() { return m_progressOrNegative1IfError; }
    const int &getProgressOrNegative1IfError() const { return m_progressOrNegative1IfError; }

    unsigned long long m_workshopId;  // +0x0, "WorkshopId"
    int m_progressOrNegative1IfError; // +0x8, "ProgressOrNegative1IfError"
};

class CommPacketPreGameClientState : public CommPacket {
public:
    // A packet of the command 'R' (0x52), cleared (0x59c6e0). The destructor
    // is the compiler's (0x57cef0, kept out of line by
    // game/comm/commhandler/commhandler.cpp).
    CommPacketPreGameClientState();

    // Back to the state of a player who has not told the host anything: a
    // random civilization, no scenario player, no team, not in the lobby nor
    // ready, no files and no workshop item (0x59d2f0).
    void clear();
    // 0x59ddc0: the state of a player of a game's options: cleared, then
    // the player's (setFromPlayer), in the lobby, of the given version and
    // data file's CRC.
    void fill(const GameOptionsPlayer *player, unsigned char version, unsigned int crc, bool takeChoices);
    // 0x59ddf0: the other way: a player of the options given the state's
    // civilization (by its old number), CRC of the data file, version, team
    // and place in the scenario (the host takes a client's state so). The
    // name is ours, chosen to sort where the code lies.
    void fillPlayer(GameOptionsPlayer *player) const;
    // 0x59f5d0: the player's civilization, team and place in the scenario
    // when `takeChoices`, otherwise a random civilization, no team and no
    // place; and the player's CRC of the data file and version.
    void setFromPlayer(const GameOptionsPlayer *player, bool takeChoices);

    // 0x59dfc0: how far the transfer of the files got: the average of their
    // progress, 100 when there are none, and -1 when one of them failed.
    int getProgress() const;

    // 0x59c860, 0x59c970: whether two states are the same, member by member
    // (the files' statuses in order).
    bool operator==(const CommPacketPreGameClientState &other) const;
    bool operator!=(const CommPacketPreGameClientState &other) const;

    void setCivilizationId(const CivType &value) { m_civilizationId = value; }
    CivType &getCivilizationId() { return m_civilizationId; }
    const CivType &getCivilizationId() const { return m_civilizationId; }
    void setScenarioPlayerIndex(const ScenarioPlayerIndexNoGaia &value) { m_scenarioPlayerIndex = value; }
    ScenarioPlayerIndexNoGaia &getScenarioPlayerIndex() { return m_scenarioPlayerIndex; }
    const ScenarioPlayerIndexNoGaia &getScenarioPlayerIndex() const { return m_scenarioPlayerIndex; }
    void setTeamIndex(const Team::Id &value) { m_teamIndex = value; }
    Team::Id &getTeamIndex() { return m_teamIndex; }
    const Team::Id &getTeamIndex() const { return m_teamIndex; }
    void setIsInLobby(const bool &value) { m_isInLobby = value; }
    bool &getIsInLobby() { return m_isInLobby; }
    const bool &getIsInLobby() const { return m_isInLobby; }
    void setIsReady(const bool &value) { m_isReady = value; }
    bool &getIsReady() { return m_isReady; }
    const bool &getIsReady() const { return m_isReady; }
    void setDatFileCrc(const unsigned int &value) { m_datFileCrc = value; }
    unsigned int &getDatFileCrc() { return m_datFileCrc; }
    const unsigned int &getDatFileCrc() const { return m_datFileCrc; }
    void setMultiPlayerGameVersion(const unsigned char &value) { m_multiPlayerGameVersion = value; }
    unsigned char &getMultiPlayerGameVersion() { return m_multiPlayerGameVersion; }
    const unsigned char &getMultiPlayerGameVersion() const { return m_multiPlayerGameVersion; }
    void setFileTransferStatuses(const std::vector<FileTransferStatus> &value) { m_fileTransferStatuses = value; }
    std::vector<FileTransferStatus> &getFileTransferStatuses() { return m_fileTransferStatuses; }
    const std::vector<FileTransferStatus> &getFileTransferStatuses() const { return m_fileTransferStatuses; }
    void setWorkshopSubscribeStatus(const WorkshopSubscribeStatus &value) { m_workshopSubscribeStatus = value; }
    WorkshopSubscribeStatus &getWorkshopSubscribeStatus() { return m_workshopSubscribeStatus; }
    const WorkshopSubscribeStatus &getWorkshopSubscribeStatus() const { return m_workshopSubscribeStatus; }

    CivType m_civilizationId;                               // +0x8, "CivilizationId"
    ScenarioPlayerIndexNoGaia m_scenarioPlayerIndex;        // +0xc, "ScenarioPlayerIndex"
    Team::Id m_teamIndex;                                   // +0x10, "TeamIndex"
    bool m_isInLobby;                                       // +0x14, "IsInLobby"
    bool m_isReady;                                         // +0x15, "IsReady"
    unsigned int m_datFileCrc;                              // +0x18, "DatFileCrc"
    unsigned char m_multiPlayerGameVersion;                 // +0x1c, "MultiPlayerGameVersion"
    std::vector<FileTransferStatus> m_fileTransferStatuses; // +0x20, "FileTransferStatuses"
    WorkshopSubscribeStatus m_workshopSubscribeStatus;      // +0x30, "WorkshopSubscribeStatus"
};

// Register the classes with the reflection (0x59ead0, 0x59f100, 0x59f350).
void registerCommPacketPreGameClientState();
void registerFileTransferStatus();
void registerWorkshopSubscribeStatus();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(FileTransferStatus, m_uniqueFile) == 0x0, "");
static_assert(offsetof(FileTransferStatus, m_progressOrNegative1IfError) == 0x14, "");
static_assert(sizeof(FileTransferStatus) == 0x18, "");
static_assert(offsetof(WorkshopSubscribeStatus, m_workshopId) == 0x0, "");
static_assert(offsetof(WorkshopSubscribeStatus, m_progressOrNegative1IfError) == 0x8, "");
static_assert(sizeof(WorkshopSubscribeStatus) == 0x10, "");
static_assert(offsetof(CommPacketPreGameClientState, m_civilizationId) == 0x8, "");
static_assert(offsetof(CommPacketPreGameClientState, m_scenarioPlayerIndex) == 0xc, "");
static_assert(offsetof(CommPacketPreGameClientState, m_teamIndex) == 0x10, "");
static_assert(offsetof(CommPacketPreGameClientState, m_isInLobby) == 0x14, "");
static_assert(offsetof(CommPacketPreGameClientState, m_isReady) == 0x15, "");
static_assert(offsetof(CommPacketPreGameClientState, m_datFileCrc) == 0x18, "");
static_assert(offsetof(CommPacketPreGameClientState, m_multiPlayerGameVersion) == 0x1c, "");
static_assert(offsetof(CommPacketPreGameClientState, m_fileTransferStatuses) == 0x20, "");
static_assert(offsetof(CommPacketPreGameClientState, m_workshopSubscribeStatus) == 0x30, "");
static_assert(sizeof(CommPacketPreGameClientState) == 0x40, "");
#endif

// commpregameclientstate.cpp: the state a player's computer reports before
// a game (commpregameclientstate.h). Partly reconstructed: the registrations
// with the reflection and the instances of the reflection's templates they
// make, the packet's constructor and clear, which the comm handler's
// setup reaches (through CommPreGameHostState's constructor and
// CommPlayer::clear), the progress of its files, which the setup
// screen's refresh shows, and its filling from a player of the options
// (fill, setFromPlayer), which the setup screen's setup calls; also
// a player of the options filled from it (fillPlayer, the host's
// handling of a client's state) and the writers of FileTransferStatus
// (0x59bf60, 0x5a01a0). Engine::createTypes calls the registrations of
// FileTransferStatus and WorkshopSubscribeStatus twenty-fourth and
// twenty-fifth; game/comm/commhandler/commhandler.cpp calls the packet's.
// The name clear is ours: it sorts in front of ReflectClass<...>::create
// (0x59d350), as the decorated names must.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it follows game/comm/commhandler/commhandlervotecontroller.cpp and holds
// from 0x599eb0 the instances, the registrations in the order of their names
// (0x59ead0, 0x59f100, 0x59f350) and the members' write and the instances of
// engine/serialize/serializers/stdserializer.h behind them (to about the
// address 0x59fe20), which are not reconstructed yet.

#include "game/comm/commpregameclientstate.h"

#include "engine/reflect/reflect.h"
#include "game/dlc/civilization.h"
#include "game/settings/civilizationchoice.h"
#include "game/settings/gameoptionsplayer.h"

// 0x599eb0
template
void ReflectClass<CommPacketPreGameClientState>::addMember<unsigned char>(String name,
    void (CommPacketPreGameClientState::*set)(const unsigned char &),
    unsigned char &(CommPacketPreGameClientState::*get)(),
    const unsigned char &(CommPacketPreGameClientState::*getConst)() const);

// 0x59a000
template
void ReflectClass<FileTransferStatus>::addMember<int>(String name, void (FileTransferStatus::*set)(const int &),
    int &(FileTransferStatus::*get)(), const int &(FileTransferStatus::*getConst)() const);

// 0x59a150
template
void ReflectClass<WorkshopSubscribeStatus>::addMember<int>(String name,
    void (WorkshopSubscribeStatus::*set)(const int &), int &(WorkshopSubscribeStatus::*get)(),
    const int &(WorkshopSubscribeStatus::*getConst)() const);

// 0x59a2a0
template
void ReflectClass<CommPacketPreGameClientState>::addMember<unsigned int>(String name,
    void (CommPacketPreGameClientState::*set)(const unsigned int &),
    unsigned int &(CommPacketPreGameClientState::*get)(),
    const unsigned int &(CommPacketPreGameClientState::*getConst)() const);

// 0x59a3f0
template
void ReflectClass<CommPacketPreGameClientState>::addMember<ScenarioPlayerIndexNoGaia>(String name,
    void (CommPacketPreGameClientState::*set)(const ScenarioPlayerIndexNoGaia &),
    ScenarioPlayerIndexNoGaia &(CommPacketPreGameClientState::*get)(),
    const ScenarioPlayerIndexNoGaia &(CommPacketPreGameClientState::*getConst)() const);

// 0x59a540
template
void ReflectClass<CommPacketPreGameClientState>::addMember<std::vector<FileTransferStatus> >(String name,
    void (CommPacketPreGameClientState::*set)(const std::vector<FileTransferStatus> &),
    std::vector<FileTransferStatus> &(CommPacketPreGameClientState::*get)(),
    const std::vector<FileTransferStatus> &(CommPacketPreGameClientState::*getConst)() const);

// 0x59a690
template
void ReflectClass<FileTransferStatus>::addMember<UniqueFile>(String name,
    void (FileTransferStatus::*set)(const UniqueFile &), UniqueFile &(FileTransferStatus::*get)(),
    const UniqueFile &(FileTransferStatus::*getConst)() const);

// 0x59a7e0
template
void ReflectClass<CommPacketPreGameClientState>::addMember<WorkshopSubscribeStatus>(String name,
    void (CommPacketPreGameClientState::*set)(const WorkshopSubscribeStatus &),
    WorkshopSubscribeStatus &(CommPacketPreGameClientState::*get)(),
    const WorkshopSubscribeStatus &(CommPacketPreGameClientState::*getConst)() const);

// 0x59a930
template
void ReflectClass<CommPacketPreGameClientState>::addMember<CivType>(String name,
    void (CommPacketPreGameClientState::*set)(const CivType &), CivType &(CommPacketPreGameClientState::*get)(),
    const CivType &(CommPacketPreGameClientState::*getConst)() const);

// 0x59aa80
template
void ReflectClass<CommPacketPreGameClientState>::addMember<Team::Id>(String name,
    void (CommPacketPreGameClientState::*set)(const Team::Id &), Team::Id &(CommPacketPreGameClientState::*get)(),
    const Team::Id &(CommPacketPreGameClientState::*getConst)() const);

// 0x59abd0
template
void ReflectClass<WorkshopSubscribeStatus>::addMember<unsigned long long>(String name,
    void (WorkshopSubscribeStatus::*set)(const unsigned long long &),
    unsigned long long &(WorkshopSubscribeStatus::*get)(),
    const unsigned long long &(WorkshopSubscribeStatus::*getConst)() const);

// 0x59ad20
template
void ReflectClass<CommPacketPreGameClientState>::addMember<bool>(String name,
    void (CommPacketPreGameClientState::*set)(const bool &), bool &(CommPacketPreGameClientState::*get)(),
    const bool &(CommPacketPreGameClientState::*getConst)() const);

// 0x59ae70
template
void ReflectRegistry::addClass<CommPacketPreGameClientState>(String name, const char *parentName);

// 0x59bf60
template
Result ReflectRegistry::write<FileTransferStatus>(OmJson &json, const FileTransferStatus &value);

// 0x59c6e0
CommPacketPreGameClientState::CommPacketPreGameClientState() : CommPacket(0x52)
{
    clear();
}

// 0x59c860
bool CommPacketPreGameClientState::operator==(const CommPacketPreGameClientState &other) const
{
    return m_isInLobby == other.m_isInLobby && m_isReady == other.m_isReady
           && m_civilizationId == other.m_civilizationId && m_scenarioPlayerIndex == other.m_scenarioPlayerIndex
           && m_datFileCrc == other.m_datFileCrc && m_teamIndex == other.m_teamIndex
           && m_multiPlayerGameVersion == other.m_multiPlayerGameVersion
           && m_fileTransferStatuses == other.m_fileTransferStatuses
           && m_workshopSubscribeStatus == other.m_workshopSubscribeStatus;
}

// 0x59c970
bool CommPacketPreGameClientState::operator!=(const CommPacketPreGameClientState &other) const
{
    return !(*this == other);
}

// 0x59c990
template
Civilization *IntrusiveTree<Civilization, &Civilization::m_link, CivilizationOrder, false, true>::Find<int>(
    const int &key);

// 0x59d2f0
void CommPacketPreGameClientState::clear()
{
    m_isInLobby = false;
    m_isReady = false;
    m_civilizationId = RANDOM_CIV;
    m_scenarioPlayerIndex = g_nullScenarioPlayerIndex;
    m_datFileCrc = 0;
    m_teamIndex = Team::TEAM_UNRESOLVED;
    m_multiPlayerGameVersion = 0;
    m_fileTransferStatuses.clear();
    m_workshopSubscribeStatus.m_workshopId = 0;
    m_workshopSubscribeStatus.m_progressOrNegative1IfError = -1;
}

// 0x59ddc0
void CommPacketPreGameClientState::fill(const GameOptionsPlayer *player, unsigned char version, unsigned int crc,
                                        bool takeChoices)
{
    clear();
    setFromPlayer(player, takeChoices);
    m_multiPlayerGameVersion = version;
    m_isInLobby = true;
    m_datFileCrc = crc;
}

// 0x59ddf0
void CommPacketPreGameClientState::fillPlayer(GameOptionsPlayer *player) const
{
    CivilizationChoice choice(CivilizationMode::get(1), ref_ptr<const Civilization>(g_civilizations.Find(1)));
    choice.setFromOldId(m_civilizationId);
    player->setCivilization(choice);
    player->mDatFileCrc = m_datFileCrc;
    player->mMultiPlayerGameVersion = m_multiPlayerGameVersion;
    player->mUserChosenTeam = m_teamIndex;
    player->setScenarioPlayerIndex(m_scenarioPlayerIndex);
}

// 0x59dfc0
int CommPacketPreGameClientState::getProgress() const
{
    if (m_fileTransferStatuses.size() == 0)
        return 100;
    int sum = 0;
    int count = 0;
    for (std::vector<FileTransferStatus>::const_iterator it = m_fileTransferStatuses.begin(),
             end = m_fileTransferStatuses.end();
         it != end; ++it) {
        if (it->m_progressOrNegative1IfError == -1)
            return -1;
        sum += it->m_progressOrNegative1IfError;
        count++;
    }
    return sum / count;
}

// 0x59e010
template
const std::type_info &ClassMember<CommPacketPreGameClientState, ScenarioPlayerIndexNoGaia >::getTypeInfo() const;

// 0x59e020
template
const std::type_info &ClassMember<CommPacketPreGameClientState, std::vector<FileTransferStatus> >::getTypeInfo() const;

// 0x59e030 (also ReflectClass<WorkshopSubscribeStatus>'s)
template
const std::type_info &ClassMember<CommPacketPreGameClientState, WorkshopSubscribeStatus>::getTypeInfo() const;

// 0x59e040 (also ReflectEnum<CivType>'s)
template
const std::type_info &ClassMember<CommPacketPreGameClientState, CivType>::getTypeInfo() const;

// 0x59e050 (also ReflectEnum<Team::Id>'s)
template
const std::type_info &ClassMember<CommPacketPreGameClientState, Team::Id>::getTypeInfo() const;

// 0x59e060
template
const std::type_info &ClassMember<WorkshopSubscribeStatus, unsigned long long>::getTypeInfo() const;

// 0x59e070
template
const std::type_info &ReflectClass<CommPacketPreGameClientState>::getTypeInfo() const;

// 0x59e080
template
const std::type_info &ReflectClass<FileTransferStatus>::getTypeInfo() const;

// 0x59ead0
void registerCommPacketPreGameClientState()
{
    g_reflectRegistry->addClass<CommPacketPreGameClientState>("CommPacketPreGameClientState", "CommPacket");
    reflectMember("CommPacketPreGameClientState", "CivilizationId", &CommPacketPreGameClientState::setCivilizationId,
                  &CommPacketPreGameClientState::getCivilizationId, &CommPacketPreGameClientState::getCivilizationId);
    reflectMember("CommPacketPreGameClientState", "ScenarioPlayerIndex",
                  &CommPacketPreGameClientState::setScenarioPlayerIndex,
                  &CommPacketPreGameClientState::getScenarioPlayerIndex,
                  &CommPacketPreGameClientState::getScenarioPlayerIndex);
    reflectMember("CommPacketPreGameClientState", "TeamIndex", &CommPacketPreGameClientState::setTeamIndex,
                  &CommPacketPreGameClientState::getTeamIndex, &CommPacketPreGameClientState::getTeamIndex);
    reflectMember("CommPacketPreGameClientState", "IsInLobby", &CommPacketPreGameClientState::setIsInLobby,
                  &CommPacketPreGameClientState::getIsInLobby, &CommPacketPreGameClientState::getIsInLobby);
    reflectMember("CommPacketPreGameClientState", "IsReady", &CommPacketPreGameClientState::setIsReady,
                  &CommPacketPreGameClientState::getIsReady, &CommPacketPreGameClientState::getIsReady);
    reflectMember("CommPacketPreGameClientState", "DatFileCrc", &CommPacketPreGameClientState::setDatFileCrc,
                  &CommPacketPreGameClientState::getDatFileCrc, &CommPacketPreGameClientState::getDatFileCrc);
    reflectMember("CommPacketPreGameClientState", "MultiPlayerGameVersion",
                  &CommPacketPreGameClientState::setMultiPlayerGameVersion,
                  &CommPacketPreGameClientState::getMultiPlayerGameVersion,
                  &CommPacketPreGameClientState::getMultiPlayerGameVersion);
    reflectMember("CommPacketPreGameClientState", "FileTransferStatuses",
                  &CommPacketPreGameClientState::setFileTransferStatuses,
                  &CommPacketPreGameClientState::getFileTransferStatuses,
                  &CommPacketPreGameClientState::getFileTransferStatuses);
    reflectMember("CommPacketPreGameClientState", "WorkshopSubscribeStatus",
                  &CommPacketPreGameClientState::setWorkshopSubscribeStatus,
                  &CommPacketPreGameClientState::getWorkshopSubscribeStatus,
                  &CommPacketPreGameClientState::getWorkshopSubscribeStatus);
}

// 0x59f100
void registerFileTransferStatus()
{
    g_reflectRegistry->add(new ReflectClass<FileTransferStatus>("FileTransferStatus"));
    reflectMember("FileTransferStatus", "UniqueFile", &FileTransferStatus::setUniqueFile,
                  &FileTransferStatus::getUniqueFile, &FileTransferStatus::getUniqueFile);
    reflectMember("FileTransferStatus", "ProgressOrNegative1IfError",
                  &FileTransferStatus::setProgressOrNegative1IfError,
                  &FileTransferStatus::getProgressOrNegative1IfError,
                  &FileTransferStatus::getProgressOrNegative1IfError);
}

// 0x59f350
void registerWorkshopSubscribeStatus()
{
    g_reflectRegistry->add(new ReflectClass<WorkshopSubscribeStatus>("WorkshopSubscribeStatus"));
    reflectMember("WorkshopSubscribeStatus", "WorkshopId", &WorkshopSubscribeStatus::setWorkshopId,
                  &WorkshopSubscribeStatus::getWorkshopId, &WorkshopSubscribeStatus::getWorkshopId);
    reflectMember("WorkshopSubscribeStatus", "ProgressOrNegative1IfError",
                  &WorkshopSubscribeStatus::setProgressOrNegative1IfError,
                  &WorkshopSubscribeStatus::getProgressOrNegative1IfError,
                  &WorkshopSubscribeStatus::getProgressOrNegative1IfError);
}

// 0x59f5d0
void CommPacketPreGameClientState::setFromPlayer(const GameOptionsPlayer *player, bool takeChoices)
{
    if (takeChoices) {
        m_civilizationId = static_cast<CivType>(player->mCivilizationChoice.getGameCivilizationId());
        m_teamIndex = static_cast<Team::Id>(player->mResolvedTeam);
        m_scenarioPlayerIndex = player->mScenarioPlayerIndex;
    }
    else {
        m_civilizationId = RANDOM_CIV;
        m_teamIndex = Team::TEAM_SELF;
        m_scenarioPlayerIndex = g_nullScenarioPlayerIndex;
    }
    m_datFileCrc = player->mDatFileCrc;
    m_multiPlayerGameVersion = player->mMultiPlayerGameVersion;
}

// 0x5a01a0 (the reflection's writer, kept out of line)
template
Result Serializer<FileTransferStatus>::write(OmJson &json, const FileTransferStatus &value);

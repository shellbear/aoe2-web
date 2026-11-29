// steamprovider.cpp: the network provider of an offline Steam, for the browser
// build (written by unit R from what the game asks of it). The comm handler makes it
// (TComm_Provider_Steam, game/comm/providers/steam/steam_com_provider.h) and
// starts it; it has no lobbies, statistics or network, and its workshop has
// no mods: its start does what TComm_Workshop_Steam's start (0x5c3460) does
// with the option NOMODS, which hands ModManager's onModsValidated (0x7ce440)
// to the main thread. The game's next update (Game::update,
// ProcessMainThreadCalls) runs it, and onModsValidated runs
// Game::GameSetupPostModManagerInit, the way to the main menu.

#include "Decomp/Placeholders.h"
#include "engine/core/log.h"
#include "engine/core/mainthread.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/comm/providers/icomm_workshop.h"
#include "game/comm/providers/steam/steam_com_provider.h"
#include "game/comm/commhandler/commplayer.h"

#include <steam/steam_api.h>

namespace {

class OfflineMatchmaking : public IComm_Matchmaking {
public:
    void start(IComm_Provider *, CommMatchmakingCallback *) override {}
    void vfunc_2() override {}
    void vfunc_3() override {}
    void vfunc_4() override {}
    void vfunc_5() override {}
    void vfunc_6() override {}
    void vfunc_7() override {}
    // No lobby: no member to kick.
    void kickMember(unsigned long long, unsigned char) override {}
    void vfunc_9() override {}
    void vfunc_10() override {}
    void vfunc_11() override {}
    // No lobby offline: no texts, and none taken.
    StringMap getSetupTexts(CommPreGameHostState *) override { return StringMap(); }
    bool setSetupTexts(const StringMap &) override { return false; }
    void vfunc_14() override {}
    void vfunc_15() override {}
    // No lobby offline.
    unsigned long long getLobbyId() override { return 0; }
    void vfunc_18() override {}
    void vfunc_19() override {}
    // No lobby offline: no member's packages.
    bool getMemberPackages(unsigned long long, std::vector<ref_ptr<DlcPackage>> *) override { return false; }
    void vfunc_22() override {}
    void vfunc_23() override {}
    void vfunc_24() override {}
    void vfunc_25() override {}
    void vfunc_26() override {}
    void vfunc_27() override {}
    // No statistics offline.
    int getUserStat(unsigned long long, const char *, int) override { return 0; }
};

class OfflineStats : public IComm_Stats {
public:
    void vfunc_1() override {}
    void vfunc_2() override {}
    void vfunc_3() override {}
    void vfunc_4() override {}
    void reportGameEnd(const GameEndReport &) override {}
    int getStat(int) override { return 0; }
    void vfunc_7() override {}
    void vfunc_8() override {}
    void vfunc_9() override {}
    void vfunc_10() override {}
    void vfunc_11() override {}
    void vfunc_12() override {}
    void vfunc_13() override {}
    void vfunc_14() override {}
    void vfunc_15() override {}
    void vfunc_16() override {}
    void vfunc_17() override {}
    void vfunc_18() override {}
    void vfunc_19() override {}
    void vfunc_20() override {}
    int getRank(int) override { return 0; }
    int getPlayerRating(CommPlayerIndexIncludingGaia) override { return 0; }
    void getRatings(int *, int *) override {}
    // No leaderboards offline: the ratings are not kept.
    void setPlayerRating(CommPlayerIndexExcludingGaia, int, int) override {}
    void vfunc_25() override {}
    void vfunc_26() override {}
    void vfunc_27() override {}
    void vfunc_28() override {}
    void vfunc_29() override {}
};

class OfflineWorkshop : public IComm_Workshop {
public:
    // TComm_Workshop_Steam's start with NOMODS (0x5c3460): its three log
    // lines, then the mods are valid at once.
    bool start() override
    {
        g_log->log(L"steam_com_workshop.cpp", 33, "Main", true, "Begin mod validation...");
        g_log->log(L"steam_com_workshop.cpp", 36, "Main", true,
                   "Skipping enumeration of mods due to commandline NOMODS...");
        g_log->log(L"steam_com_workshop.cpp", 37, "Mod", true, "Skipping enumeration of mods due to commandline NOMODS");
        QueueMainThreadCall([] { g_modManager->onModsValidated(); });
        return true;
    }
    void vfunc_2() override {}
    void vfunc_3() override {}
    void vfunc_4() override {}
    void vfunc_5() override {}
    // No mods offline: nothing to subscribe to.
    void subscribeItem(unsigned long long) override {}
    void vfunc_7() override {}
    // No mods offline.
    void useWorkshopItem(unsigned long long) override {}
    void vfunc_9() override {}
    void vfunc_10() override {}
};

} // namespace

TComm_Provider_Steam::TComm_Provider_Steam() : unk_0x25c0(NULL), m_callback(NULL)
{
}

TComm_Provider_Steam::~TComm_Provider_Steam()
{
}

// The lobbies are started with the comm handler as their owner, the
// workshop validates the mods. (The Steam provider also adds four players
// and the handler of its ticket packet: nothing offline uses them.)
void TComm_Provider_Steam::start(CommMatchmakingCallback *matchmakingCallback, CommProviderCallback *providerCallback)
{
    m_callback = providerCallback;
    m_matchmaking = new OfflineMatchmaking();
    m_matchmaking->start(this, matchmakingCallback);
    m_stats = new OfflineStats();
    m_workshop = new OfflineWorkshop();
    m_workshop->start();
}

// The comm handler's destructor: the parts go.
void TComm_Provider_Steam::vfunc_5()
{
    delete m_workshop;
    m_workshop = NULL;
    delete m_stats;
    m_stats = NULL;
    delete m_matchmaking;
    m_matchmaking = NULL;
}

// No network work to do in a frame.
bool TComm_Provider_Steam::vfunc_8()
{
    return false;
}

// The offline Steam's user (platform/web/steam.cpp): id 0.
unsigned long long TComm_Provider_Steam::getLocalSteamId()
{
    return SteamUser()->GetSteamID().ConvertToUint64();
}

// Offline there are no friends: only this computer's user has a name.
const char *TComm_Provider_Steam::getPersonaName(unsigned long long steamId)
{
    if (steamId == 0)
        return SteamFriends()->GetPersonaName();
    return "";
}

// Offline: SteamUser's BLoggedOn says no.
bool TComm_Provider_Steam::isLoggedOn()
{
    return SteamUser()->BLoggedOn();
}

// Offline: there is no one to send a packet to.
void TComm_Provider_Steam::sendPacket(unsigned long long, const void *, unsigned int, bool)
{
}

void TComm_Provider_Steam::vfunc_7()
{
}

void TComm_Provider_Steam::vfunc_9()
{
}

void TComm_Provider_Steam::vfunc_10()
{
}

void TComm_Provider_Steam::vfunc_11()
{
}

// No overlay: the page is not opened.
void TComm_Provider_Steam::vfunc_12(const char *)
{
}

// Offline: no network, so no connections (a multiplayer game's host, a
// client's join and its peers'; the comm handler asks only in one).
ref_ptr<CommP2PChannel> TComm_Provider_Steam::FUN_005bbc50()
{
    return ref_ptr<CommP2PChannel>();
}

ref_ptr<CommClientConnect> TComm_Provider_Steam::FUN_005bafe0(unsigned long long hostSteamId)
{
    return ref_ptr<CommClientConnect>();
}

ref_ptr<CommP2PChannel> TComm_Provider_Steam::FUN_005bb6b0(unsigned long long steamId)
{
    return ref_ptr<CommP2PChannel>();
}

void TComm_Provider_Steam::vfunc_16()
{
}

void TComm_Provider_Steam::vfunc_17()
{
}

// The Steamworks API for the browser build: no Steam client runs here.

#include <steam/steam_api.h>

bool SteamAPI_Init()
{
    return false;
}

void SteamAPI_Shutdown()
{
}

bool SteamAPI_RestartAppIfNecessary(uint32)
{
    return false;
}

void SteamAPI_WriteMiniDump(uint32, void *, uint32)
{
}

// No client runs the callbacks: a registered one is never called (an
// EditPanel's overlay callback).
void SteamAPI_RegisterCallback(CCallbackBase *, int)
{
}

void SteamAPI_UnregisterCallback(CCallbackBase *)
{
}

// The user of a Steam client that is not there: not logged on, no account.
class OfflineSteamUser : public ISteamUser {
public:
    HSteamUser GetHSteamUser() override { return 0; }
    bool BLoggedOn() override { return false; }
    CSteamID GetSteamID() override { return CSteamID(); }
};

ISteamUser *SteamUser()
{
    static OfflineSteamUser user;
    return &user;
}

// The applications of a Steam client that is not there: the game in English,
// owned with every expansion this version knows, none of them to download.
class OfflineSteamApps : public ISteamApps {
public:
    bool BIsSubscribed() override { return true; }
    bool BIsLowViolence() override { return false; }
    bool BIsCybercafe() override { return false; }
    bool BIsVACBanned() override { return false; }
    const char *GetCurrentGameLanguage() override { return "english"; }
    const char *GetAvailableGameLanguages() override { return "english"; }
    bool BIsSubscribedApp(uint32) override { return true; }
    bool BIsDlcInstalled(uint32) override { return true; }
    uint32 GetEarliestPurchaseUnixTime(uint32) override { return 0; }
    bool BIsSubscribedFromFreeWeekend() override { return false; }
    int GetDLCCount() override { return 0; }
    bool BGetDLCDataByIndex(int, uint32 *, bool *, char *, int) override { return false; }
    void InstallDLC(uint32) override {}
    void UninstallDLC(uint32) override {}
    void RequestAppProofOfPurchaseKey(uint32) override {}
    bool GetCurrentBetaName(char *, int) override { return false; }
    bool MarkContentCorrupt(bool) override { return false; }
    uint32 GetInstalledDepots(uint32, uint32 *, uint32) override { return 0; }
    uint32 GetAppInstallDir(uint32, char *folder, uint32 size) override
    {
        if (folder != NULL && size > 0)
            folder[0] = 0;
        return 0;
    }
    bool BIsAppInstalled(uint32) override { return true; }
    CSteamID GetAppOwner() override { return CSteamID(); }
    const char *GetLaunchQueryParam(const char *) override { return ""; }
    bool GetDlcDownloadProgress(uint32, uint64 *, uint64 *) override { return false; }
    // The build of the depot Steam installed; there is none (the version
    // text then reads 5.8.0).
    int GetAppBuildId() override { return 0; }
};

ISteamApps *SteamApps()
{
    static OfflineSteamApps apps;
    return &apps;
}

// The friends of a Steam client that is not there: the player's own name is
// that of a player without an account (a first profile takes it).
// No friends, groups or clans, and no overlay: the store cannot be opened.
class OfflineSteamFriends : public ISteamFriends {
public:
    const char *GetPersonaName() override { return "Player"; }
    SteamAPICall_t SetPersonaName(const char *) override { return 0; }
    EPersonaState GetPersonaState() override { return k_EPersonaStateOffline; }
    int GetFriendCount(int) override { return 0; }
    CSteamID GetFriendByIndex(int, int) override { return CSteamID(); }
    EFriendRelationship GetFriendRelationship(CSteamID) override { return k_EFriendRelationshipNone; }
    EPersonaState GetFriendPersonaState(CSteamID) override { return k_EPersonaStateOffline; }
    const char *GetFriendPersonaName(CSteamID) override { return ""; }
    bool GetFriendGamePlayed(CSteamID, FriendGameInfo_t *) override { return false; }
    const char *GetFriendPersonaNameHistory(CSteamID, int) override { return ""; }
    int GetFriendSteamLevel(CSteamID) override { return 0; }
    const char *GetPlayerNickname(CSteamID) override { return NULL; }
    int GetFriendsGroupCount() override { return 0; }
    FriendsGroupID_t GetFriendsGroupIDByIndex(int) override { return -1; }
    const char *GetFriendsGroupName(FriendsGroupID_t) override { return NULL; }
    int GetFriendsGroupMembersCount(FriendsGroupID_t) override { return 0; }
    void GetFriendsGroupMembersList(FriendsGroupID_t, CSteamID *, int) override {}
    bool HasFriend(CSteamID, int) override { return false; }
    int GetClanCount() override { return 0; }
    CSteamID GetClanByIndex(int) override { return CSteamID(); }
    const char *GetClanName(CSteamID) override { return ""; }
    const char *GetClanTag(CSteamID) override { return ""; }
    bool GetClanActivityCounts(CSteamID, int *, int *, int *) override { return false; }
    SteamAPICall_t DownloadClanActivityCounts(CSteamID *, int) override { return 0; }
    int GetFriendCountFromSource(CSteamID) override { return 0; }
    CSteamID GetFriendFromSourceByIndex(CSteamID, int) override { return CSteamID(); }
    bool IsUserInSource(CSteamID, CSteamID) override { return false; }
    void SetInGameVoiceSpeaking(CSteamID, bool) override {}
    void ActivateGameOverlay(const char *) override {}
    void ActivateGameOverlayToUser(const char *, CSteamID) override {}
    void ActivateGameOverlayToWebPage(const char *) override {}
};

ISteamFriends *SteamFriends()
{
    static OfflineSteamFriends friends;
    return &friends;
}

// The statistics and achievements of a Steam client that is not there:
// nothing is kept and nothing is reported (ModManager's pre-order check sets
// ACHIEVEMENT_PREORDER, src/modmanager.cpp).
class OfflineSteamUserStats : public ISteamUserStats {
public:
    bool RequestCurrentStats() override { return false; }
    bool GetStat(const char *, int32 *) override { return false; }
    bool GetStat(const char *, float *) override { return false; }
    bool SetStat(const char *, int32) override { return false; }
    bool SetStat(const char *, float) override { return false; }
    bool UpdateAvgRateStat(const char *, float, double) override { return false; }
    bool GetAchievement(const char *, bool *) override { return false; }
    bool SetAchievement(const char *) override { return false; }
};

ISteamUserStats *SteamUserStats()
{
    static OfflineSteamUserStats stats;
    return &stats;
}

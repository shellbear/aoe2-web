// The part of the Steamworks API the game calls, declared as the Steamworks SDK
// declares it. The Windows build links steam_api.dll; the browser build links
// platform/web/steam.cpp instead.

#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_MSC_VER)
#define S_API extern "C" __declspec(dllimport)
#define S_CALLTYPE __cdecl
#else
#define S_API extern "C"
#define S_CALLTYPE
#endif

typedef int32_t int32;
typedef uint32_t uint32;
typedef uint64_t uint64;
typedef int32_t HSteamUser;

class CSteamID {
public:
    CSteamID() : m_unAll64Bits(0) {}
    uint64 ConvertToUint64() const { return m_unAll64Bits; }

private:
    uint64 m_unAll64Bits;
};

class ISteamUser {
public:
    virtual HSteamUser GetHSteamUser() = 0;
    virtual bool BLoggedOn() = 0;
    virtual CSteamID GetSteamID() = 0;
};

// The applications and their content: whether the player owns them, the
// languages, the installed DLC, the build.
class ISteamApps {
public:
    virtual bool BIsSubscribed() = 0;
    virtual bool BIsLowViolence() = 0;
    virtual bool BIsCybercafe() = 0;
    virtual bool BIsVACBanned() = 0;
    virtual const char *GetCurrentGameLanguage() = 0;
    virtual const char *GetAvailableGameLanguages() = 0;
    virtual bool BIsSubscribedApp(uint32 appID) = 0;
    virtual bool BIsDlcInstalled(uint32 appID) = 0;
    virtual uint32 GetEarliestPurchaseUnixTime(uint32 nAppID) = 0;
    virtual bool BIsSubscribedFromFreeWeekend() = 0;
    virtual int GetDLCCount() = 0;
    virtual bool BGetDLCDataByIndex(int iDLC, uint32 *pAppID, bool *pbAvailable, char *pchName,
                                    int cchNameBufferSize) = 0;
    virtual void InstallDLC(uint32 nAppID) = 0;
    virtual void UninstallDLC(uint32 nAppID) = 0;
    virtual void RequestAppProofOfPurchaseKey(uint32 nAppID) = 0;
    virtual bool GetCurrentBetaName(char *pchName, int cchNameBufferSize) = 0;
    virtual bool MarkContentCorrupt(bool bMissingFilesOnly) = 0;
    virtual uint32 GetInstalledDepots(uint32 appID, uint32 *pvecDepots, uint32 cMaxDepots) = 0;
    virtual uint32 GetAppInstallDir(uint32 appID, char *pchFolder, uint32 cchFolderBufferSize) = 0;
    virtual bool BIsAppInstalled(uint32 appID) = 0;
    virtual CSteamID GetAppOwner() = 0;
    virtual const char *GetLaunchQueryParam(const char *pchKey) = 0;
    virtual bool GetDlcDownloadProgress(uint32 nAppID, uint64 *punBytesDownloaded, uint64 *punBytesTotal) = 0;
    virtual int GetAppBuildId() = 0;
};
S_API ISteamApps *S_CALLTYPE SteamApps();

typedef uint32 AppId_t;
typedef uint64 SteamAPICall_t;
typedef int16_t FriendsGroupID_t;
enum EPersonaState { k_EPersonaStateOffline = 0 };
enum EFriendRelationship { k_EFriendRelationshipNone = 0 };
struct FriendGameInfo_t;

// The player's friends (SteamFriends015, as the SDK of the time declares it,
// to the slot the game reaches): the game asks for the player's own name and
// opens the overlay's browser on the store (slot 30).
class ISteamFriends {
public:
    virtual const char *GetPersonaName() = 0;
    virtual SteamAPICall_t SetPersonaName(const char *pchPersonaName) = 0;
    virtual EPersonaState GetPersonaState() = 0;
    virtual int GetFriendCount(int iFriendFlags) = 0;
    virtual CSteamID GetFriendByIndex(int iFriend, int iFriendFlags) = 0;
    virtual EFriendRelationship GetFriendRelationship(CSteamID steamIDFriend) = 0;
    virtual EPersonaState GetFriendPersonaState(CSteamID steamIDFriend) = 0;
    virtual const char *GetFriendPersonaName(CSteamID steamIDFriend) = 0;
    virtual bool GetFriendGamePlayed(CSteamID steamIDFriend, FriendGameInfo_t *pFriendGameInfo) = 0;
    virtual const char *GetFriendPersonaNameHistory(CSteamID steamIDFriend, int iPersonaName) = 0;
    virtual int GetFriendSteamLevel(CSteamID steamIDFriend) = 0;
    virtual const char *GetPlayerNickname(CSteamID steamIDPlayer) = 0;
    virtual int GetFriendsGroupCount() = 0;
    virtual FriendsGroupID_t GetFriendsGroupIDByIndex(int iFG) = 0;
    virtual const char *GetFriendsGroupName(FriendsGroupID_t friendsGroupID) = 0;
    virtual int GetFriendsGroupMembersCount(FriendsGroupID_t friendsGroupID) = 0;
    virtual void GetFriendsGroupMembersList(FriendsGroupID_t friendsGroupID, CSteamID *pOutSteamIDMembers,
                                            int nMembersCount) = 0;
    virtual bool HasFriend(CSteamID steamIDFriend, int iFriendFlags) = 0;
    virtual int GetClanCount() = 0;
    virtual CSteamID GetClanByIndex(int iClan) = 0;
    virtual const char *GetClanName(CSteamID steamIDClan) = 0;
    virtual const char *GetClanTag(CSteamID steamIDClan) = 0;
    virtual bool GetClanActivityCounts(CSteamID steamIDClan, int *pnOnline, int *pnInGame, int *pnChatting) = 0;
    virtual SteamAPICall_t DownloadClanActivityCounts(CSteamID *psteamIDClans, int cClansToRequest) = 0;
    virtual int GetFriendCountFromSource(CSteamID steamIDSource) = 0;
    virtual CSteamID GetFriendFromSourceByIndex(CSteamID steamIDSource, int iFriend) = 0;
    virtual bool IsUserInSource(CSteamID steamIDUser, CSteamID steamIDSource) = 0;
    virtual void SetInGameVoiceSpeaking(CSteamID steamIDUser, bool bSpeaking) = 0;
    virtual void ActivateGameOverlay(const char *pchDialog) = 0;
    virtual void ActivateGameOverlayToUser(const char *pchDialog, CSteamID steamID) = 0;
    virtual void ActivateGameOverlayToWebPage(const char *pchURL) = 0;
};
S_API ISteamFriends *S_CALLTYPE SteamFriends();

// The player's statistics and achievements; the game sets achievements
// (ModManager's pre-order check sets ACHIEVEMENT_PREORDER, slot 7).
class ISteamUserStats {
public:
    virtual bool RequestCurrentStats() = 0;
    virtual bool GetStat(const char *pchName, int32 *pData) = 0;
    virtual bool GetStat(const char *pchName, float *pData) = 0;
    virtual bool SetStat(const char *pchName, int32 nData) = 0;
    virtual bool SetStat(const char *pchName, float fData) = 0;
    virtual bool UpdateAvgRateStat(const char *pchName, float flCountThisSession, double dSessionLength) = 0;
    virtual bool GetAchievement(const char *pchName, bool *pbAchieved) = 0;
    virtual bool SetAchievement(const char *pchName) = 0;
};
S_API ISteamUserStats *S_CALLTYPE SteamUserStats();

S_API bool S_CALLTYPE SteamAPI_Init();
S_API void S_CALLTYPE SteamAPI_Shutdown();
S_API bool S_CALLTYPE SteamAPI_RestartAppIfNecessary(uint32 unOwnAppID);
S_API ISteamUser *S_CALLTYPE SteamUser();
S_API void S_CALLTYPE SteamAPI_WriteMiniDump(uint32 uStructuredExceptionCode, void *pvExceptionInfo, uint32 uBuildID);

// The callbacks: an object the Steam client calls with the result of an event
// once SteamAPI_RunCallbacks runs, registered for the event's number. As the
// SDK of the time declares them (steam_api.h): CCallbackImpl<size>'s table
// holds its two Run slots and the size of the event (an EditPanel's at
// 0x9b22a4, CCallback<EditPanel, GameOverlayActivated_t>'s at 0x9b22b4).
class CCallbackBase {
public:
    CCallbackBase()
    {
        m_nCallbackFlags = 0;
        m_iCallback = 0;
    }
    // Not a virtual destructor: the interface crosses the DLL's boundary.
    virtual void Run(void *pvParam) = 0;
    virtual void Run(void *pvParam, bool bIOFailure, SteamAPICall_t hSteamAPICall) = 0;
    int GetICallback() { return m_iCallback; }
    virtual int GetCallbackSizeBytes() = 0;

protected:
    enum { k_ECallbackFlagsRegistered = 0x01, k_ECallbackFlagsGameServer = 0x02 };
    uint8_t m_nCallbackFlags;
    int m_iCallback;
};

S_API void S_CALLTYPE SteamAPI_RegisterCallback(CCallbackBase *pCallback, int iCallback);
S_API void S_CALLTYPE SteamAPI_UnregisterCallback(CCallbackBase *pCallback);

template <int sizeof_P>
class CCallbackImpl : protected CCallbackBase {
public:
    ~CCallbackImpl()
    {
        if (m_nCallbackFlags & k_ECallbackFlagsRegistered)
            SteamAPI_UnregisterCallback(this);
    }
    void SetGameserverFlag(bool bGameserver)
    {
        if (bGameserver)
            m_nCallbackFlags |= k_ECallbackFlagsGameServer;
    }

protected:
    virtual void Run(void *pvParam) = 0;
    virtual void Run(void *pvParam, bool /*bIOFailure*/, SteamAPICall_t /*hSteamAPICall*/) { Run(pvParam); }
    virtual int GetCallbackSizeBytes() { return sizeof_P; }
};

// An object's method called with an event of the type P.
template <class T, class P, bool bGameServer = false>
class CCallback : public CCallbackImpl<sizeof(P)> {
public:
    typedef void (T::*func_t)(P *);

    CCallback(T *pObj, func_t func) : m_pObj(NULL), m_Func(NULL)
    {
        if (bGameServer)
            this->SetGameserverFlag(true);
        Register(pObj, func);
    }
    void Register(T *pObj, func_t func)
    {
        if (!pObj || !func)
            return;
        if (this->m_nCallbackFlags & CCallbackBase::k_ECallbackFlagsRegistered)
            Unregister();
        m_pObj = pObj;
        m_Func = func;
        SteamAPI_RegisterCallback(this, P::k_iCallback);
    }
    void Unregister() { SteamAPI_UnregisterCallback(this); }

protected:
    virtual void Run(void *pvParam) { (m_pObj->*m_Func)((P *)pvParam); }

    T *m_pObj;
    func_t m_Func;
};

// The overlay was opened or closed (k_iSteamFriendsCallbacks + 31).
struct GameOverlayActivated_t {
    enum { k_iCallback = 300 + 31 };
    uint8_t m_bActive;      // true when it was opened
};

// steam_com_provider.h: the network provider that goes through Steam
// (TComm_Provider_Steam, by RTTI). Partly reconstructed: only the
// registration of its packet with the reflection. The provider itself is
// replaced in the browser (offline, platform/web): the class is declared
// here as the comm handler, which makes it, needs it.
//
// Original path: game/comm/providers/steam/steam_com_provider.cpp is the path
// its checks pass; the header's is not known.

#pragma once

#include <stddef.h>

#include <vector>

#include "game/comm/providers/icomm_provider.h"

// 0x25f8 bytes. The executable's constructor (0x5b9f70) also registers two
// Steam callbacks (an overlay's and a failed P2P session's, at +0x25d0 and
// +0x25e4); its slot 1 (0x5ba470) makes and starts the lobbies
// (TComm_Matchmaking_Steam, 0x5b1d00), the statistics (TComm_Stats_Steam,
// 0x5bd0c0) and the workshop (TComm_Workshop_Steam, 0x5c2ce0, whose start,
// 0x5c3460, has the main thread call ModManager's onModsValidated when
// NOMODS is given), and slot 5 (0x5baef0) lets them go. The slots' addresses
// are listed for the browser's replacement; their arguments are those
// IComm_Provider declares.
class TComm_Provider_Steam : public IComm_Provider {
public:
    TComm_Provider_Steam();                                                     // 0x5b9f70
    ~TComm_Provider_Steam();                                                    // slot 0, 0x5ba210 (deleting)
    void start(CommMatchmakingCallback *matchmakingCallback,
               CommProviderCallback *providerCallback) override;                // slot 1, 0x5ba470
    unsigned long long getLocalSteamId() override;                              // 0x5ba400
    const char *getPersonaName(unsigned long long steamId) override;            // 0x5ba430
    bool isLoggedOn() override;                                                 // 0x5ba6d0
    void vfunc_5() override;                                                    // 0x5baef0
    void sendPacket(unsigned long long steamId, const void *data, unsigned int size, bool reliable) override; // 0x5ba840
    void vfunc_7() override;                                                    // 0x5bc160
    bool vfunc_8() override;                                                    // 0x5ba690
    void vfunc_9() override;                                                    // 0x5ba780
    void vfunc_10() override;                                                   // 0x5bafb0
    void vfunc_11() override;                                                   // 0x5ba330
    void vfunc_12(const char *url) override;                                                   // 0x5baed0
    ref_ptr<CommP2PChannel> FUN_005bbc50() override;                            // 0x5bbc50
    ref_ptr<CommClientConnect> FUN_005bafe0(unsigned long long hostSteamId) override; // 0x5bafe0
    ref_ptr<CommP2PChannel> FUN_005bb6b0(unsigned long long steamId) override;  // 0x5bb6b0
    void vfunc_16() override;                                                   // 0x5ba300
    void vfunc_17() override;                                                   // 0x5bb1f0

    // TODO(decomp): the type of the list at +0x25b4 is not settled (the
    // destructor frees it as a std::vector, 0x432840).
    std::vector<int> unk_0x25b4;                // +0x25b4
    void *unk_0x25c0;                           // +0x25c0, 0x28 bytes made by slot 1 (0x5b8a70)
    CommProviderCallback *m_callback;           // +0x25c4, slot 1's second argument
    char unk_0x25c8[0x8];
    char unk_0x25d0[0x28];                      // +0x25d0, the two Steam callbacks (CCallback<...>)
};

// Registers the provider's packet with the reflection (0x5bc150).
void registerSteamComProvider();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TComm_Provider_Steam, unk_0x25b4) == 0x25b4, "");
static_assert(offsetof(TComm_Provider_Steam, m_callback) == 0x25c4, "");
static_assert(sizeof(TComm_Provider_Steam) == 0x25f8, "");
#endif

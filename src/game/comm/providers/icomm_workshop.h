// icomm_workshop.h: the interface of the network code to the shared mods
// (IComm_Workshop, by RTTI). The provider makes one (IComm_Provider +0x2590)
// and starts it (slot 1); through Steam it is TComm_Workshop_Steam
// (game/comm/providers/steam/steam_com_workshop.cpp, 0x140 bytes), which the
// browser replaces (no mods). Only the constructor is reconstructed
// (icomm_workshop.cpp); the slots keep their numbers but slot 1.
//
// Original path: not known; game/comm/providers/icomm_workshop.h is
// provisional.

#pragma once

class IComm_Workshop {
public:
    IComm_Workshop();                               // 0x5b0880
    // Inline: the deleting destructor (0x5b08a0, slot 0) only stores the
    // virtual table.
    virtual ~IComm_Workshop() {}
    // Slot 1: validates the mods, then has the main thread call ModManager's
    // onModsValidated (with NOMODS at once: TComm_Workshop_Steam's slot 1,
    // 0x5c3460). True.
    virtual bool start() = 0;
    virtual void vfunc_2() = 0;
    virtual void vfunc_3() = 0;
    virtual void vfunc_4() = 0;
    virtual void vfunc_5() = 0;
    // Slot 6: subscribes to a workshop item (through Steam, ISteamUGC's
    // SubscribeItem with a call result: TComm_Workshop_Steam's 0x5c5ac0). The
    // Game tab asks it for a lobby's mod the player lacks (0x64a670).
    virtual void subscribeItem(unsigned long long id) = 0;
    virtual void vfunc_7() = 0;
    // Slot 8: told of the workshop item of the mod a lobby's game plays,
    // once it is installed (the game setup screen's 0x65f730).
    virtual void useWorkshopItem(unsigned long long id) = 0;
    virtual void vfunc_9() = 0;
    virtual void vfunc_10() = 0;
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(IComm_Workshop) == 0x4, "");
#endif

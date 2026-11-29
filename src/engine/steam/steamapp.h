// steamapp.h: the game's applications on Steam (SteamApp: the game and each
// of its expansions), and the options of the command line that make the
// game act as if one were owned or not (steamapp.cpp).
//
// Original path: not known; engine/steam/steamapp.h is provisional. The
// class name and its enumeration's are from RTTI
// (EnumCommandLineHandler<SteamApp::SubscriptionState>); the names of the
// values are ours but for HIDDEN, the one name the options take. The other
// names are ours; those of the methods fit the order of the decorated names
// in steamapp.cpp (they sort behind the deleting destructors and in front of
// std::vector's _Buy, so they start with a capital letter).

#pragma once

#include <stddef.h>

#include "engine/core/enumcommandlinehandler.h"

class CommandLine;

// A Steam application, 0x88 bytes. Each has an option of the command line,
// "<name>_HIDDEN", that makes the game act as though it did not exist.
class SteamApp {
public:
    // What the player has of an application. A table of four letters keeps
    // them in this order, "husi" (0xaace24).
    enum SubscriptionState {
        HIDDEN = 0,             // as if it did not exist on Steam
        UNSUBSCRIBED = 1,       // not owned
        SUBSCRIBED = 2,         // owned (ISteamApps::BIsSubscribedApp)
        INSTALLED = 3,          // owned and installed (ISteamApps::BIsDlcInstalled)
    };

    // Registers the application's option, "Simulate <name> ownership", in
    // the category of the Steam applications. The destructor is the
    // compiler's: inline, each static object's (0x9a98a0) expands the
    // option's.
    SteamApp(int appId, const char *name, int hiddenWhenNotOwned);  // 0x46fa20

    // The state the option forces when it is given, else INSTALLED when
    // Steam has the application installed, SUBSCRIBED when the player owns
    // it, else UNSUBSCRIBED, or HIDDEN for an application that is to be
    // hidden when it is not owned.
    SubscriptionState GetSubscriptionState();                       // 0x46fd10
    // A state's letter in "husi", and the state of a letter (HIDDEN for one
    // that is not there).
    static char ToChar(SubscriptionState state);                    // 0x46fd70
    static SubscriptionState ToSubscriptionState(char letter);      // 0x46fd80

    int m_appId;                                        // +0x0
    int unk_0x4;                                        // +0x4, not set by the constructor
    int m_hiddenWhenNotOwned;                           // +0x8
    const char *m_name;                                 // +0xc
    EnumCommandLineHandler<SubscriptionState> m_option; // +0x10
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(EnumCommandLineHandler<SteamApp::SubscriptionState>, m_set) == 0x40, "");
static_assert(offsetof(EnumCommandLineHandler<SteamApp::SubscriptionState>, m_value) == 0x44, "");
static_assert(offsetof(EnumCommandLineHandler<SteamApp::SubscriptionState>, m_callback) == 0x48, "");
static_assert(offsetof(EnumCommandLineHandler<SteamApp::SubscriptionState>, m_values) == 0x70, "");
static_assert(sizeof(EnumCommandLineHandler<SteamApp::SubscriptionState>) == 0x78, "");
static_assert(offsetof(SteamApp, m_option) == 0x10, "");
static_assert(sizeof(SteamApp) == 0x88, "");
#endif

// Adds the category of the Steam applications' options to the command line
// (0x4700b0). Engine::create calls it eighth.
void installSteamAppOptions(CommandLine *commandLine);

// steamapp.cpp: the game's applications on Steam (steamapp.h): SteamApp, its
// command-line options (the category "SteamApp", the table of the values its
// options take, and the function that adds the category, which
// Engine::create calls eighth) and the instances of
// EnumCommandLineHandler<SteamApp::SubscriptionState>'s members
// (engine/core/enumcommandlinehandler.h).
//
// Original path: not known (provisional). The file runs from 0x46f570 to
// 0x470360:
// - in front of it lie the last methods of the streaming sound player
//   (0x46f3f0, engine/sound); 0x46f570, std::_Destroy_range for the table's
//   entries, opens the instances of templates (`??$`) that come first in a
//   file.
// - then, in the order of their decorated names: the constructors (the
//   table's, 0x46f730; EnumCommandLineHandler's, 0x46f780; std::vector's
//   copy; the entry's copy; SteamApp's, 0x46fa20), the destructors (from
//   0x46fb10, the entry's at 0x46fc20), EnumCommandLineHandler's deleting
//   destructor (0x46fc80), SteamApp's state of ownership (0x46fd10) and the
//   conversions of a state to and from its letter (0x46fd70, 0x46fd80),
//   std::vector's _Buy and _Tidy, the handler's apply (0x46fee0), getValue
//   (0x46ff10) and help (0x46ff20), the adder, the handler's isSet
//   (0x4700d0) and parse (0x4700e0), and last SteamSystem's create
//   (0x4701f0) and destroy (0x4702e0).
// - from 0x470360 a constructor starts the next file.
// Its static initialisers are 147 (0x410b70, the category) and 148
// (0x410c30, the table); its data run from the category (0xada258) to the
// table (0xada294, 12 bytes). The letters of the states lie in .data
// (0xaace24).
//
// The adder's name is ours, of the form all the adders take; it sorts
// between the handler's help and isSet.
//
// SteamSystem's create and destroy (0x4701f0, 0x4702e0) are not written here:
// the browser build replaces them (platform/web/subsystems.cpp), and the
// Windows build would have them talk to the Steam client.
//
// Not written here, as they come from templates or from the compiler:
//   0x46f570 to 0x46f680   std::_Destroy_range, the vector's construction
//                          from a list (_Range_construct_or_tidy) and its
//                          copy of a range, for the table's entries
//   0x46f8d0               the vector's copy constructor (the entry's,
//                          0x46f990, is claimed below)
//   0x46fb10 to 0x46fbe0   the destructors of the vector's guard and the
//                          vector (the entry's, 0x46fc20, is claimed below)
//   0x46fc80               EnumCommandLineHandler's deleting destructor
//   0x46fda0, 0x46fe60     std::vector's _Buy and _Tidy
//
// The SteamApps objects (game/steamapps.cpp) are static, and their
// constructors put their options into this file's category: this file's
// static objects must be made first, as the original's order of object
// files has it (engine\ before game\).

#include "engine/steam/steamapp.h"

#include <vector>

#include <steam/steam_api.h>

#include "engine/core/commandline.h"
#include "engine/core/enumcommandlinehandler.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// 0x410b70 (static initialiser 147)
// The options. The category holds one option for each Steam application: an
// EnumCommandLineHandler<SteamApp::SubscriptionState> that SteamApp's
// constructor makes with the application's name ("BASEGAME", "DLC1", ...),
// the description "Simulate %s ownership" and the table below. Given as
// <name>_HIDDEN, it makes the game act as though the application did not
// exist on Steam. The names sort as the static initialisers' addresses do.
static CommandLineCategory s_commandLineOptions("SteamApp");   // 0xada258
// 0x410c30 (static initialiser 148)
static CommandLineEnumValues<SteamApp::SubscriptionState> s_subscriptionStates({
    {"HIDDEN", SteamApp::HIDDEN, "Doesn't Exist on steam"},
});   // 0xada294

// The letters of the states, in their order (0xaace24).
static char s_stateLetters[4] = {'h', 'u', 's', 'i'};

// The instances of the templates' members (steamapp.cpp is the only file
// that makes a table or a handler).

// 0x46f730
template
CommandLineEnumValues<SteamApp::SubscriptionState>::CommandLineEnumValues(
    const std::vector<CommandLineEnumValues<SteamApp::SubscriptionState>::Entry> &entries);

// 0x46f780
template
EnumCommandLineHandler<SteamApp::SubscriptionState>::EnumCommandLineHandler(
    CommandLineCategory *category, const CommandLineEnumValues<SteamApp::SubscriptionState> *values,
    const char *name, const char *description, std::function<void(SteamApp::SubscriptionState)> callback);

// 0x46f990
// The table entry's copy constructor (the compiler's,
// engine/core/enumcommandlinehandler.h), kept out of line.
KEPT_OUT_OF_LINE_CALLED(CommandLineEnumValues<SteamApp::SubscriptionState>::Entry::Entry);

// 0x46fa20
SteamApp::SteamApp(int appId, const char *name, int hiddenWhenNotOwned)
    : m_appId(appId), m_hiddenWhenNotOwned(hiddenWhenNotOwned), m_name(name),
      m_option(&s_commandLineOptions, &s_subscriptionStates, name, String("Simulate %s ownership", name).cString())
{
}

// 0x46fc20
// The table entry's destructor (the compiler's), likewise.
KEPT_OUT_OF_LINE_CALLED(CommandLineEnumValues<SteamApp::SubscriptionState>::Entry::~Entry);

// 0x46fd10
SteamApp::SubscriptionState SteamApp::GetSubscriptionState()
{
    if (m_option.isSet())
        return m_option.getValue();
    if (SteamApps()->BIsDlcInstalled(m_appId))
        return INSTALLED;
    if (SteamApps()->BIsSubscribedApp(m_appId))
        return SUBSCRIBED;
    return m_hiddenWhenNotOwned == 0 ? UNSUBSCRIBED : HIDDEN;
}

// 0x46fd70
char SteamApp::ToChar(SubscriptionState state)
{
    return s_stateLetters[state];
}

// 0x46fd80
SteamApp::SubscriptionState SteamApp::ToSubscriptionState(char letter)
{
    for (unsigned int i = 0; i < 4; i++) {
        if (s_stateLetters[i] == letter)
            return (SubscriptionState)i;
    }
    return HIDDEN;
}

// 0x46fee0
template
void EnumCommandLineHandler<SteamApp::SubscriptionState>::apply() const;

// 0x46ff10
template
SteamApp::SubscriptionState EnumCommandLineHandler<SteamApp::SubscriptionState>::getValue() const;

// 0x46ff20
template
String EnumCommandLineHandler<SteamApp::SubscriptionState>::help(int depth) const;

// 0x4700b0
void installSteamAppOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x4700d0
template
bool EnumCommandLineHandler<SteamApp::SubscriptionState>::isSet() const;

// 0x4700e0
template
void EnumCommandLineHandler<SteamApp::SubscriptionState>::parse(const std::vector<String> &arguments);

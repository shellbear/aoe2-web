// steamstoreprompt.h: the questions that offer to open the Steam store on
// content the player lacks: a data set not installed or not bought. Partly
// reconstructed: steamstoreprompt.cpp says what is written.
//
// Original path: not known; game/ui/steamstoreprompt.cpp is provisional, and
// so are the names.

#pragma once

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/steam/steamapp.h"

class DlcPackage;
class Panel;

// The question for the game's own application (221380) when a data set is
// not installed (or, for UNSUBSCRIBED, not bought): the message, then "go to
// the Steam store?". The panel is not read. 0x7043c0.
void promptDataSetFromStore(Panel *unused, SteamApp::SubscriptionState state);
// The question itself, on the top screen: the message and "go to the Steam
// store?"; yes opens the address in the Steam overlay. The panel is not
// read. 0x704730.
void promptSteamStore(Panel *unused, const char *message, const char *url);
// The question for the packages a file needs that are not installed: their
// names after the message; the store's page of the only one's first Steam
// application, else the game's. The panel is not read. 0x704440.
void promptPackagesFromStore(Panel *unused, const std::vector<ref_ptr<DlcPackage> > &packages);

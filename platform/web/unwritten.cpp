// The virtual functions of partly reconstructed classes that are not written
// yet, defined here as stops.
//
// A missing function is a stop by itself in the browser build: the linker
// leaves it to the page, which ends the run when it is called. A class's
// virtual table cannot be left out that way. Clang (the Itanium C++ ABI)
// emits it with the class's first virtual function defined outside the
// class, and without that function no file has it; Visual C++ emits it with
// every constructor, so the original build does not need this file. Each
// definition goes when the function is written in its own file.

#include <stdio.h>
#include <stdlib.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/panelsystem.h"
#include "game/campaign/achievementssequenceitem.h"
#include "game/campaign/moviesequenceitem.h"
#include "game/campaign/newdlccampaign.h"
#include "game/campaign/olddlccampaign.h"
#include "game/campaign/slideshow.h"
#include "game/comm/commfiletransfer.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/randommap/randommapfileextension.h"
#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/scenario/campaignfile.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/settings/gameoptions.h"
#include "game/settings/playerprofile.h"

// Defined by tools/build_web.py --explore, which carries on past a stop.
extern "C" void explore_reached(const char *name) __attribute__((weak));

// Stops the run at a function that is not reconstructed yet, as a missing
// function does.
static void NotReconstructed(const char *name)
{
    if (explore_reached != NULL) {
        explore_reached(name);
        return;
    }
    printf("missing function: %s\n", name);
    abort();
}

// --- game/campaign ------------------------------------------------------------------------

// 0x5438f0

// 0x559a70
// 0x559ba0
// 0x559c60
// 0x559e50
// 0x559f00
// 0x55a470
// 0x55aa70

// --- the streams of the game's files ----------------------------------------------------------


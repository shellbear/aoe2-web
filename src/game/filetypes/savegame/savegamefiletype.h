// savegamefiletype.h: the base of the kinds of saved games (single and
// multiplayer, multiplayersavegamefiletype.h and
// singleplayersavegamefiletype.h).
//
// Original path: game/filetypes/savegame/savegamefiletype.h (the Definitive
// Edition's binary passes Game/FileTypes/SaveGame/SaveGameFileType.h for its
// inline functions). The class name is from RTTI. Everything here is
// inline: its constructor is expanded in its subclasses' (with the
// description it takes by value), and its deleting destructor is the
// compiler's (0x5e1d10, folded with RandomMapFileType's).

#pragma once

#include <utility>

#include "engine/reflect/pending.h"
#include "game/filetypes/gamefiletype.h"

class SaveGameFileType : public GameFileType {
public:
    SaveGameFileType(LocalizedString description) : GameFileType(std::move(description)) {}
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(SaveGameFileType) == 0x34, "");
#endif

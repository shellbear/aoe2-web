// gamefileextension.h: an extension of the files of a kind (GameFileType):
// its text (".rms", ".scx" ...), the storage point its files are in and the
// text that describes it. Each kind makes its extensions when it is made;
// an extension puts itself in its kind's list and in the tree of all
// extensions by their text.
//
// Original path: not known; game/filetypes/gamefileextension.cpp after the
// Definitive Edition's Game/FileTypes/ (its GameFileType.cpp and the files
// of the extensions of each kind). The class names are from RTTI; the
// member and function names are ours, chosen to fall in the order of the
// decorated names in each file: slot 2 (readFileInfo) lies behind the
// random map scripts' slot 5 and in front of the other kinds', which have
// slot 5 names of their own (getDependencies, resolveDependencies). Partly
// reconstructed: the constructor and the destructor
// (gamefileextension.cpp).

#pragma once

#include <stddef.h>
#include <string.h>

#include <vector>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/dlc/dlcpackage.h"

class GameFileInfo;
class GameFileType;

// The package of a number (game/dlc/dlcpackage.h): an inline function of a
// header not known yet, which takes the number by value and hands the tree's
// Find (0x54bae0) its address (the lists of dependencies keep the number in
// one place for all their calls).
inline DlcPackage *GetPackage(int number)
{
    return g_dlcPackages.Find(number);
}

// Defined by this file.

class GameFileExtension : public RefCounted {
public:
    // Puts itself in its kind's list of extensions and in the tree of all
    // extensions.
    GameFileExtension(GameFileType *type, String extension, StoragePoint point,
                      LocalizedString description);                 // 0x5e03b0
    // Takes itself out of the tree.
    virtual ~GameFileExtension();                                   // 0x5e0500, slot 1: 0x5e0590
    // Reads what the game shows of a file of this extension (each kind of
    // extension has its own) into *info.
    virtual Result readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info) = 0;        // slot 2
    // Whether its files are saved games one can go on playing, and whether
    // they come from a multiplayer game (false here; the saved games'
    // extensions say).
    virtual bool isSavedGame();                                     // slot 3, 0x428c50
    virtual bool isMultiplayer();                                   // slot 4, 0x428c50

    String m_extension;                 // +0x8, with its '.'
    StoragePoint m_storagePoint;        // +0x14, where its files are
    LocalizedString m_description;      // +0x18
    GameFileType *m_type;               // +0x2c
    IntrusiveTreeLink m_link;           // +0x30, in g_gameFileExtensions
};

// The order of the tree of extensions: by their text (strcmp).
struct GameFileExtensionOrder {
    int operator()(const GameFileExtension &extension, const GameFileExtension &other) const
    {
        return strcmp(extension.m_extension.cString(), other.m_extension.cString());
    }
};

// Every extension, by its text (0xaf26f8).
extern IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder> g_gameFileExtensions;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(GameFileExtension, m_extension) == 0x8, "");
static_assert(offsetof(GameFileExtension, m_storagePoint) == 0x14, "");
static_assert(offsetof(GameFileExtension, m_description) == 0x18, "");
static_assert(offsetof(GameFileExtension, m_type) == 0x2c, "");
static_assert(offsetof(GameFileExtension, m_link) == 0x30, "");
static_assert(sizeof(GameFileExtension) == 0x40, "");
#endif

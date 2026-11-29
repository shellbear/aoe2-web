// gamesetupplayerlist.h: the list of the files a game needs, with how far
// each one's transfer got: the non-polymorphic object the game setup screen
// holds at +0x968 (and the second one it holds at +0x96c). The classes have
// no virtual table, so RTTI does not name them; every name here is ours.
//
// Original path: not known; game/ui/gamesetupscreen/gamesetupplayerlist.h is
// provisional (the screen's own file is game/ui/gamesetupscreen/
// gamesetupscreen.cpp, 0x64f28b, so this class's file is most likely beside
// it). The unit's functions lie from 0x6602a0 to 0x662330 (see the .cpp).
//
// What the screen keeps:
//   +0x968  GameSetupPlayerList *m_playerList     (0x24 bytes)
//   +0x96c  GameSetupPlayerFileSlots *m_slots     (0xc bytes)
// Both are made with `new` by the screen's constructor (0x6481f2/0x648137)
// and deleted by its destructor (0x64915f/0x64913f), so they are pointers,
// not ref_ptr (a ref_ptr would count references instead).
//
// A game needs files the players do not all have yet: the custom map files
// and the saved game of the host state (CommPreGameHostState, whose +0x250
// and whose game options' custom files are its list). Each of them is a
// UniqueFile, a path and a CRC. GameSetupPlayerList checks each required
// file against the disk: the file that is there with the same CRC needs no
// transfer; the others are received from the host (a CommReceiveFile), and
// the list says how far each transfer got. GameSetupPlayerFileSlots keeps
// the same files as plain rows, all of them there, which is what the host
// shows.

#pragma once

#include <stddef.h>

#include <utility>
#include <vector>

#include "engine/core/callback.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/comm/commpregameclientstate.h"    // FileTransferStatus

class CommFileTransfer;
class CommPreGameHostState;
class CommReceiveFile;

// Not reconstructed yet: what a row of GameSetupPlayerFileSlots keeps a list
// of. Only two things are known of it: the object at its +0x44, and that
// object's slot 6, which answers whether it still belongs to the row. The
// list is empty at every point this reconstruction reaches (nothing it can
// call puts a row there), so the class's identity does not change what runs.
class TYPE_6621e0 : public RefCounted {
public:
    virtual void vfunc_2() = 0;
    virtual void vfunc_3() = 0;
    virtual void vfunc_4() = 0;
    virtual void vfunc_5() = 0;
    virtual bool isWanted() = 0;        // slot 6

    char unk_0x08[0x3c];                // +0x08
    TYPE_6621e0 *unk_0x44;              // +0x44
};

// One required file and the state of its transfer, 0x1c bytes: the entry of
// GameSetupPlayerList's std::vector.
//
// The state says where the file is:
//   0  there, with the CRC the game expects (nothing to transfer)
//   1  being received (m_receiveFile is the transfer)
//   2  the transfer failed (m_receiveFile was dropped)
//   3, 4 not reached by anything reconstructed yet
class GameSetupPlayerListFile {
public:
    // 0x660d60: takes the file, checks it against the disk and starts its
    // transfer when the CRC is not the one expected.
    GameSetupPlayerListFile(UniqueFile file);
    // Whether the file is there or its transfer finished (0x661640).
    bool isReady() const;
    // Whether the file's transfer failed (0x661660).
    bool isFailed() const;
    // Takes the state on from the transfer's: a finished transfer makes the
    // file ready, a failed one makes it failed (0x662170).
    void update(bool *changed);

    UniqueFile m_file;                          // +0x00
    int m_state;                                // +0x14
    ref_ptr<CommReceiveFile> m_receiveFile;     // +0x18
};

// One required file of GameSetupPlayerFileSlots and the things that show it,
// 0x20 bytes: the element of its std::vector.
class GameSetupPlayerListSlot {
public:
    // 0x660f60: the file; the list of things that show it starts empty.
    GameSetupPlayerListSlot(UniqueFile file);
    // Takes the things that no longer want to be shown out of the list
    // (0x6621e0).
    void removeDead();

    std::vector<ref_ptr<TYPE_6621e0> > m_items; // +0x00
    UniqueFile m_file;                          // +0x0c
};

// The files the game needs and their transfers (the screen's +0x968).
class GameSetupPlayerList {
public:
    // 0x660cd0.
    GameSetupPlayerList();
    // 0x648b20, in gamesetupscreen.cpp: written out, the screen deletes the
    // list as the executable does (the destructor called, 0x24 bytes freed).
    ~GameSetupPlayerList();
    // Whether every file is there or its transfer finished (0x661610, the
    // screen's "all players ready", 0x656db0).
    bool isReady() const;
    // Whether a file's transfer failed (0x662300, which the screen's
    // 0x660290 asks).
    bool hasFailed() const;
    // What the host state records of the transfers: a FileTransferStatus for
    // each file, its CRC and how far the transfer got, 0 to 100 or -1
    // (0x661680).
    std::vector<FileTransferStatus> getFileStatuses() const;
    // Rebuilds the list from the files the game needs, and notes in
    // `changed` whether every file is now there for the first time
    // (0x661b10).
    void refresh(CommPreGameHostState &hostState, bool *changed);

    // The listeners of a file that arrived (the screen's).
    CallbackList<void, const FilePath &> m_callbacks;   // +0x00
    std::vector<GameSetupPlayerListFile> m_files;       // +0x14
    bool m_allFilesPresent;                             // +0x20
};

// The same files as plain rows, all of them there (the screen's +0x96c).
class GameSetupPlayerFileSlots {
public:
    // The rows, each file's 100 per cent there (0x661980).
    std::vector<FileTransferStatus> getFileStatuses() const;
    // Remakes the rows from the files the game needs; a Result when one of
    // them cannot be checked (0x661e10).
    Result refresh(CommPreGameHostState &hostState);

    std::vector<GameSetupPlayerListSlot> m_slots;   // +0x00
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(GameSetupPlayerListFile, m_state) == 0x14, "");
static_assert(offsetof(GameSetupPlayerListFile, m_receiveFile) == 0x18, "");
static_assert(sizeof(GameSetupPlayerListFile) == 0x1c, "");
static_assert(offsetof(GameSetupPlayerListSlot, m_file) == 0xc, "");
static_assert(sizeof(GameSetupPlayerListSlot) == 0x20, "");
static_assert(offsetof(GameSetupPlayerList, m_files) == 0x14, "");
static_assert(offsetof(GameSetupPlayerList, m_allFilesPresent) == 0x20, "");
static_assert(sizeof(GameSetupPlayerList) == 0x24, "");
static_assert(sizeof(GameSetupPlayerFileSlots) == 0xc, "");
#endif

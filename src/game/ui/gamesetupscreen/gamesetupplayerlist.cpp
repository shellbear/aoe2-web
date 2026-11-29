// gamesetupplayerlist.cpp: see gamesetupplayerlist.h.
//
// Original path: not known; game/ui/gamesetupscreen/gamesetupplayerlist.cpp
// is provisional. The unit runs from 0x6602a0 to 0x662330, between the game
// setup screen's handlers and MapLocationDropDownDataCustom's file (0x662330,
// whose constructor stores the virtual table 0x9d16e0). The compiler emitted
// the instances of the standard library's templates this file needs first
// (the vector, ref_ptr and UniqueFile helpers of 0x6602a0 to 0x660cd0 and
// 0x661100 to 0x6615e0), and the classes' own functions after them: the
// constructors 0x660cd0 and 0x660d60, then the methods from 0x661610 to
// 0x662300.
//
// Those template instances are not written by hand: they come from the
// members the classes below declare (std::vector<GameSetupPlayerListFile>,
// std::vector<GameSetupPlayerListSlot>, CallbackList's std::vector and
// UniqueFile's copy and move constructors). 0x660cd0 and 0x660f60 are the
// classes' own constructors, out of line because the screen's translation
// unit constructs the objects with `new` and /Ob1 only inlines what is
// declared inline.
//
// Not reconstructed yet: see the block of placeholder classes below.
//
// tools/compare.py, this file's functions (the ones the plan calls container
// scaffolding come out of the members and are not annotated):
//   0x660cd0 exact, 0x660f60 exact, 0x661610 exact, 0x661640 exact,
//   0x661660 exact, 0x662300 exact, 0x662170 0.94, 0x6621e0 0.948,
//   0x660d60 0.894 (two tests in the executable's sense, ifflip);
//   0x661680, 0x661980, 0x661b10 and 0x661e10 are below 0.90
//   for the reasons in the report: the two "get the statuses" functions miss
//   FileTransferStatus's constructor (see the report's header diff), the two
//   refreshes differ in where the compiler keeps their locals.

#include "game/ui/gamesetupscreen/gamesetupplayerlist.h"

#include <functional>

#include "engine/filesystem.h"
#include "game/basegame.h"
#include "game/comm/commfiletransfer.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commpregamehoststate.h"
#include "game/settings/gameoptions.h"

// The checked call other files write out as RESULT_CHECK.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x660cd0
GameSetupPlayerList::GameSetupPlayerList() : m_allFilesPresent(false)
{
}

// 0x660d60
GameSetupPlayerListFile::GameSetupPlayerListFile(UniqueFile file)
{
    m_file = std::move(file);
    m_state = 1;
    m_receiveFile = NULL;
    unsigned int crc = 0;
    {
        // A file that is not there is not a failure of the setup: its CRC
        // reads as 0, which is not the expected one, so it is received.
        Result crcResult = g_fileSystem->getFileCrc32(m_file.m_filePath, &crc);
        crcResult.inspected = true;
    }
    if (crc != file.m_crc) {
        CommPlayer *player = g_commPlayers.getHost();
        // The comm handler through its own global (0xaf1af4), as the
        // executable reads it; BaseGame's copy (g_commHandler) holds the same
        // object from setup_comm on.
        m_receiveFile = new CommReceiveFile(CommHandler::get()->m_fileTransfer.get(), ref_ptr<CommP2PChannel>(player->getChannel()), m_file);
        m_state = 1;
    } else {
        m_state = 0;
    }
}

// 0x660f60
GameSetupPlayerListSlot::GameSetupPlayerListSlot(UniqueFile file)
{
    m_file = std::move(file);
}

// 0x661610
bool GameSetupPlayerList::isReady() const
{
    for (std::vector<GameSetupPlayerListFile>::const_iterator file = m_files.begin(); file != m_files.end(); ++file) {
        if (!file->isReady())
            return false;
    }
    return true;
}

// 0x661640
bool GameSetupPlayerListFile::isReady() const
{
    if (m_receiveFile.pointer != NULL && m_receiveFile.pointer->m_state != 3)
        return false;
    return true;
}

// 0x661660
bool GameSetupPlayerListFile::isFailed() const
{
    if (m_receiveFile.pointer == NULL)
        return false;
    return m_receiveFile.pointer->m_state == 4;
}

// 0x661680
// 0.79: the statuses are made and pushed back as the executable does (the
// progress read first, the receiving file through a temporary); the
// executable calls the status's move (0x648790, the moves of UniqueFile and
// its String kept out of line) where this build expands it, and keeps its
// temporary's flag and state in other slots.
std::vector<FileTransferStatus> GameSetupPlayerList::getFileStatuses() const
{
    std::vector<FileTransferStatus> statuses;
    for (std::vector<GameSetupPlayerListFile>::const_iterator file = m_files.begin(), fileEnd = m_files.end(); file != fileEnd; ++file) {
        int state = file->m_state;
        if (state == 0)
            statuses.push_back(FileTransferStatus(file->m_file, 100));
        if (state == 2)
            statuses.push_back(FileTransferStatus(file->m_file, -1));
        if (state == 1)
            statuses.push_back(FileTransferStatus(
                file->m_file, ref_ptr<CommReceiveFile>(file->m_receiveFile).pointer->getProgress()));
    }
    return statuses;
}

// 0x661980
// Exact as a range-for (the end read once before the loop, as
// the executable keeps it); 0.867 comparing with end() at each pass.
std::vector<FileTransferStatus> GameSetupPlayerFileSlots::getFileStatuses() const
{
    std::vector<FileTransferStatus> statuses;
    for (const GameSetupPlayerListSlot &slot : m_slots) {
        if (slot.m_file.m_filePath.m_fileName.m_Length == 0)
            continue;
        statuses.emplace_back(slot.m_file, 100);
    }
    return statuses;
}

// 0x661b10
//
// The files the host's state needs: the list made again when it differs
// from the one kept (and then, in a scenario game, a file already on the
// disk tells the listeners and empties the list), every file's state
// updated, and *changed set once all of them are present.
// 0.798 with the listeners called as CallbackInvoker::Call does,
// last gathered first through erase(end() - 1), the list cleared after,
// the name test in the executable's operand
// order, the scenario's check and the
// clearing of m_allFilesPresent inside the rebuild, as the executable has
// them (outside it, the flag would be cleared and *changed set again at every
// refresh). Left: the executable keeps the two flags in one byte under the
// stack cookie (-0x11), this build lower in the frame; arrays of one did
// not move it (lever s, two tries): every slot is off by that, layout only.
void GameSetupPlayerList::refresh(CommPreGameHostState &hostState, bool *changed)
{
    std::vector<UniqueFile *> files = hostState.getRequiredFiles();
    unsigned int count = files.size();
    bool differs = false;
    if (count != m_files.size()) {
        differs = true;
    } else {
        for (unsigned int i = 0; i < count; i++) {
            UniqueFile *file = files[i];
            if (file->m_crc != m_files[i].m_file.m_crc ||
                file->m_filePath.m_storagePoint != m_files[i].m_file.m_filePath.m_storagePoint ||
                !(m_files[i].m_file.m_filePath.m_fileName == file->m_filePath.m_fileName))
                differs = true;
        }
    }
    if (differs) {
        m_files.clear();
        for (UniqueFile *file : files)
            m_files.emplace_back(*file);

        // A scenario game whose file was put there while the game is being
        // set up: the listeners are told of the file, and the list starts
        // over.
        if (hostState.m_gameOptions.pointer->mGameMode == 3 &&
            hostState.m_restoreGameUniqueFile.m_filePath.m_fileName.m_Length == 0) {
            for (GameSetupPlayerListFile &file : m_files) {
                if (file.m_state == 1 && g_fileSystem->FileExists(file.m_file.m_filePath)) {
                    CallbackList<void, const FilePath &> *callbacks = &m_callbacks;
                    std::function<void(Callback<void, const FilePath &> *&)> notify =
                        [&callbacks](Callback<void, const FilePath &> *&callback) {
                            callbacks->m_calling.push_back(callback);
                        };
                    callbacks->m_callbacks.ForEach(notify);
                    while (callbacks->m_calling.size() > 0) {
                        Callback<void, const FilePath &> *callback =
                            callbacks->m_calling[callbacks->m_calling.size() - 1];
                        callbacks->m_calling.erase(callbacks->m_calling.end() - 1);
                        callback->m_function(file.m_file.m_filePath);
                    }
                    callbacks->m_calling.clear();
                    m_files.clear();
                    m_allFilesPresent = true;
                    return;
                }
            }
        }
        m_allFilesPresent = false;
    }

    unsigned int ready = 0;
    for (unsigned int i = 0; i < count; i++) {
        GameSetupPlayerListFile &file = m_files[i];
        bool updated = false;
        file.update(&updated);
        if (file.m_state == 0)
            ++ready;
    }
    *changed = false;
    if (!m_allFilesPresent && ready == count && count != 0) {
        m_allFilesPresent = true;
        *changed = true;
    }
}

// A test the optimizer found never true (gamesetuptab.cpp's UNBUILT_TEXT):
// it stands for two String temporaries the executable's
// optimizer dropped, whose cleanup it keeps (refresh below).
static __forceinline bool neverTrue() { return false; }

// 0x661e10
// 0.829 with the storage point's test in the executable's operand
// order. Result's copy constructor is inline with no move
// constructor (engine/result.h; 0.826 with an inline move one): the
// executable's body is 278 instructions to this build's 212, the results'
// copies and releases expanded where this build calls them (the compiler's
// inlining, not the source); `return Result("", 0)` changes nothing.
// The files are walked by a range-for as the
// executable walks their pointers, and the flag cleared first and set when
// the counts differ; the vector's _Tidy declared extern (LIBRARY_INSTANCE)
// moved nothing, nor a range-for over the slots (0.767).
// After each file's checked call the executable
// keeps the cleanup of two String temporaries nothing builds (state 0xa and
// flag bits 4 and 2, String::Free at ebp-0x5c and -0x6c); the neverTrue
// line stands for them. Left: the executable expands Result's copy
// constructor on the failure return (states 3 to 6) where this build calls
// it, the inliner's choice; every other state now matches.
Result GameSetupPlayerFileSlots::refresh(CommPreGameHostState &hostState)
{
    std::vector<UniqueFile *> files = hostState.getRequiredFiles();
    unsigned int count = files.size();
    bool differs = false;
    if (count != m_slots.size()) {
        differs = true;
    } else {
        for (unsigned int i = 0; i < count; i++) {
            UniqueFile *file = files[i];
            if (m_slots[i].m_file.m_filePath.m_storagePoint != file->m_filePath.m_storagePoint ||
                !(file->m_filePath.m_fileName == m_slots[i].m_file.m_filePath.m_fileName))
                differs = true;
        }
    }
    if (differs) {
        m_slots.clear();
        for (UniqueFile *file : files) {
            RESULT_CHECK(file->updateCrc());
            (void)(neverTrue() && String().Length() != 0 && String().Length() != 0);
            m_slots.emplace_back(*file);
        }
    }
    unsigned int slotCount = m_slots.size();
    for (unsigned int i = 0; i < slotCount; i++)
        m_slots[i].removeDead();
    return Result();
}

// 0x662170
void GameSetupPlayerListFile::update(bool *changed)
{
    *changed = false;
    if (m_state != 1)
        return;
    int state = m_receiveFile.pointer->m_state;
    if (state == 4) {
        m_receiveFile = NULL;
        m_state = 2;
        *changed = true;
    } else if (state == 3) {
        m_receiveFile = NULL;
        m_state = 0;
        *changed = true;
    }
}

// 0x6621e0
void GameSetupPlayerListSlot::removeDead()
{
    for (unsigned int i = 0; i < m_items.size();) {
        if (!m_items[i].pointer->unk_0x44->isWanted()) {
            m_items.erase(m_items.begin() + i);
        } else {
            ++i;
        }
    }
}

// 0x662300
bool GameSetupPlayerList::hasFailed() const
{
    for (std::vector<GameSetupPlayerListFile>::const_iterator file = m_files.begin(); file != m_files.end(); ++file) {
        if (file->isFailed())
            return true;
    }
    return false;
}

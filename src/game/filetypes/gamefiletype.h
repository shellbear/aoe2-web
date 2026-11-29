// gamefiletype.h: a kind of file the game lists, reads and writes: random
// map scripts, saved games (single and multiplayer), campaigns and
// scenarios. A kind has the text that describes it, its extensions
// (game/filetypes/gamefileextension.h), the one new files get, and its
// place in the list of all kinds. Engine::create makes one of each.
//
// Original path: game/filetypes/gamefiletype.cpp (the Definitive Edition's
// binary passes Game/FileTypes/GameFileType.cpp). The class names are from
// RTTI; the member and function names are ours. Partly reconstructed: the
// constructor, the destructor, the search of the extensions, the default
// extension and the saving that fails (gamefiletype.cpp).

#pragma once

#include <stddef.h>

#include <utility>
#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "game/dlc/dlcpackage.h"
#include "game/filetypes/gamefileextension.h"
#include "game/filetypes/savegame/savegamefileheader.h"

// Not reconstructed yet.

// What the game shows of one file of a kind (class name from RTTI; 0x50
// bytes, its deleting destructor 0x5e2f00): the packages the file needs, its
// path, the extension that read it and what the file system knows of it.
class DlcOptions;

class GameFileInfo : public RefCounted {
public:
    // Inline: the extensions' readFileInfo expand it (0x5e3230). Each value
    // is taken by value and moved in.
    GameFileInfo(std::vector<ref_ptr<DlcPackage>> packages, FilePath path, ref_ptr<GameFileExtension> extension,
                 TFileDetails details)
        : m_packages(std::move(packages)), m_path(std::move(path)), m_extension(std::move(extension)),
          m_details(details)
    {
    }
    // The destructor is the compiler's, not declared (0x5e2f00 deletes,
    // game/filetypes/randommap/randommapfileextension.cpp; 0x5e7640 is a
    // copy kept out of line, game/filetypes/savegame/savegamefileinfo.cpp):
    // getDetails is the browser's key function.
    // Slot 2 (0x5e0950, game/filetypes/gamefileextension.cpp): the file's
    // details as pairs of a name and a value (the file screens' details'
    // lists show them as "name : value").
    virtual void getDetails(std::vector<std::pair<String, String>> *details);
    // 0x5e0c90: the package of the highest number of those it needs (none
    // for none).
    ref_ptr<DlcPackage> getNewestPackage();
    // 0x5e0c10 (game/filetypes/gamefileextension.cpp): the content of the
    // packages the file needs (DlcOptions::createFromPackages): a failure
    // for none, or for packages of more than one data set.
    Result createDlcOptions(ref_ptr<DlcOptions> *options);

    // 0x5e0cf0: the lowest subscription state of the packages the file
    // needs (INSTALLED when it needs none). It lies just in front of
    // GameFileType's constructor, the end of another file.
    SteamApp::SubscriptionState getSubscriptionState();

    std::vector<ref_ptr<DlcPackage>> m_packages;    // +0x8
    FilePath m_path;                                // +0x14
    ref_ptr<GameFileExtension> m_extension;         // +0x24
    TFileDetails m_details;                         // +0x28
};

// Defined by this file.

class GameFileType : public RefCounted {
public:
    // Puts itself at the end of the list of kinds.
    GameFileType(LocalizedString description);                      // 0x5e0d00
    // Takes itself out of the list.
    virtual ~GameFileType();                                        // 0x5e0df0, slot 1: 0x5e0e90
    // The files of this kind that are there, through each extension, whose
    // description reads and whose packages' lowest subscription state is at
    // least `minimum`.
    virtual std::vector<ref_ptr<GameFileInfo>> findFiles(int minimum);    // slot 2, 0x5e1040
    // Saves the game into a file of this kind, by its name in the kind's
    // folder (the scenarios' writes the editor's scenario); this one fails
    // ("Save not implemented for this file type").
    virtual Result save(const String &fileName);                     // slot 3, 0x5e16b0

    // The extension of a text ("." and the letters, in any case); fails,
    // with a message that names the kind and its default extension, when
    // the kind has none such.
    Result FindExtension(const String &text, ref_ptr<GameFileExtension> *extension); // 0x5e0ec0
    // The same for a kind of extension of its own (CampaignFileExtension
    // and the like). The instances are the same code, which the linker
    // keeps once (0x5e6460, among the saved games' files).
    template <class T>
    Result FindExtension(const String &text, ref_ptr<T> *extension);
    // Whether the kind has the extension of a text (FindExtension succeeds).
    bool hasExtension(const String &text);                          // 0x5e15e0
    // What the extension of a path's text reads of the file (its
    // readFileInfo); fails as FindExtension does when the kind has no such
    // extension (0x5e1390).
    Result getFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info);
    // The same for a kind of info of its own (SaveGameFileInfo: the
    // instance at 0x62f130, among game/game.cpp's code, the first file that
    // needed it).
    template <class T>
    Result getFileInfo(const FilePath &path, ref_ptr<T> *info);
    // The extension new files of this kind get (0x4db330, the linker folded
    // it with other code of the same bytes).
    GameFileExtension *getDefaultExtension() const;
    // The text of that extension, its '.' first (0x5e15d0; a save
    // screen's list of files, 0x6a658c, asks it). The name is ours, chosen
    // to sort between getFileInfo and hasExtension.
    const String &getNewFileExtension() const;
    void setDefaultExtension(ref_ptr<GameFileExtension> extension); // 0x5e1710
    // The text that describes the kind (the file screens show it). Out of
    // line: the screens call 0x499ce0, code of the same bytes the linker
    // folded it with (a library getter of its argument's +0x8). The name is
    // ours.
    LocalizedString &getDescription();

    LocalizedString m_description;                          // +0x8
    std::vector<ref_ptr<GameFileExtension>> m_extensions;   // +0x1c
    ref_ptr<GameFileExtension> m_defaultExtension;          // +0x28
    IntrusiveListLink<GameFileType> m_link;                 // +0x2c, in g_gameFileTypes
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(GameFileInfo, m_packages) == 0x8, "");
static_assert(offsetof(GameFileInfo, m_path) == 0x14, "");
static_assert(offsetof(GameFileInfo, m_extension) == 0x24, "");
static_assert(offsetof(GameFileInfo, m_details) == 0x28, "");
static_assert(sizeof(GameFileInfo) == 0x50, "");
#endif

// Every kind, in the order they were made (0xaf2718).
extern IntrusiveList<GameFileType, &GameFileType::m_link> g_gameFileTypes;

// The instance at 0x5e6460 checks the result as the RESULT_CHECK macro of
// the files does (a result handed on fails the caller; one let go counts as
// inspected).
template <class T>
Result GameFileType::FindExtension(const String &text, ref_ptr<T> *extension)
{
    ref_ptr<GameFileExtension> found;
    {
        Result checked = FindExtension(text, &found);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    *extension = static_cast<T *>(found.pointer);
    return Result("", 0);
}

// 0x62f130 is the instance for SaveGameFileInfo, in game/game.cpp's span;
// not scored, as an instance in a header. It checks the result as
// FindExtension's does.
template <class T>
Result GameFileType::getFileInfo(const FilePath &path, ref_ptr<T> *info)
{
    ref_ptr<GameFileInfo> found;
    {
        Result checked = getFileInfo(path, &found);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    *info = static_cast<T *>(found.pointer);
    return Result("", 0);
}

// A saved game's info (class name from RTTI; virtual table 0x9ca5c4; 0x78
// bytes): a file's info and the saved game's header. Its code lies in the
// saved games' files (game/filetypes/savegame/savegamefileinfo.cpp): the
// constructor (0x5e7420), the deleting destructor (0x5e76d0, of the
// compiler's destructor, not declared: getDetails is the browser's key
// function), slot 2 (0x5e77a0) and slot 3 (0x5e7980).
class RgeFile;
class SaveGameFileExtension;
class SaveGameFileInfo : public GameFileInfo {
public:
    // The info of a file to save the game into: the extension that writes
    // it, its path, the packages the game uses, the file system's details
    // (none yet) and the header of the game. Each value but the header is
    // taken by value.
    SaveGameFileInfo(ref_ptr<GameFileExtension> extension, FilePath path,
                     std::vector<ref_ptr<DlcPackage>> packages, TFileDetails details,
                     const SaveGameFileHeader &header);                    // 0x5e7420
    // 0x5e77a0: the file's details, and the header's unless its unk_0x20
    // is set (0x5e6620).
    void getDetails(std::vector<std::pair<String, String>> *details) override;
    // Slot 3 (0x5e7980; the world's save calls it, not
    // reconstructed yet): the file opened for writing at the info's path,
    // its saved game's header written, into `file`.
    virtual Result openForWriting(ref_ptr<RgeFile> *file);
    // 0x5e77d0: the info's extension as a saved game's.
    SaveGameFileExtension *getSaveGameExtension();
    // 0x5e77e0: the file opened for reading at the info's path, read to
    // the end of its header (the extension's openSavedGame), into `file`.
    Result openForReading(ref_ptr<RgeFile> *file);

    SaveGameFileHeader m_header;                           // +0x50
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(GameFileType, m_description) == 0x8, "");
static_assert(offsetof(GameFileType, m_extensions) == 0x1c, "");
static_assert(offsetof(GameFileType, m_defaultExtension) == 0x28, "");
static_assert(offsetof(GameFileType, m_link) == 0x2c, "");
static_assert(sizeof(GameFileType) == 0x34, "");
static_assert(offsetof(SaveGameFileInfo, m_header) == 0x50, "");
static_assert(sizeof(SaveGameFileInfo) == 0x78, "");
#endif

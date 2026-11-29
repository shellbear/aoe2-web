// fileserver.h: what turns a file's name into its path (FileServer, by
// RTTI), and the one that puts the name in a folder
// (AppendToFilePathFileServer, by RTTI). A campaign of an expansion keeps one
// of its package's folder while its steps play (NewDlcCampaignScenario's
// slot 2).
//
// Original path: not known; engine/filesystem/fileserver.h is ours. The
// functions of AppendToFilePathFileServer lie in engine/filesystem/
// filepath.cpp's span (0x43bb80, 0x43bc10). The names of the functions and
// the member are ours.

#pragma once

#include "engine/filesystem/filepath.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

// Neither class has a virtual destructor: the table of each has the one
// slot.
class FileServer {
public:
    // The path of a file's name.
    virtual Result resolve(const String &name, FilePath *path) = 0;    // slot 0
};

class AppendToFilePathFileServer : public FileServer {
public:
    explicit AppendToFilePathFileServer(FilePath folder);              // 0x43bb80

    // The name put in the folder, in the folder's storage point.
    Result resolve(const String &name, FilePath *path) override;       // slot 0, 0x43bc10

    FilePath m_folder;      // +0x4
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AppendToFilePathFileServer) == 0x14, "");
#endif

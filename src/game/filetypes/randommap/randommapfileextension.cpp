// randommapfileextension.cpp: see randommapfileextension.h. Partly
// reconstructed: the constructors and the lists of dependencies.
//
// The file runs from about 0x5e2a20 (an instance of std::vector's move
// constructor) to 0x5e3610, where the multiplayer saved games' extensions
// start. In the order of their decorated names: RmsExtension's constructor
// (0x5e2a70), the leaves' (from 0x5e2b70 to 0x5e2de0), RmsExtension's
// destructor, kept out of line for the unwinding (0x5e2eb0), GameFileInfo's
// deleting destructor (0x5e2f00: this file is the first to make one),
// RmsExtension's and the leaves' deleting destructors (0x5e2fa0, 0x5e3000:
// the linker folded the leaves' to one, and the campaigns' and scenarios'
// extensions' to these two), getDependencies (0x5e3060, folded for Def, Inc
// and Rms; 0x5e3100) and readFileInfo (0x5e3230). Its data are the
// descriptions (from 0xaad98c to 0xaad9c8) and the extensions' texts.
//
// Not written here: the compiler's and the templates' functions.

#include "game/filetypes/randommap/randommapfileextension.h"

#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "game/filetypes/gamefiletype.h"
#include "keptoutofline.h"

// 0x41ce70 (static initialiser 305)
// The descriptions of the extensions (from 0xaad98c to 0xaad9c8); .rms and
// .rms2 share one.
static const LocalizedString s_rmsDescription("IDS_FILE_EXTENSION_DESCRIPITON_RMS");
// 0x41cdb0 (static initialiser 306)
static const LocalizedString s_defDescription("IDS_FILE_EXTENSION_DESCRIPITON_DEF");
// 0x41ce10 (static initialiser 307)
static const LocalizedString s_incDescription("IDS_FILE_EXTENSION_DESCRIPITON_INC");

// 0x5e2a70
RmsExtension::RmsExtension(GameFileType *type, String extension, LocalizedString description)
    : GameFileExtension(type, std::move(extension), StoragePoint::RANDOM_MAP_SCRIPTS, std::move(description))
{
}

// 0x5e2b70
RmsExtension_Def::RmsExtension_Def(GameFileType *type) : RmsExtension(type, ".def", s_defDescription)
{
}

// 0x5e2c40
RmsExtension_Inc::RmsExtension_Inc(GameFileType *type) : RmsExtension(type, ".inc", s_incDescription)
{
}

// 0x5e2d10
RmsExtension_Rms2::RmsExtension_Rms2(GameFileType *type) : RmsExtension(type, ".rms2", s_rmsDescription)
{
}

// 0x5e2de0
// Exact (0.651 otherwise) with RmsExtension's destructor behind
// it, 0x5e2eb0, claimed below: analysis/functions.tsv runs this function on
// into it, and a claim ends the range.
RmsExtension_Rms::RmsExtension_Rms(GameFileType *type) : RmsExtension(type, ".rms", s_rmsDescription)
{
}

// 0x5e2eb0
// RmsExtension's destructor, the compiler's (implicit), kept out of line for
// the constructors' unwinding.
KEPT_OUT_OF_LINE_CALLED(RmsExtension::~RmsExtension);

// 0x5e2f00 (deleting)
// GameFileInfo's, the compiler's (gamefiletype.h), which readFileInfo's
// infos' virtual table holds.
KEPT_OUT_OF_LINE_CALLED(GameFileInfo::~GameFileInfo);

// 0x5e2fa0 (deleting)
// The scalar deleting destructors of the compiler's destructors (implicit,
// lever ec): the base's destructor called, nothing of their own. The linker
// folded the campaigns' and scenarios' extensions' to these two, and the
// leaves' (0x5e3000) to one.
KEPT_OUT_OF_LINE_CALLED(RmsExtension::~RmsExtension);

// 0x5e3000 (deleting)
KEPT_OUT_OF_LINE_CALLED(RmsExtension_Rms::~RmsExtension_Rms);

// 0x5e3060
// The linker folded Def's, Inc's and Rms's, the same code, to one.
Result RmsExtension_Def::getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {};
    return Result();
}

// 0x5e3060
Result RmsExtension_Inc::getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {};
    return Result();
}

// 0x5e3060
Result RmsExtension_Rms::getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {};
    return Result();
}

// 0x5e3100
// The linker folded the same function of the other "2" extensions (.tmsx2,
// .msx2, .mgx2, .gax2) to this one.
Result RmsExtension_Rms2::getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(2), GetPackage(3), GetPackage(4)};
    return Result();
}

// 0x5e3230
// What a script shows: the packages its extension needs and what the file
// system knows of the file. A failure of either is the result.
// 0.86: the calls and their order are the executable's; the frame's offsets
// and where the zeroed details are built differ.
Result RmsExtension::readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info)
{
    std::vector<ref_ptr<DlcPackage>> packages;
    {
        Result result = getDependencies(&packages);
        if (!result)
            return result;
    }
    TFileDetails details = TFileDetails();
    {
        Result result = path.getInfo(&details);
        if (!result)
            return result;
    }
    *info = new GameFileInfo(std::move(packages), path, this, details);
    return Result();
}

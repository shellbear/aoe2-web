// multiplayersavegamefileextensions.cpp: see
// multiplayersavegamefileextensions.h.
//
// The file runs from 0x5e3610 to 0x5e4410, where the multiplayer saved
// games' kind starts. In the order of their decorated names: the base's
// constructor (0x5e3610) and deleting destructor (0x5e3710), a helper
// (0x5e3770), the leaves' constructors (0x5e39d0 to 0x5e3eb0), the base's
// destructor kept out of line for the unwinding (0x5e3f80), the leaves'
// deleting destructors (0x5e3fd0, folded to one), readFileInfo (from
// 0x5e4030 to 0x5e40f0) and resolveDependencies (from 0x5e4150 to
// 0x5e43b0). Msx's and Tmsx's resolveDependencies are one; Msx2's and
// Tmsx2's were folded with RmsExtension_Rms2::getDependencies (0x5e3100),
// isMultiplayer with every function that returns true (0x49b080). Its data:
// the descriptions (from 0xaad9c8 to 0xaada54) and the texts of the
// extensions.
// The compiler's destructors are claimed at their addresses.

#include "game/filetypes/savegame/multiplayersavegamefileextensions.h"

#include <utility>
#include <vector>

#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/savegame/savegamefileheader.h"
#include "game/settings/gameoptions.h"
#include "keptoutofline.h"

// 0x41cf90 (static initialiser 308)
// The descriptions of the extensions (from 0xaad9c8 to 0xaada54).
static const LocalizedString s_mgsDescription("IDS_FILE_EXTENSION_DESCRIPTION_MGS");
// 0x41d050 (static initialiser 309)
static const LocalizedString s_msxDescription("IDS_FILE_EXTENSION_DESCRIPTION_MSX");
// 0x41cff0 (static initialiser 310)
static const LocalizedString s_msx2Description("IDS_FILE_EXTENSION_DESCRIPTION_MSX2");
// 0x41ced0 (static initialiser 311)
static const LocalizedString s_aoe2MpGameDescription("IDS_FILE_EXTENSION_DESCRIPTION_AOE2MPGAME");
// 0x41d110 (static initialiser 312)
static const LocalizedString s_tmsxDescription("IDS_FILE_EXTENSION_DESCRIPTION_TMSX_TEMP_RECORDED_GAME_MULTI_PLAYER");
// 0x41d0b0 (static initialiser 313)
static const LocalizedString s_tmsx2Description("IDS_FILE_EXTENSION_DESCRIPTION_TMSX2_TEMP_RECORDED_GAME_MULTI_PLAYER");
// 0x41cf30 (static initialiser 314)
static const LocalizedString s_aoe2MpTempDescription(
    "IDS_FILE_EXTENSION_DESCRIPTION_AOE2MPTEMP_TEMP_RECORDED_GAME_MULTI_PLAYER");

// 0x49b080
bool MultiPlayerSaveGameFileExtension::isMultiplayer()
{
    return true;
}

// 0x5e3100
// The unit instantiates the vector's copy constructor (gameoptions.h's
// DlcOptions, 0x5e3770's copy), which gives _Buy a second user. With all
// five resolveDependencies written `*dependencies = {...}`, operator= then
// calls a copy of the range's assign that inlines more, where the
// executable calls _Assign_range with its empty tag (they drop to
// 0.96-0.99). Mgs's written with assign instead
// leaves all five exact, as the executable: that form is kept.
Result MultiPlayerSaveGameFileExtension_Msx2::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(2), GetPackage(3), GetPackage(4)};
    return Result();
}

// 0x5e3100
Result SaveGameExtension_Tmsx2::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(2), GetPackage(3), GetPackage(4)};
    return Result();
}

// 0x5e3610
MultiPlayerSaveGameFileExtension::MultiPlayerSaveGameFileExtension(GameFileType *type, String extension,
                                                                   LocalizedString description)
    : SaveGameFileExtension(type, std::move(extension), std::move(description), StoragePoint::MP_SAVEGAMES, 1, 1, 1)
{
}

// 0x5e3710 (deleting)
// The compiler's destructor (the header declares none): it calls
// GameFileExtension's (0x5e0500) out of line.
KEPT_OUT_OF_LINE_CALLED(MultiPlayerSaveGameFileExtension::~MultiPlayerSaveGameFileExtension);

// 0x5e3770
// SaveGameFileExtension::makeSaveInfo's body (savegamefileextension.cpp)
// with the path made free before the info is made.
// Same 0.80, as makeSaveInfo's 0.80 and for its reason: the calls, their
// arguments and the stores are the executable's in order; the frame
// differs (the executable zeroes the counted temporary before the new and
// spreads the details' zeroing). Left, as there.
void MultiPlayerSaveGameFileExtension::makeUniqueSaveInfo(std::reference_wrapper<ref_ptr<SaveGameFileInfo> > file,
                                                          String name, const SaveGameFileHeader &settings)
{
    FilePath path(m_storagePoint, name + m_extension);
    path.makeUnique();
    file.get() = ref_ptr<SaveGameFileInfo>(new SaveGameFileInfo(
        this, std::move(path), settings.m_gameOptions.pointer->getDlcOptions().pointer->m_packages, TFileDetails(),
        settings)).pointer;
}

// 0x5e39d0
MultiPlayerSaveGameFileExtension_Aoe2MpGame::MultiPlayerSaveGameFileExtension_Aoe2MpGame(GameFileType *type)
    : MultiPlayerSaveGameFileExtension(type, ".aoe2mpgame", s_aoe2MpGameDescription)
{
}

// 0x5e3aa0
MultiPlayerSaveGameFileExtension_Mgs::MultiPlayerSaveGameFileExtension_Mgs(GameFileType *type)
    : MultiPlayerSaveGameFileExtension(type, ".mgs", s_mgsDescription)
{
}

// 0x5e3b70
MultiPlayerSaveGameFileExtension_Msx2::MultiPlayerSaveGameFileExtension_Msx2(GameFileType *type)
    : MultiPlayerSaveGameFileExtension(type, ".msx2", s_msx2Description)
{
}

// 0x5e3c40
MultiPlayerSaveGameFileExtension_Msx::MultiPlayerSaveGameFileExtension_Msx(GameFileType *type)
    : MultiPlayerSaveGameFileExtension(type, ".msx", s_msxDescription)
{
}

// 0x5e3d10
SaveGameExtension_Aoe2MpTempSaveGame::SaveGameExtension_Aoe2MpTempSaveGame(GameFileType *type)
    : MultiPlayerSaveGameFileExtension(type, ".aoe2mptemp", s_aoe2MpTempDescription)
{
}

// 0x5e3de0
SaveGameExtension_Tmsx2::SaveGameExtension_Tmsx2(GameFileType *type)
    : MultiPlayerSaveGameFileExtension(type, ".tmsx2", s_tmsx2Description)
{
}

// 0x5e3eb0
SaveGameExtension_Tmsx::SaveGameExtension_Tmsx(GameFileType *type)
    : MultiPlayerSaveGameFileExtension(type, ".tmsx", s_tmsxDescription)
{
}

// 0x5e3f80
// The base's destructor, the compiler's, kept out of line for the
// constructors' unwinding (a claim ends 0x5e3eb0's range here).
KEPT_OUT_OF_LINE_CALLED(MultiPlayerSaveGameFileExtension::~MultiPlayerSaveGameFileExtension);

// 0x5e3fd0 (deleting)
// The leaves' deleting destructors, the compiler's, folded to one (every
// leaf's virtual table holds it): GameFileExtension's destructor called.
KEPT_OUT_OF_LINE_CALLED(MultiPlayerSaveGameFileExtension_Aoe2MpGame::~MultiPlayerSaveGameFileExtension_Aoe2MpGame);

// 0x5e4030
Result SaveGameExtension_Aoe2MpTempSaveGame::readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info)
{
    return Result("", 0, "parsing of aoe2mptemp files not implemented");
}

// 0x5e4090
Result SaveGameExtension_Tmsx2::readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info)
{
    return Result("", 0, "parsing of tmsx2 files not implemented");
}

// 0x5e40f0
Result SaveGameExtension_Tmsx::readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info)
{
    return Result("", 0, "parsing of tmsx files not implemented");
}

// 0x5e4150
Result MultiPlayerSaveGameFileExtension_Aoe2MpGame::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    return Result("", 0, "unified multiplayer file extension must contain dependency information");
}

// 0x5e41b0
// The linker folded SaveGameExtension_Gam's to this one.
// assign, not `=`: see 0x5e3100.
Result MultiPlayerSaveGameFileExtension_Mgs::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    dependencies->assign({GetPackage(0)});
    return Result();
}

// 0x5e42a0
// The linker folded Tmsx's, Mgx's and Gax's to this one.
Result MultiPlayerSaveGameFileExtension_Msx::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(0), GetPackage(1)};
    return Result();
}

// 0x5e42a0
Result SaveGameExtension_Tmsx::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(0), GetPackage(1)};
    return Result();
}

// 0x5e43b0
Result SaveGameExtension_Aoe2MpTempSaveGame::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    return Result("", 0, "unified extension must contain dependency information");
}

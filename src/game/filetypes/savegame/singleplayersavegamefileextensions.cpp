// singleplayersavegamefileextensions.cpp: see
// singleplayersavegamefileextensions.h.
//
// The file runs from 0x5e58c0 to about 0x5e5ca0, behind the saved games'
// extensions' base (savegamefileextension.cpp). In it: the constructors
// (0x5e58c0 to 0x5e5b60) and Aoe2SpGame's resolveDependencies (0x5e5c40);
// the others' were folded with the multiplayer ones' (0x5e41b0, 0x5e42a0)
// and the random map scripts' (0x5e3100). Its data: the descriptions
// (0xaadaa4 to 0xaadaf4).

#include "game/filetypes/savegame/singleplayersavegamefileextensions.h"

#include <vector>

// 0x41d360 (static initialiser 320)
// The descriptions of the extensions (0xaadaa4 to 0xaadaf4).
static const LocalizedString s_gamDescription("IDS_FILE_EXTENSION_DESCRIPTION_GAM");
// 0x41d420 (static initialiser 321)
static const LocalizedString s_gaxDescription("IDS_FILE_EXTENSION_DESCRIPTION_GAX");
// 0x41d3c0 (static initialiser 322)
static const LocalizedString s_gax2Description("IDS_FILE_EXTENSION_DESCRIPTION_GAX2");
// 0x41d300 (static initialiser 323)
static const LocalizedString s_aoe2SpGameDescription("IDS_FILE_EXTENSION_DESCRIPTION_AOE2SPGAME");

// 0x5e3100
// Folded with RmsExtension_Rms2::getDependencies.
Result SaveGameExtension_Gax2::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(2), GetPackage(3), GetPackage(4)};
    return Result();
}

// 0x5e41b0
// Folded with MultiPlayerSaveGameFileExtension_Mgs's.
Result SaveGameExtension_Gam::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(0)};
    return Result();
}

// 0x5e42a0
// Folded with MultiPlayerSaveGameFileExtension_Msx's.
Result SaveGameExtension_Gax::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(0), GetPackage(1)};
    return Result();
}

// 0x5e58c0
SaveGameExtension_Aoe2SpGame::SaveGameExtension_Aoe2SpGame(GameFileType *type)
    : SinglePlayerSaveGameFileExtension(type, ".aoe2spgame", s_aoe2SpGameDescription, 1, 0)
{
}

// 0x5e59a0
SaveGameExtension_Gam::SaveGameExtension_Gam(GameFileType *type)
    : SinglePlayerSaveGameFileExtension(type, ".gam", s_gamDescription, 1, 0)
{
}

// 0x5e5a80
SaveGameExtension_Gax2::SaveGameExtension_Gax2(GameFileType *type)
    : SinglePlayerSaveGameFileExtension(type, ".gax2", s_gax2Description, 1, 0)
{
}

// 0x5e5b60
SaveGameExtension_Gax::SaveGameExtension_Gax(GameFileType *type)
    : SinglePlayerSaveGameFileExtension(type, ".gax", s_gaxDescription, 1, 0)
{
}

// 0x5e5c40
Result SaveGameExtension_Aoe2SpGame::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    return Result("", 0, "Unified extensions must embed dependency information");
}

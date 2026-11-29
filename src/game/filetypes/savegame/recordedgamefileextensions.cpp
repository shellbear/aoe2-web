// recordedgamefileextensions.cpp: see recordedgamefileextensions.h.
//
// The file runs from 0x5e4890 to 0x5e4d60, where the saved games'
// extensions' base starts (savegamefileextension.cpp). In it: the base's
// constructor (0x5e4890) and deleting destructor (0x5e4980), the leaves'
// constructors (0x5e49e0 to 0x5e4b80), the base's destructor kept out of
// line for the unwinding (0x5e4c50), the leaves' deleting destructors
// (0x5e4ca0, folded to one) and Aoe2SpRecord's resolveDependencies
// (0x5e4d00); Mgx's and Mgx2's were folded with others (0x5e42a0, 0x5e3100),
// isMultiplayer with every function that returns true (0x49b080). Its data:
// the descriptions (0xaada68 to 0xaadaa4).

#include "game/filetypes/savegame/recordedgamefileextensions.h"

#include <vector>
#include "keptoutofline.h"

// 0x41d2a0 (static initialiser 317)
// The descriptions of the extensions (0xaada68 to 0xaadaa4).
static const LocalizedString s_mgxDescription("IDS_FILE_EXTENSION_DESCRIPTION_MGX_RECORDED_GAME");
// 0x41d240 (static initialiser 318)
static const LocalizedString s_mgx2Description("IDS_FILE_EXTENSION_DESCRIPTION_MGX2_RECORDED_GAME");
// 0x41d1e0 (static initialiser 319)
static const LocalizedString s_aoe2RecordDescription("IDS_FILE_EXTENSION_DESCRIPTION_AOE2RECORD_RECORDED_GAME");

// 0x49b080
// Folded with the other functions that return true.
bool SaveGameExtensionRecordedGame::isMultiplayer()
{
    return true;
}

// 0x5e3100
// Folded with RmsExtension_Rms2::getDependencies.
Result SaveGameExtension_Mgx2::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(2), GetPackage(3), GetPackage(4)};
    return Result();
}

// 0x5e42a0
// Folded with MultiPlayerSaveGameFileExtension_Msx's.
Result SaveGameExtension_Mgx::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(0), GetPackage(1)};
    return Result();
}

// 0x5e4890
// The extension and the description are copied to the base, not moved.
SaveGameExtensionRecordedGame::SaveGameExtensionRecordedGame(GameFileType *type, String extension,
                                                             LocalizedString description)
    : SinglePlayerSaveGameFileExtension(type, extension, description, 0, 2)
{
}

// 0x5e4980 (deleting)
// The compiler's destructor (the header declares none): it calls
// GameFileExtension's (0x5e0500) out of line. The single player saved
// games' leaves (Gam, Gax, Gax2, Aoe2SpGame) share this code.
KEPT_OUT_OF_LINE_CALLED(SaveGameExtensionRecordedGame::~SaveGameExtensionRecordedGame);

// 0x5e49e0
SaveGameExtension_Aoe2SpRecord::SaveGameExtension_Aoe2SpRecord(GameFileType *type)
    : SaveGameExtensionRecordedGame(type, ".aoe2record", s_aoe2RecordDescription)
{
}

// 0x5e4ab0
SaveGameExtension_Mgx2::SaveGameExtension_Mgx2(GameFileType *type)
    : SaveGameExtensionRecordedGame(type, ".mgx2", s_mgx2Description)
{
}

// 0x5e4b80
SaveGameExtension_Mgx::SaveGameExtension_Mgx(GameFileType *type)
    : SaveGameExtensionRecordedGame(type, ".mgx", s_mgxDescription)
{
}

// 0x5e4c50
// The base's destructor, the compiler's, kept out of line for the
// constructors' unwinding (a claim ends 0x5e4b80's range here).
KEPT_OUT_OF_LINE_CALLED(SaveGameExtensionRecordedGame::~SaveGameExtensionRecordedGame);

// 0x5e4ca0 (deleting)
// The leaves' deleting destructors, the compiler's, folded to one.
KEPT_OUT_OF_LINE_CALLED(SaveGameExtension_Aoe2SpRecord::~SaveGameExtension_Aoe2SpRecord);

// 0x5e4d00
Result SaveGameExtension_Aoe2SpRecord::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    return Result("", 0, "Unified extension must have embedded dependencies");
}

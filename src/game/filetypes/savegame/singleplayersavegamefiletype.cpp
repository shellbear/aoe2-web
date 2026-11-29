// singleplayersavegamefiletype.cpp: see singleplayersavegamefiletype.h.
// Partly reconstructed: the constructors and the default extension's
// getter.
//
// The file runs from 0x5e7d90 to about 0x5e8340, where the campaigns' file
// starts; in front of it lie the saved games' headers and information. In
// it: the extensions' base's constructor (0x5e7d90) and deleting destructor
// (0x5e7e90), the kind's constructor (0x5e7ef0) and deleting destructor
// (0x5e8170), the default extension's getter (0x5e81d0) and a function not
// reached yet (0x5e81f0). Its data:
// the description (0xaadb08) and the kind (0xaf2734).

#include "game/filetypes/savegame/singleplayersavegamefiletype.h"

#include <utility>

#include "engine/filesystem/storagepoint.h"
#include "game/filetypes/savegame/recordedgamefileextensions.h"
#include "game/filetypes/savegame/singleplayersavegamefileextensions.h"
#include "keptoutofline.h"

// Defined here.

// 0x41d530 (static initialiser 327)
ref_ptr<SinglePlayerSaveGameFileType> g_singlePlayerSaveGameFileType;

// The extension a kind's extension is known to be here. A function template
// outside a class, so called: every instance is the same code, folded with
// the other functions that return their argument (0x426d40). The name is
// ours.
template <class T, class U>
T *extensionCast(U *extension);

template <class T, class U>
T *extensionCast(U *extension)
{
    return static_cast<T *>(extension);
}

// 0x41d540 (static initialiser 326)
// The kind's description (0xaadb08).
static const LocalizedString s_description("IDS_FILE_TYPE_DESCRIPTION_SINGLE_PLAYER_SAVE_GAME");

// 0x4db340 (UnitAIModule::getCurrentTarget's code, which the linker kept for both)
SaveGameExtension_Aoe2SpRecord *SinglePlayerSaveGameFileType::getRecordingExtension()
{
    return m_recordingExtension;
}

// 0x5e7d90
SinglePlayerSaveGameFileExtension::SinglePlayerSaveGameFileExtension(GameFileType *type, String extension,
                                                                     LocalizedString description, int unk_0x40,
                                                                     int unk_0x48)
    : SaveGameFileExtension(type, std::move(extension), std::move(description), StoragePoint::SAVEGAMES, 0, unk_0x40,
                            unk_0x48)
{
}

// 0x5e7e90 (deleting)
// The compiler's destructor (the header declares none): it calls
// GameFileExtension's (0x5e0500) out of line.
KEPT_OUT_OF_LINE_CALLED(SinglePlayerSaveGameFileExtension::~SinglePlayerSaveGameFileExtension);

// 0x5e7ef0
// The extensions put themselves in the kind's list.
SinglePlayerSaveGameFileType::SinglePlayerSaveGameFileType() : SaveGameFileType(s_description)
{
    new SaveGameExtension_Gam(this);
    new SaveGameExtension_Gax(this);
    new SaveGameExtension_Gax2(this);
    setDefaultExtension(new SaveGameExtension_Aoe2SpGame(this));
    new SaveGameExtension_Mgx(this);
    new SaveGameExtension_Mgx2(this);
    m_recordingExtension = new SaveGameExtension_Aoe2SpRecord(this);
}

// 0x5e8170 (deleting)
// The compiler's destructor: GameFileType's (0x5e0df0) called.
KEPT_OUT_OF_LINE_CALLED(SinglePlayerSaveGameFileType::~SinglePlayerSaveGameFileType);

// 0x5e81d0
SaveGameFileExtension *SinglePlayerSaveGameFileType::getDefaultSaveExtension()
{
    return extensionCast<SaveGameFileExtension>(
        extensionCast<SinglePlayerSaveGameFileExtension>(getDefaultExtension()));
}

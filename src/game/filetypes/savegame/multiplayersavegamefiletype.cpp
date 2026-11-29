// multiplayersavegamefiletype.cpp: see multiplayersavegamefiletype.h.
//
// The file runs from 0x5e4410 (the constructor) to about 0x5e4890, where the
// recorded games' extensions start. In it: SaveGameFileType's destructor,
// kept out of line for the unwinding (0x5e4690), the deleting destructor
// (0x5e46e0), the default extension's getter (0x5e4740) and the name of a
// restored game's save (0x5e4750). Its data:
// the description (0xaada54) and the kind (0xaf2724).

#include "game/filetypes/savegame/multiplayersavegamefiletype.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/core/guid.h"
#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "game/filetypes/savegame/multiplayersavegamefileextensions.h"
#include "keptoutofline.h"

// The extension a kind's extension is known to be here (as
// singleplayersavegamefiletype.cpp's: every instance is folded at
// 0x426d40).
template <class T, class U>
T *extensionCast(U *extension);

template <class T, class U>
T *extensionCast(U *extension)
{
    return static_cast<T *>(extension);
}

// The text of a game text's number, and of a key of the string tables, in
// the player's language; "" when there is none. Inline.
static __forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

static __forceinline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// Defined here.

// 0x41d170 (static initialiser 316)
ref_ptr<MultiPlayerSaveGameFileType> g_multiPlayerSaveGameFileType;

// 0x41d180 (static initialiser 315)
// The kind's description (0xaada54).
static const LocalizedString s_description("IDS_FILE_TYPE_DESCRIPTION_MULTI_PLAYER_SAVE_GAME");

// 0x5e4410
// The extensions put themselves in the kind's list.
MultiPlayerSaveGameFileType::MultiPlayerSaveGameFileType() : SaveGameFileType(s_description)
{
    new SaveGameExtension_Tmsx(this);
    new SaveGameExtension_Tmsx2(this);
    m_temporaryExtension = new SaveGameExtension_Aoe2MpTempSaveGame(this);
    new MultiPlayerSaveGameFileExtension_Mgs(this);
    new MultiPlayerSaveGameFileExtension_Msx(this);
    new MultiPlayerSaveGameFileExtension_Msx2(this);
    setDefaultExtension(new MultiPlayerSaveGameFileExtension_Aoe2MpGame(this));
}

// 0x5e4690
// The compiler's destructor, kept out of line for the unwinding of the
// constructor: it calls GameFileType's (0x5e0df0).
KEPT_OUT_OF_LINE_CALLED(MultiPlayerSaveGameFileType::~MultiPlayerSaveGameFileType);

// 0x5e46e0 (deleting)
KEPT_OUT_OF_LINE_CALLED(MultiPlayerSaveGameFileType::~MultiPlayerSaveGameFileType);

// 0x5e4740
MultiPlayerSaveGameFileExtension *MultiPlayerSaveGameFileType::getDefaultSaveExtension()
{
    return extensionCast<MultiPlayerSaveGameFileExtension>(getDefaultExtension());
}

// 0x5e4750
String MultiPlayerSaveGameFileType::getTemporarySaveName(const Guid &guid)
{
    const char *text = localizedText(9955);
    const char *save = localizedString("MP_SAVE");
    return String("%s - %s - %s", save, text, guid.toString().cString());
}

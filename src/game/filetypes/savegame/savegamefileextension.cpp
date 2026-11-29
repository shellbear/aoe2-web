// savegamefileextension.cpp: see savegamefileextension.h. Partly
// reconstructed: the constructor, isSavedGame, readFileInfo, openSavedGame
// and the helpers.
//
// The file runs from 0x5e4d60 (the constructor) to about 0x5e58c0, where the
// single player saves' extensions start; in front of it lie the recorded
// games' extensions. In it: the deleting destructor (0x5e4e70), isSavedGame
// (0x5e4ed0), readFileInfo (0x5e4ee0), isStillExpected (0x5e5080) and helpers
// (0x5e5650 to 0x5e5670).

#include "game/filetypes/savegame/savegamefileextension.h"

#include <utility>

#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/serialize/streamserializer.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/savegame/savegamefileheader.h"
#include "game/settings/gameoptions.h"
#include "keptoutofline.h"

#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x5e4d60
SaveGameFileExtension::SaveGameFileExtension(GameFileType *type, String extension, LocalizedString description,
                                             StoragePoint point, int unk_0x44, int unk_0x40, int unk_0x48)
    : GameFileExtension(type, std::move(extension), point, std::move(description)),
      m_isSavedGame(unk_0x40), m_isMultiplayer(unk_0x44), m_saveFileType(unk_0x48)
{
}

// 0x5e4e70 (deleting)
// The compiler's destructor (the header declares none): it calls
// GameFileExtension's (0x5e0500) out of line.
KEPT_OUT_OF_LINE_CALLED(SaveGameFileExtension::~SaveGameFileExtension);

// 0x5e4ed0
bool SaveGameFileExtension::isSavedGame()
{
    return m_isSavedGame == 1;
}

// 0x5e4ee0
// The info only: the file opened is let go (closed) at once.
Result SaveGameFileExtension::readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info)
{
    ref_ptr<RgeFile> file;
    RESULT_CHECK(openSavedGame(path, info, &file));
    return Result("", 0);
}

// 0x5e5080
// 0.932 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md, Result's successes).
// Through a stream of the file's bytes as they are (mode 1): a
// recording's two positions (the extension's kind 2; the save writes them
// for the kinds 2 and 3, a quirk kept: a kind 3 file is not read so); then
// the header, through the compressor (mode 0), as the save writes it
// (SaveGameFileInfo::openForWriting). The info is made of the path, the
// packages the header's options use, the file system's details and the
// header; the file is handed back last.
// Same 0.90: the calls, their arguments, the tests and the stores in
// order; the executable zeroes the details through two zeroed times it
// copies in, and stores the stream's mode twice in its constructor (0,
// then 1), where this build zeroes the whole and stores once (layout and
// a dead store; two attempts, left).
Result SaveGameFileExtension::openSavedGame(const FilePath &path, ref_ptr<GameFileInfo> *info,
                                            ref_ptr<RgeFile> *file)
{
    TFileDetails details = TFileDetails();
    RESULT_CHECK(path.getInfo(&details));
    ref_ptr<RgeFile> opened;
    RESULT_CHECK(RgeFile::openRead(&opened, path));
    RgeStream stream(opened, 1);
    if (getSaveFileType() == 2) {
        stream.m_mode = 1;
        int pos = 0;
        RESULT_CHECK(SRead("", 0, "& pos", &stream, &pos));
        RESULT_CHECK(SRead("", 0, "& pos", &stream, &pos));
    }
    stream.m_mode = 0;
    SaveGameFileHeader header;
    RESULT_CHECK(header.read(m_extension, &stream));
    *info = new SaveGameFileInfo(this, path, header.m_gameOptions.pointer->getDlcOptions().pointer->m_packages, details,
                                 header);
    *file = opened;
    return Result("", 0);
}

// 0x5e5650
int SaveGameFileExtension::getSaveFileType()
{
    return m_saveFileType;
}

// 0x5e5660
bool SaveGameFileExtension::isSinglePlayer()
{
    return m_isMultiplayer == 0;
}

// 0x5e5670
// Same 0.80: the calls, their arguments and the stores are the
// executable's in order (the path, the info's new, its details, the
// packages' copy, its constructor, the result counted into `file`); the
// frame differs (the executable zeroes the counted temporary before the
// new and spreads the details' zeroing). Two attempts; left. The
// out parameter is a std::reference_wrapper by value (0.801); assigning the
// counted temporary itself instead of its pointer scores 0.787.
void SaveGameFileExtension::makeSaveInfo(std::reference_wrapper<ref_ptr<SaveGameFileInfo> > file, String name,
                                         const SaveGameFileHeader &settings)
{
    FilePath path(m_storagePoint, name + m_extension);
    file.get() = ref_ptr<SaveGameFileInfo>(new SaveGameFileInfo(
        this, std::move(path), settings.m_gameOptions.pointer->getDlcOptions().pointer->m_packages, TFileDetails(),
        settings)).pointer;
}

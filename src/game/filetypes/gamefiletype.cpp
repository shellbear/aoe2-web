// gamefiletype.cpp: see gamefiletype.h.
//
// The file runs from 0x5e0d00 (the constructor) to 0x5e1aa0, where the
// random map scripts' kind starts. In it: the destructor (0x5e0df0) and the
// deleting one (0x5e0e90), a search of the extensions by their text
// (0x5e0ec0) and its user (0x5e15e0), the virtual functions (0x5e1040,
// 0x5e16b0), the default extension (0x5e15d0 gives it, 0x5e1710 sets it)
// and instances of std::vector's templates (0x5e1390, 0x5e17c0 to
// 0x5e1a30). The list of kinds (0xaf2718) and the text of the failure to
// find an extension (0xaad964) are this file's. The default extension's
// getter is folded away (0x4db330).
//
// Not written here: the instances of std::vector's templates and the
// deleting destructor. Written here, though it lies in front of the
// file: GameFileInfo's 0x5e0cf0.

#include "game/filetypes/gamefiletype.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "engine/filesystem.h"
#include "engine/strings/strings.h"

// Defined here.

// 0x41cce0 (static initialiser 301)
// The failure to find an extension (0xaad964): the text, the kind's
// description and its default extension.
static const LocalizedString s_invalidExtension("IDS_SAVE_SCREEN_ERROR_s_ID_NOT_VALID_EXTENSION_FOR_s_FILES_s_IS_THE_NEW_TYPE");

// 0x41ccc0 (static initialiser 302)
IntrusiveList<GameFileType, &GameFileType::m_link> g_gameFileTypes;

// 0x5e0cf0
SteamApp::SubscriptionState GameFileInfo::getSubscriptionState()
{
    return DlcPackage::getLowestSubscriptionState(m_packages);
}

// 0x5e0d00
GameFileType::GameFileType(LocalizedString description) : m_description(std::move(description))
{
    g_gameFileTypes.Append(this);
}

// 0x5e0df0, 0x5e0e90 (deleting)
GameFileType::~GameFileType()
{
    g_gameFileTypes.Remove(this);
}

// 0x5e0ec0
Result GameFileType::FindExtension(const String &text, ref_ptr<GameFileExtension> *extension)
{
    std::vector<ref_ptr<GameFileExtension>>::iterator it =
        std::find_if(m_extensions.begin(), m_extensions.end(), [&text](const ref_ptr<GameFileExtension> &candidate) {
            return candidate.pointer->m_extension.EqualsNoCase(text.cString());
        });
    if (m_extensions.end() == it)
        return Result(0, "", 0, s_invalidExtension.GetText(),
                      text.cString(), m_description.GetText(),
                      getDefaultExtension()->m_extension.cString());
    *extension = *it;
    return Result();
}

// 0x4db330 (the linker folded it with other code of the same bytes)
GameFileExtension *GameFileType::getDefaultExtension() const
{
    return m_defaultExtension.pointer;
}

// Folded by the linker with a library getter of the same bytes (0x499ce0, a
// std::function's): no code of its own.
LocalizedString &GameFileType::getDescription()
{
    return m_description;
}

// 0x5e1040
// The extensions in their order, each one's files ("*" and the extension, in
// its storage point), each file read through the extension.
// 0.928: the read's result taken into a bool of its
// own before the test, as the executable keeps it (its temporaries go
// before the subscription's call). What is left is the frame's slots: the
// executable keeps `info` nearest the frame's top.
std::vector<ref_ptr<GameFileInfo>> GameFileType::findFiles(int minimum)
{
    std::vector<ref_ptr<GameFileInfo>> found;
    for (const ref_ptr<GameFileExtension> &extension : m_extensions) {
        std::vector<TFileInfo> files;
        String pattern("*%s", extension.pointer->m_extension.cString());
        g_fileSystem->FindAllMatchingFiles(pattern.cString(), extension.pointer->m_storagePoint, &files,
                                           (FindFlags)0x41);
        for (const TFileInfo &file : files) {
            ref_ptr<GameFileInfo> info;
            bool read = extension.pointer->readFileInfo(FilePath(extension.pointer->m_storagePoint, file.name), &info);
            if (read && info.pointer->getSubscriptionState() >= minimum)
                found.push_back(info);
        }
    }
    return found;
}

// 0x5e1390
// The extension is looked up by the path's text; a failure is handed on.
Result GameFileType::getFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info)
{
    String text = path.getExtension();
    ref_ptr<GameFileExtension> extension;
    {
        Result checked = FindExtension(text, &extension);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return extension.pointer->readFileInfo(path, info);
}

// 0x5e15d0
const String &GameFileType::getNewFileExtension() const
{
    return m_defaultExtension.pointer->m_extension;
}

// 0x5e15e0
// The save screen calls it.
bool GameFileType::hasExtension(const String &text)
{
    ref_ptr<GameFileExtension> extension;
    return FindExtension(text, &extension);
}

// 0x5e16b0
Result GameFileType::save(const String &fileName)
{
    return Result("", 0, "Save not implemented for this file type");
}

// 0x5e1710
void GameFileType::setDefaultExtension(ref_ptr<GameFileExtension> extension)
{
    m_defaultExtension = std::move(extension);
}

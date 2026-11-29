// gamefileextension.cpp: see gamefileextension.h.
//
// The file's span is not settled: the constructor (0x5e03b0) starts the
// functions with a constructor's name; the tree's destructor (0x5e04f0), the
// extension's (0x5e0500), the deleting one (0x5e0590) and the members of the
// tree of extensions follow (FromLink 0x5e05c0, GetFirst 0x5e05d0, GetNext
// 0x5e0610, Insert 0x5e0650, InsertHelp 0x5e0740, Remove 0x5e0830, RemoveAll
// 0x5e08f0, ToLink 0x5e0940), then
// GameFileInfo's functions (0x5e0950 to 0x5e0cf0); GameFileType's file
// starts at 0x5e0d00. The tree (0xaf26f8) is this file's. isSavedGame and
// isMultiplayer are 0x428c50, which the linker folded with every function
// that returns false.
//
// Written here: GameFileInfo's details (slot 2, 0x5e0950), the content of
// its packages (0x5e0c10) and its newest package (0x5e0c90), and the
// instances of the tree's template (engine/core/intrusivetree.h). Not
// written: the deleting destructor (the compiler's).

#include "game/filetypes/gamefileextension.h"

#include <stdlib.h>

#include <utility>

#include "Decomp/Placeholders.h"
#include "engine/core/mainthread.h"
#include "engine/localization/localizationmanager.h"
#include "game/dlc/dlcpackage.h"
#include "game/filetypes/gamefiletype.h"
#include "game/settings/gameoptions.h"

// Defined here.

// 0x41cca0 (static initialiser 300)
IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder> g_gameFileExtensions;

// 0x428c50
bool GameFileExtension::isSavedGame()
{
    return false;
}

// 0x428c50
bool GameFileExtension::isMultiplayer()
{
    return false;
}

// 0x5e03b0
GameFileExtension::GameFileExtension(GameFileType *type, String extension, StoragePoint point,
                                     LocalizedString description)
    : m_extension(std::move(extension)), m_storagePoint(point), m_description(std::move(description)), m_type(type)
{
    type->m_extensions.push_back(ref_ptr<GameFileExtension>(this));
    g_gameFileExtensions.Insert(this);
}

// 0x5e04f0 (a jump to RemoveAll)
template
IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::~IntrusiveTree();

// 0x5e0500, 0x5e0590 (deleting)
GameFileExtension::~GameFileExtension()
{
    g_gameFileExtensions.Remove(this);
}

// The tree of extensions' members (engine/core/intrusivetree.h).

// 0x5e05c0
template
GameFileExtension *IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::FromLink(IntrusiveTreeLink *link);

// 0x5e05d0
template
GameFileExtension *IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::GetFirst();

// 0x5e0610
template
GameFileExtension *IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::GetNext(GameFileExtension *element);

// 0x5e0650
template
void IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::Insert(GameFileExtension *element);

// 0x5e0740
template
void IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x5e0830
template
void IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::Remove(GameFileExtension *element);

// 0x5e08f0
template
void IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::RemoveAll();

// 0x5e0940
template
IntrusiveTreeLink *IntrusiveTree<GameFileExtension, &GameFileExtension::m_link, GameFileExtensionOrder>::ToLink(GameFileExtension *element);

// The text of a localized string (the language's GetString of its number or
// key, "" for none, the text itself when it is not looked up). Inline: the
// executable expands it at each use, which this build's compiler does for
// a plain inline one only once in getDetails: hence __forceinline.
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *found;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        found = g_localization->GetString(DAT_00ada368);
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        found = g_localization->GetString(text.m_keyOrText.cString());
    }
    return found != NULL ? found : "";
}

// 0x5e0950
// "Type": the extension's description; "Path": the file's resolved path;
// "Dependencies": the names of the packages it needs, ", " between them.
// Each pair goes through addDetail (engine/core/mainthread.h), which takes
// its texts by value.
void GameFileInfo::getDetails(std::vector<std::pair<String, String>> *details)
{
    addDetail(*details, String("Type"), String(localizedText(m_extension.pointer->m_description)));
    addDetail(*details, String("Path"), m_path.Resolve());
    String dependencies;
    bool first = true;
    for (ref_ptr<DlcPackage> package : m_packages) {
        if (!first)
            dependencies += ", ";
        first = false;
        dependencies += localizedText(package.pointer->m_name);
    }
    addDetail(*details, String("Dependencies"), String(dependencies));
}

// 0x5e0c10
// 0.825: the executable zeroes the result it returns before the call
// (TODO(decomp): not understood: no form tried makes this compiler do it).
Result GameFileInfo::createDlcOptions(ref_ptr<DlcOptions> *options)
{
    return DlcOptions::createFromPackages(m_packages, options);
}

// 0x5e0c90
ref_ptr<DlcPackage> GameFileInfo::getNewestPackage()
{
    return DlcPackage::findNewest(m_packages);
}

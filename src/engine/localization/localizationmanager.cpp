// localizationmanager.cpp: the texts of the game in the player's language
// (localizationmanager.h). Partly reconstructed.
//
// The unit runs from 0x446dd0 to 0x4495e0, between JsonStringServer's file
// and engine/localization/localizedstring.cpp. Its data are the names of the
// three key-value files (0xaac9d0 to 0xaac9d8), the table of Steam's
// languages (0xaac9e0) and the manager's global (0xad13e0). In it but not
// written here, as they come from templates or from the compiler:
//   0x446dd0, 0x446fb0,    std::vector<std::shared_ptr<KeyValueStringTable> >'s
//   0x446fe0, 0x449590     _Emplace_reallocate, a construction of an element,
//                          emplace and push_back
//   0x447190               std::make_shared<KeyValueStringTable>
//   0x4472d0               FilePath's constructor, kept out of line
//   0x447e20               a copy of a String (String's copy constructor)
//   0x447f50               the destructor of the std::list of the tables'
//                          unordered_map
//   0x4480e0               std::shared_ptr<KeyValueStringTable>'s move
//                          assignment
//   0x448190, 0x449510     std::_Ref_count_obj<KeyValueStringTable>'s deleting
//                          destructor and _Destroy (which inlines the table's
//                          destructor)
//   (LocalizationRuntimeLogger's deleting destructor at 0x4481b0, folded
//                          with those of the other proxies, is claimed
//                          below)
// Written here though it lies elsewhere: GetCurrentLanguageIndex, which the
// linker folded with the other functions that return the member at +0x0
// (0x43c0d0, the intrusive list's GetFirst).

#include "engine/localization/localizationmanager.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <memory>
#include <unordered_map>
#include <vector>

#include <windows.h>
#include <steam/steam_api.h>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/log.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/localization/common/keyvaluestringtable.h"
#include "engine/localization/gamefilesystemproxy.h"
#include "engine/localization/stringserver.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/fontmanager.h"
#include "keptoutofline.h"

// Defined here.

// What the readers of the localization's files report to
// (LocalizationRuntimeLogger, by RTTI): it drops every message. Its deleting
// destructor (0x4481b0) is in this file's span, folded with those of the
// other proxies.
class LocalizationRuntimeLogger : public LogProxy {
public:
    // Folded with the game's other empty functions of one argument (0x43a3d0).
    virtual void log(const char *message) {}
};

LocalizationManager *g_localization;

// The code of English, the language the texts fall back to.
static const char *const s_englishCode = "en";

// The key-value files of the texts: the common ones in their storage point,
// and the language's (and the mods' for it) in the language's.
static const char *s_commonStringsFile = "key-value\\non-localized-key-value-strings-utf8.txt";
static const char *s_stringsFile = "key-value\\key-value-strings-utf8.txt";
static const char *s_moddedStringsFile = "key-value\\key-value-modded-strings-utf8.txt";

// Whether the mods' common texts and their English ones are loaded
// (0xad13f8): once for the program's life, whatever the language.
static bool s_unlocalizedModStringsLoaded;

// 0x4472c0
// An intrusive list's constructor (engine/core/intrusivelist.h): the string
// servers' list's, which the linker folded with other code of the same bytes.
template
IntrusiveList<StringServer, &StringServer::m_link>::IntrusiveList();

// 0x4472d0
// FilePath's constructor from a storage point and a name (inline in
// filepath.h): the copy this file calls.
KEPT_OUT_OF_LINE_CALLED(FilePath::FilePath);

// 0x447360
// A language is a directory of resources whose name has two letters and that
// has the key-value file. The common texts and the English ones must load;
// if either does not, or there is no English, no language is chosen. The
// language is Steam's when Steam's changed since the last time (the registry
// keeps it), else the one the registry keeps, else English.
// `language` is declared just above its first use (declup.py).
// The exception states (ehstates.py, first divergence): at the second
// load's `result = ...` the executable expands the lines' shared_ptr
// assignment (a copy under state 0x1c, swapped in, the old one released)
// where this build calls it out of line, which shifts every later state
// by two; then three states with no action (0x26 to 0x28, unbuilt
// temporaries) in the Steam language part. The executable's
// two tables are two pointers (the common one at -0x2c released last,
// the English one at -0x48/-0x44 released first after SetLanguage), but a
// second table declared before the first test (0.917) or after the first
// push_back (0.918) adds states; the swap written out
// (make_shared().swap(table), 0.935) is not expanded either; one
// SteamApps() kept in a local is wrong (the executable calls it twice,
// 0x447c3d and 0x447c46). All reverted: the inliner's choice, two
// attempts.
LocalizationManager::LocalizationManager()
    : m_language(-1), m_englishLanguage(-1), m_modStringsLoaded(false)
{
    g_localization = this;
    std::vector<TFileInfo> files;
    g_fileSystem->FindAllMatchingFiles("resources\\*", &files, (FindFlags)2);
    for (unsigned int i = 0; i < files.size(); i++) {
        String name = files[i].name;
        name.ConvertToLower();
        if (name.Length() == 2 && name != "..") {
            String path = LanguageFilePath(name.cString());
            if (g_fileSystem->FileExists(path.cString(), StoragePoint::NONE))
                m_languages.push_back(name.cString());
        }
    }

    LocalizationRuntimeLogger log;
    GameFileSystemProxy fileSystem;
    std::shared_ptr<KeyValueStringTable> table = std::make_shared<KeyValueStringTable>();
    Result result = table->Load(FilePath(StoragePoint::COMMON_STRINGS, s_commonStringsFile).Resolve().cString(),
                                &fileSystem, &log);
    if (!result)
        return;
    m_commonTables.push_back(table);

    table = std::make_shared<KeyValueStringTable>();
    result = table->Load(FilePath(StoragePoint::LOC_STRINGS, s_stringsFile).Resolve().cString(), &fileSystem,
                         &log);
    if (!result)
        return;
    m_englishTables.push_back(table);

    if (!GetLanguageIndex(s_englishCode, &m_englishLanguage))
        return;

    // TODO(decomp): the list of the game's languages Steam has is asked for
    // and not used.
    SteamApps()->GetAvailableGameLanguages();
    const char *steamLanguage = SteamApps()->GetCurrentGameLanguage();
    steamLanguage = steamLanguage != NULL ? steamLanguage : "";
    const char *lastSteamLanguage = g_registryOptions->getTextOption("SteamLanguage");
    int language = -1;
    if (_stricmp(steamLanguage, lastSteamLanguage != NULL ? lastSteamLanguage : "") != 0) {
        g_registryOptions->setTextOption("SteamLanguage", steamLanguage);
        TranslateSteamLanguage(steamLanguage, &language);
    }
    if (language == -1) {
        const char *code = g_registryOptions->getTextOption("Language");
        if (!GetLanguageIndex(code != NULL ? code : "", &language))
            language = m_englishLanguage;
    }
    SetLanguage(language);
}

// 0x447e20
// String's copy constructor (inline in engine/strings/strings.h): the copy
// this file calls.
KEPT_OUT_OF_LINE_CALLED(String::String);

// 0x447e50
// The list of string servers' members (engine/core/intrusivelist.h), which
// this unit is the first to use; the destructor is a jump to RemoveAll.
template
IntrusiveList<StringServer, &StringServer::m_link>::~IntrusiveList();

// 0x448040
LocalizationManager::~LocalizationManager()
{
    g_localization = NULL;
}

// 0x4481b0 (deleting)
// The compiler's destructor, in the deleting one the linker folded with the
// other proxies' (GameFileSystemProxy's).
KEPT_OUT_OF_LINE_CALLED(LocalizationRuntimeLogger::~LocalizationRuntimeLogger);

// 0x4481d0
const char *LocalizationManager::GetCurrentLanguage()
{
    return m_languages[m_language].cString();
}

// 0x4481e0
const char *LocalizationManager::GetLanguage(int index)
{
    return m_languages[index].cString();
}

// 0x448200
int LocalizationManager::GetLanguageCount()
{
    return m_languages.size();
}

// 0x448220
bool LocalizationManager::GetLanguageIndex(const char *code, int *index)
{
    unsigned int count = m_languages.size();
    for (unsigned int i = 0; i < count; i++) {
        if (_stricmp(code, m_languages[i].cString()) == 0) {
            *index = i;
            return true;
        }
    }
    return false;
}

// 0x448290
// A language without a name has its code instead.
const char *LocalizationManager::GetLanguageName(int index)
{
    const char *code = m_languages[index].cString();
    const char *name = GetString(String("LANGUAGE_NAME_%s", code).cString());
    return name == NULL ? code : name;
}

// 0x448350
template
StringServer *IntrusiveList<StringServer, &StringServer::m_link>::GetNext(StringServer *element);

// 0x448370
// The keys that have no text are kept in order, each once.
const char *LocalizationManager::GetString(const char *key)
{
    const char *text = NULL;
    if (!GetStringInternal(key, &text)) {
        String missing(key);
        std::vector<String>::iterator position = std::lower_bound(
            m_missingKeys.begin(), m_missingKeys.end(), missing,
            [](const String &element, const String &value) { return strcmp(element.cString(), value.cString()) < 0; });
        if (position == m_missingKeys.end() || *position != missing)
            m_missingKeys.insert(position, missing);
    }
    return text;
}

// 0x4485c0
// `text` may be null for the tables, not for the string servers.
bool LocalizationManager::GetStringInternal(const char *key, const char **text)
{
    const char *found;
    for (std::vector<std::shared_ptr<KeyValueStringTable> >::iterator table = m_commonTables.begin();
         table != m_commonTables.end(); ++table) {
        if ((found = (*table)->Find(key)) != NULL)
            goto found;
    }
    for (std::vector<std::shared_ptr<KeyValueStringTable> >::iterator table = m_languageTables.begin();
         table != m_languageTables.end(); ++table) {
        if ((found = (*table)->Find(key)) != NULL)
            goto found;
    }
    for (std::vector<std::shared_ptr<KeyValueStringTable> >::iterator table = m_englishTables.begin();
         table != m_englishTables.end(); ++table) {
        if ((found = (*table)->Find(key)) != NULL)
            goto found;
    }
    for (StringServer *server = m_stringServers.GetFirst(); server != NULL;
         server = m_stringServers.GetNext(server)) {
        if ((found = server->getString(key)) != NULL) {
            *text = found;
            return true;
        }
    }
    return false;

found:
    if (text != NULL)
        *text = found;
    return true;
}

// 0x448680
// Same 0.91: the binary tests each table's load as `failed` (setne) where
// this build tests `succeeded` (sete); and the frame's slots.
// Once the mods are ready, the texts of the enabled mods, the last mod's
// first: for a language other than English, the language's modded texts
// (each time the language changes); and once for the program's life the
// common texts and the English modded ones, which the English tables take
// with the language set to English meanwhile. A mod's table goes in front
// of the game's. False when there are no mods (or they are not ready, or
// the texts are already loaded), or when a table does not load.
bool LocalizationManager::InitModStrings()
{
    unsigned int count;
    if (g_modManager == NULL || !g_modManager->m_modsReady || (count = g_modManager->m_mods.size()) == 0
        || m_modStringsLoaded)
        return false;
    m_modStringsLoaded = true;
    GameFileSystemProxy fileSystem;
    LocalizationRuntimeLogger log;
    String moddedFile;
    String path;
    if (GetCurrentLanguageIndex() != m_englishLanguage) {
        for (unsigned int mod = count; mod != 0; mod--) {
            ModPackage *info = g_modManager->getMod(mod - 1);
            if (info != NULL && info->m_isEnabled) {
                moddedFile = s_moddedStringsFile;
                if (info->hasFile(StoragePoint::LOC_STRINGS, moddedFile)) {
                    path = info->getDirectory(StoragePoint::LOC_STRINGS);
                    path += moddedFile;
                    std::shared_ptr<KeyValueStringTable> table = std::make_shared<KeyValueStringTable>();
                    Result result = table->Load(FilePath(StoragePoint::NONE, path).Resolve().cString(), &fileSystem,
                                                &log);
                    if (!result)
                        return false;
                    m_languageTables.insert(m_languageTables.begin(), table);
                }
            }
        }
    }
    if (!s_unlocalizedModStringsLoaded) {
        s_unlocalizedModStringsLoaded = true;
        for (unsigned int mod = count; mod != 0; mod--) {
            ModPackage *info = g_modManager->getMod(mod - 1);
            if (info != NULL && info->m_isEnabled) {
                if (info->hasFile(StoragePoint::COMMON_STRINGS, s_commonStringsFile)) {
                    path = info->getDirectory(StoragePoint::COMMON_STRINGS);
                    path += s_commonStringsFile;
                    std::shared_ptr<KeyValueStringTable> table = std::make_shared<KeyValueStringTable>();
                    Result result = table->Load(FilePath(StoragePoint::NONE, path).Resolve().cString(), &fileSystem,
                                                &log);
                    if (!result)
                        return false;
                    m_commonTables.insert(m_commonTables.begin(), table);
                }
            }
        }
        int language = m_language;
        m_language = m_englishLanguage;
        for (; count != 0; count--) {
            ModPackage *info = g_modManager->getMod(count - 1);
            if (info != NULL && info->m_isEnabled) {
                moddedFile = s_moddedStringsFile;
                if (info->hasFile(StoragePoint::LOC_STRINGS, moddedFile)) {
                    path = info->getDirectory(StoragePoint::LOC_STRINGS);
                    path += moddedFile;
                    std::shared_ptr<KeyValueStringTable> table = std::make_shared<KeyValueStringTable>();
                    Result result = table->Load(FilePath(StoragePoint::NONE, path).Resolve().cString(), &fileSystem,
                                                &log);
                    if (!result)
                        return false;
                    m_englishTables.insert(m_englishTables.begin(), table);
                }
            }
        }
        m_language = language;
    }
    return true;
}

// 0x448cb0
bool LocalizationManager::IsLanguageSet()
{
    return m_language != -1;
}

// 0x448cc0
const String &LocalizationManager::LanguageFilePath(const char *language)
{
    static String path;
    path = String("resources\\%s\\strings\\%s", language, s_stringsFile);
    return path;
}

// 0x448e30
template
void IntrusiveList<StringServer, &StringServer::m_link>::Remove(StringServer *element);

// 0x448e90
template
void IntrusiveList<StringServer, &StringServer::m_link>::RemoveAll();

// 0x448ee0
// English needs no table of its own: its texts are always loaded. A table
// that does not load leaves the language chosen without its texts, the
// registry, the fonts and the string servers as they were.
void LocalizationManager::SetLanguage(int index)
{
    if (index == m_language)
        return;
    m_language = index;
    const char *code = m_languages[index].cString();
    std::vector<std::shared_ptr<KeyValueStringTable> >::iterator table = m_languageTables.begin();
    while (table != m_languageTables.end()) {
        (*table)->Clear();
        table = m_languageTables.erase(table);
    }
    m_modStringsLoaded = false;

    String path;
    if (m_englishLanguage != index) {
        LocalizationRuntimeLogger log;
        GameFileSystemProxy fileSystem;
        String directory = g_fileSystem->GetStoragePointPath(StoragePoint::LOC_STRINGS);
        directory.Replace("<locale>", code, 0);
        directory += s_stringsFile;
        path = FilePath(StoragePoint::NONE, directory).Resolve();
        std::shared_ptr<KeyValueStringTable> table = std::make_shared<KeyValueStringTable>();
        Result result = table->Load(path.cString(), &fileSystem, &log);
        if (!result)
            return;
        m_languageTables.push_back(table);
        m_modStringsLoaded = InitModStrings();
    }

    g_registryOptions->setTextOption("Language", code);
    g_fontManager->LoadFonts(g_osServices->m_window);
    for (StringServer *server = m_stringServers.GetFirst(); server != NULL;
         server = m_stringServers.GetNext(server)) {
        if (m_language == m_englishLanguage)
            server->clearLanguage();
        FatalOnFailure(server->loadLanguage(code));
    }
}

// 0x449350
template
IntrusiveListLink<StringServer> *IntrusiveList<StringServer, &StringServer::m_link>::ToLink(StringServer *element);

// 0x449360
bool LocalizationManager::TranslateSteamLanguage(const char *steamLanguage, int *index)
{
    static const char *const languages[][2] = {
        {"french", "fr"},
        {"english", s_englishCode},
        {"schinese", "zh"},
        {"german", "de"},
        {"spanish", "es"},
        {"italian", "it"},
        {"koreana", "ko"},
        {"brazilian", "br"},
        {"dutch", "nl"},
        {"russian", "ru"},
        {"japanese", "jp"},
        {"custom", "xx"},
    };
    for (const auto &language : languages) {
        if (_stricmp(steamLanguage, language[0]) == 0)
            return GetLanguageIndex(language[1], index);
    }
    return false;
}

// 0x43c0d0 (folded with the other getters of the member at +0x0)
// tools/compare.py then reports the binary's calls of the string servers'
// list's GetFirst (0x43c0d0 too) in GetStringInternal and SetLanguage as
// calls of this function: the folding, not a difference.
int LocalizationManager::GetCurrentLanguageIndex()
{
    return m_language;
}

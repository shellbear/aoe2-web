// localizationmanager.h: the texts of the game in the player's language. The
// manager finds the languages the game has, loads the tables of texts (the
// key-value files of resources\_common and resources\<language>, the English
// one always, as the texts a language lacks fall back to), chooses the
// language from Steam's or the registry's, and looks texts up by their keys.
//
// Original path: not known; engine/localization/localizationmanager.h is
// provisional, beside engine/localization/localizedstring.cpp (a path the
// executable keeps). The class name is from RTTI
// (Singleton<LocalizationManager>); the names of the member functions are
// ours, chosen to sort as the compiler emitted them (the list's GetNext and
// Remove lie among them, hence their capital letters), and those of the data
// members too. Partly reconstructed (localizationmanager.cpp says what is
// left).

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/localization/stringserver.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

// A table of texts read from a key-value file
// (engine/localization/common/keyvaluestringtable.h).
class KeyValueStringTable;

// Defined here.

class LocalizationManager;
// The manager (0xad13e0): the constructor sets it, the destructor clears it.
extern LocalizationManager *g_localization;
// The text of a number looked up in the tables (0xad1400;
// engine/localization/localizedstringserializer.cpp).
extern char s_number[100];

class LocalizationManager {
public:
    // Finds the languages, loads the tables of the common and the English
    // texts, and chooses the language.
    LocalizationManager();                                      // 0x447360
    ~LocalizationManager();                                     // 0x448040

    static Result create()
    {
        new LocalizationManager();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_localization;
        return Result("", 0);
    }

    // The code of the chosen language ("en"), and of a language by its index.
    const char *GetCurrentLanguage();                           // 0x4481d0
    // The index of the chosen language, -1 for none (0x43c0d0, folded with
    // the other getters of the member at +0x0).
    int GetCurrentLanguageIndex();
    const char *GetLanguage(int index);                         // 0x4481e0
    int GetLanguageCount();                                     // 0x448200
    // The index of a language by its code, without regard to case.
    bool GetLanguageIndex(const char *code, int *index);        // 0x448220
    // The language's name in the chosen language ("LANGUAGE_NAME_<code>").
    const char *GetLanguageName(int index);                     // 0x448290
    // The text of a key, or null; a key without a text is remembered
    // (m_missingKeys).
    const char *GetString(const char *key);                     // 0x448370
    // The text of a key from the common table, the chosen language's, the
    // English one and the string servers, in that order.
    bool GetStringInternal(const char *key, const char **text); // 0x4485c0
    // Loads the texts of the mods: the chosen language's, and once the common
    // and the English ones.
    bool InitModStrings();                                      // 0x448680
    // Whether a language is chosen.
    bool IsLanguageSet();                                       // 0x448cb0
    // The path of the table of texts of a language (a static String, which
    // the next call overwrites).
    const String &LanguageFilePath(const char *language);       // 0x448cc0
    // Chooses a language: loads its table (unless it is English), records it
    // in the registry, remakes the fonts and tells the string servers.
    void SetLanguage(int index);                                // 0x448ee0
    // The index of the language of a name Steam gives ("french").
    bool TranslateSteamLanguage(const char *steamLanguage, int *index); // 0x449360

    int m_language;                                             // +0x0, -1 while none is chosen
    int m_englishLanguage;                                      // +0x4
    std::vector<String> m_languages;                            // +0x8, the codes of the languages there are
    std::vector<std::shared_ptr<KeyValueStringTable> > m_commonTables;      // +0x14
    std::vector<std::shared_ptr<KeyValueStringTable> > m_englishTables;     // +0x20
    std::vector<std::shared_ptr<KeyValueStringTable> > m_languageTables;    // +0x2c, the chosen language's
    IntrusiveList<StringServer, &StringServer::m_link> m_stringServers;     // +0x38
    std::vector<String> m_missingKeys;                          // +0x40, sorted
    bool m_modStringsLoaded;                                    // +0x4c
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(LocalizationManager, m_languages) == 0x8, "");
static_assert(offsetof(LocalizationManager, m_commonTables) == 0x14, "");
static_assert(offsetof(LocalizationManager, m_englishTables) == 0x20, "");
static_assert(offsetof(LocalizationManager, m_languageTables) == 0x2c, "");
static_assert(offsetof(LocalizationManager, m_stringServers) == 0x38, "");
static_assert(offsetof(LocalizationManager, m_missingKeys) == 0x40, "");
static_assert(offsetof(LocalizationManager, m_modStringsLoaded) == 0x4c, "");
static_assert(sizeof(LocalizationManager) == 0x50, "");
#endif

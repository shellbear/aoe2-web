// jsonstringserver.h: the texts of a folder of a package, read from its JSON
// files "strings-<language>.json" (JsonStringServer, by RTTI): the texts of
// the expansions' campaigns.
//
// Original path: not known; engine/localization/jsonstringserver.h is
// provisional (jsonstringserver.cpp says where the file lies). The names of
// the members are ours.

#pragma once

#include <stddef.h>

#include "engine/filesystem/filepath.h"
#include "engine/json/json.h"
#include "engine/localization/stringserver.h"
#include "engine/result.h"

// 0x28 bytes. The destructor is the compiler's (0x446670 deleting).
class JsonStringServer : public StringServer {
public:
    // Reads the folder's texts at once (StringServer::Initialize).
    JsonStringServer(FilePath folder);                                  // 0x446550

    Result loadDefaultLanguage(const char *language) override;         // slot 2, 0x4467e0
    Result loadLanguage(const char *language) override;                // slot 3, 0x446b60
    void clearLanguage() override;                                      // slot 4, 0x446d10
    const char *getString(const char *key) override;                   // slot 5, 0x446bc0

    // 0x446840: reads the texts of a language into `strings`; a file that is
    // not there is no failure unless it is `required`.
    Result loadFile(OmJson &strings, const char *language, bool required);

    FilePath m_folder;          // +0x10
    OmJson m_defaultStrings;    // +0x20, of the language the others fall back to
    OmJson m_strings;           // +0x24, of the player's language
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(JsonStringServer, m_folder) == 0x10, "");
static_assert(offsetof(JsonStringServer, m_defaultStrings) == 0x20, "");
static_assert(offsetof(JsonStringServer, m_strings) == 0x24, "");
static_assert(sizeof(JsonStringServer) == 0x28, "");
#endif

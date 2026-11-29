// stringserver.h: a source of texts besides the tables of LocalizationManager
// (engine/localization/localizationmanager.h). A string server puts itself in
// the manager's list when it is made and takes itself out when it goes; the
// manager asks the servers for a text its tables lack, and tells them when
// the player's language changes. JsonStringServer (0x446550 on, not
// reconstructed) is the one kind: the texts of a DLC's campaigns, read from
// "<folder>\strings-<language>.json".
//
// Original path: not known; engine/localization/stringserver.h is
// provisional. The class name is from RTTI (a RefCounted whose slots 2 to 5
// are pure). Initialize is ours, chosen to sort behind the list's Append
// (stringserver.cpp); the names of the virtual functions and of the link are
// ours, from what JsonStringServer does in them.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/result.h"

class StringServer : public RefCounted {
public:
    // Puts the server at the end of LocalizationManager's list.
    StringServer();                                             // 0x449ce0
    // Takes the server out of the list.
    virtual ~StringServer();                                    // slot 1, 0x449d60 (0x449dd0 deleting)

    // Reads the texts of the language the others fall back to (English):
    // they must be there.
    virtual Result loadDefaultLanguage(const char *language) = 0;  // slot 2
    // Reads the texts of a language, when it has them.
    virtual Result loadLanguage(const char *language) = 0;         // slot 3
    // Drops the texts of the language (LocalizationManager::SetLanguage
    // calls it before loadLanguage when the language is English).
    virtual void clearLanguage() = 0;                              // slot 4
    // The text of a key, or null: the language's, else the default one's.
    virtual const char *getString(const char *key) = 0;            // slot 5

    IntrusiveListLink<StringServer> m_link;                     // +0x8, in LocalizationManager::m_stringServers

protected:
    // Reads the default language's texts, then the chosen language's when
    // it is not English. A failure ends the program. The derived class's
    // constructor calls it once its members are made.
    void Initialize();                                          // 0x449e50
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(StringServer, m_link) == 0x8, "");
static_assert(sizeof(StringServer) == 0x10, "");
#endif

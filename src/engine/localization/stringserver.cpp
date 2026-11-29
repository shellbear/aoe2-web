// stringserver.cpp: a source of texts besides the tables (stringserver.h).
//
// The unit runs from 0x449ce0 to 0x449fa0: behind
// engine/localization/localizedstring.cpp, whose last function sorts behind
// this file's constructor, and in front of engine/core/randommanager.cpp.
// Its functions lie in the order of their decorated names: the constructor,
// the destructor, the deleting destructor (0x449dd0, which the compiler
// writes), the list's Append (an instance of engine/core/intrusivelist.h,
// first needed here) and Initialize.
//
// Initialize (tools/compare.py: same 0.80) has the executable's calls, but
// the executable destroys its two temporary Results through Result's
// destructor out of line (0x42bab0), where this compiler expands the release
// of their failure: an inlining decision.

#include "engine/localization/stringserver.h"

#include <stddef.h>
#include <string.h>

#include "engine/core/errors.h"
#include "engine/core/intrusivelist.h"
#include "engine/localization/localizationmanager.h"
#include "engine/result.h"

// 0x449ce0
StringServer::StringServer()
{
    g_localization->m_stringServers.Append(this);
}

// 0x449d60, 0x449dd0 (deleting)
StringServer::~StringServer()
{
    g_localization->m_stringServers.Remove(this);
}

// 0x449e00
template
void IntrusiveList<StringServer, &StringServer::m_link>::Append(StringServer *element);

// 0x449e50
void StringServer::Initialize()
{
    FatalOnFailure(loadDefaultLanguage("en"));
    const char *language = g_localization->GetCurrentLanguage();
    if (strcmp(language, "en") != 0)
        FatalOnFailure(loadLanguage(language));
}

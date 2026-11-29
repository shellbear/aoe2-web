// jsonstringserver.cpp: the texts of a folder of a package
// (jsonstringserver.h).
//
// Original path: not known; engine/localization/jsonstringserver.cpp is
// provisional, after the class. The file runs from 0x446550 to 0x446dd0:
// engine/localization/gamefilesystemproxy.cpp ends in front of it and
// engine/localization/localizationmanager.cpp begins behind it (the files of
// engine\localization\ lie in the order of their names). Its functions lie in
// the order of their decorated names: the constructor, the deleting
// destructor (0x446670, the compiler's), OmJson::getMember (0x446730, inline
// in engine/json/json.h, kept out of line here), then the members. So the
// slots' names that engine/localization/stringserver.h gives do not all fit
// (the original's sort: slot 2, loadFile, slot 3, slot 5, slot 4); loadFile's
// name is chosen to fit between the first two.

#include "engine/localization/jsonstringserver.h"

#include <stddef.h>

#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/json/json.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x446550
JsonStringServer::JsonStringServer(FilePath folder) : m_folder(static_cast<FilePath &&>(folder))
{
    Initialize();
}

// 0x446670 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(JsonStringServer::~JsonStringServer);

// 0x446730
// OmJson::getMember (inline in engine/json/json.h), kept out of line here.
KEPT_OUT_OF_LINE(OmJson::getMember);

// 0x4467e0
Result JsonStringServer::loadDefaultLanguage(const char *language)
{
    return loadFile(m_defaultStrings, language, true);
}

// 0x446840
Result JsonStringServer::loadFile(OmJson &strings, const char *language, bool required)
{
    FilePath path(m_folder.getStoragePoint(),
                  String("%s\\strings-%s.json", m_folder.getFileName().cString(), language));
    if (!required && !g_fileSystem->FileExists(path))
        return Result();
    RESULT_CHECK(loadJsonFile(path.Resolve(), strings));
    return Result();
}

// 0x446b60
Result JsonStringServer::loadLanguage(const char *language)
{
    return loadFile(m_strings, language, false);
}

// 0x446bc0
// The text of the player's language, else the default language's.
const char *JsonStringServer::getString(const char *key)
{
    OmJson text = m_strings.getMember(String(key));
    if (text->getType() == OmJsonBase::TYPE_NULL) {
        text.m_value = m_defaultStrings.getMember(String(key)).m_value.pointer;
        if (text->getType() == OmJsonBase::TYPE_NULL)
            return NULL;
    }
    return text->getString().cString();
}

// 0x446d10
void JsonStringServer::clearLanguage()
{
    m_strings = OmJson();
}

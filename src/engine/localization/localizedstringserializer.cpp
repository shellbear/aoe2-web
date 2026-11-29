// localizedstringserializer.cpp: the reader of a LocalizedString from JSON
// (localizedstringserializer.h). Partly reconstructed: the reader only.
//
// Original path: not known (provisional). The unit runs from 0x4495e0 to
// 0x449ce0, between engine/localization/localizationmanager.cpp and the
// string servers' file (engine/localization/stringserver.cpp), with the
// buffer of the numbers it looks up as its data (0xad1400, behind the
// localization manager's global). In it but not written here:
//   0x4495e0   OmJsonLocation's constructor (engine/json/json.h), kept out of
//              line
//   (0x449680, OmJson's implicit move assignment, which moves its ref_ptr
//   and drops the copy that returns, is claimed below)
// The writer's places name the original's file:
// engine/localization/localizedstring.cpp, where the reader lies too,
// probably.

#include "engine/localization/localizedstringserializer.h"

#include <stdlib.h>

#include "engine/json/json.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// The text of the number looked up last (0xad1400; the scenario editor's
// units' list looks a number up in it too).
char s_number[100];

// 0x4495e0
// OmJsonLocation's constructor (inline in engine/json/json.h): the copy
// this file calls.
KEPT_OUT_OF_LINE_CALLED(OmJsonLocation::OmJsonLocation);

// 0x449680
// OmJson's move assignment (the compiler's, engine/json/json.h), kept out of
// line.
KEPT_OUT_OF_LINE_CALLED(OmJson::operator=);

// 0x449710
Result Serializer<LocalizedString>::read(const OmJson &json, LocalizedString &value)
{
    // TODO(decomp): a String made first and destroyed last, never used.
    String unused;
    if (json->getType() == OmJsonBase::TYPE_STRING) {
        String key = json->getString();
        value.m_isLocalized = true;
        value.m_id = -2;
        value.m_keyOrText = static_cast<String &&>(key);
    }
    else if (json->getType() == OmJsonBase::TYPE_INTEGER) {
        value.m_isLocalized = true;
        value.m_id = json->getInt();
        value.m_keyOrText.Clear(false);
    }
    else if (json->getType() == OmJsonBase::TYPE_NULL) {
        value.m_isLocalized = false;
        value.m_id = -2;
        value.m_keyOrText.Clear(false);
    }
    else
        return Result(0, "", 0, "Expected string, int, or null");
    // A text it names must be in the tables.
    if (value.m_isLocalized && (value.m_id != -2 || value.m_keyOrText.Length() != 0)) {
        bool registered;
        if (value.m_id != -2) {
            _itoa_s(value.m_id, s_number, 100, 10);
            registered = g_localization->GetStringInternal(s_number, NULL);
        }
        else if (value.m_keyOrText.Length() > 0)
            registered = g_localization->GetStringInternal(value.m_keyOrText.cString(), NULL);
        else
            registered = false;
        if (!registered) {
            if (value.m_id != -2)
                return Result(0, "", 0, "String key not registered: %d", value.m_id);
            return Result(0, "", 0, "String key not registered: %s", value.m_keyOrText.cString());
        }
    }
    return Result();
}

// 0x449920
// 0.728: the writers in
// engine/serialize/serializers/basicserializer.h (inline bodies that make
// OmJsonLocations) change how this file's compiler lays the frame out; the
// calls are the same (found by bisecting the headers; taking
// unsigned int's writer out of line, which restored reflect.cpp's 0x44c540,
// does not change this one). Without those writers, 0.76: the same calls with the same arguments, in the same order but
// one: the executable makes the place (0x4495e0) and clears the new value's
// pointer before it allocates the value; this source's place, a local made
// first, comes out apart from the allocation in another way (with the place
// inside the new-expression, 0.757, the allocation comes first).
// TODO(decomp): the original's form not found; an inline maker of a new
// value taking the place as an argument would fit.
// Not reached by the game's run (nothing writes a LocalizedString to JSON).
// TODO(decomp): the number is written as an unsigned 32-bit value (the upper
// half of the integer 0), not sign-extended: -1 would be written as
// 4294967295.
// 0.787 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak).
__declspec(safebuffers) Result Serializer<LocalizedString>::write(OmJson &json, const LocalizedString &value)
{
    int number = value.m_id;
    if (number != -2) {
        OmJsonLocation location(__FILE__, __LINE__, 0);   // :49
        json = OmJson(new OmJsonInteger(static_cast<unsigned int>(number), location));
        return Result();
    }
    if (value.m_keyOrText.Length() > 0) {
        OmJsonLocation location(__FILE__, __LINE__, 0);   // :57
        json = OmJson(new OmJsonString(value.m_keyOrText, location));
        return Result();
    }
    json = OmJson();
    return Result();
}

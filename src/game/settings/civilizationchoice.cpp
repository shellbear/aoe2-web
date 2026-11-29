// civilizationchoice.cpp: the ways of choosing a civilization and a
// player's choice (civilizationchoice.h). Partly reconstructed: the table of
// the modes, CivilizationChoice's constructor, which a new player profile
// reaches (GameOptionsPlayer, MultiPlayerQuickMatchOptions), and the two
// numbers a choice stands for (getCivilizationId, getGameCivilizationId).
//
// Original path: not known (provisional, after the Definitive Edition's
// Game/Settings/CivilizationChoice.cpp). The file runs from 0x606d00
// to 0x607ed0: in front of it the file of the campaigns' progress
// (game/settings/playerprofile.h) ends with its reading's helpers, behind it
// game/settings/difficulty.cpp starts with its template (the directory's
// files lie in the order of their names, and "civilizationchoice" sorts
// between the two). The compiler emits a file's functions in the order of
// their decorated names: the instances of templates first (0x606d00
// to 0x606f30, the checked readings and writings of the members), the
// constructor (0x607010), then the methods; the inline functions the static
// initialiser calls come last (0x607d80, CivilizationMode's deleting
// destructor; 0x607e00, the counted pointer's move constructor, which the
// copy of the table's temporary calls for each mode; 0x607e20,
// CivilizationMode's constructor). Its static initialiser is the 351st
// (0x41e0f0); 0x9a8370 destroys the table at exit.
//
// Not reconstructed yet (the run does not reach them):
//   0x607080, 0x607240     the reading of a civilization's number ("&
//                          civType", "Invalid Civilization Id") and of a
//                          mode's ("Invalid Civilization Mode ")
//   0x6076b0               the writing of a civilization's number
//                          ("refCivilization->getId()")
//   0x607990, 0x607ba0     the reading ("& mrefCivilizationMode", "&
//                          mrefSpecificCivilization") and the writing

#include "game/settings/civilizationchoice.h"

#include <array>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "game/dlc/civilization.h"
#include "keptoutofline.h"

// Defined here.

typedef std::array<ref_ptr<const CivilizationMode>, 4> CivilizationModes;
// 0x41e0f0 (static initialiser 351)
// The four modes are made into a temporary table, whose counted pointers
// are then moved into this one.
CivilizationModes g_civilizationModes = CivilizationModes{
    new CivilizationMode(0, LocalizedString("IDS_SPECIFIC_CIVILIZATION"), 0),
    new CivilizationMode(1, LocalizedString(10270), 32),
    new CivilizationMode(2, LocalizedString(10269), 33),
    new CivilizationMode(3, LocalizedString(10268), 34),
};

// 0x607010
CivilizationChoice::CivilizationChoice(const ref_ptr<const CivilizationMode> &mode,
                                       const ref_ptr<const Civilization> &civilization)
    : mrefCivilizationMode(mode), mrefSpecificCivilization(civilization)
{
}

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// The instances of the checked readings and writings of the members
// (engine/serialize/streamserializer.h), in front of the file's own
// functions.

// 0x606d00
template
Result SRead<const Civilization>(const char *file, int line, const char *expression, Stream *stream,
                                 ref_ptr<const Civilization> *value);

// 0x606dc0
template
Result SRead<const CivilizationMode>(const char *file, int line, const char *expression, Stream *stream,
                                     ref_ptr<const CivilizationMode> *value);

// 0x606e80
template
Result SWrite<const Civilization>(const char *file, int line, const char *expression, Stream *stream,
                                  ref_ptr<const Civilization> *value);

// 0x606f30
// The mode's writer (inline in civilizationchoice.h) expanded.
template
Result SWrite<const CivilizationMode>(const char *file, int line, const char *expression, Stream *stream,
                                      ref_ptr<const CivilizationMode> *value);

// 0x607080
Result StreamSerializer<ref_ptr<const Civilization> >::Read(Stream *stream, ref_ptr<const Civilization> *value)
{
    CivType civType;
    RESULT_CHECK(SRead("", 0, "& civType", stream, &civType));
    *value = g_civilizations.Find(civType);
    if (value->pointer == NULL)
        return Result("", 0, "Invalid Civilization Id");
    return Result();
}

// 0x607240
// 0.994: the number is read through 0x543bb0,
// ReadWithTypeConversion<int, int>, as the executable does (the read of a
// type kept as an int that other types share).
Result StreamSerializer<ref_ptr<const CivilizationMode> >::Read(Stream *stream,
                                                               ref_ptr<const CivilizationMode> *value)
{
    int id;
    RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "& id", stream, &id));
    *value = CivilizationMode::get(id);
    if (value->pointer == NULL)
        return Result("", 0, "Invalid Civilization Mode ");
    return Result();
}

// 0x607430
void CivilizationChoice::setMode(const CivilizationMode *mode)
{
    mrefCivilizationMode = mode;
}

// 0x607460
void CivilizationChoice::setCivilization(const Civilization *civilization)
{
    mrefSpecificCivilization = civilization;
}

// 0x607490
// 0.884 with the parameter itself passed to the tree's
// Find: /GS then copies it into a local under the stack cookie, where the
// executable keeps the number; a one-element array changes nothing: the
// same calls, tests and stores in order; the executable lets go of each
// mode's temporary in each branch and lays the branches out otherwise (two
// attempts: an if chain, a switch, 0.808).
void CivilizationChoice::setFromOldId(int id)
{
    if (id == 32) {
        mrefCivilizationMode = CivilizationMode::get(1);
    } else if (id == 33) {
        mrefCivilizationMode = CivilizationMode::get(2);
    } else if (id == 34) {
        mrefCivilizationMode = CivilizationMode::get(3);
    } else {
        mrefCivilizationMode = CivilizationMode::get(0);
        mrefSpecificCivilization = g_civilizations.Find(reinterpret_cast<const CivType &>(id));
        if (mrefSpecificCivilization.pointer == NULL)
            mrefSpecificCivilization = Civilization::getDefault();
    }
}

// 0x6076b0
Result StreamSerializer<ref_ptr<const Civilization> >::Write(Stream *stream, ref_ptr<const Civilization> *value)
{
    int id = value->pointer->m_id;
    RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "refCivilization->getId()", stream, &id));
    return Result();
}

// 0x607820
int CivilizationChoice::getCivilizationId() const
{
    if (mrefCivilizationMode.pointer->GetId() == 0)
        return mrefSpecificCivilization.pointer->m_id;
    return mrefCivilizationMode.pointer->m_civilizationId;
}

// 0x607840
int CivilizationChoice::getGameCivilizationId() const
{
    if (mrefCivilizationMode.pointer->GetId() == 2)
        return SPECTATOR_CIV;
    return mrefSpecificCivilization.pointer->m_id;
}

// 0x607860
void CivilizationChoice::makeValid(int minimum)
{
    std::vector<ref_ptr<const Civilization>> civilizations = Civilization::getPlayable(minimum);
    std::vector<ref_ptr<const Civilization>>::iterator it = civilizations.begin();
    for (; it != civilizations.end(); ++it) {
        if (it->pointer == mrefSpecificCivilization.pointer)
            break;
    }
    if (it == civilizations.end())
        mrefSpecificCivilization = Civilization::getDefault();
}

// 0x607990
Result CivilizationChoice::Read(Stream *stream)
{
    mrefSpecificCivilization = g_civilizations.GetFirst();
    RESULT_CHECK(SRead("", 0, "& mrefCivilizationMode", stream, &mrefCivilizationMode));
    RESULT_CHECK(SRead("", 0, "& mrefSpecificCivilization", stream, &mrefSpecificCivilization));
    return Result();
}

// 0x607ba0
Result CivilizationChoice::Write(Stream *stream)
{
    RESULT_CHECK(SWrite("", 0, "mrefCivilizationMode", stream, &mrefCivilizationMode));
    RESULT_CHECK(SWrite("", 0, "mrefSpecificCivilization", stream, &mrefSpecificCivilization));
    return Result();
}

// 0x43c0d0 (folded with the other getters of a member at +0x0)
const CivilizationMode *CivilizationChoice::getMode() const
{
    return mrefCivilizationMode.pointer;
}

// 0x4833c0 (folded with the other getters of a member at +0x4)
const Civilization *CivilizationChoice::getCivilization() const
{
    return mrefSpecificCivilization.pointer;
}

// 0x607d80 (deleting)
KEPT_OUT_OF_LINE_CALLED(CivilizationMode::~CivilizationMode);

// 0x607e20
// The constructor, kept out of line for the table's static initialiser.
KEPT_OUT_OF_LINE_CALLED(CivilizationMode::CivilizationMode);

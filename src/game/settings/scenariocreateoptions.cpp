// scenariocreateoptions.cpp: the options of a new scenario
// (ScenarioCreateOptions, declared in game/settings/playerprofile.h): their
// reading and writing in the player's profile.
//
// Original path: not known; game/settings/scenariocreateoptions.cpp is
// provisional, after the class. The file runs from 0x622b80 (behind
// game/settings/randommapgroupmanager.cpp) to 0x623440 (where
// game/settings/hotkeyhandler.cpp starts). Its data: the version
// (ScenarioCreateOptions::VERSION, 0x9ce7bc).
//
#include "game/settings/playerprofile.h"

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "game/settings/gameoptions.h"
#include "game/settings/settingsexchange.h"

// Defined here.

const int ScenarioCreateOptions::VERSION;

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x622d20
// The content options written through their own writer, the result handed on
// as the caller's.
Result SWrite(const char *file, int line, const char *expression, Stream *stream, DlcOptions *value)
{
    return PassOn(value->Write(stream));
}

// 0x622de0
void ScenarioCreateOptions::makeValid()
{
    m_dlcOptions.pointer->makeValid(3);
    mScenarioStartMode = 0;
}

// 0x622c60
// The content options read through their own reader, the result handed on
// as the caller's.
Result SRead(const char *file, int line, const char *expression, Stream *stream, DlcOptions *value)
{
    Result result = PassOnReference(StreamSerializer<DlcOptions>::Read(stream, value));
    return result;
}

// 0x622e00
// 0.890 with the file's successes written
// `Result("", 0)` as the executable's are (docs/levers.md), and
// the version read into a one-element array,
// lever ag, as DlcOptions::Read: the reads, their arguments and the stores match in order; the
// executable places the unknown version's failure at the end and lays the
// frame out otherwise (0x3c bytes against 0x40). Tried: the body
// inside `if ((unsigned)(version - 1) <= 2)`, and `version < 1 ||
// version > 3` (0.875 each). Layout only.
// The versions 1 to 3: the first named a data set and takes its packages,
// the third holds the content options, the second neither.
Result ScenarioCreateOptions::read(Stream *pS)
{
    int version[1] = {0};
    RESULT_CHECK(SRead("", 0, "& version", pS, version));
    if ((unsigned int)(version[0] - 1) >= 3)
        return Result(0, "", 0, "Unknown scenario create options version %d\n", version[0]);
    if (version[0] == 1) {
        ref_ptr<GameDataSet> refGameDataSet;
        RESULT_CHECK(SRead("", 0, "& refGameDataSet", pS, &refGameDataSet));
        m_dlcOptions = new DlcOptions(refGameDataSet.pointer, refGameDataSet.pointer->GetPackages(3));
    } else if (version[0] > 2) {
        RESULT_CHECK(SRead("", 0, "mrefDlcOptions.get()", pS, m_dlcOptions.pointer));
    }
    RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "& mScenarioStartMode", pS, &mScenarioStartMode));
    return Result("", 0);
}

// 0x623200
Result ScenarioCreateOptions::write(Stream *pS)
{
    RESULT_CHECK(SWrite("", 0, "VERSION", pS, &VERSION));
    RESULT_CHECK(SWrite("", 0, "*mrefDlcOptions", pS, m_dlcOptions.pointer));
    RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "mScenarioStartMode", pS, &mScenarioStartMode));
    return Result("", 0);
}

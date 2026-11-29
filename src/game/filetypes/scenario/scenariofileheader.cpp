// scenariofileheader.cpp: see scenariofileheader.h.
//
// Original path: not known (provisional). Its functions lie among the content
// options' readers (game/settings/dlcoptionsexchange.cpp's span): the make of
// one from a scenario for its write (0x5ec200), the constructor (0x5ec310),
// the read (0x5ec910), the reset (0x5ecf20), the write (0x5ecf60) and the
// make-and-write World::writeScenario calls (0x5ed2b0); the two checked
// writes the write needs (0x5ec060, 0x5ec110) lie in front of 0x5ec200.

#include "game/filetypes/scenario/scenariofileheader.h"

#include <stdlib.h>
#include <time.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/localization/localizationmanager.h"
#include "engine/serialize/streamserializer.h"
#include "game/campaign/basescenario.h"
#include "game/campaign/tribescenario.h"
#include "game/dlc/dlcpackage.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/settings/gameoptions.h"
#include "game/settings/settingsexchange.h"
#include "keptoutofline.h"

// A failed call fails the caller with its result; one that succeeded counts
// as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// 0x564020
// A bool kept in the file as an int (its copy lies among TribeScenario's
// code, which reads others the same way).
static Result readBoolAsInt(const char *file, int line, const char *expression, Stream *stream, bool *value)
{
    int stored;
    RESULT_CHECK(SRead(file, line, expression, stream, &stored));
    *value = stored != 0;
    return Result();
}

// 0x5ebfa0
template
Result SRead<const DlcOptions>(const char *file, int line, const char *expression, Stream *stream,
                               ref_ptr<const DlcOptions> *value);

// The version of the header this build writes (the reader takes the
// content from the file from 3 on).
static const int CURRENT_VERSION = 3;

// The text of a scenario's text (its definition is game/ui/
// tribeobjectivesdialog.cpp's, the same inline body: this file expands it).
inline const char *ScenarioText::getText() const
{
    if (m_textId != -2) {
        _itoa_s(m_textId, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        return text != NULL ? text : "";
    }
    return m_text.cString();
}

// 0x5ec060
template
Result SWrite<const DlcOptions>(const char *file, int line, const char *expression, Stream *stream,
                                ref_ptr<const DlcOptions> *value);

// 0x5ec110
// A bool written as an int (what readBoolAsInt reads).
template
Result SWriteWithTypeConversion<int, bool>(const char *file, int line, const char *expression, Stream *stream,
                                           const bool *value);

// 0x5ec180
// DlcOptions' constructor (inline in game/settings/gameoptions.h), the copy
// the compiler kept out of line here: read calls it (lever cl).
KEPT_OUT_OF_LINE_CALLED(DlcOptions::DlcOptions);

// 0x5ec200
ScenarioFileHeader::ScenarioFileHeader(TribeScenario *scenario)
{
    mTimeStamp = (int)time(NULL);
    mInstructions = scenario->m_description.getText();
    mHasAnySinglePlayerVictoryConditions = scenario->hasIndividualConditions();
    mActivePlayerCount = scenario->getActivePlayerCount().m_value;
    mrefDlcOptions = scenario->m_dlcOptions;
}

// 0x5ec310
ScenarioFileHeader::ScenarioFileHeader()
{
    reset();
}

// 0x5ec910
// The instructions read checked success-if, failure-else
// (RESULT_CHECK_ELSE, tools/greedy/elsegreedy.py), 0.830.
// Same 0.67: layout only (the temporaries' frame slots; 16 of `lea [ebp - 0x30]`
// against `[ebp - 0x28]`): the reads, tests and failures are the executable's in
// order. Two attempts at most; left. The executable zeroes a word
// at [ebp-0x14], under the cookie, at entry; the found extension or the
// packages declared at the top, the extension as a one-element array and
// the header's size as one: 0.58-0.675, none higher.
// 0.804 with both the found extension and the options as
// one-element arrays (lever ag: the executable keeps them in the two words
// under the cookie, above the Result temporaries), the found one cleared
// twice as the executable does, and the version test as `<= 2` (cmp 2,
// jg); the options alone as one: 0.68. This build destroys
// the arrays through the compiler's vector destructor helper where the
// executable expands the counted pointers' destructors (the same release).
Result ScenarioFileHeader::read(Stream *stream, const String &extension)
{
    reset();
    int headerSize = 0;
    RESULT_CHECK(SRead("", 0, "& headerSize", stream, &headerSize));
    int version;
    RESULT_CHECK(SRead("", 0, "& version", stream, &version));
    if (version >= 2)
        RESULT_CHECK(SRead("", 0, "& mTimeStamp", stream, &mTimeStamp));
    RESULT_CHECK_ELSE(mInstructions.ReadIntSizeIncludesNullTerminator(stream));
    RESULT_CHECK(readBoolAsInt("", 0, "& mHasAnySinglePlayerVictoryConditions", stream,
                               &mHasAnySinglePlayerVictoryConditions));
    RESULT_CHECK(SRead("", 0, "& mActivePlayerCount", stream, &mActivePlayerCount));
    if (version <= 2) {
        ref_ptr<ScenarioFileExtension> found[1] = {NULL};
        found[0] = NULL;
        RESULT_CHECK(g_scenarioFileType.pointer->FindExtension(extension, &found[0]));
        std::vector<ref_ptr<DlcPackage> > packages;
        RESULT_CHECK(found[0].pointer->resolveDependencies(&packages));
        ref_ptr<DlcOptions> options[1] = {new DlcOptions(ref_ptr<const GameDataSet>(), std::vector<ref_ptr<DlcPackage> >())};
        RESULT_CHECK(DlcOptions::createFromPackages(packages, &options[0]));
        mrefDlcOptions = options[0].pointer;
    }
    else {
        RESULT_CHECK(SRead("", 0, "& mrefDlcOptions", stream, &mrefDlcOptions));
    }
    return Result("", 0);
}

// 0x5ecf20
void ScenarioFileHeader::reset()
{
    mTimeStamp = 0;
    mInstructions.Clear(false);
    mHasAnySinglePlayerVictoryConditions = false;
    mActivePlayerCount = 0;
    mrefDlcOptions = NULL;
}

// 0x5ecf60
Result ScenarioFileHeader::write(Stream *stream)
{
    long headerSize = 0L;
    RESULT_CHECK(SWrite("", 0, "0L", stream, &headerSize));
    RESULT_CHECK(SWrite("", 0, "CURRENT_VERSION", stream, &CURRENT_VERSION));
    RESULT_CHECK(SWrite("", 0, "mTimeStamp", stream, &mTimeStamp));
    RESULT_CHECK(mInstructions.WriteIntSizeIncludesNullTerminator(stream));
    RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "mHasAnySinglePlayerVictoryConditions", stream,
                                               &mHasAnySinglePlayerVictoryConditions));
    RESULT_CHECK(SWrite("", 0, "mActivePlayerCount", stream, &mActivePlayerCount));
    RESULT_CHECK(SWrite("", 0, "mrefDlcOptions", stream, &mrefDlcOptions));
    return Result("", 0);
}

// 0x5ed2b0
Result ScenarioFileHeader::writeScenarioHeader(Stream *stream, TribeScenario *scenario)
{
    ScenarioFileHeader header(scenario);
    return header.write(stream);
}

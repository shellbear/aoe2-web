// dlcoptionsexchange.cpp: the content options a game may use (DlcOptions)
// read from a stream and written to it through their counted pointer, as the
// options and the profile exchange them (game/settings/settingsexchange.h).
// Partly reconstructed: the writing, which saving the profiles reaches, and
// the reading, which the host's state's copy reaches.
//
// Original path: not known; the file is ours (provisional). Its functions lie
// from about 0x5ebfa0 (behind game/filetypes/scenario/scenariofiletype.cpp)
// to 0x5ed370 (in front of game/filetypes/fileupgrade.cpp).
//
// Not reconstructed yet (the run does not reach them): 0x5ebfa0 to
// 0x5ec310, 0x5ec910 to 0x5ed2b0.

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "game/settings/gameoptions.h"
#include "game/settings/settingsexchange.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        const Result checked = (expression); \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x5ec380
// New options, empty, read by their own reader, then held by `value`; a
// failure leaves `value` as it was.
Result StreamSerializer<ref_ptr<const DlcOptions> >::Read(Stream *stream, ref_ptr<const DlcOptions> *value)
{
    ref_ptr<DlcOptions> options(new DlcOptions(ref_ptr<const GameDataSet>(), std::vector<ref_ptr<DlcPackage> >()));
    RESULT_CHECK(StreamSerializer<DlcOptions>::Read(stream, options.pointer));
    *value = options.pointer;
    return Result();
}

// 0x5ec600
Result StreamSerializer<DlcOptions>::Read(Stream *stream, DlcOptions *value)
{
    RESULT_CHECK(value->Read(stream));
    return Result();
}

// 0x5ec750
Result StreamSerializer<ref_ptr<const DlcOptions> >::Write(Stream *stream, ref_ptr<const DlcOptions> *value)
{
    RESULT_CHECK(StreamSerializer<DlcOptions>::Write(stream, value->pointer));
    return Result();
}

// 0x5ec8b0
Result StreamSerializer<DlcOptions>::Write(Stream *stream, const DlcOptions *value)
{
    return const_cast<DlcOptions *>(value)->Write(stream);
}

// gamescreenoptions.cpp: see gamescreenoptions.h.
//
// The file runs from about 0x6160b0 to 0x6165b0, in front of
// game/settings/gamespeed.cpp: the mode's write in its byte (0x6160b0, an
// instance of the conversion's template), the reading and the writing.

#include "game/settings/gamescreenoptions.h"

#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "engine/strings/strings.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x6160b0
template
Result SWriteWithTypeConversion<char, int>(const char *file, int line, const char *expression, Stream *stream,
                                           const int *value);

// 0x616120
// The score's mode a byte read zero-extended (ReadWithTypeConversion<unsigned
// char, int>, 0x613d00; the char instance 0x613b90 would make
// a byte above 127 negative), though the write writes it as a char.
Result GameScreenOptions::read(Stream *pS)
{
    RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "& mScoreMode", pS, &mScoreMode));
    RESULT_CHECK(SRead("", 0, "& mScoreDisplayOn", pS, &mScoreDisplayOn));
    RESULT_CHECK(SRead("", 0, "& mTimeDisplayOn", pS, &mTimeDisplayOn));
    return Result("", 0);
}

// 0x616360
// The two flags written from copies, as the executable does (exact so,
// 0.918 written from the members).
Result GameScreenOptions::write(Stream *pS) const
{
    RESULT_CHECK(SWriteWithTypeConversion<char>("", 0, "mScoreMode", pS, &mScoreMode));
    bool scoreDisplayOn = mScoreDisplayOn;
    RESULT_CHECK(SWrite("", 0, "mScoreDisplayOn", pS, &scoreDisplayOn));
    bool timeDisplayOn = mTimeDisplayOn;
    RESULT_CHECK(SWrite("", 0, "mTimeDisplayOn", pS, &timeDisplayOn));
    return Result("", 0);
}

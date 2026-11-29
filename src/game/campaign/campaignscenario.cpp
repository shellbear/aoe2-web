// campaignscenario.cpp: see campaignscenario.h. Partly reconstructed: the
// reading of a scenario's entry, which reading the campaigns' files reaches.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it is a file of its own, with its own copies of the versions (0xaad4ec,
// 0xaad4f0), and runs from about 0x54fc10 to 0x550250, where
// ForgottenSlideShow's file starts. In it: the reading (0x54fc70) and the
// writing (0x54ff80, "mSize", "mOffset") of an entry. Not reconstructed yet:
// 0x54fc10 (an instance of a template, which calls 0x54a420). 0x5501d0 after
// it is ForgottenSlideShow's (game/campaign/forgottenslideshow.cpp).

#include "game/campaign/campaignscenario.h"

#include "engine/serialize/streamserializer.h"

// Defined here.

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x54fc70
Result CampaignScenario::read(int fileVersion, Stream *stream)
{
    RESULT_CHECK(SRead("", 0, "& mSize", stream, &m_size));
    RESULT_CHECK(SRead("", 0, "& mOffset", stream, &m_offset));
    if (CAMPAIGN_FILE_VERSION_1_00 == fileVersion) {
        RESULT_CHECK(m_name.readFixedBufferSize(0xff, stream, true));
        RESULT_CHECK(m_fileName.readFixedBufferSize(0xff, stream, true));
    }
    else {
        RESULT_CHECK(m_name.Read(stream));
        RESULT_CHECK(m_fileName.Read(stream));
    }
    if (CAMPAIGN_FILE_VERSION_1_00 == fileVersion) {
        short oldStructPadding = 0;
        RESULT_CHECK(SRead("", 0, "& oldStructPadding", stream, &oldStructPadding));
    }
    return Result("", 0);
}

// 0x54ff80
Result CampaignScenario::write(Stream *stream)
{
    RESULT_CHECK(SWrite("", 0, "mSize", stream, &m_size));
    RESULT_CHECK(SWrite("", 0, "mOffset", stream, &m_offset));
    RESULT_CHECK(m_name.Write(stream));
    RESULT_CHECK(m_fileName.Write(stream));
    return Result("", 0);
}

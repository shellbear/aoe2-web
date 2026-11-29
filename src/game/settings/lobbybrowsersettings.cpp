// lobbybrowsersettings.cpp: the filters of the lobby browser
// (lobbybrowsersettings.h). Partly reconstructed: the constructor and the
// defaults, which a new player profile reaches.
//
// Original path: not known; game/settings/lobbybrowsersettings.cpp is
// provisional. The file runs from 0x617b50 (the constructor, behind
// game/settings/hotkeyhandlerbase.cpp) to 0x6182d0, where
// game/settings/mapinfo.cpp starts with MapInfo's constructor. The compiler
// emits a file's functions in the order of their decorated names: the
// constructor, the deleting destructor (0x617bd0, the compiler's), then
// the reading (0x617c30) and reset (0x618260). Its texts lie from 0x9cd54c to
// 0x9cd5e0.
//
// Serialize is capitalised to fall between the deleting destructor and
// reset, as 0x617c30 does.

#include "game/settings/lobbybrowsersettings.h"

#include "engine/reflect/pending.h"
#include "engine/serialize/serializestream.h"
#include "keptoutofline.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x617b50
LobbyBrowserSettings::LobbyBrowserSettings(Settings *parent) : Settings(parent)
{
    reset();
}

// 0x617bd0 (deleting)
// The compiler's destructor (not declared), expanded.
KEPT_OUT_OF_LINE_CALLED(LobbyBrowserSettings::~LobbyBrowserSettings);

// 0x617c30
// The filters, read or written by the stream's direction, as the profile's
// version holds them.
Result LobbyBrowserSettings::Serialize(float version, SerializeStream *pS)
{
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mMatchType", pS, &mMatchType));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mRegion", pS, &mRegion));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mGameMode", pS, &mGameMode));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mMapStyle", pS, &mMapStyle));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mMapType", pS, &mMapType));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mMapSize", pS, &mMapSize));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mResourceLevel", pS, &mResourceLevel));
    RESULT_CHECK(Exchange("", 0, "&mPopCap", pS, &mPopCap));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mStartingAge", pS, &mStartingAge));
    if (version >= 5.1f)
        RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mGameSpeed", pS, &mGameSpeed));
    if (version >= 1.17f)
        RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mEndingAge", pS, &mEndingAge));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mVictoryCondition", pS, &mVictoryCondition));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mRankedType", pS, &mRankedType));
    RESULT_CHECK(ExchangeWithTypeConversion<unsigned char>("", 0, "&mAllowCheats", pS, &mAllowCheats));
    if (version >= 1.23f)
        RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mGameDataSetIdOrNegative1ForAny", pS,
                                                     &mGameDataSetIdOrNegative1ForAny));
    if (version >= 5.0f)
        RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "&mModdedFilterRulesOrNegative1ForAny", pS,
                                                     &mModdedFilterRulesOrNegative1ForAny));
    return Result("", 0);
}

// 0x618260
void LobbyBrowserSettings::reset()
{
    mGameDataSetIdOrNegative1ForAny = -1;
    mModdedFilterRulesOrNegative1ForAny = -1;
    mMatchType = 2;
    mRegion = 3;
    mGameMode = -1;
    mMapStyle = -1;
    mMapType = -1;
    mMapSize = -1;
    mResourceLevel = -1;
    mPopCap = -1;
    mGameSpeed = -1;
    mStartingAge = -1;
    mEndingAge = -1;
    mVictoryCondition = -1;
    mRankedType = -1;
    mAllowCheats = false;
}

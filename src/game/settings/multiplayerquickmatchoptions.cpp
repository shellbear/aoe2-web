// multiplayerquickmatchoptions.cpp: the options of a quick match
// (multiplayerquickmatchoptions.h). Partly reconstructed: the constructor,
// which a new player profile reaches, and the texts of a player's humanity
// that a saved game's details show.
//
// Original path: not known; game/settings/multiplayerquickmatchoptions.cpp
// is provisional, after the class. The file runs from 0x61dbd0 to 0x61e680,
// where game/settings/playerprofilemanager.cpp starts with PlayerProfile's
// constructor; in front of it lie MapSettings' constructor and two
// predicates (0x61db40 to 0x61dbd0, game/settings/mapinfo.cpp says more).
// The compiler emits a file's functions in the order of their decorated
// names: the instances of templates first (0x61dbd0 and 0x61de30, the
// reading of a CivilizationChoice through the functions of its
// file, 0x607990 and 0x607ba0), the constructor, the deleting destructor
// (0x61dd90, the compiler's), then the methods. Its texts lie from 0x9ce380
// to 0x9ce41c.
//
// Not reconstructed yet (the run does not reach them):
//   (none)
// Written here though its class is another's: CommPlayerName::getText
// (0x61e550, game/comm/commhandler/commplayer.h), the text of a player,
// whose code lies among this file's.

#include "game/settings/multiplayerquickmatchoptions.h"

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/serialize/serializestream.h"
#include "engine/strings/strings.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/gameversionmanager.h"
#include "game/settings/gameoptionsplayer.h"
#include "keptoutofline.h"

// Defined here.

// 0x61dbd0
template
Result Exchange<CivilizationChoice>(const char *file, int line, const char *expression, SerializeStream *pS,
                                    CivilizationChoice *value);

// 0x61de30
// The executable's flags for its returned results are the inline readers'
// (StreamMembers, serializestream.h).
Result StreamExchange<CivilizationChoice>::Do(SerializeStream *pS, CivilizationChoice *value)
{
    if (pS->m_mode == 0)
        return StreamMembers<CivilizationChoice>::Read(pS, value);
    return StreamMembers<CivilizationChoice>::Write(pS, value);
}

// 0x61dc80
MultiPlayerQuickMatchOptions::MultiPlayerQuickMatchOptions(Settings *parent)
    : Settings(parent), mGameMode(0), unk_0x10(0),
      mCivilizationChoice(CivilizationMode::get(1),
                          ref_ptr<const Civilization>(
                              g_gameVersionManager->GetCurrentDataSet()->RandomCivilization(SteamApp::SUBSCRIBED))),
      mMapSize(2), mRegion(3), mRanked(true), mGameDataSetIdOrNegative1ForAny(-1)
{
}

// 0x61dd90 (deleting)
// The compiler's destructor (not declared), expanded.
KEPT_OUT_OF_LINE_CALLED(MultiPlayerQuickMatchOptions::~MultiPlayerQuickMatchOptions);

// 0x61e240
// Slot 3: the options made valid. A data set (not any) none of whose
// applications is visible becomes The Conquerors'; a map size (not -1) at
// most the largest of the visible data sets' (+0x50); the civilization one
// of those installed.
void MultiPlayerQuickMatchOptions::makeValid()
{
    if (mGameDataSetIdOrNegative1ForAny != -1) {
        int id = mGameDataSetIdOrNegative1ForAny;
        if (g_dataSets.Find(id)->GetSubscriptionState() <= SteamApp::HIDDEN)
            mGameDataSetIdOrNegative1ForAny = g_gameVersionManager->GetDefaultDataSet()->m_id;
    }
    if (mMapSize != -1) {
        std::vector<ref_ptr<GameDataSet>> dataSets = GameDataSet::GetSubscribed(SteamApp::UNSUBSCRIBED);
        int largest = 0;
        for (std::vector<ref_ptr<GameDataSet>>::iterator it = dataSets.begin(); it != dataSets.end(); ++it) {
            if ((*it).pointer->m_largestMapSize > largest)
                largest = (*it).pointer->m_largestMapSize;
        }
        mMapSize = Min<int>(mMapSize, largest);
    }
    mCivilizationChoice.makeValid(SteamApp::INSTALLED);
}

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x61dee0
// The version (1, only written: what is read is dropped), then the options,
// read or written by the stream's direction.
Result MultiPlayerQuickMatchOptions::Serialize(SerializeStream *pS)
{
    int version = 1;
    RESULT_CHECK(Exchange("", 0, "& version", pS, &version));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "& mGameDataSetIdOrNegative1ForAny", pS,
                                                 &mGameDataSetIdOrNegative1ForAny));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "& mGameMode", pS, &mGameMode));
    RESULT_CHECK(Exchange("", 0, "& mCivilizationChoice", pS, &mCivilizationChoice));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "& mMapSize", pS, &mMapSize));
    RESULT_CHECK(ExchangeWithTypeConversion<int>("", 0, "& mRegion", pS, &mRegion));
    RESULT_CHECK(Exchange("", 0, "& mRanked", pS, &mRanked));
    return Result("", 0);
}

// 0x61e3b0
// Humanity 5 has no text of its own ("??05??").
String MultiPlayerQuickMatchOptions::getHumanityText(int humanity)
{
    switch (humanity) {
    case 0:
        return String("Human Open");
    case 1:
        return String("Closed");
    case 2:
        return String("Human");
    case 3:
        return String("Human Eliminated");
    case 4:
        return String("AI");
    case 6:
        return String("Spectator");
    default:
        return String("??%02d??", humanity);
    }
}

// 0x61e550
String CommPlayerName::getText() const
{
    if (m_script.Length() == 0)
        return String("%s [%s]", m_name.cString(), m_civilization.cString());
    if (m_isScriptName)
        return String("%s [%s]", m_name.cString(), m_civilization.cString());
    return String("%s (%s) [%s]", m_name.cString(), m_script.cString(), m_civilization.cString());
}

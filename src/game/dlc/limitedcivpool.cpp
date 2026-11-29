// limitedcivpool.cpp: the limited pool of civilizations (limitedcivpool.h).
// Partly reconstructed: the constructors, the destructor, the choice of the
// day's civilizations, which a new player profile reaches (GameOptions'
// reset), the description a saved game's details show, and the search of
// the pool.
//
// Original path: not known (provisional). The file runs from 0x5dc130 to
// 0x5de820: in front of it game/dlc/dlcpackageunit.cpp is one constructor;
// behind it the next file starts with instances of templates (0x5de820,
// 0x5de850). The compiler emits a file's functions in the order of their
// decorated names: the instances of templates first (0x5dc130 to 0x5dd8d0),
// the constructors (the one of a day, `@H@Z`, before the one without
// arguments, `@XZ`), the destructor, the deleting destructor (0x5ddab0, the
// compiler's), then the methods: choose, the description, contains.
//
// Not written here, as they come from templates: 0x5dc130 (std::vector's
// _Insert_range, which choose's insert calls) and the other instances of
// the standard library's templates from 0x5dc460 to 0x5dd6d0 (a sort and
// its helpers, which the description uses).

#include "game/dlc/limitedcivpool.h"

#include <stdlib.h>

#include <algorithm>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/core/timestamp.h"
#include "engine/steam/steamapp.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"

// Defined here.

// 0x5dd8d0
LimitedCivPool::LimitedCivPool(int dayNumber) : m_timeStamp(-1), m_dayNumber(-1), m_cycleDay(dayNumber % 180)
{
    choose();
}

// 0x5dd990
LimitedCivPool::LimitedCivPool()
    : m_timeStamp(timeStampNow()), m_dayNumber(getDayNumber(m_timeStamp)), m_cycleDay(m_dayNumber % 180)
{
    choose();
}

// 0x5dda40, 0x5ddab0 (deleting)
LimitedCivPool::~LimitedCivPool()
{
    m_civilizations.clear();
}

// 0x5ddae0
// Four of the original civilizations, each a step of a prime number of
// places from the one before (the prime is the day's, in a cycle of 13; the
// first place of the list, the Britons' of The Age of Kings, is never
// chosen); then the civilization of The Forgotten, The African Kingdoms and
// Rise of the Rajas that falls on the day, the last two only when their
// packages are there. The sizes divide as ints. One variable holds the
// packages' numbers (the binary keeps them in one place); what is left (same
// 0.98) is the place on the stack of the count of The Forgotten's
// civilizations.
void LimitedCivPool::choose()
{
    int packageId = 2;
    DlcPackage *kings = g_dlcPackages.Find(packageId);
    packageId = 3;
    DlcPackage *conquerors = g_dlcPackages.Find(packageId);
    packageId = 4;
    DlcPackage *forgotten = g_dlcPackages.Find(packageId);
    packageId = 5;
    DlcPackage *africanKingdoms = g_dlcPackages.Find(packageId);
    packageId = 6;
    DlcPackage *riseOfTheRajas = g_dlcPackages.Find(packageId);

    std::vector<ref_ptr<DlcPackageCivilization>> kingsCivilizations = kings->GetCivilizations();
    std::vector<ref_ptr<DlcPackageCivilization>> conquerorsCivilizations = conquerors->GetCivilizations();
    std::vector<ref_ptr<DlcPackageCivilization>> originalCivilizations(std::move(kingsCivilizations));
    originalCivilizations.insert(originalCivilizations.end(), conquerorsCivilizations.begin(),
                                 conquerorsCivilizations.end());
    std::vector<ref_ptr<DlcPackageCivilization>> forgottenCivilizations = forgotten->GetCivilizations();

    int originalCount = static_cast<int>(originalCivilizations.size()) - 1;
    int forgottenCount = static_cast<int>(forgottenCivilizations.size());
    int primes[17] = {5, 7, 11, 13, 23, 29, 31, 41, 43, 47, 59, 61, 67};
    int step = primes[m_cycleDay % 13];
    int first = m_cycleDay % originalCount + 1;
    int second = (m_cycleDay + step) % originalCount + 1;
    int third = (m_cycleDay + step * 2) % originalCount + 1;
    int fourth = (m_cycleDay + step * 2 + step) % originalCount + 1;
    int fifth = m_cycleDay % forgottenCount;

    m_civilizations.clear();
    m_civilizations.push_back(originalCivilizations[first]);
    m_civilizations.push_back(originalCivilizations[second]);
    m_civilizations.push_back(originalCivilizations[third]);
    m_civilizations.push_back(originalCivilizations[fourth]);
    m_civilizations.push_back(forgottenCivilizations[fifth]);
    m_chosen[first]++;
    m_chosen[second]++;
    m_chosen[third]++;
    m_chosen[fourth]++;
    m_chosen[fifth]++;

    if (africanKingdoms != NULL) {
        std::vector<ref_ptr<DlcPackageCivilization>> civilizations = africanKingdoms->GetCivilizations();
        int chosen = m_cycleDay % static_cast<int>(civilizations.size());
        m_civilizations.push_back(civilizations[chosen]);
        m_chosen[chosen]++;
    }
    if (riseOfTheRajas != NULL) {
        std::vector<ref_ptr<DlcPackageCivilization>> civilizations = riseOfTheRajas->GetCivilizations();
        int chosen = m_cycleDay % static_cast<int>(civilizations.size());
        m_civilizations.push_back(civilizations[chosen]);
        m_chosen[chosen]++;
    }
}

// The text of a localized string (the language's GetString of its number or
// key, "" for none, the text itself when it is not looked up). Inline: the
// executable expands it at each use (__forceinline: this build's compiler
// keeps a plain inline one out of line at times, as gameoptions.cpp's).
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *found;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        found = g_localization->GetString(DAT_00ada368);
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        found = g_localization->GetString(text.m_keyOrText.cString());
    }
    return found != NULL ? found : "";
}

// 0x5ddfb0
// The civilizations sorted by their packages' numbers; then, for each
// package not named yet, a heading for The Age of Kings' (number 2) or The
// Forgotten's (4) package, and every civilization of that package, ", "
// between them (a package without a heading of its own goes on the line
// before). The packages are named by their texts; a package named in the
// civilizations' loop is added to the names too.
String LimitedCivPool::civilizationsDescription() const
{
    String text;
    std::vector<String> named;
    std::vector<ref_ptr<DlcPackageCivilization>> civilizations;
    for (const ref_ptr<DlcPackageCivilization> &civilization : m_civilizations)
        civilizations.push_back(civilization);
    std::sort(civilizations.begin(), civilizations.end(),
              [](ref_ptr<DlcPackageCivilization> a, ref_ptr<DlcPackageCivilization> b) {
                  return a.pointer->m_package->m_id < b.pointer->m_package->m_id;
              });
    int listed = 0;
    for (unsigned int i = 0; i < civilizations.size(); i++) {
        DlcPackage *package = civilizations[i].pointer->m_package;
        if (std::find(named.begin(), named.end(), String(localizedText(package->m_name))) != named.end())
            continue;
        if (package->m_id == 2) {
            String name(localizedText(package->m_name));
            named.push_back(name);
            text += String("\n    * %s: ", name);
            listed = 0;
        } else if (package->m_id == 4) {
            const char *found = g_localization->GetString("IDS_GAME_DATA_SET_DESCRIPTION_FORGOTTEN");
            String name(found != NULL ? found : "");
            named.push_back(name);
            text += String("\n    * %s: ", name);
            listed = 0;
        }
        for (unsigned int j = 0; j < civilizations.size(); j++) {
            String civilizationName(civilizations[j].pointer->m_civilization->getName());
            if (package == civilizations[j].pointer->m_package) {
                text += String("%s%s", listed == 0 ? "" : ", ", civilizationName);
                listed++;
                if (std::find(named.begin(), named.end(), String(localizedText(package->m_name))) == named.end())
                    named.push_back(String(localizedText(package->m_name)));
            }
        }
    }
    return text;
}

// 0x5de7c0
bool LimitedCivPool::contains(const Civilization *civilization, SteamApp::SubscriptionState minimum) const
{
    for (unsigned int i = 0; i < m_civilizations.size(); i++) {
        if (m_civilizations[i].pointer->m_civilization == civilization &&
            m_civilizations[i].pointer->m_package->GetSubscriptionState() >= minimum)
            return true;
    }
    return false;
}

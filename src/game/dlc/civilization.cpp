// civilization.cpp: the civilizations (Civilization and
// DlcPackageCivilization, by RTTI; civilization.h). Partly reconstructed: the
// making of the civilizations by the packages (what
// GameVersionManager::setup reaches), the civilization's destructor, and the
// registration of CivType with the reflection, which Engine::createTypes
// calls twenty-ninth.
//
// Original path: not known (provisional, after its header's path). The file
// runs from 0x5c9330 (Civilization's constructor; CommStateJoinGame's file
// ends in front of it) to about 0x5cbee0, where the campaigns' file starts.
// Its data are the list of the civilizations' technologies (0xaf25e0, the
// static initialiser 291) and the tree of civilizations (0xaf25ec, 292), a
// counted tree (its Insert counts a reference to the civilization, its
// Remove drops it; engine/core/intrusivetree.h). The tree's Find (0x59c990)
// lies in an earlier file.
// The compiler emits a file's functions in the order of their decorated
// names; the names here are chosen to fit (AddCivilization in front of the
// list's GetNext, the Init* functions between it and the tree's Insert).
//
// In it but not written here:
//   0x5c9490, 0x5c94d0,    the instances of the list's and the tree's
//   0x5c9940, 0x5c9ee0     templates (engine/core/intrusivelist.h,
//   to 0x5ca320            intrusivetree.h), named below at their addresses
// Not reconstructed yet (nothing the run reaches calls them):
//   0x5c99c0               the music of a random civilization
//                          ("random.mp3")
//   0x5ca0e0               whether a technology is a civilization's

#include "game/dlc/civilization.h"

#include <stddef.h>
#include <stdlib.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/reflect.h"
#include "engine/strings/strings.h"
#include "engine/ui/styledpanel.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "keptoutofline.h"

// Defined here.

// 0x41c7d0 (static initialiser 291)
// The two technologies of every civilization made (0xaf25e0).
std::vector<int> g_civilizationTechnologies;
// 0x41c7e0 (static initialiser 292)
CivilizationTree g_civilizations;

// 0x5c9330
// TODO(decomp): the text of the name is looked up and dropped (an inline
// member of LocalizedString whose result goes unused).
Civilization::Civilization(CivType id, const char *music, int nameId, int aiNameId, int uniqueTechnology,
                           int civilizationTechnology, bool playable)
    : m_id(id), m_music(music), m_nameId(nameId), m_aiNameBaseId(aiNameId), m_uniqueTechnology(uniqueTechnology),
      m_civilizationTechnology(civilizationTechnology), m_playable(playable)
{
    LocalizedString name(nameId);
    if (name.m_id != -2)
        StyledPanel::GetString(name.m_id);
    g_civilizationTechnologies.push_back(uniqueTechnology);
    g_civilizationTechnologies.push_back(civilizationTechnology);
    g_civilizations.Insert(this);
}

// 0x5c9490
template
CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_civilizationLink>::~CountedIntrusiveList();

// 0x5c94d0
template
IntrusiveTree<Civilization, &Civilization::m_link, CivilizationOrder, false, true>::~IntrusiveTree();

// 0x5c9510, 0x5c95b0 (deleting)
Civilization::~Civilization()
{
    for (DlcPackageCivilization *package = m_packages.GetFirst(); package != NULL; package = m_packages.GetNext(package))
        package->m_package->m_civilizations.Remove(package);
    m_packages.RemoveAll();
}

// 0x5c95e0 (deleting)
// The compiler's destructor (civilization.h), the copy AddCivilization's
// package's virtual table holds.
KEPT_OUT_OF_LINE_CALLED(DlcPackageCivilization::~DlcPackageCivilization);

// 0x5c9640
// The text that describes the civilization depends on the package's data
// set (The Conquerors' texts or the expansions').
void AddCivilization(DlcPackage *package, CivType id, const char *music, int nameId, int aiNameId,
                     int uniqueTechnology, int civilizationTechnology, bool playable)
{
    Civilization *civilization = g_civilizations.Find(id);
    if (civilization == NULL)
        civilization = new Civilization(id, music, nameId, aiNameId, uniqueTechnology, civilizationTechnology, playable);
    int dataSet = package->m_dataSet.pointer->m_id;
    DlcPackageCivilization *packageCivilization =
        new DlcPackageCivilization(civilization, package, id + (dataSet == 0 ? 20149 : 120149));
    civilization->m_packages.Append(packageCivilization);
    package->m_civilizations.Append(packageCivilization);
}

// 0x5c9900
// 0.571: frame only. The same call with the same key; the executable keeps
// the key under a stack cookie, which neither an int, a CivType nor a
// temporary key gives here (two attempts).
Civilization *Civilization::getDefault()
{
    return g_civilizations.Find(1);
}

// 0x5c9940
template
DlcPackageCivilization *CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_civilizationLink>::GetNext(DlcPackageCivilization *element);

// 0x5c97d0
std::vector<ref_ptr<const Civilization>> Civilization::getPlayable(int minimum)
{
    std::vector<ref_ptr<const Civilization>> civilizations;
    for (const Civilization *civilization = g_civilizations.GetFirst(); civilization != NULL;
         civilization = g_civilizations.next(civilization)) {
        if (civilization->m_playable && civilization->getSubscriptionState() >= minimum)
            civilizations.emplace_back(civilization);
    }
    return civilizations;
}

// 0x5c9960
template
const Civilization *IntrusiveTree<Civilization, &Civilization::m_link, CivilizationOrder, false, true>::next(
    const Civilization *element) const;

// 0x5c98b0
const char *Civilization::getAiName(unsigned int index) const
{
    int id = m_aiNameBaseId + (index + 1);
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x5c9970
int Civilization::getAiNameCount() const
{
    if (m_aiNameBaseId == -2)
        return 0;
    _itoa_s(m_aiNameBaseId, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return atoi(text != NULL ? text : "");
}

// The music of a random civilization (0xaad884, in the file's data).
static const char *s_randomMusic = "random.mp3";

// 0x5c99c0
const char *Civilization::getRandomMusic()
{
    return s_randomMusic;
}

// 0x5c99d0
// The packages' list has no const accessors: the executable calls the same
// GetFirst and GetNext as everywhere.
int Civilization::getSubscriptionState() const
{
    CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_civilizationLink> &packages =
        const_cast<Civilization *>(this)->m_packages;
    int highest = 0;
    for (DlcPackageCivilization *package = packages.GetFirst(); package != NULL; package = packages.GetNext(package)) {
        int state = package->m_package->GetSubscriptionState();
        highest = Max<int>(highest, state);
    }
    return highest;
}

// 0x5c9a30
void InitCivilizationsConquerors(DlcPackage *package)
{
    AddCivilization(package, SPANISH_CIV, "spanish.mp3", 10284, 5800, 440, 492, true);
    AddCivilization(package, AZTEC_CIV, "aztecs.mp3", 10285, 5820, 24, 460, true);
    AddCivilization(package, MAYAN_CIV, "mayans.mp3", 10286, 5840, 4, 485, true);
    AddCivilization(package, HUNS_CIV, "huns.mp3", 10287, 5860, 21, 483, true);
    AddCivilization(package, KOREAN_CIV, "koreans.mp3", 10288, 5880, 445, 486, true);
}

// 0x5c9af0
void InitCivilizationsDlc1(DlcPackage *package)
{
    AddCivilization(package, ITALIAN_CIV, "italians.mp3", 10289, 5900, 494, 499, true);
    AddCivilization(package, INDIAN_CIV, "indians.mp3", 10290, 5920, 506, 507, true);
    AddCivilization(package, INCAS_CIV, "incas.mp3", 10291, 5940, 516, 517, true);
    AddCivilization(package, MAGYARS_CIV, "magyars.mp3", 10292, 5960, 514, 515, true);
    AddCivilization(package, SLAVS_CIV, "slavs.mp3", 10293, 5980, 512, 513, true);
}

// 0x5c9bc0
void InitCivilizationsDlc2(DlcPackage *package)
{
    AddCivilization(package, PORTUGUESE_CIV, "Portuguese.mp3", 10294, 106000, 572, 573, true);
    AddCivilization(package, ETHIOPIAN_CIV, "Ethiopians.mp3", 10295, 106020, 574, 575, true);
    AddCivilization(package, MALIAN_CIV, "Malians.mp3", 10296, 106040, 576, 577, true);
    AddCivilization(package, BERBER_CIV, "Berbers.mp3", 10297, 106060, 578, 579, true);
}

// 0x5c9c60
void InitCivilizationsDlc3(DlcPackage *package)
{
    AddCivilization(package, KHMER_CIV, "Khmer.mp3", 10298, 106080, 622, 623, true);
    AddCivilization(package, MALAY_CIV, "Malay.mp3", 10299, 106100, 624, 625, true);
    AddCivilization(package, BURMESE_CIV, "Burmese.mp3", 10300, 106120, 626, 627, true);
    AddCivilization(package, VIETNAMESE_CIV, "Vietnamese.mp3", 10301, 106140, 628, 629, true);
}

// 0x5c9d00
// Gaia has no music, no second text and no technologies, and cannot be
// chosen. Civilization 1 (the Britons) has no name in CivType.
void InitCivilizationsKings(DlcPackage *package)
{
    AddCivilization(package, GAIA_CIV, "", 10102, -2, 0, 0, false);
    AddCivilization(package, static_cast<CivType>(1), "british.mp3", 10271, 4400, 3, 461, true);
    AddCivilization(package, FRANK_CIV, "french.mp3", 10272, 4420, 83, 493, true);
    AddCivilization(package, GOTH_CIV, "goth.mp3", 10273, 4440, 16, 457, true);
    AddCivilization(package, TEUTON_CIV, "teuton.mp3", 10274, 4460, 11, 489, true);
    AddCivilization(package, JAPANESE_CIV, "japanese.mp3", 10275, 4480, 59, 484, true);
    AddCivilization(package, CHINESE_CIV, "chinese.mp3", 10276, 4500, 52, 462, true);
    AddCivilization(package, BYZANTINE_CIV, "byzantin.mp3", 10277, 4520, 61, 464, true);
    AddCivilization(package, PERSIAN_CIV, "persian.mp3", 10278, 4540, 7, 488, true);
    AddCivilization(package, SARACEN_CIV, "saracen.mp3", 10279, 4560, 9, 490, true);
    AddCivilization(package, TURKISH_CIV, "turk.mp3", 10280, 4580, 10, 491, true);
    AddCivilization(package, VIKING_CIV, "viking.mp3", 10281, 4600, 49, 463, true);
    AddCivilization(package, MONGOL_CIV, "mongol.mp3", 10282, 4620, 6, 487, true);
    AddCivilization(package, CELT_CIV, "celt.mp3", 10283, 4640, 5, 482, true);
}

// 0x5c9ee0
template
void IntrusiveTree<Civilization, &Civilization::m_link, CivilizationOrder, false, true>::Insert(Civilization *element);

// 0x5c9fd0
template
void IntrusiveTree<Civilization, &Civilization::m_link, CivilizationOrder, false, true>::InsertHelp(IntrusiveTreeLink *z);

// 0x5ca090
template
void CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_civilizationLink>::Append(DlcPackageCivilization *element);

// 0x5ca140
template
void CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_civilizationLink>::Remove(DlcPackageCivilization *element);

// 0x5ca1a0
template
void CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_packageLink>::Remove(DlcPackageCivilization *element);

// 0x5ca200
template
void IntrusiveTree<Civilization, &Civilization::m_link, CivilizationOrder, false, true>::Remove(Civilization *element);

// 0x5ca2d0
template
void CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_civilizationLink>::RemoveAll();

// 0x5ca320
template
void IntrusiveTree<Civilization, &Civilization::m_link, CivilizationOrder, false, true>::RemoveAll();

// 0x5ca0e0
bool Civilization::isCivilizationTechnology(int technology, bool *own) const
{
    if (own != NULL)
        *own = false;
    if (std::find(g_civilizationTechnologies.begin(), g_civilizationTechnologies.end(), technology)
        == g_civilizationTechnologies.end())
        return false;
    if ((m_uniqueTechnology == technology || m_civilizationTechnology == technology) && own != NULL)
        *own = true;
    return true;
}

// 0x5ca370
ref_ptr<ui::Drawable> Civilization::GetIcon(int markUninstalled, int markBonus)
{
    DlcPackage *best = NULL;
    for (DlcPackageCivilization *package = m_packages.GetFirst(); package != NULL; package = m_packages.GetNext(package)) {
        if (best == NULL || package->m_package->GetSubscriptionState() > best->GetSubscriptionState())
            best = package->m_package;
    }
    return best->GetIcon(markUninstalled, markBonus);
}

// 0x5ca420
// The table is made in the frame at each call.
const char *Civilization::getCodeName(unsigned int id)
{
    if (id <= 31) {
        const char *names[32];
        names[0] = "GAYA";
        names[1] = "BRITISH";
        names[2] = "FRANK";
        names[3] = "GOTH";
        names[4] = "TEUTON";
        names[5] = "JAPANESE";
        names[6] = "CHINESE";
        names[7] = "BYZANTINE";
        names[8] = "PERSIAN";
        names[9] = "SARACEN";
        names[10] = "TURKISH";
        names[11] = "VIKING";
        names[12] = "MONGOL";
        names[13] = "CELT";
        names[14] = "SPANISH";
        names[15] = "AZTEC";
        names[16] = "MAYAN";
        names[17] = "HUNS";
        names[18] = "KOREAN";
        names[19] = "ITALIAN";
        names[20] = "INDIAN";
        names[21] = "INCAS";
        names[22] = "MAGYARS";
        names[23] = "SLAVS";
        names[24] = "PORTUGUESE";
        names[25] = "ETHIOPIAN";
        names[26] = "MALIAN";
        names[27] = "BERBER";
        names[28] = "KHMER";
        names[29] = "MALAY";
        names[30] = "BURMESE";
        names[31] = "VIETNAMESE";
        return names[id];
    }
    return NULL;
}

// 0x5ca530
void registerCivType()
{
    g_reflectRegistry->add(new ReflectEnum<CivType>("Civilization::Id"));
    reflectValue("Civilization::Id", "GAIA_CIV", GAIA_CIV);
    reflectValue("Civilization::Id", "FRANK_CIV", FRANK_CIV);
    reflectValue("Civilization::Id", "GOTH_CIV", GOTH_CIV);
    reflectValue("Civilization::Id", "TEUTON_CIV", TEUTON_CIV);
    reflectValue("Civilization::Id", "JAPANESE_CIV", JAPANESE_CIV);
    reflectValue("Civilization::Id", "CHINESE_CIV", CHINESE_CIV);
    reflectValue("Civilization::Id", "BYZANTINE_CIV", BYZANTINE_CIV);
    reflectValue("Civilization::Id", "PERSIAN_CIV", PERSIAN_CIV);
    reflectValue("Civilization::Id", "SARACEN_CIV", SARACEN_CIV);
    reflectValue("Civilization::Id", "TURKISH_CIV", TURKISH_CIV);
    reflectValue("Civilization::Id", "VIKING_CIV", VIKING_CIV);
    reflectValue("Civilization::Id", "MONGOL_CIV", MONGOL_CIV);
    reflectValue("Civilization::Id", "CELT_CIV", CELT_CIV);
    reflectValue("Civilization::Id", "SPANISH_CIV", SPANISH_CIV);
    reflectValue("Civilization::Id", "AZTEC_CIV", AZTEC_CIV);
    reflectValue("Civilization::Id", "MAYAN_CIV", MAYAN_CIV);
    reflectValue("Civilization::Id", "HUNS_CIV", HUNS_CIV);
    reflectValue("Civilization::Id", "KOREAN_CIV", KOREAN_CIV);
    reflectValue("Civilization::Id", "ITALIAN_CIV", ITALIAN_CIV);
    reflectValue("Civilization::Id", "INDIAN_CIV", INDIAN_CIV);
    reflectValue("Civilization::Id", "INCAS_CIV", INCAS_CIV);
    reflectValue("Civilization::Id", "MAGYARS_CIV", MAGYARS_CIV);
    reflectValue("Civilization::Id", "SLAVS_CIV", SLAVS_CIV);
    reflectValue("Civilization::Id", "PORTUGUESE_CIV", PORTUGUESE_CIV);
    reflectValue("Civilization::Id", "ETHIOPIAN_CIV", ETHIOPIAN_CIV);
    reflectValue("Civilization::Id", "MALIAN_CIV", MALIAN_CIV);
    reflectValue("Civilization::Id", "BERBER_CIV", BERBER_CIV);
    reflectValue("Civilization::Id", "KHMER_CIV", KHMER_CIV);
    reflectValue("Civilization::Id", "MALAY_CIV", MALAY_CIV);
    reflectValue("Civilization::Id", "BURMESE_CIV", BURMESE_CIV);
    reflectValue("Civilization::Id", "VIETNAMESE_CIV", VIETNAMESE_CIV);
    reflectValue("Civilization::Id", "NULL_CIV", NULL_CIV);
    reflectValue("Civilization::Id", "RANDOM_CIV", RANDOM_CIV);
    reflectValue("Civilization::Id", "SPECTATOR_CIV", SPECTATOR_CIV);
    reflectValue("Civilization::Id", "MIRROR_RANDOM_CIV", MIRROR_RANDOM_CIV);
}

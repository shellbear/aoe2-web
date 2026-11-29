// civilization.h: the civilizations. Each package adds the civilizations it
// brings (civilization.cpp's Init* functions, which game/dlc/
// gameversionmanager.cpp calls); a civilization is made the first time a
// package adds it, and puts itself in the tree of civilizations by its
// number. A package's DlcPackageCivilization ties the two together.
// Partly reconstructed (civilization.cpp says what is left).
//
// Original path: game/dlc/civilization.h is a path the executable passes
// (from an inline function of that header, 0x6571f0). The class names are
// from RTTI (Civilization, DlcPackageCivilization, ReflectEnum<CivType>);
// the reflection registers the enumeration under the name
// "Civilization::Id", and the names of its values are the texts it registers
// for them (game/dlc/civilization.cpp). Every other name is ours.

#pragma once

#include <stddef.h>
#include <stdlib.h>

#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/reflect.h"
#include "engine/ui/drawable.h"

// The game's random numbers (game/basegame.h).
int debug_rand(const char *file, int line);     // 0x5404f0
// The buffer a text's number is written into to look the text up
// (src/Decomp/Placeholders.h).
extern char DAT_00ada368[100];

class DlcPackage;

enum CivType {
    NULL_CIV = -1,
    GAIA_CIV = 0,
    // 1 is not registered: its name is not known.
    FRANK_CIV = 2,
    GOTH_CIV = 3,
    TEUTON_CIV = 4,
    JAPANESE_CIV = 5,
    CHINESE_CIV = 6,
    BYZANTINE_CIV = 7,
    PERSIAN_CIV = 8,
    SARACEN_CIV = 9,
    TURKISH_CIV = 10,
    VIKING_CIV = 11,
    MONGOL_CIV = 12,
    CELT_CIV = 13,
    SPANISH_CIV = 14,
    AZTEC_CIV = 15,
    MAYAN_CIV = 16,
    HUNS_CIV = 17,
    KOREAN_CIV = 18,
    ITALIAN_CIV = 19,
    INDIAN_CIV = 20,
    INCAS_CIV = 21,
    MAGYARS_CIV = 22,
    SLAVS_CIV = 23,
    PORTUGUESE_CIV = 24,
    ETHIOPIAN_CIV = 25,
    MALIAN_CIV = 26,
    BERBER_CIV = 27,
    KHMER_CIV = 28,
    MALAY_CIV = 29,
    BURMESE_CIV = 30,
    VIETNAMESE_CIV = 31,
    RANDOM_CIV = 32,
    SPECTATOR_CIV = 33,
    MIRROR_RANDOM_CIV = 34,
};

class Civilization;

// A civilization a package brings, 0x24 bytes. Its constructor is inline
// (AddCivilization expands it) and its destructor implicit: the deleting
// destructor (0x5c95e0) stores only RefCounted's virtual table.
class DlcPackageCivilization : public RefCounted {
public:
    DlcPackageCivilization(Civilization *civilization, DlcPackage *package, int descriptionId)
        : m_civilization(civilization), m_package(package), m_descriptionId(descriptionId)
    {
    }

    Civilization *m_civilization;                                   // +0x8
    DlcPackage *m_package;                                          // +0xc
    // +0x10, the text that describes the civilization in the package's data
    // set: 20149 or 120149 (The Conquerors' or the expansions'), plus the
    // civilization's number.
    int m_descriptionId;
    // Its text ("" for none); 0x707ec0 is the copy kept out of line.
    const char *getDescription() const
    {
        if (m_descriptionId == -2)
            return "";
        _itoa_s(m_descriptionId, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        return text != NULL ? text : "";
    }
    IntrusiveListLink<DlcPackageCivilization> m_packageLink;        // +0x14, in DlcPackage::m_civilizations
    IntrusiveListLink<DlcPackageCivilization> m_civilizationLink;   // +0x1c, in Civilization::m_packages
};

// A civilization, 0x3c bytes.
class Civilization : public RefCounted {
public:
    // 0x5c9330. Its number, music, name (a text number), a second text
    // number, its unique technology, the technology that gives its bonuses
    // and whether a player can choose it. Lists both technologies in
    // s_civilizationTechnologies and puts itself in the tree.
    Civilization(CivType id, const char *music, int nameId, int aiNameId, int uniqueTechnology,
                 int civilizationTechnology, bool playable);
    // Takes itself out of the lists of the packages that bring it. Slot 1
    // (0x5c95b0 deleting).
    virtual ~Civilization();                                        // 0x5c9510
    // 0x5c97d0: every civilization a player can choose whose subscription
    // state (getSubscriptionState) is at least `minimum`, in the tree's
    // order.
    static std::vector<ref_ptr<const Civilization>> getPlayable(int minimum);
    // 0x5c98b0: a computer player's name of its own, by its index: the text
    // of its m_aiNameBaseId plus the index plus one ("" for none).
    const char *getAiName(unsigned int index) const;
    // 0x5c9900: the civilization of number 1 (the Britons), the one a
    // choice falls back on.
    static Civilization *getDefault();
    // 0x5c9970: the number of the computer players' names it has: the text
    // of its m_aiNameBaseId in the player's language, read as a number (0 for
    // Gaia's -2, or a text that is not there).
    int getAiNameCount() const;
    // 0x5c99c0: the music a random civilization plays, "random.mp3"
    // (s_randomMusic, 0xaad884).
    static const char *getRandomMusic();
    // 0x5c99d0: the highest subscription state of the packages that bring
    // it (0, SteamApp's HIDDEN, for none).
    int getSubscriptionState() const;
    // 0x5ca0e0: whether a technology is any civilization's own, and in *own
    // (when given) whether it is this one's.
    bool isCivilizationTechnology(int technology, bool *own) const;
    // 0x5ca370: its icon: that of the package that brings it with the
    // highest subscription state (the first of those that tie), with that
    // package's overlay (DlcPackage::GetIcon).
    ref_ptr<ui::Drawable> GetIcon(int markUninstalled, int markBonus);
    // 0x5ca420: the code name of a civilization's number, 0 to 31 ("GAYA",
    // "BRITISH", ... "VIETNAMESE"), null past them (a game's log of its
    // players asks it, 0x5c1425). The name is ours.
    static const char *getCodeName(unsigned int id);
    // One of the computer players' names at random, as the index of its
    // text. Inline: the game setup screen's start (0x6571f0) expands it; its
    // random number passes this header's path and line 276.
    // Its name in the player's language ("" for none). Inline: the start
    // of a level expands it; 0x707ec0 is a copy kept out of line, which the
    // linker folded with the other classes' same getters of a text number
    // at +0x10.
    const char *getName() const
    {
        if (m_nameId == -2)
            return "";
        _itoa_s(m_nameId, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        return text != NULL ? text : "";
    }
    unsigned int drawAiNameIndex() const
    {
        unsigned int count = getAiNameCount();
        return (unsigned int)debug_rand(__FILE__, 276) % count;
    }

    CivType m_id;                       // +0x8
    const char *m_music;                // +0xc, in the storage point SOUND_MUSIC
    int m_nameId;                       // +0x10
    int m_aiNameBaseId;                       // +0x14, -2 for Gaia, 4400 and on for the others
    int m_uniqueTechnology;             // +0x18 (Britons 3, Yeomen)
    int m_civilizationTechnology;       // +0x1c (Britons 461)
    bool m_playable;                    // +0x20, false for Gaia
    // +0x24, the packages that bring it.
    CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_civilizationLink> m_packages;
    IntrusiveTreeLink m_link;           // +0x2c, in g_civilizations
};

// The order of the tree of civilizations: by their number (compareValues of
// the numbers made ints, engine/reflect/reflect.h).
struct CivilizationOrder {
    int operator()(const Civilization &civilization, const Civilization &other) const
    {
        return compareValues<int>(civilization.m_id, other.m_id);
    }
    int operator()(const Civilization &civilization, const int &id) const
    {
        return compareValues<int>(civilization.m_id, id);
    }
};

// The civilizations by their number (0xaf25ec; the static initialiser 292).
// The tree holds a reference to each.
typedef IntrusiveTree<Civilization, &Civilization::m_link, CivilizationOrder, false, true> CivilizationTree;
extern CivilizationTree g_civilizations;
// Its Find by a number lies in the pregame client state's file (0x59c990,
// explicitly instantiated there). game.cpp, gameoptions.cpp and
// launchlevel.cpp declare it not instantiated in them: there the
// executable's callers give the key's copy a stack cookie, as when the
// compiler does not see Find's body; in the other files measured
// (gameoptionsplayer.cpp, worldplayerbase.cpp, scenarioeditorscreen1.cpp)
// its callers match with the body seen. Why the original differed by file
// is not known.

// 0x5c9640: adds a civilization to a package, making the civilization the
// first time.
void AddCivilization(DlcPackage *package, CivType id, const char *music, int nameId, int unk4,
                     int uniqueTechnology, int civilizationTechnology, bool playable);

// The civilizations of each package: The Conquerors' (0x5c9a30), The
// Forgotten's (0x5c9af0), The African Kingdoms' (0x5c9bc0), Rise of the
// Rajas' (0x5c9c60) and The Age of Kings' with Gaia (0x5c9d00). The names
// fit the order of the decorated names (the packages' keys: CONQUERORS,
// DLC1 to DLC3, and the kings).
void InitCivilizationsConquerors(DlcPackage *package);
void InitCivilizationsDlc1(DlcPackage *package);
void InitCivilizationsDlc2(DlcPackage *package);
void InitCivilizationsDlc3(DlcPackage *package);
void InitCivilizationsKings(DlcPackage *package);

// Registers the enumeration with the reflection (0x5ca530).
void registerCivType();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DlcPackageCivilization, m_civilization) == 0x8, "");
static_assert(offsetof(DlcPackageCivilization, m_descriptionId) == 0x10, "");
static_assert(offsetof(DlcPackageCivilization, m_packageLink) == 0x14, "");
static_assert(offsetof(DlcPackageCivilization, m_civilizationLink) == 0x1c, "");
static_assert(sizeof(DlcPackageCivilization) == 0x24, "");
static_assert(offsetof(Civilization, m_id) == 0x8, "");
static_assert(offsetof(Civilization, m_playable) == 0x20, "");
static_assert(offsetof(Civilization, m_packages) == 0x24, "");
static_assert(offsetof(Civilization, m_link) == 0x2c, "");
static_assert(sizeof(Civilization) == 0x3c, "");
#endif

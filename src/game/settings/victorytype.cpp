// victorytype.cpp: the kinds of victory (victorytype.h): their constructors
// and the table of the thirteen kinds, which static initialiser 380
// (0x41ea20) makes; and a victory condition's details (VictoryCondition,
// game/settings/gameoptions.h), whose code follows the kinds'.
//
// Original path: not known (provisional, after its header's). The functions
// lie from 0x627a80 on, behind the registration of Team::Id (0x6274f0,
// game/settings/team.cpp), which may share the file. The compiler's
// destructors (0x627a80, 0x627b20, 0x6280d0, 0x628160) are claimed below;
// std::vector<VictoryChoice>'s instances (0x627be0 to 0x627dd0, 0x628080,
// 0x628120, 0x6281b0) are the library's (decomp/replaced.tsv).

#include "game/settings/victorytype.h"

#include <stdlib.h>

#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/mainthread.h"
#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "game/settings/gameoptions.h"
#include "keptoutofline.h"

// Defined here.

// 0x420f10 (static initialiser 366)
// The label of a victory condition's details (text 4320; 0xaade54, in front
// of the names, also data made at compile time).
static LocalizedString s_victoryLabel(0x10e0);

// The names of the kinds, by their text numbers; the last kind has none
// (0xaade68 to 0xaadf58, 0x14 bytes apart: the executable has them as data
// made at compile time). Each is a static of its own: each has an
// initialiser of its own that registers its destructor (the last one's also
// makes its empty key). The names are ours; the compiler emits the
// initialisers in an order of their names that ours do not keep.

// 0x421000 (static initialiser 367)
static LocalizedString s_victoryName0(0x260e);
// 0x420fb0 (static initialiser 368)
static LocalizedString s_victoryName1(0x10e1);
// 0x4210a0 (static initialiser 369)
static LocalizedString s_victoryName2(0x10e2);
// 0x4211e0 (static initialiser 370)
static LocalizedString s_victoryName3(0x10e3);
// 0x420f60 (static initialiser 371)
static LocalizedString s_victoryName4(0x10e4);
// 0x421050 (static initialiser 372)
static LocalizedString s_victoryName5(0x10e5);
// 0x4210f0 (static initialiser 373)
static LocalizedString s_victoryName6(0x10e6);
// 0x421330 (static initialiser 374)
static LocalizedString s_victoryName7(0x10e9);
// 0x421230 (static initialiser 375)
static LocalizedString s_victoryName8(0x10ea);
// 0x421280 (static initialiser 376)
static LocalizedString s_victoryName9(0x10ec);
// 0x421190 (static initialiser 377)
static LocalizedString s_victoryName10(0x240c);
// 0x421140 (static initialiser 378)
static LocalizedString s_victoryName11(0x10ed);
// 0x4212d0 (static initialiser 379)
// The key "SUDDEN_DEATH_MODE" (0x9ace14), as the executable passes it
// (strscan): an empty text would leave the kind with no name.
static LocalizedString s_victoryName12("SUDDEN_DEATH_MODE");

// 0x41ea20 (static initialiser 380)
// Each kind is made in turn into a temporary table, which the global is
// copied from (the executable's eh vector copy constructor; written as a
// std::array made from a braced std::array, which this compiler does not
// elide). Kind 7
// takes a score (its choices are texts by number), kind 8 a number of years
// (its choices are the numbers written out); only kind 11 does not let teams
// be locked.
std::array<ref_ptr<VictoryType>, 13> g_victoryTypes = std::array<ref_ptr<VictoryType>, 13>{{
    new VictoryType(0, s_victoryName0, LocalizedString(0x75ee), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(1, s_victoryName1, LocalizedString(0x75ef), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(2, s_victoryName2, LocalizedString(), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(3, s_victoryName3, LocalizedString(), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(4, s_victoryName4, LocalizedString(), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(5, s_victoryName5, LocalizedString(), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(6, s_victoryName6, LocalizedString(), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(7, s_victoryName7, LocalizedString(0x75f0), 1,
                    new VictoryAmountType(LocalizedString(0x34cf), LocalizedString(0x763b),
                                          {
                                              {LocalizedString(0x2634), 15000},
                                              {LocalizedString(0x2635), 13000},
                                              {LocalizedString(0x2636), 11000},
                                              {LocalizedString(0x2637), 9000},
                                              {LocalizedString(0x2638), 7000},
                                              {LocalizedString(0x2639), 5000},
                                              {LocalizedString(0x263a), 3000},
                                          })),
    new VictoryType(8, s_victoryName8, LocalizedString(0x75f1), 1,
                    new VictoryAmountType(LocalizedString(0x34d0), LocalizedString(0x763c),
                                          {
                                              {LocalizedString(String("14000")), 14000},
                                              {LocalizedString(String("13000")), 13000},
                                              {LocalizedString(String("12000")), 12000},
                                              {LocalizedString(String("11000")), 11000},
                                              {LocalizedString(String("10000")), 10000},
                                              {LocalizedString(String("9000")), 9000},
                                              {LocalizedString(String("8000")), 8000},
                                              {LocalizedString(String("7000")), 7000},
                                              {LocalizedString(String("6000")), 6000},
                                              {LocalizedString(String("5000")), 5000},
                                              {LocalizedString(String("4000")), 4000},
                                          })),
    new VictoryType(9, s_victoryName9, LocalizedString(0x75ee), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(10, s_victoryName10, LocalizedString(), 1, ref_ptr<VictoryAmountType>()),
    new VictoryType(11, s_victoryName11, LocalizedString(0x75f2), 0, ref_ptr<VictoryAmountType>()),
    new VictoryType(12, s_victoryName12, LocalizedString(), 1, ref_ptr<VictoryAmountType>()),
}};

// 0x627e80
VictoryAmountType::VictoryAmountType(const LocalizedString &title, const LocalizedString &rollover,
                                     const std::vector<VictoryChoice> &choices)
    : m_title(title), m_rollover(rollover), m_choices(choices)
{
}

// 0x627f60
VictoryType::VictoryType(const int &id, const LocalizedString &name, const LocalizedString &description,
                         int allowsLockedTeams, const ref_ptr<VictoryAmountType> &amounts)
    : m_id(id), m_name(name), m_description(description), m_allowsLockedTeams(allowsLockedTeams),
      m_amounts(amounts)
{
}

// 0x627a80 (deleting)
// The compiler's destructors (not declared): the amounts' choices' vector
// destroyed through its out-of-line copy (0x6281b0).
KEPT_OUT_OF_LINE_CALLED(VictoryAmountType::~VictoryAmountType);

// 0x627b20 (deleting)
KEPT_OUT_OF_LINE_CALLED(VictoryType::~VictoryType);

// 0x6280d0
// The table's destructor (std::array's, the compiler's), which the static
// initialiser's atexit entry calls.
KEPT_OUT_OF_LINE_CALLED(std::array<ref_ptr<VictoryType>, 13>::~array);

// 0x628160
// A choice's destructor, the compiler's (its text's).
KEPT_OUT_OF_LINE_CALLED(VictoryChoice::~VictoryChoice);

// The text of a localized string (the language's GetString of its number or
// key, "" for none, the text itself when it is not looked up). Inline: the
// executable expands it at each use (__forceinline: this build's compiler
// keeps a plain inline one out of line, as gameoptions.cpp's).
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

// A kind of victory by its number as a counted copy, as the executable
// expands its getter here (the temporary's flag in the frame).
static __forceinline ref_ptr<VictoryType> victoryTypeOf(int type)
{
    return g_victoryTypes[type];
}

// 0x628230
// The kind's name under the label, then the amount for a kind that takes
// one. 0.997 with the kind through victoryTypeOf,
// whose returned temporary gives the executable's flag.
void VictoryCondition::getDetails(std::vector<std::pair<String, String>> *details)
{
    const ref_ptr<VictoryType> &type = victoryTypeOf(m_type);
    addDetail(*details, String(localizedText(s_victoryLabel)), String(localizedText(type.pointer->m_name)));
    if (type.pointer->m_amounts.pointer != NULL)
        addDetail(*details, String("Victory Amount"), String("%d", m_amount));
}

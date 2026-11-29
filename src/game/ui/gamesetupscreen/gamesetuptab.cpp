// gamesetuptab.cpp: the Game tab of the game setup screen.
//
// Original path: game/ui/gamesetupscreen/gamesetupscreen.cpp (the file's
// checker passes that path); this is the part of it that builds the tab's
// controls, kept in a file of its own so that units can work side by side.
//
// Written here:
//   0x644fc0, 0x645440, 0x645560, 0x6469e0, 0x646c90, 0x646f10 and the
//              predicate 0x64a170: std::sort's instance over ref_ptr<MapInfo>
//              (the location list's maps after the groups, by name) and
//              its helpers, written out (gamesetupmaps.h has the predicate)
//   0x646850   the maps sorted for the game's list: std::partition over
//              ref_ptr<MapInfo>, the groups of random maps first
//   0x64a670   the Game tab's controls: the form field of the game's data set
//              and, under it, one label and one drop-down list per setting
//              (game type, map style, location, map size, difficulty, other
//              players, resources, population, game speed, reveal map,
//              starting and ending age, treaty length, victory and its
//              amount), a hidden scenario button beside the map size, and the
//              check boxes of the tab in a second form.
//
// 0x64a670 is called only from the screen's factory 0x64f0e0 (another unit's).
// It leaves the controls in the screen's owning handles at +0x27c and after,
// and copies the player's modded data set into +0xbc0 and +0xbc4.
//
// In 0x64a670, the
// check box 0x34e6's rollover is "%s %s" of its text (0x7646) and the
// REPLAY_ROLLOVER_ADDENDUM, as the executable makes it (strscan; the text
// alone would be wrong); the String's temporaries add 31 instructions.
// Partly reconstructed (tools/compare.py: 0x646850 exact, 0x64a670 0.736;
// the sort's six functions and its predicate exact or 0.96 and above).
// The rows of the tab with their lists and their handlers, the scenario
// button, the data set field and the check boxes are written (the handlers and
// control offsets settled from the disassembly of 0x64a670 and of the lambda
// thunks 0x652e30 to 0x6547a0); the check boxes' toggle functions are the
// screen's members, in gamesetupscreen.cpp. What is not, and why the score is
// what it is:
//   - the local frame differs: the original keeps its temporaries at other
//     slots (two std::function objects, two FontSets, the 0xf4-byte drop-down
//     look, the 0x40-byte form layout) and the compare tool keeps the stack
//     offsets, so many of the `[ebp-0x...]` operands differ;
//   - the check boxes' own look (0x474db0 makes them);
//   - the options' accessor 0x655d70
//     asked at each of its 18 uses, the 22 handlers and the 15 rollover
//     helps copy-assigned (copyAssign), PanelHelp built from a String by
//     copy (engine/ui/panel.h); and three things the executable does:
//     the rows of the game's mode set here (as 0x65a560
//     does, inline: mode 8's ages 6 and 5, mode 7's ending age 5), the data
//     set's field disabled in a lobby,
//     the players' row for a single player game only and the treaty's row
//     only for a data set with game mode 1 (its handles cleared otherwise).
//     Left: the frame's slots, "" kept in a register where the executable
//     loads it at each use, and the panels' owning handles: the executable expands 5 of
//     its 34 assignments and calls the class body's assignment out of line
//     (0x64a0a0) for the rest, this build expands 12; an explicit
//     out-of-line specialization for every use was tried and reverted (it
//     gave 0x64a670 0.703, the screen's constructor 0x64f0e0 0.665,
//     which expands 13 of 30): the compiler's inlining budget, not the
//     source.
//   - the data set's field
//     is returned by FormLayout::createDropDown and moved into +0x6e4 (its
//     type), which the field's every use reads again; the list's look is
//     set again after each data set's lines; the mods' names are formatted
//     as Strings (by address, type 14), their icons moved out of the
//     branch's temporary; and the line of the player's modded data set the
//     executable adds (the data sets' icon, "  %s" of its title, the next
//     value, which becomes the choice).
//   - the workshop's subscription to a lobby's
//     mod the player lacks (IComm_Workshop slot 6), as the executable
//     does. Still different and not chased: two String cleanups the
//     executable flags (bits 0x1 and 0x2, never set) around the data set's
//     choice, and the recording box's set_state, one call after both
//     branches in the executable, one per branch here.
//
// Not reconstructed yet:
//   the form layout (0x474940, 0x475170, 0x475350, 0x474db0) and the form
//   fields (ui::FormField, ui::FormFieldDropDown, ui::FormFieldButton), which
//   the engine's interface has no header for yet: they are placeholders here;
//   the game type change 0x658340 (U3's) and the other setting-change handlers
//   the drop-down lists run (0x6584f0 to 0x659d30, U6's), which the screen's
//   header declares and this file calls;
//   the data sets' and the mod's icons (0x5d5e90, 0x655ec0, 0x655e60) and the
//   mod manager's lookups (0x7ce240, 0x7ce330, 0x7cf9f0, 0x7d2270): the
//   ModManager class of Placeholders.h does not declare them yet;

#include "game/ui/gamesetupscreen/gamesetupscreen.h"
#include "game/ui/gamesetupscreen/gamesetupmaps.h"

#include <stddef.h>
#include <stdlib.h>

#include <algorithm>
#include <functional>
#include <new>
#include <vector>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "keptoutofline.h"
#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/drawable.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/formfield.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/looks.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/rectborder.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/comm/providers/icomm_workshop.h"
#include "game/dlc/gamedataset.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"
#include "game/settings/mapinfo.h"
#include "game/settings/randommapgroupmanager.h"
#include "mapsize.h"

// Not reconstructed yet.

// A field returned by value from the form's layout, handed to a member's
// move assignment as a counted pointer of the base: the executable passes
// the call's result to ref_ptr<RefCounted>'s move (0x64a100) as it is
// (the pointer is the field's whatever its type).
extern template ref_ptr<RefCounted> ref_ptr<RefCounted>::operator=(ref_ptr<RefCounted> &&other);
template <class T>
static inline ref_ptr<RefCounted> &&movedAsBase(ref_ptr<T> &&field)
{
    return reinterpret_cast<ref_ptr<RefCounted> &&>(field);
}

// The six check boxes' toggle functions (0x659720, 0x6589b0, 0x658580,
// 0x658980, 0x657fb0, 0x659660) are GameSetupScreen's members, written with
// the other setting-change handlers in gamesetupscreen.cpp; the lambdas below
// call them.

// A LocalizedString's text (LocalizedString::GetText, inline; 0x5970a0 is
// the copy kept out of line, game/comm/commhandler/commplayer.cpp), which the
// tab expands for the game modes' rollover texts.
static __forceinline const char *gameModeText(const LocalizedString &text)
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

// A handler assigned as the executable assigns it: a std::function made
// first, then copied in (0x4667c0 and its kin), never moved.
template <class T>
static __forceinline void copyAssign(T &to, const T &from)
{
    to = from;
}







// The game's own data the tab reads: the flag 0xaf3a84 (which the tab clears
// when it subscribes to a mod's workshop item) and the treaty lengths' list
// (0xaae00c with its count 0xaae044). No other file declares them yet; the
// report names them.
extern int DAT_00af3a84;
extern int g_treatyLengthCount;
extern int g_treatyLengths[];

// The text of a number of the string tables, or "".
static __forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a key of the string tables, or "".
static __forceinline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}


// The maps sorted for the game's list: the groups of random maps first, then
// the others (std::partition's algorithm; the instantiation that the linker
// put here, which 0x65a640 calls).

inline bool IsRandomMapGroup::operator()(ref_ptr<MapInfo> map) const
{
    return g_randomMapGroupManager->isGroup(map.pointer->m_id);
}

// The maps' std::sort instance (0x646f10) and its helpers, the library's
// algorithm (_Sort_unchecked and the functions it calls) written out over
// the vector's unwrapped pointers, the predicate (gamesetupmaps.h's lambda)
// passed by value as the executable's callers push it.

// The library's _Move_backward_unchecked, which 0x644fc0 expands.
static inline MapIterator moveBackward(MapIterator first, MapIterator last, MapIterator dest)
{
    while (first != last)
        *--dest = std::move(*--last);
    return dest;
}

// 0x644fc0
// The library's _Insertion_sort_unchecked (0.999: one address kept in a
// register differently, layout only).
MapIterator FUN_00644fc0(MapIterator first, const MapIterator last, MapNameLess less)
{
    if (first != last) {
        for (MapIterator next = first; ++next != last;) {
            MapIterator next1 = next;
            ref_ptr<MapInfo> value = std::move(*next);
            if (less(value, *first)) {
                moveBackward(first, next, ++next1);
                *first = std::move(value);
            } else {
                for (MapIterator first1 = next1; less(value, *--first1); next1 = first1)
                    *next1 = std::move(*first1);
                *next1 = std::move(value);
            }
        }
    }
    return last;
}

// 0x645440, 0x64a170 (lambda)
// The library's _Med3_unchecked. 0x64a170 is the predicate's body
// (gamesetupmaps.h), which this function calls and the others expand.
void FUN_00645440(MapIterator first, MapIterator mid, MapIterator last, MapNameLess less)
{
    if (less(*mid, *first))
        std::iter_swap(mid, first);
    if (less(*last, *mid)) {
        std::iter_swap(last, mid);
        if (less(*mid, *first))
            std::iter_swap(mid, first);
    }
}

// The library's _Guess_median_unchecked, which 0x645560 expands.
static inline void guessMedian(MapIterator first, MapIterator mid, MapIterator last, MapNameLess less)
{
    const int count = last - first;
    if (40 < count) {
        const int step = (count + 1) >> 3;
        const int twoStep = step << 1;
        FUN_00645440(first, first + step, first + twoStep, less);
        FUN_00645440(mid - step, mid, mid + step, less);
        FUN_00645440(last - twoStep, last - step, last, less);
        FUN_00645440(first + step, mid, last - step, less);
    } else {
        FUN_00645440(first, mid, last, less);
    }
}

// 0x645560
// The library's _Partition_by_median_guess_unchecked.
std::pair<MapIterator, MapIterator> FUN_00645560(MapIterator first, MapIterator last, MapNameLess less)
{
    MapIterator mid = first + ((last - first) >> 1);
    guessMedian(first, mid, last - 1, less);
    MapIterator pFirst = mid;
    MapIterator pLast = pFirst + 1;

    while (first < pFirst && !less(*(pFirst - 1), *pFirst) && !less(*pFirst, *(pFirst - 1)))
        --pFirst;
    while (pLast < last && !less(*pLast, *pFirst) && !less(*pFirst, *pLast))
        ++pLast;

    MapIterator gFirst = pLast;
    MapIterator gLast = pFirst;
    for (;;) {
        for (; gFirst < last; ++gFirst) {
            if (less(*pFirst, *gFirst)) {
            } else if (less(*gFirst, *pFirst)) {
                break;
            } else if (pLast != gFirst) {
                std::iter_swap(pLast, gFirst);
                ++pLast;
            } else {
                ++pLast;
            }
        }
        for (; first < gLast; --gLast) {
            if (less(*(gLast - 1), *pFirst)) {
            } else if (less(*pFirst, *(gLast - 1))) {
                break;
            } else if (--pFirst != gLast - 1) {
                std::iter_swap(pFirst, gLast - 1);
            }
        }
        if (gLast == first && gFirst == last)
            return std::pair<MapIterator, MapIterator>(pFirst, pLast);
        if (gLast == first) {
            if (pLast != gFirst)
                std::iter_swap(pFirst, pLast);
            ++pLast;
            std::iter_swap(pFirst, gFirst);
            ++pFirst;
            ++gFirst;
        } else if (gFirst == last) {
            if (--gLast != --pFirst)
                std::iter_swap(gLast, pFirst);
            std::iter_swap(pFirst, --pLast);
        } else {
            std::iter_swap(gFirst, --gLast);
            ++gFirst;
        }
    }
}

// 0x646850
// The library's bidirectional partition (_Partition_unchecked),
// its predicate and iterator tag passed as the caller pushes them, the
// predicate taking its map by value.
MapIterator FUN_00646850(MapIterator first, MapIterator last, IsRandomMapGroup isGroup,
                         std::bidirectional_iterator_tag)
{
    for (;;) {
        for (;;) {
            if (first == last)
                return first;
            if (!isGroup(*first))
                break;
            ++first;
        }
        do {
            --last;
            if (first == last)
                return first;
        } while (!isGroup(*last));
        std::iter_swap(first, last);
        ++first;
    }
}

void FUN_00646c90(MapIterator first, int hole, int top, ref_ptr<MapInfo> &&value, MapNameLess less);

// 0x6469e0
// The library's _Pop_heap_hole_by_index.
void FUN_006469e0(MapIterator first, int hole, int bottom, ref_ptr<MapInfo> &&value, MapNameLess less)
{
    const int top = hole;
    int index = hole;
    const int maxNonLeaf = (bottom - 1) >> 1;
    while (index < maxNonLeaf) {
        index = 2 * index + 2;
        if (less(*(first + index), *(first + (index - 1))))
            --index;
        *(first + hole) = std::move(*(first + index));
        hole = index;
    }
    if (index == maxNonLeaf && bottom % 2 == 0) {
        *(first + hole) = std::move(*(first + (bottom - 1)));
        hole = bottom - 1;
    }
    FUN_00646c90(first, hole, top, std::move(value), less);
}

// 0x646c90
// The library's _Push_heap_by_index.
void FUN_00646c90(MapIterator first, int hole, int top, ref_ptr<MapInfo> &&value, MapNameLess less)
{
    for (int index = (hole - 1) >> 1; top < hole && less(*(first + index), value); index = (hole - 1) >> 1) {
        *(first + hole) = std::move(*(first + index));
        hole = index;
    }
    *(first + hole) = std::move(value);
}

// The library's _Make_heap_unchecked, _Pop_heap_unchecked (with
// _Pop_heap_hole_unchecked) and _Sort_heap_unchecked, which 0x646f10 expands.
static inline void makeHeap(MapIterator first, MapIterator last, MapNameLess less)
{
    int bottom = last - first;
    for (int hole = bottom >> 1; 0 < hole;) {
        --hole;
        ref_ptr<MapInfo> value = std::move(*(first + hole));
        FUN_006469e0(first, hole, bottom, std::move(value), less);
    }
}

static inline void popHeapHole(MapIterator first, MapIterator last, MapIterator dest, ref_ptr<MapInfo> &&value,
                               MapNameLess less)
{
    *dest = std::move(*first);
    FUN_006469e0(first, 0, last - first, std::move(value), less);
}

static inline void popHeap(MapIterator first, MapIterator last, MapNameLess less)
{
    if (2 <= last - first) {
        --last;
        ref_ptr<MapInfo> value = std::move(*last);
        popHeapHole(first, last, last, std::move(value), less);
    }
}

static inline void sortHeap(MapIterator first, MapIterator last, MapNameLess less)
{
    for (; 2 <= last - first; --last)
        popHeap(first, last, less);
}

// 0x646f10
// The library's _Sort_unchecked: quick sort while the divisions last, then
// a heap sort (_Make_heap_unchecked and _Sort_heap_unchecked expanded), an
// insertion sort for 32 maps or fewer. 0.960, every call and
// test in order; the heap sort's loop keeps its end in another slot and
// recomputes the count (written straight and through the library's inline
// helpers: 0.938, 0.960): layout only.
void FUN_00646f10(MapIterator first, MapIterator last, int ideal, MapNameLess less)
{
    int count;
    while (32 < (count = last - first) && 0 < ideal) {
        std::pair<MapIterator, MapIterator> mid = FUN_00645560(first, last, less);
        ideal = (ideal >> 1) + (ideal >> 2);
        if (mid.first - first < last - mid.second) {
            FUN_00646f10(first, mid.first, ideal, less);
            first = mid.second;
        } else {
            FUN_00646f10(mid.second, last, ideal, less);
            last = mid.first;
        }
    }

    if (32 < count) {
        makeHeap(first, last, less);
        sortHeap(first, last, less);
    } else if (2 <= count) {
        FUN_00644fc0(first, last, less);
    }
}

// 0x648680
// ScrollBarLook's copy constructor (the compiler's), kept out of line: the
// copies of the drop-down's look below call it for the scroll bar's look
// (its address lies among gamesetupscreen.cpp's, but
// this unit is the one whose code calls it).
KEPT_OUT_OF_LINE_CALLED(ScrollBarLook::ScrollBarLook);

// A String temporary on a path the optimizer drops. After each
// line of the data sets' list and its choice, the executable keeps the
// cleanup of a String temporary built only under a test its optimizer found
// never true: an exception state with no action (0x13 and 0x14, 0x1d and
// 0x1e, 0x23) and a flag bit (1 and 2, 0x10 and 0x20, 0x40) tested before
// String::Free though nothing sets it. The source's form is not known (a
// macro that the optimizer, not the preprocessor, compiles out, most
// likely); this test stands for it and runs nothing. Without it every later
// exception state and flag bit is numbered apart from the executable's.
static __forceinline bool neverTrue() { return false; }
#define UNBUILT_TEXT() ((void)(neverTrue() && String().Length() != 0))

// LocalizedString::GetText (0x5970a0) as the executable expands it here: the
// text itself when it is not looked up, else the text of its number, else
// that of its key ("" for none).
static __forceinline const char *textOf(const LocalizedString &name)
{
    if (!name.m_isLocalized)
        return name.m_keyOrText.m_Data;
    if (name.m_id != -2)
        return StyledPanel::GetString(name.m_id);
    if (name.m_keyOrText.m_Length == 0)
        return "";
    return localizedString(name.m_keyOrText.m_Data);
}

// 0x64a670
// The two forms' layout stores (label width 0x6e, the
// check boxes in two columns, seen on screen): the function's gap is
// elsewhere (see the file's head).
// 0.756 by first divergence of the exception states:
// (1) the states 0x13/0x14, 0x1d/0x1e and 0x23 with no action are String
// temporaries the optimizer dropped (UNBUILT_TEXT above), with flag bits 1,
// 2, 0x10, 0x20, 0x40 (the drop-down's own temporary then takes 0x80, as
// the executable's); (2) the modded data set's icon and text are locals of
// its block, alive past the choice; (3) the font set temporaries are
// FontSetOf (textpanel.h: three levels to unwind, states 0x24 to 0x27);
// (4) the map sizes' names come from 0x7d4540 (getMapSizeName), read as
// LocalizedString::GetText expanded (textOf), not GetString(0x2973 + i):
// the same texts; (5) the difficulties' list is kept to the function's end
// and walked by iterator; (6) the host test reads first, the data set's
// number is kept in a local, the mods' count read once. Every state of the
// executable now matches. Left: the inliner's budget, which expands the
// panels' handle assignment at the first 5 sites (0x64a0a0 called at 29)
// where this build expands 12 and PanelHelp's constructor (0x6483d0 at 4
// late sites) and FontSetOf's destructor (0x472640 at 2) everywhere; a
// call through a constant member pointer still expands (tried, kept out);
// the check boxes' fields, which the executable moves into their members
// from createButton's returned pointer through ref_ptr's move assignment
// (0x64a100, six calls; this build copies the pointer and clears `box`:
// the same counts); and the frame's slots. Tried
// twice: the button returned by value from an inline helper into a
// ref_ptr<RefCounted> and moved into the member (0.753: this
// build constructs the temporary empty first and expands the move where
// the executable passes the call's uninitialised result straight to
// 0x64a100), and the helper's local moved out by cast (0.746). Both
// reverted. Now createButton returns the field by value
// (formfield.h) and each result goes straight to the member's move
// through movedAsBase, the move's instance declared extern here so that
// it is called (0x64a100) as the executable does: 0.760, and
// createButton exact, ScenarioCreateDialog::layout 0.830.
void GameSetupScreen::createGameTab()
{
    // The form field of the game's data set, at the top of the tab.
    ui::FormLayout layout(this, NULL);
    layout.set_rect(ui::Rect(0x203, 0x1b, 0x11d, 0x1f4));
    layout.m_labelWidth = 0x6e;     // the executable's store at 0x64a702
    m_dataSetField = layout.createDropDown(localizedString("IDS_GAME_DATA_SET_LABEL"),
                                      localizedString("IDS_GAME_DATA_SET_ROLLOVER"));
    m_dataSetField.pointer->m_control.get()->SetColumn(0, 0x18);
    DropDownLook style = m_dataSetField.pointer->m_control.get()->m_style;

    // The data sets the player may play, and the game's selected one.
    std::vector<ref_ptr<GameDataSet> > dataSets = GameDataSet::GetSubscribed(1);
    GameOptions *options = getGameOptions().pointer;
    m_modWorkshopId = options->mModdedDatasetWorkshopId;
    m_modTitle = options->mModdedDatasetTitle;
    int selectedDataSet = getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer->m_id;
    ModPackage *mod = NULL;
    if (m_comm->IsHost()) {
        mod = g_modManager->getDataMod();
    } else {
        mod = g_modManager->getModByWorkshopId(m_modWorkshopId, 0);
        if (mod != NULL) {
            g_modManager->setModInUse(mod);
            m_clientState.getDatFileCrc() = mod->getDataChecksum();
        }
    }
    if (m_modWorkshopId != 0 && !m_isDownloadingMod && mod == NULL) {
        m_isDownloadingMod = true;
        m_comm->m_provider->m_workshop->subscribeItem(m_modWorkshopId);
        DAT_00af3a84 = 0;
    }

    // One line per data set and one per entry of it; a line's value is the
    // data set's number in its upper half and the entry's in its lower.
    int choice = 0;
    for (std::vector<ref_ptr<GameDataSet> >::iterator it = dataSets.begin(); it != dataSets.end(); ++it) {
        GameDataSet *dataSet = it->pointer;
        int id = dataSet->m_id;
        int value = id << 16;
        m_dataSetField.pointer->AddLine(dataSet->GetDLCIcon(1, 0).pointer,
                       localizedString(dataSet->m_description),
                       [this, dataSet]() { setDataSet(dataSet, NULL); }, value);
        if (selectedDataSet == id && mod == NULL && m_modWorkshopId == 0) {
            choice = value;
            UNBUILT_TEXT();
        } else {
            UNBUILT_TEXT();
        }

        unsigned int count = dataSet->m_mods.size();
        for (unsigned int i = 0; i < count; i++) {
            ModPackage *entry = dataSet->GetMod(i);
            if (entry == NULL)
                continue;
            if (entry->unk_0x408 == 4 && getGameOptions().pointer->mMultiPlayerKind != 0)
                continue;
            value++;
            // The executable moves the icon out of the branch's temporary
            // (and lets the temporaries go after the line's text is made).
            ref_ptr<ui::Drawable> icon(std::move(entry->unk_0x408 == 4 ? g_modManager->getIconPublishedNewer()
                                                                       : g_modManager->getIconDataSet()));
            String text("  %s", entry->m_name);
            m_dataSetField.pointer->AddLine(icon.pointer, text.cString(),
                           [this, dataSet, entry]() { setDataSet(dataSet, entry); }, value);
            if (selectedDataSet == id && mod == entry) {
                choice = value;
                UNBUILT_TEXT();
            } else {
                UNBUILT_TEXT();
            }
        }

        // The player's modded data set: a line of its own, after its data
        // set's mods, with the data sets' icon; it is the choice.
        if (m_isDownloadingMod && id == selectedDataSet && m_modTitle.Length() != 0
            && m_modWorkshopId != 0) {
            ref_ptr<ui::Drawable> icon = g_modManager->getIconDataSet();
            String text("  %s", m_modTitle);
            m_dataSetField.pointer->AddLine(icon.pointer, text.cString(),
                           [this, dataSet]() { setDataSet(dataSet, NULL); }, value + 1);
            choice = value + 1;
            UNBUILT_TEXT();
        }
        // The list's look again after each data set's lines.
        m_dataSetField.pointer->m_control.get()->SetStyle(style); // 0x47c110
    }
    m_dataSetField.pointer->m_control.get()->SetChoiceByValue(choice);
    if (getGameOptions().pointer->mMultiPlayerKind == 1)
        m_dataSetField.pointer->set_disabled(true);

    // The rows of the tab: one label and one drop-down list each.
    int y = layout.m_y;

    // The game type.
    m_gameTypeLabel = create_text(this, 0x34c6, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, true, false, -1, false);
    static_cast<TextPanel *>(m_gameTypeLabel.get())->set_alignment(2, 0, 0);
    m_gameTypeDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x7641)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->m_onSelect, [this](int) {
        setGameType();
    });
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->ClearChoice();
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedText(0x25b5), 0);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedText(0x2624), 9);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedText(0x2619), 1);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedText(0x2617), 2);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedText(0x34e4), 3);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedText(0x2622), 6);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedText(0x2621), 7);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedText(0x2623), 8);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->m_notifySame = true;
    ref_ptr<const DlcOptions> groups = getGameOptions().pointer->getDlcOptions();
    const DlcOptions *dlcOptions = groups.pointer;
    if (dlcOptions->hasGameMode(0))
        static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedString("RELIC_MODE"), 10);
    if (dlcOptions->hasGameMode(2))
        static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->AddLine(localizedString("SUDDEN_DEATH_MODE"), 11);
    // Every line of the game type list gets the rollover text of its game
    // mode.
    {
        ListPanel *lines = static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->m_list.get();
        int count = lines->m_lines.size();
        for (int i = 0; i < count; i++) {
            ref_ptr<const GameMode> mode = g_gameModes[lines->get_line_value(i)];
            lines->set_line_help(i, PanelHelp(String(gameModeText(mode.pointer->m_rollover)), 35));
        }
    }

    // The rows the game's mode has (as 0x65a560 sets them): no resources for
    // mode 2; mode 7 has no ending age and ends in the fifth; mode 8 has
    // neither age, and starts in the sixth and ends in the fifth. The map
    // size's row is hidden for the map styles 1 and 3.
    m_startingAgeVisible = 1;
    m_endingAgeVisible = 1;
    m_resourcesVisible = 1;
    switch (getGameOptions().pointer->mGameMode) {
    case 2:
        m_resourcesVisible = 0;
        break;
    case 7:
        m_endingAgeVisible = 0;
        getGameOptions().pointer->mEndingAge = 5;
        break;
    case 8:
        m_startingAgeVisible = 0;
        m_endingAgeVisible = 0;
        getGameOptions().pointer->setAges(6, 5);
        break;
    }
    m_mapSizeVisible = 1;
    switch (getGameOptions().pointer->getMapStyle()) {
    case 1:
    case 3:
        m_mapSizeVisible = 0;
        break;
    }

    y += 0x1a;

    // The map's description, and the map style.
    m_scenarioFileText = create_text(this, "", 0x22b, y, 0xf8, 0x30, FontSetOf(11), false, false, true, -1, false);
    static_cast<TextPanel *>(m_scenarioFileText.get())
        ->m_look.SetBorder(new ui::RectBorder(GetBevelColors()[5], 2));
    static_cast<TextPanel *>(m_scenarioFileText.get())->set_word_wrap(true);
    copyAssign<PanelHelp>(static_cast<TextPanel *>(m_scenarioFileText.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x75dd)), 35));

    m_mapStyleLabel = create_text(this, 0x34f8, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, true, false, -1, false);
    static_cast<TextPanel *>(m_mapStyleLabel.get())->set_alignment(2, 0, 0);
    m_mapStyleDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x7648)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->m_onSelect, [this](int value) {
        setMapStyle(value);
    });
    refreshCustomMaps();
    static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->ClearChoice();
    static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->AddLine(localizedText(0x34f9), 0);
    static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->AddLine(localizedText(0x34e7), 1);
    if (ref_ptr<const DlcOptions>(getGameOptions().pointer->mrefDlcOptions).pointer->hasGameMode(3))
        static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->AddLine(localizedString("SPECIAL_MAPS_LABEL"), 3);
    if (m_customMaps.size() > 0)
        static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->AddLine(localizedText(0x34fa), 2);

    y += 0x1a;

    // The location: the refresh fills its lines; 0x659ee0 above made +0x88c.
    m_locationLabel = create_text(this, 0x34c7, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, true, false, -1, false);
    static_cast<TextPanel *>(m_locationLabel.get())->set_alignment(2, 0, 0);
    m_locationDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_locationDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x762b)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_locationDropDown.get())->m_onSelect, [this](int) {
        setMapLocation();
    });

    y += 0x1a;

    // The map size.
    m_mapSizeLabel = create_text(this, 0x34c8, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_mapSizeLabel.get())->set_alignment(2, 0, 0);
    m_mapSizeDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_mapSizeDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x762a)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_mapSizeDropDown.get())->m_onSelect, [this](int value) {
        setMapSize(value);
    });
    {
        // The data set's map sizes ("Tiny (2 player)" to "Giant"): one line
        // each, its number the entry's (0x7d4540 makes the entries).
        const GameDataSet *dataSet = getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer;
        for (int i = 0; i <= dataSet->m_largestMapSize; i++)
            static_cast<DropDownPanel *>(m_mapSizeDropDown.get())->AddLine(textOf(getMapSizeName(i)), i);
    }
    static_cast<DropDownPanel *>(m_mapSizeDropDown.get())->SetChoice(getGameOptions().pointer->mMapSize);

    // The scenario button beside the map size, hidden until a game type
    // shows it; its function pushes the scenario's setup screen.
    m_selectScenarioButton = create_button(this, 0x24d0, 0, 0x274, y, 0xaf, 0x18, 4, -1, 1, std::function<void()>());
    copyAssign<PanelHelp>(m_selectScenarioButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(0x7639)), 35));
    m_selectScenarioButton.get()->set_visible(0);
    copyAssign<std::function<void()> >(static_cast<ButtonPanel *>(m_selectScenarioButton.get())->m_onClick, [this]() {
        showScenarioFileScreen();
    });

    y += 0x1a;

    // The difficulty: the game's difficulties, the easiest first.
    m_difficultyLabel = create_text(this, 0x34c9, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_difficultyLabel.get())->set_alignment(2, 0, 0);
    m_difficultyDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_difficultyDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x763d)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_difficultyDropDown.get())->m_onSelect, [this](int value) {
        setDifficulty(value);
    });
    // The executable keeps the list to the end of the function.
    std::vector<ref_ptr<const Difficulty> > difficulties = getDifficultiesEasiestFirst();
    for (std::vector<ref_ptr<const Difficulty> >::iterator it = difficulties.begin(); it != difficulties.end(); ++it) {
        const Difficulty *entry = it->pointer;
        static_cast<DropDownPanel *>(m_difficultyDropDown.get())->AddLine(textOf(entry->m_name), entry->m_id);
    }

    y += 0x1a;

    // The number of other players: eight lines, numbered 1 to 8.
    // A single player game only.
    if (getGameOptions().pointer->mMultiPlayerKind == 0) {
        m_playerCountLabel = create_text(this, 0x34e5, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, true, false, -1, false);
        static_cast<TextPanel *>(m_playerCountLabel.get())->set_alignment(2, 0, 0);
        m_playerCountDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
        copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_playerCountDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x7600)), 35));
        copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_playerCountDropDown.get())->m_onSelect, [this](int value) {
            setPlayerCount(value);
        });
        static_cast<DropDownPanel *>(m_playerCountDropDown.get())->ClearChoice();
        for (int i = 1; i <= 8; i++) {
            char buffer[0x100];
            FormatArgument argument(i - 1);
            FormatArgument *arguments[1] = {&argument};
            FormatToBuffer(buffer, 0x1000, "%d", 1, arguments);
            static_cast<DropDownPanel *>(m_playerCountDropDown.get())->AddLine(buffer, i);
        }

        y += 0x1a;
    }

    // The resources.
    m_resourcesLabel = create_text(this, 0x34ca, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_resourcesLabel.get())->set_alignment(2, 0, 0);
    m_resourcesDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_resourcesDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x7632)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_resourcesDropDown.get())->m_onSelect, [this](int value) {
        setResourceLevel(value);
    });
    static_cast<DropDownPanel *>(m_resourcesDropDown.get())->AddLine(localizedText(0x10e7), 0);
    static_cast<DropDownPanel *>(m_resourcesDropDown.get())->AddLine(localizedText(0x2608), 1);
    static_cast<DropDownPanel *>(m_resourcesDropDown.get())->AddLine(localizedText(0x2609), 2);
    static_cast<DropDownPanel *>(m_resourcesDropDown.get())->AddLine(localizedText(0x260a), 3);

    y += 0x1a;

    // The population limit: 25 to 200, then 250, 300, 400 and 500.
    m_populationLabel = create_text(this, 0x34cc, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_populationLabel.get())->set_alignment(2, 0, 0);
    m_populationDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_populationDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x763f)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_populationDropDown.get())->m_onSelect, [this](int value) {
        setPopulationLimit(value);
    });
    static_cast<DropDownPanel *>(m_populationDropDown.get())->ClearChoice();
    for (int i = 0x19; i <= 0xc8; i += 0x19) {
        char buffer[0x100];
        FormatArgument argument(i);
        FormatArgument *arguments[1] = {&argument};
        FormatToBuffer(buffer, 0x1000, "%d", 1, arguments);
        static_cast<DropDownPanel *>(m_populationDropDown.get())->AddLine(buffer, i);
    }
    static_cast<DropDownPanel *>(m_populationDropDown.get())->AddLine(localizedString("250"), 0xfa);
    static_cast<DropDownPanel *>(m_populationDropDown.get())->AddLine(localizedString("300"), 0x12c);
    static_cast<DropDownPanel *>(m_populationDropDown.get())->AddLine(localizedString("400"), 0x190);
    static_cast<DropDownPanel *>(m_populationDropDown.get())->AddLine(localizedString("500"), 0x1f4);

    y += 0x1a;

    // The game speed.
    m_gameSpeedLabel = create_text(this, 0x34cd, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_gameSpeedLabel.get())->set_alignment(2, 0, 0);
    m_gameSpeedDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_gameSpeedDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x7643)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_gameSpeedDropDown.get())->m_onSelect, [this](int value) {
        setGameSpeed(value);
    });
    static_cast<DropDownPanel *>(m_gameSpeedDropDown.get())->AddLine(localizedText(0x332d), 0);
    static_cast<DropDownPanel *>(m_gameSpeedDropDown.get())->AddLine(localizedText(0x332e), 1);
    static_cast<DropDownPanel *>(m_gameSpeedDropDown.get())->AddLine(localizedText(0x332f), 2);

    y += 0x1a;

    // The reveal map: the visibility of the map at the start. Its lambda
    // reads the control's value (thunk 0x653950, +0x840).
    m_revealMapLabel = create_text(this, 0x34d2, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_revealMapLabel.get())->set_alignment(2, 0, 0);
    m_revealMapDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_revealMapDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x7634)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_revealMapDropDown.get())->m_onSelect, [this](int) {
        setRevealMap(static_cast<DropDownPanel *>(m_revealMapDropDown.get())->GetChoiceValue());
    });
    static_cast<DropDownPanel *>(m_revealMapDropDown.get())->AddLine(localizedText(0x261b), 0);
    static_cast<DropDownPanel *>(m_revealMapDropDown.get())->AddLine(localizedText(0x261c), 1);
    static_cast<DropDownPanel *>(m_revealMapDropDown.get())->AddLine(localizedText(0x261d), 2);

    y += 0x1a;

    // The starting age. Its lambda reads the control's value (thunk
    // 0x6538b0, +0x790) and sets the starting age, keeping the ending one.
    m_startingAgeLabel = create_text(this, 0x34cb, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_startingAgeLabel.get())->set_alignment(2, 0, 0);
    m_startingAgeDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x7631)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->m_onSelect, [this](int) {
        setStartingAge(static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->GetChoiceValue());
    });
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->AddLine(localizedText(0x10e7), 0);
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->AddLine(localizedText(0x1069), 2);
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->AddLine(localizedText(0x106a), 3);
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->AddLine(localizedText(0x106b), 4);
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->AddLine(localizedText(0x106c), 5);
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->AddLine(localizedText(0x106d), 6);

    y += 0x1a;

    // The ending age. Its lambda reads the control's value (thunk 0x653eb0,
    // +0x7a8) and sets the ending age, keeping the starting one.
    m_endingAgeLabel = create_text(this, 0x34fb, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_endingAgeLabel.get())->set_alignment(2, 0, 0);
    m_endingAgeDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x7630)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->m_onSelect, [this](int) {
        setEndingAge(static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->GetChoiceValue());
    });
    static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->AddLine(localizedText(0x10e7), 0);
    static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->AddLine(localizedText(0x1069), 2);
    static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->AddLine(localizedText(0x106a), 3);
    static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->AddLine(localizedText(0x106b), 4);
    static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->AddLine(localizedText(0x106c), 5);

    y += 0x1a;

    // The treaty length: "None", then the game's lengths in minutes. Its
    // lambda reads the control's value (thunk 0x653cf0, +0x858).
    // Only for a data set that has treaties (game mode 1); none otherwise.
    if (ref_ptr<const DlcOptions>(getGameOptions().pointer->mrefDlcOptions).pointer->hasGameMode(1)) {
        m_treatyLengthLabel = create_text(this, localizedString("TREATY_LENGTH"), 0x203, y, 0x6e, 0x18, FontSetOf(11),
                                false, false, false, -1, false);
        static_cast<TextPanel *>(m_treatyLengthLabel.get())->set_alignment(2, 0, 0);
        m_treatyLengthDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
        copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_treatyLengthDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x4f1d)), 35));
        copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_treatyLengthDropDown.get())->m_onSelect, [this](int) {
            setTreatyLength(static_cast<DropDownPanel *>(m_treatyLengthDropDown.get())->GetChoiceValue());
        });
        static_cast<DropDownPanel *>(m_treatyLengthDropDown.get())->AddLine(localizedText(0x2936), 0);
        {
            const char *minutes = localizedString("MINUTES");
            for (int i = 1; i < g_treatyLengthCount; i++) {
                int length = g_treatyLengths[i];
                char buffer[0x100];
                FormatArgument argument(length);
                FormatArgument unit(minutes);
                FormatArgument *arguments[2] = {&argument, &unit};
                FormatToBuffer(buffer, 0x1000, "%d %s", 2, arguments);
                static_cast<DropDownPanel *>(m_treatyLengthDropDown.get())->AddLine(buffer, length);
            }
        }

        y += 0x1a;
    } else {
        m_treatyLengthLabel = NULL;
        m_treatyLengthDropDown = NULL;
    }

    // The victory condition. Its lambda reads the control's value (thunk
    // 0x6537e0, +0x7d8); the lines are the mode's kinds, the refresh
    // (0x65a640) adds them while +0x8c0 is set.
    m_victoryLabel = create_text(this, 0x34ce, 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_victoryLabel.get())->set_alignment(2, 0, 0);
    m_victoryDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_victoryDropDown.get())->m_rolloverHelp, PanelHelp(String(localizedText(0x762c)), 35));
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_victoryDropDown.get())->m_onSelect, [this](int) {
        setVictoryType(static_cast<DropDownPanel *>(m_victoryDropDown.get())->GetChoiceValue());
    });

    y += 0x1a;

    // The victory's amount, whose label and lines the refresh fills. Its
    // lambda reads the control's value (thunk 0x653850, +0x7f0).
    m_victoryListNeedsRebuild = 1;
    m_victoryAmountLabel = create_text(this, "", 0x203, y, 0x6e, 0x18, FontSetOf(11), false, false, false, -1, false);
    static_cast<TextPanel *>(m_victoryAmountLabel.get())->set_alignment(2, 0, 0);
    m_victoryAmountDropDown = create_drop_down(this, 0x274, y, 0xaf, 0x18, 11, NULL);
    copyAssign<std::function<void(int)> >(static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->m_onSelect, [this](int) {
        setVictoryAmount(static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->GetChoiceValue());
    });

    // The check boxes of the tab, in a second form under the rows. Each one's
    // function is set on the control of its field (the field's handle at
    // +0x1c, the control's function at its +0x5a8).
    m_victoryAmountListNeedsRebuild = 1;
    layout.set_rect(ui::Rect(0x203, y + 0x1a, 0x11d, 400));
    // Two columns, labels 0x6e wide (the executable's stores
    // to the layout's +0x30 and +0x38 at 0x64e731, 0x64e73b); without them
    // the boxes would stand in one column running off the parchment (seen in a
    // screenshot compared with the original's, shotdiff.py).
    layout.m_columnsPerRow = 2;
    layout.m_labelWidth = 0x6e;
    m_teamTogetherField = movedAsBase(layout.createButton(localizedText(0x34d1), localizedText(0x7633), true, NULL));
    copyAssign<std::function<void(bool)> >(static_cast<ui::FormFieldButton *>(m_teamTogetherField.pointer)->m_control.get()
        ->m_onToggle, [this](bool state) { setTeamTogether(state); });
    m_lockTeamsField = movedAsBase(layout.createButton(localizedText(0x34d3), localizedText(0x7644), true, NULL));
    copyAssign<std::function<void(bool)> >(static_cast<ui::FormFieldButton *>(m_lockTeamsField.pointer)->m_control.get()
        ->m_onToggle, [this](bool state) { setTeamsLocked(state); });
    m_allTechsField = movedAsBase(layout.createButton(localizedText(0x34d4), localizedText(0x7637), true, NULL));
    copyAssign<std::function<void(bool)> >(static_cast<ui::FormFieldButton *>(m_allTechsField.pointer)->m_control.get()
        ->m_onToggle, [this](bool state) { setFullTechTreeEnabled(state); });
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        m_lockSpeedField = movedAsBase(layout.createButton(localizedText(0x34d5), localizedText(0x7645), true, NULL));
        copyAssign<std::function<void(bool)> >(static_cast<ui::FormFieldButton *>(m_lockSpeedField.pointer)->m_control.get()
            ->m_onToggle, [this](bool state) { setSpeedLocked(state); });
        m_allowCheatsField = movedAsBase(layout.createButton(localizedText(0x34d6), localizedText(0x7638), true, NULL));
        copyAssign<std::function<void(bool)> >(static_cast<ui::FormFieldButton *>(m_allowCheatsField.pointer)->m_control.get()
            ->m_onToggle, [this](bool state) { setCheatsEnabled(state); });
    }
    // Its rollover ends with the replay addendum, looked up first (strscan:
    // the executable's "%s %s" at 0x64ee28, not the
    // rollover alone).
    {
        const char *addendum = localizedString("REPLAY_ROLLOVER_ADDENDUM");
        String rollover("%s %s", localizedText(0x7646), addendum);
        m_recordGameField = movedAsBase(layout.createButton(localizedText(0x34e6), rollover.cString(), true, NULL));
        copyAssign<std::function<void(bool)> >(static_cast<ui::FormFieldButton *>(m_recordGameField.pointer)->m_control.get()
            ->m_onToggle, [this](bool state) { setRecordGameEnabled(state); });
    }

    // The recording's check box in a lobby: its state is the options' when a
    // saved game is to be restored (the host's state names one), otherwise
    // it is turned on.
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        if (m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.m_Length != 0) {
            static_cast<ui::FormFieldButton *>(m_recordGameField.pointer)->m_control.get()
                ->set_state(getGameOptions().pointer->mRecordGameEnabled);
        } else {
            getGameOptions().pointer->mRecordGameEnabled = true;
            static_cast<ui::FormFieldButton *>(m_recordGameField.pointer)->m_control.get()
                ->set_state(1);
        }
    }
}

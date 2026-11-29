// civilizationchoice.h: how a player's civilization is chosen: one of four
// ways (CivilizationMode: a specific civilization, at random, as a
// spectator, or as a mirror of another player's), and the civilization
// itself when it is a specific one (CivilizationChoice). Every player of a
// game's options (game/settings/gameoptionsplayer.h) and the options of a
// quick match hold one.
//
// Original path: not known; game/settings/civilizationchoice.cpp is
// provisional, after the Definitive Edition's
// Game/Settings/CivilizationChoice.cpp, whose class CivilizationChoice holds
// the mode by number (mCivilizationModeId) where this one holds the object.
// CivilizationMode is the class name RTTI gives (derived from RefCounted).
// The member names of CivilizationChoice are the texts of its file's checks
// ("& mrefCivilizationMode", "& mrefSpecificCivilization"), and GetId is
// the name the texts give the mode's number ("refCivMode->GetId()"); every
// other name is ours.

#pragma once

#include <stddef.h>

#include <array>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/serialize/serializestream.h"
#include "engine/serialize/streamserializer.h"

class Civilization;

// A way of choosing a civilization, 0x24 bytes. The four lie in a table
// (g_civilizationModes) by their numbers.
class CivilizationMode : public RefCounted {
public:
    // Inline. The static initialiser of the table calls the copy the
    // compiler kept out of line, at the end of the file's code (0x607e20,
    // behind the deleting destructor, 0x607d80, the compiler's).
    CivilizationMode(int id, const LocalizedString &name, int civilizationId)
        : m_id(id), m_name(name), m_civilizationId(civilizationId)
    {
    }
    // Declared empty in the original: its deleting destructor (0x607d80)
    // stores the class's table first.
    ~CivilizationMode() override {}

    // The mode of a number, null past the four. Inline; 0x59df50 is the
    // copy the compiler kept out of line, in
    // game/comm/commpregameclientstate.cpp's code (the first file that uses
    // it), which every caller calls (the body compiled out of line is the
    // same bytes).
    static ref_ptr<const CivilizationMode> get(unsigned int id);

    int GetId() const { return m_id; }

    int m_id;                   // +0x8, its number in the table
    LocalizedString m_name;     // +0xc, "Choose...", "Random", "Spectator", "Mirror"
    // +0x20: the number that stands for the mode among the civilizations'
    // numbers, in the old lists of civilizations (32 at random, 33 a
    // spectator, 34 a mirror; 0 for a specific civilization, which gives its
    // own).
    int m_civilizationId;
};

// The modes by their numbers (0xaf28c0): 0 a specific civilization
// ("IDS_SPECIFIC_CIVILIZATION", "Choose..."), 1 at random (text 10270,
// "Random"), 2 a spectator (10269, "Spectator"), 3 a mirror (10268,
// "Mirror"). The static initialiser 351 (0x41e0f0) makes them.
extern std::array<ref_ptr<const CivilizationMode>, 4> g_civilizationModes;

inline ref_ptr<const CivilizationMode> CivilizationMode::get(unsigned int id)
{
    if (id >= 4)
        return NULL;
    return g_civilizationModes[id];
}

// A choice of civilization: the mode and, when it is a specific one, the
// civilization (class name from the Definitive Edition; 8 bytes).
class CivilizationChoice {
public:
    // 0x607010
    CivilizationChoice(const ref_ptr<const CivilizationMode> &mode,
                       const ref_ptr<const Civilization> &civilization);
    // 0x607820: the number that stands for the choice among the
    // civilizations' numbers: the specific civilization's, or the mode's
    // (32 at random, 33 a spectator, 34 a mirror).
    int getCivilizationId() const;
    // 0x607840: the number a game is set up with: the specific
    // civilization's, or 33 for a spectator (a random or mirror choice's
    // specific civilization is the one the game uses).
    int getGameCivilizationId() const;
    // Each counted pointer's move assignment (engine/core/refcounted.h). Not
    // this file's: it lies in game/settings/gameoptionsplayer.cpp's span
    // (0x614230), and GameOptionsPlayer::reset calls it where an inline one
    // would be expanded, so it is defined there.
    CivilizationChoice &operator=(CivilizationChoice &&other);
    // The mode and the specific civilization (0x43c0d0 and 0x4833c0: the
    // linker folded each with the other getters of a member at +0x0 and
    // +0x4).
    const CivilizationMode *getMode() const;
    const Civilization *getCivilization() const;
    // 0x607430: the mode set.
    void setMode(const CivilizationMode *mode);
    // 0x607460: the specific civilization set.
    void setCivilization(const Civilization *civilization);
    // 0x607490: the choice that stands for an old civilization number: 32
    // at random, 33 a spectator, 34 a mirror, any other that civilization
    // (the Britons when there is none of that number).
    void setFromOldId(int id);
    // 0x607860: the specific civilization kept when it is among those a
    // player can choose of a subscription state of at least `minimum`
    // (Civilization::getPlayable), else the default one (the Britons;
    // MultiPlayerQuickMatchOptions::makeValid asks for 3, INSTALLED).
    void makeValid(int minimum);
    // 0x607990, 0x607ba0: the choice read from a stream and written to it:
    // the mode by its number, then the civilization by its number. The
    // reading starts from the first civilization of the tree.
    Result Read(Stream *stream);
    Result Write(Stream *stream);
    // The copies are the compiler's (the game options' copy constructor,
    // 0x57c210, copies each player's).
    CivilizationChoice(const CivilizationChoice &other) = default;
    CivilizationChoice &operator=(const CivilizationChoice &other) = default;

    ref_ptr<const CivilizationMode> mrefCivilizationMode;       // +0x0
    ref_ptr<const Civilization> mrefSpecificCivilization;       // +0x4
};

// A mode is read by its number (0x607240; "Invalid Civilization Mode " for
// none) and written so; the writing is inline (the stream's write of a mode,
// 0x606f30, expands it).
template <>
class StreamSerializer<ref_ptr<const CivilizationMode> > {
public:
    static Result Read(Stream *stream, ref_ptr<const CivilizationMode> *value);
    static Result Write(Stream *stream, ref_ptr<const CivilizationMode> *value)
    {
        int id = value->pointer->GetId();
        return SWriteWithTypeConversion<int>("", 0, "refCivMode->GetId()", stream, &id);
    }
};

// A civilization is read by its number (0x607080; "Invalid Civilization Id"
// for none) and written so (0x6076b0).
template <>
class StreamSerializer<ref_ptr<const Civilization> > {
public:
    static Result Read(Stream *stream, ref_ptr<const Civilization> *value);
    static Result Write(Stream *stream, ref_ptr<const Civilization> *value);
};

// A choice written by its writer, the result handed on as the caller's
// (0x613f50, in game/settings/gameoptionsplayer.cpp's span).
Result SWrite(const char *file, int line, const char *expression, Stream *stream, CivilizationChoice *value);
// And read by its reader (0x60ace0, in game/settings/gameoptions.cpp's span).
Result SRead(const char *file, int line, const char *expression, Stream *stream, CivilizationChoice *value);

// The exchange of a choice, by the stream's direction (0x61de30, defined in
// game/settings/multiplayerquickmatchoptions.cpp, whose span holds it: the
// executable calls it, it does not expand it).
template <>
struct StreamExchange<CivilizationChoice> {
    static Result Do(SerializeStream *pS, CivilizationChoice *value);
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CivilizationMode, m_id) == 0x8, "");
static_assert(offsetof(CivilizationMode, m_name) == 0xc, "");
static_assert(offsetof(CivilizationMode, m_civilizationId) == 0x20, "");
static_assert(sizeof(CivilizationMode) == 0x24, "");
static_assert(offsetof(CivilizationChoice, mrefSpecificCivilization) == 0x4, "");
static_assert(sizeof(CivilizationChoice) == 0x8, "");
#endif

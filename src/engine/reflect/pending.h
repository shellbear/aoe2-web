// pending.h: classes of other parts of the engine that the reflected types
// hold as members, declared here with their sizes and what the
// registrations use, until their own files are reconstructed. Not a file of
// the original: when a class's file is written, its declaration here goes.

#pragma once

#include <stddef.h>

#include <array>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/uicolor.h"

namespace ui {

// A position, or a size, 8 bytes.
class Position {
public:
    Position() = default;
    Position(int x, int y) : x(x), y(y) {}

    // Inline: the drawings of ui::TextStyle move a text by an offset with it
    // (engine/ui/textstyle.cpp, 0x4a1520, 0x4a1560, 0x4a15b0).
    Position operator+(const Position &other) const { return Position(x + other.x, y + other.y); }

    int x;                  // +0x0, or the width
    int y;                  // +0x4, or the height
};

// A rectangle, 16 bytes: its corner and its size (LabelStyle's is 0, 0,
// 10, 10; a panel's area, engine/ui/panel.h).
class Rect {
public:
    Rect() = default;
    // 0x5d8050 is a copy the compiler kept out of line
    // (game/dlc/gameversionmanager.cpp).
    Rect(int x, int y, int width, int height) : x(x), y(y), width(width), height(height) {}
    // A corner and a size (a screen's area, the screen stack's).
    Rect(const Position &position, const Position &size)
        : x(position.x), y(position.y), width(size.x), height(size.y)
    {
    }
    Rect(const Rect &other) : x(other.x), y(other.y), width(other.width), height(other.height) {}
    // From a RECT of Windows. Inline; 0x48ab60 is the copy the compiler kept
    // out of line (engine/ui/scrollbarpanel.cpp).
    Rect(const RECT &rect) : x(rect.left), y(rect.top), width(rect.right - rect.left), height(rect.bottom - rect.top) {}
    // The rectangle as a RECT of Windows (SetRect). Called, not inlined:
    // 0x712080, in game/ui/tribepanelbutton.cpp's code, where it is defined.
    RECT toRECT() const;

    // The corner, as the first half of the rectangle, and the size, as the
    // second.
    const Position &getPosition() const { return *reinterpret_cast<const Position *>(&x); }
    const Position &getSize() const { return *reinterpret_cast<const Position *>(&width); }

    // The rectangle cut to the part of it inside `bounds` (engine/ui/rect.cpp).
    Rect clip(const Rect &bounds) const;                    // 0x49fd90
    // A point moved into the rectangle (engine/ui/rect.cpp).
    Position constrain(const Position &point) const;        // 0x49fe60
    // Whether a point is in the rectangle, its right and bottom edges out.
    // Inline; 0x48afb0 is the copy the compiler kept out of line
    // (engine/ui/scrollbarpanel.cpp, where its name sorts in front of
    // ScrollBarPanel::SetVisualStyle).
    bool Contains(const Position &point) const
    {
        return point.x >= x && point.y >= y && point.x < x + width && point.y < y + height;
    }
    // Whether the rectangle is not the drawing context's one of no clipping.
    // Inline, used in engine/ui/drawcontext.cpp only, where it is defined
    // (0x49e880, the copy SetClip calls). The name is ours.
    inline bool IsClipping() const;

    int x;                  // +0x0
    int y;                  // +0x4
    int width;              // +0x8
    int height;             // +0xc
};

} // namespace ui

// A text of the localization, by its key. 0x14 bytes (LabelStyle's default
// one: false, -2 and an empty String).
class LocalizedString {
public:
    // All inline; 0x5d7f80 and 0x5d7fe0 are copies of the second and the
    // third the compiler kept out of line (game/dlc/gameversionmanager.cpp).
    // No text: false and -2 (VictoryType's constructor makes one, and the
    // game modes without a rollover text have it).
    LocalizedString() : m_isLocalized(false), m_id(-2) {}
    // The text of a number (Terrain::create, Difficulty::create).
    LocalizedString(int id) : m_isLocalized(true), m_id(id) {}
    // The text of a key (GameMode::create).
    LocalizedString(const char *key) : m_isLocalized(true), m_id(-2), m_keyOrText(key) {}
    // A text shown as it is, not looked up: false, -2 and the text (the
    // name of an AI script's file, game/ai/aiscripts.cpp).
    explicit LocalizedString(const String &text) : m_isLocalized(false), m_id(-2), m_keyOrText(text) {}

    // Its text: the text itself when it is not looked up, else the text of
    // its number, else that of its key in the language ("" for none)
    // (0x5970a0; the executable keeps its one copy among
    // game/comm/commhandler/commplayer.cpp's code, where it is written).
    const char *GetText() const;
    // The text of a number, the text kept before dropped (inline; 0x89a610
    // is the copy the master objects' reading kept out of line).
    void setId(int id)
    {
        m_isLocalized = true;
        m_id = id;
        m_keyOrText.Clear(false);
    }

    bool m_isLocalized;           // +0x0
    int m_id;            // +0x4
    String m_keyOrText;         // +0x8
};

// An index of a kind told apart by its tag type, with its count and its
// invalid value (TypedIndex<CommPlayerIndexIncludingGaiaPhantomType, unsigned
// int, 9, 0xffffffff> and the like, by RTTI). 4 bytes.
//
// A default index is the invalid one: the constructors of
// CommPreGameHostState (0x5a1190) and CommPacketPreGameClientState
// (0x59c6e0) store -1 for theirs. The copy constructor is declared because
// the executable passes an index by value in memory, not in a register
// (the constructor of the comm players, 0x596ab0, and CommPlayer::clear,
// 0x597760): a type with a copy constructor of its own is not trivially
// copyable. The Definitive Edition's TypedIndex (exported symbols) has the
// same three constructors and a static Null, the invalid index, which this
// build keeps in .data for each kind (0xaad300, 0xaad534, 0xaad538:
// placeholders below and in game/comm/commhandler/commplayer.h, defined in
// game/comm/commhandler/commplayer.cpp). The constructors are constexpr so
// that those are constant data, as in the executable.
template <class Tag, class T, T Count, T Invalid>
class TypedIndex {
public:
    constexpr TypedIndex() : m_value(Invalid) {}
    constexpr explicit TypedIndex(T value) : m_value(value) {}
    constexpr TypedIndex(const TypedIndex &other) : m_value(other.m_value) {}

    bool operator==(const TypedIndex &other) const { return m_value == other.m_value; }
    bool operator<(const TypedIndex &other) const { return m_value < other.m_value; }
    // Out of line in unoptimised code: the world's players' instances are
    // 0x802390 and, folded with the other getters of a member at +0x0,
    // 0x43c0d0 (pathsys.cpp's RandomMapInfo::findScoutPlace).
    bool operator>=(const TypedIndex &other) const { return m_value >= other.m_value; }
    T raw() const { return m_value; }
    // The post-increment; the world's new game calls it out of line (its
    // instance for the world's players is 0x689050).
    TypedIndex operator++(int)
    {
        TypedIndex old = *this;
        ++m_value;
        return old;
    }

    // Whether the index is a valid one, below the count: declared only;
    // the chat's instance for the comm players' indices is 0x8042e0
    // (tchat.cpp).
    bool isValid() const;

    T m_value;              // +0x0
};
class CommPlayerIndexIncludingGaiaPhantomType;
class ScenarioPlayerIndexNoGaiaPhantomType;
// The two kinds the reflected types hold (the names of the typedefs are
// ours, after the tags).
typedef TypedIndex<CommPlayerIndexIncludingGaiaPhantomType, unsigned int, 9, 0xffffffff> CommPlayerIndexIncludingGaia;
typedef TypedIndex<ScenarioPlayerIndexNoGaiaPhantomType, unsigned int, 8, 0xffffffff> ScenarioPlayerIndexNoGaia;
// Their invalid indices (TypedIndex<...>::Null in the Definitive Edition),
// -1 in the executable's .data: 0xaad300 and 0xaad538.
extern CommPlayerIndexIncludingGaia g_nullCommPlayerIndexIncludingGaia;
extern ScenarioPlayerIndexNoGaia g_nullScenarioPlayerIndex;

// To whom a chat message goes: one flag per player and Gaia, 9 bytes (the
// setter of CommPacketChat's copies 8 and 1). A class (its RTTI name,
// `.?AVChatDestinationMap@@`) whose readers and writers are a
// std::array<bool, 9>'s: the reader from JSON checks the index with at()
// (game/comm/commpackets.cpp).
class ChatDestinationMap {
public:
    std::array<bool, 9> m_players;    // +0x0
};

// The base of the game's settings (Settings, by RTTI, a RefCounted): the
// player's profiles and each profile, the options of a game, of the lobby
// browser, of a quick match, of a new scenario. Settings may belong to other
// settings, which they ask to save them. 0xc bytes; the destructor is the
// compiler's (0x57d460 is the deleting one).
class Settings : public RefCounted {
public:
    // Inline: the constructors of the settings expand it.
    Settings(Settings *parent) : m_parent(parent) {}

    // Saves the settings: these ask the settings they belong to, when they
    // belong to some (0x587c90 is the copy the compiler kept out of line).
    virtual Result save()                                   // slot 2
    {
        if (m_parent != NULL)
            return m_parent->save();
        return Result(); // Result() kept: Result("", 0) here drops the AI actions' saves
    }
    // Puts the settings in a state that can be used.
    virtual void makeValid() = 0;                           // slot 3

    Settings *m_parent;     // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ChatDestinationMap) == 0x9, "");
static_assert(sizeof(ui::Rect) == 0x10, "");
static_assert(sizeof(ui::Position) == 0x8, "");
static_assert(sizeof(LocalizedString) == 0x14, "");
static_assert(offsetof(Settings, m_parent) == 0x8, "");
static_assert(sizeof(Settings) == 0xc, "");
#endif

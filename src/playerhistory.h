// playerhistory.h: a player's history (class name not known; the world
// player's +0x2130, WorldPlayer::m_history): the points its score graph
// draws and the events marked on it (ages reached, wonders, ...).
//
// Original path: not known; playerhistory.cpp is provisional (the code lies
// at 0x8468c0 to 0x8482f0, with no source path near it). Every name here is
// ours. Partly reconstructed: the constructor, the destructor and the
// small methods, the wonders' events, the reading from a saved game and the
// save.

#pragma once

#include <stddef.h>

#include "engine/result.h"

class Stream;
class WorldPlayer;

// One event of the history (0x1c bytes, calloc'd): its kind (0 to 2 the
// ages, 11 a wonder...), the point it was at, the world's time, two values
// and a small one, the next event.
struct PlayerHistoryEvent {
    char m_type;                        // +0x0
    int m_point;                        // +0x4, the number of points then
    int m_time;                         // +0x8, the world's time
    float m_first;                      // +0xc
    float m_second;                     // +0x10
    float m_value;                      // +0x14
    PlayerHistoryEvent *m_next;         // +0x18, the one made before it
};

// One point of the graph: two values, as shorts. 4 bytes.
struct PlayerHistoryPoint {
    short m_first;                      // +0x0
    short m_second;                     // +0x2
};

// 0xcc bytes.
class PlayerHistory {
public:
    // 0x8468c0: for the player, taking its starting values from its
    // attributes; with a saved game's stream, read from it (result set).
    PlayerHistory(WorldPlayer *player, Result &result, Stream *stream);
    ~PlayerHistory();                   // 0x846af0
    // 0x846b60: an event of a kind at the current point (none before the
    // first point); a wonder's (11) also goes to limitWonderEvents.
    void addEvent(char type, float first, float second, unsigned char value);
    // 0x846be0: a point of the graph (its values kept for kind 0 only; the
    // array grows by 60).
    void addPoint(char kind, float first, float second);
    // 0x846c70: a point's values (kind 0), false for none.
    int getPoint(char kind, int index, float *first, float *second);
    // The number of points, out of line: the linker folded it with the
    // identical getter of UnitAIModule (0x4dddb0), which the time line's
    // build calls (0x71d9d0).
    int getPointCount();
    // 0x846cc0: the last event of a kind, or none.
    PlayerHistoryEvent *findEvent(char type);
    // 0x846cf0: the event at a place (1 the last), false for none.
    bool getEvent(int index, PlayerHistoryEvent **event);
    // 0x846d30: the last event at a point, false for none.
    bool findEventAtPoint(int point, PlayerHistoryEvent **event);
    // 0x846d70: the place of the last event at a point and how many events
    // it has; -1 and -1 (false) for none.
    bool countEventsAtPoint(int point, int *index, char *count);
    // The timeline's point of the player's turn, once every world's +0x27c
    // turns, and its fights' events (0x8495d0).
    void updateTimeline();
    // 0x846de0: what save writes, read back (from a saved game).
    Result read(Stream *stream);
    // 0x8483c0: into a saved game.
    Result save(Stream *outfile);
    // 0x8482f0: a new wonder's event (the first) given the value 1; with
    // more than three wonders' events, of the three latest the one whose
    // second value lies most below the new one's goes, or else the new one
    // itself (false then).
    bool limitWonderEvents(PlayerHistoryEvent *event);

    PlayerHistoryPoint *m_points;       // +0x0
    PlayerHistoryEvent *m_events;       // +0x4, the last made first
    WorldPlayer *m_player;              // +0x8
    int unk_0xc;                        // +0xc
    int m_pointCount;                   // +0x10
    int m_pointCapacity;                // +0x14
    int m_ticksSincePoint;                       // +0x18
    // +0x1c to +0x38: the player's starting attributes 43, 172, 155, 153,
    // 20, 170, 154 and 152, as numbers.
    int unk_0x1c;                       // +0x1c
    int unk_0x20;                       // +0x20
    int unk_0x24;                       // +0x24
    int unk_0x28;                       // +0x28
    int unk_0x2c;                       // +0x2c
    int unk_0x30;                       // +0x30
    int unk_0x34;                       // +0x34
    int unk_0x38;                       // +0x38
    int unk_0x3c;                       // +0x3c
    int unk_0x40;                       // +0x40
    int unk_0x44;                       // +0x44, not set by the constructor
    int unk_0x48;                       // +0x48, not set by the constructor
    int unk_0x4c;                       // +0x4c
    int m_inFight;                       // +0x50
    int unk_0x54;                       // +0x54
    int unk_0x58;                       // +0x58
    short unk_0x5c[8];                  // +0x5c
    int unk_0x6c[8];                    // +0x6c
    short unk_0x8c[8];                  // +0x8c
    int unk_0x9c[8];                    // +0x9c
    float m_fightShare;                     // +0xbc, the share of the fight so far
    int unk_0xc0;                       // +0xc0
    int unk_0xc4;                       // +0xc4
    int unk_0xc8;                       // +0xc8, saved as two shorts
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(PlayerHistoryEvent) == 0x1c, "");
static_assert(offsetof(PlayerHistory, unk_0x5c) == 0x5c, "");
static_assert(offsetof(PlayerHistory, unk_0x9c) == 0x9c, "");
static_assert(sizeof(PlayerHistory) == 0xcc, "");
#endif

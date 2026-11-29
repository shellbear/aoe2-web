// playerhistory.cpp: a player's history (playerhistory.h).

#include "playerhistory.h"

#include <stddef.h>
#include <stdlib.h>

#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// The markers between the history's parts in a saved game (11, 22, 33):
// this file's own copy of the players' markers (game/baseworld.cpp's), at
// 0xab1eb8 to 0xab1eba.
static unsigned char s_historyMarker1 = 11;
static unsigned char s_historyMarker2 = 22;
static unsigned char s_historyMarker3 = 33;

// The marker check of a read (game/baseworld.cpp's code, not written yet):
// none before `version`, else the byte read must be `marker`.
Result readPlayerMarker(Stream *stream, const char *name, float version, unsigned char marker);   // 0x73a710

// 0x8468c0
// 0.825: the executable expands Result's assignment from the read's result
// with shared_ptr's assignment (0x452250) out of line (the known gap of
// engine/result.h); the stores and the attributes match.
PlayerHistory::PlayerHistory(WorldPlayer *player, Result &result, Stream *stream)
{
    unk_0xc8 = 0;
    m_player = player;
    m_points = NULL;
    m_events = NULL;
    unk_0xc = 0;
    m_pointCount = 0;
    m_pointCapacity = 0;
    m_ticksSincePoint = 0;
    unk_0x1c = 0;
    unk_0x20 = 0;
    unk_0x24 = 0;
    unk_0x28 = 0;
    unk_0x2c = 0;
    unk_0x30 = 0;
    unk_0x34 = 0;
    unk_0x38 = 0;
    unk_0x3c = 0;
    unk_0x40 = 0;
    unk_0x4c = 0;
    m_inFight = 0;
    unk_0x54 = 0;
    unk_0x58 = 0;
    m_fightShare = 0;
    unk_0xc0 = 0;
    unk_0xc4 = 0;
    for (int i = 0; i < 8; i++) {
        unk_0x5c[i] = 0;
        unk_0x6c[i] = 0;
        unk_0x8c[i] = 0;
        unk_0x9c[i] = 0;
    }
    unk_0x2c = (int)m_player->m_attributes[20];
    unk_0x30 = (int)m_player->m_attributes[170];
    unk_0x1c = (int)m_player->m_attributes[43];
    unk_0x20 = (int)m_player->m_attributes[172];
    unk_0x34 = (int)m_player->m_attributes[154];
    unk_0x38 = (int)m_player->m_attributes[152];
    unk_0x24 = (int)m_player->m_attributes[155];
    unk_0x28 = (int)m_player->m_attributes[153];
    if (stream != NULL)
        result = read(stream);
}

// 0x846af0
PlayerHistory::~PlayerHistory()
{
    if (m_points != NULL)
        free(m_points);
    PlayerHistoryEvent *event = m_events;
    while (event != NULL) {
        m_events = event->m_next;
        free(event);
        event = m_events;
    }
}

// 0x846b60
void PlayerHistory::addEvent(char type, float first, float second, unsigned char value)
{
    if (m_pointCount > 0) {
        PlayerHistoryEvent *event = static_cast<PlayerHistoryEvent *>(calloc(1, sizeof(PlayerHistoryEvent)));
        event->m_next = m_events;
        event->m_point = m_pointCount;
        event->m_first = first;
        event->m_second = second;
        event->m_time = g_game->world->m_worldTime;
        event->m_type = type;
        event->m_value = value;
        m_events = event;
        if (type == 11)
            limitWonderEvents(event);
    }
}

// 0x846be0
void PlayerHistory::addPoint(char kind, float first, float second)
{
    int count = m_pointCount;
    int capacity = m_pointCapacity;
    if (count >= capacity) {
        m_pointCapacity = capacity + 60;
        PlayerHistoryPoint *points = static_cast<PlayerHistoryPoint *>(calloc(m_pointCapacity, 4));
        if (capacity > 0) {
            char *target = reinterpret_cast<char *>(points);
            const char *source = reinterpret_cast<const char *>(m_points);
            unsigned int size = capacity * 4;
            for (unsigned int i = 0; i < size; i++)
                target[i] = source[i];
            free(m_points);
        }
        count = m_pointCount;
        m_points = points;
    }
    if (kind == 0) {
        m_points[count].m_first = (short)(int)first;
        m_points[m_pointCount].m_second = (short)(int)second;
        m_pointCount++;
        return;
    }
    m_pointCount = count + 1;
}

// 0x846c70
int PlayerHistory::getPoint(char kind, int index, float *first, float *second)
{
    if (index < m_pointCount && index >= 0) {
        if (kind == 0) {
            *first = (float)m_points[index].m_first;
            *second = (float)m_points[index].m_second;
        }
        return 1;
    }
    return 0;
}

// 0x846cc0
PlayerHistoryEvent *PlayerHistory::findEvent(char type)
{
    for (PlayerHistoryEvent *event = m_events; event != NULL; event = event->m_next) {
        if (event->m_type == type)
            return event;
    }
    return NULL;
}

// 0x846cf0
bool PlayerHistory::getEvent(int index, PlayerHistoryEvent **event)
{
    PlayerHistoryEvent *current = m_events;
    for (int place = 1; current != NULL; place++) {
        if (place == index) {
            *event = current;
            return true;
        }
        current = current->m_next;
    }
    *event = NULL;
    return false;
}

// 0x846d30
bool PlayerHistory::findEventAtPoint(int point, PlayerHistoryEvent **event)
{
    for (PlayerHistoryEvent *current = m_events; current != NULL; current = current->m_next) {
        if (current->m_point == point) {
            *event = current;
            return true;
        }
    }
    *event = NULL;
    return false;
}

// 0x846d70
bool PlayerHistory::countEventsAtPoint(int point, int *index, char *count)
{
    PlayerHistoryEvent *event = m_events;
    char found = 0;
    int first = 0;
    int any = 0;
    int place = 1;
    if (event != NULL) {
        do {
            if (event->m_point == point) {
                any = 1;
                found++;
                if (first != 1) {
                    first = 1;
                    *index = place;
                }
            }
            event = event->m_next;
            place++;
        } while (event != NULL);
        if (any == 1) {
            *count = found;
            return true;
        }
    }
    *index = -1;
    *count = -1;
    return false;
}

// 0x846de0
// What save writes, read back for a saved game's player (a history made
// empty by the constructor): the counts, the points' table (as large as
// the saved one) and its points, the events in their saved order (the last
// made first) and the totals; the version tests are the reading's.
// TODO(decomp): the executable reads each of the four tables of eight at
// +0x5c to +0x9c into its first entry, eight times (the save writes all
// eight entries): the sizes match, the entries after the first stay 0.
Result PlayerHistory::read(Stream *stream)
{
    RESULT_CHECK(readPlayerMarker(stream, "HistoryMarker1", 9.28f, s_historyMarker1));
    RESULT_CHECK(stream->Read(&m_pointCount, 4));
    RESULT_CHECK(stream->Read(&unk_0xc, 4));
    RESULT_CHECK(stream->Read(&m_pointCapacity, 4));
    RESULT_CHECK(readPlayerMarker(stream, "HistoryMarker2", 9.28f, s_historyMarker2));
    m_points = (PlayerHistoryPoint *)calloc(m_pointCapacity, 4);
    if (g_readVersion >= 10.57f) {
        for (int i = 0; i < m_pointCount; i++) {
            RESULT_CHECK(stream->Read(&m_points[i].m_first, 2));
            RESULT_CHECK(stream->Read(&m_points[i].m_second, 2));
        }
    } else if (g_readVersion >= 9.83f) {
        for (int i = 0; i < m_pointCount; i++)
            RESULT_CHECK(stream->Read(&m_points[i], 2));
    } else {
        for (int i = 0; i < m_pointCount; i++)
            RESULT_CHECK(stream->Read(&m_points[i], 1));
    }
    int count;
    PlayerHistoryEvent **link = &m_events;
    RESULT_CHECK(stream->Read(&count, 4));
    for (; count > 0; count--) {
        PlayerHistoryEvent *event = (PlayerHistoryEvent *)calloc(1, sizeof(PlayerHistoryEvent));
        RESULT_CHECK(stream->Read(&event->m_type, 1));
        RESULT_CHECK(stream->Read(&event->m_point, 4));
        if (g_readVersion >= 9.32f) {
            RESULT_CHECK(stream->Read(&event->m_first, 4));
            RESULT_CHECK(stream->Read(&event->m_second, 4));
        } else {
            event->m_first = 0;
            event->m_second = 0;
        }
        if (g_readVersion >= 9.35f) {
            RESULT_CHECK(stream->Read(&event->m_value, 4));
        } else if (g_readVersion >= 9.34f) {
            RESULT_CHECK(stream->Read(&event->m_value, 1));
        } else {
            event->m_value = 0;
        }
        if (g_readVersion >= 9.83f) {
            RESULT_CHECK(stream->Read(&event->m_time, 4));
        } else if (g_readVersion >= 9.37f) {
            RESULT_CHECK(stream->Read(&event->m_time, 4));
        } else {
            event->m_time = 0;
        }
        *link = event;
        link = &event->m_next;
    }
    if (g_readVersion >= 10.57f) {
        RESULT_CHECK(stream->Read(&unk_0x1c, 4));
        RESULT_CHECK(stream->Read(&unk_0x20, 4));
        RESULT_CHECK(stream->Read(&unk_0x24, 4));
        RESULT_CHECK(stream->Read(&unk_0x28, 4));
        RESULT_CHECK(stream->Read(&unk_0x2c, 4));
        RESULT_CHECK(stream->Read(&unk_0x30, 4));
        RESULT_CHECK(stream->Read(&unk_0x34, 4));
        RESULT_CHECK(stream->Read(&unk_0x38, 4));
        RESULT_CHECK(stream->Read(&unk_0x3c, 4));
        RESULT_CHECK(stream->Read(&unk_0x40, 4));
        RESULT_CHECK(stream->Read(&unk_0x44, 4));
        RESULT_CHECK(stream->Read(&unk_0x48, 4));
        RESULT_CHECK(stream->Read(&unk_0x4c, 4));
        RESULT_CHECK(stream->Read(&m_inFight, 4));
        RESULT_CHECK(stream->Read(&m_ticksSincePoint, 4));
    }
    if (g_readVersion >= 10.83f) {
        RESULT_CHECK(stream->Read(&unk_0x54, 4));
        RESULT_CHECK(stream->Read(&unk_0x58, 4));
        for (int i = 0; i < 8; i++)
            RESULT_CHECK(stream->Read(unk_0x5c, 2));
        for (int i = 0; i < 8; i++)
            RESULT_CHECK(stream->Read(unk_0x6c, 4));
        for (int i = 0; i < 8; i++)
            RESULT_CHECK(stream->Read(unk_0x8c, 2));
        for (int i = 0; i < 8; i++)
            RESULT_CHECK(stream->Read(unk_0x9c, 4));
        RESULT_CHECK(stream->Read(&m_fightShare, 4));
        RESULT_CHECK(stream->Read(&unk_0xc0, 4));
        RESULT_CHECK(stream->Read(&unk_0xc4, 4));
        RESULT_CHECK(stream->Read(&unk_0xc8, 2));
        RESULT_CHECK(stream->Read((char *)&unk_0xc8 + 2, 2));
    }
    RESULT_CHECK(readPlayerMarker(stream, "HistoryMarker3", 9.28f, s_historyMarker3));
    return Result("", 0);
}

// 0x8482f0
bool PlayerHistory::limitWonderEvents(PlayerHistoryEvent *event)
{
    PlayerHistoryEvent *other = m_events;
    bool found = false;
    PlayerHistoryEvent *worst = NULL;
    int count = 0;
    for (; other != NULL; other = other->m_next) {
        if (other->m_type == 11)
            count++;
    }
    event->m_value = 1.0f;
    if (count > 3) {
        other = m_events;
        int seen = 0;
        float largest = 0.0f;
        PlayerHistoryEvent *before = other;
        PlayerHistoryEvent *previous = other;
        if (other != NULL) {
            do {
                if (seen >= 3)
                    break;
                if (other->m_type == 11) {
                    seen++;
                    if (other->m_second < event->m_second) {
                        float difference = event->m_second - other->m_second;
                        if (difference > largest) {
                            found = true;
                            worst = other;
                            before = previous;
                            largest = difference;
                        }
                    }
                }
                previous = other;
                other = other->m_next;
            } while (other != NULL);
            if (found == true) {
                before->m_next = worst->m_next;
                free(worst);
                return true;
            }
        }
        m_events = event->m_next;
        free(event);
        return false;
    }
    return true;
}

// 0x8483c0
// Exact: the two marker checks written RESULT_CHECK_ELSE (the success in the
// `if`, the failure in the `else`, out of line at the end: elsegreedy.py).
// The history into a saved game (what read reads): the counts, the points
// (in the forms of the reading's versions: a byte, the first value, or
// both), the events from the last made, every total and the tables of
// eight, between the players' markers.
Result PlayerHistory::save(Stream *outfile)
{
    RESULT_CHECK_ELSE(writePlayerMarker(outfile, "WriteMarker1", s_historyMarker1));
    RESULT_CHECK(outfile->Write(&m_pointCount, 4));
    RESULT_CHECK(outfile->Write(&unk_0xc, 4));
    RESULT_CHECK(outfile->Write(&m_pointCapacity, 4));
    RESULT_CHECK_ELSE(writePlayerMarker(outfile, "WriteMarker2", s_historyMarker2));
    if (g_readVersion >= 10.57f) {
        for (int i = 0; i < m_pointCount; i++) {
            RESULT_CHECK(outfile->Write(&m_points[i].m_first, 2));
            RESULT_CHECK(outfile->Write(&m_points[i].m_second, 2));
        }
    } else if (g_readVersion >= 9.83f) {
        for (int i = 0; i < m_pointCount; i++)
            RESULT_CHECK(outfile->Write(&m_points[i], 2));
    } else {
        for (int i = 0; i < m_pointCount; i++)
            RESULT_CHECK(outfile->Write(&m_points[i], 1));
    }
    int count = 0;
    for (PlayerHistoryEvent *event = m_events; event != NULL; event = event->m_next)
        count++;
    RESULT_CHECK(outfile->Write(&count, 4));
    for (PlayerHistoryEvent *event = m_events; event != NULL; event = event->m_next) {
        RESULT_CHECK(outfile->Write(&event->m_type, 1));
        RESULT_CHECK(outfile->Write(&event->m_point, 4));
        RESULT_CHECK(outfile->Write(&event->m_first, 4));
        RESULT_CHECK(outfile->Write(&event->m_second, 4));
        if (g_readVersion >= 9.35f)
            RESULT_CHECK(outfile->Write(&event->m_value, 4))
        else
            RESULT_CHECK(outfile->Write(&event->m_value, 1))
        if (g_readVersion >= 9.83f)
            RESULT_CHECK(outfile->Write(&event->m_time, 4))
        else
            RESULT_CHECK(outfile->Write(&event->m_time, 4))
    }
    RESULT_CHECK(outfile->Write(&unk_0x1c, 4));
    RESULT_CHECK(outfile->Write(&unk_0x20, 4));
    RESULT_CHECK(outfile->Write(&unk_0x24, 4));
    RESULT_CHECK(outfile->Write(&unk_0x28, 4));
    RESULT_CHECK(outfile->Write(&unk_0x2c, 4));
    RESULT_CHECK(outfile->Write(&unk_0x30, 4));
    RESULT_CHECK(outfile->Write(&unk_0x34, 4));
    RESULT_CHECK(outfile->Write(&unk_0x38, 4));
    RESULT_CHECK(outfile->Write(&unk_0x3c, 4));
    RESULT_CHECK(outfile->Write(&unk_0x40, 4));
    RESULT_CHECK(outfile->Write(&unk_0x44, 4));
    RESULT_CHECK(outfile->Write(&unk_0x48, 4));
    RESULT_CHECK(outfile->Write(&unk_0x4c, 4));
    RESULT_CHECK(outfile->Write(&m_inFight, 4));
    RESULT_CHECK(outfile->Write(&m_ticksSincePoint, 4));
    RESULT_CHECK(outfile->Write(&unk_0x54, 4));
    RESULT_CHECK(outfile->Write(&unk_0x58, 4));
    for (int i = 0; i < 8; i++)
        RESULT_CHECK(outfile->Write(&unk_0x5c[i], 2));
    for (int i = 0; i < 8; i++)
        RESULT_CHECK(outfile->Write(&unk_0x6c[i], 4));
    for (int i = 0; i < 8; i++)
        RESULT_CHECK(outfile->Write(&unk_0x8c[i], 2));
    for (int i = 0; i < 8; i++)
        RESULT_CHECK(outfile->Write(&unk_0x9c[i], 4));
    RESULT_CHECK(outfile->Write(&m_fightShare, 4));
    RESULT_CHECK(outfile->Write(&unk_0xc0, 4));
    RESULT_CHECK(outfile->Write(&unk_0xc4, 4));
    RESULT_CHECK(outfile->Write(&unk_0xc8, 2));
    RESULT_CHECK(outfile->Write((char *)&unk_0xc8 + 2, 2));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker3", s_historyMarker3));
    return Result("", 0);
}

// 0x8495d0
// A point of the graph once every world's +0x27c turns: the player's military
// and economy scores (attributes 37 and 40; none below 0), then the fights:
// each of the eight unit classes' losses (attributes 110 on, 126 on) is
// compared with the last point's. A share of what it killed and lost of its
// strength above 0.12 starts a fight or adds to it; when the share falls under
// it, a fight worth 0.15 ends in an event of the kind 11, of the class that
// lost the most.
// The conversions to unsigned are the runtime's __ftoui3 (0x8d4e90). 0.889:
// the calls, the tests and the stores match; where the executable keeps a
// register holding the attributes across __ftoui3 it reloads differently
// (two attempts).
void PlayerHistory::updateTimeline()
{
    m_ticksSincePoint++;
    if (m_ticksSincePoint < static_cast<World *>(g_game->world.get())->m_timeSlice)
        return;
    m_ticksSincePoint -= static_cast<World *>(g_game->world.get())->m_timeSlice;
    float *attributes = m_player->m_attributes;
    float military = attributes[37];
    float economy = attributes[40];
    float first;
    float second;
    if (military + economy < 0.0f) {
        first = 0.0f;
        second = 0.0f;
    } else {
        first = (float)(short)(int)military;
        second = (float)(short)(int)economy;
    }
    addPoint(0, first, second);
    float *current = m_player->m_attributes;
    int killedFirst = (int)current[20] - unk_0x2c;
    int razedFirst = (int)current[170] - unk_0x30;
    int killedSecond = (int)current[43] - unk_0x1c;
    int razedSecond = (int)current[172] - unk_0x20;
    int lostFirst = (int)current[154] - unk_0x34;
    int lostFirstValue = (int)current[152] - unk_0x38;
    int lostSecond = (int)current[155] - unk_0x24;
    int lostSecondValue = (int)current[153] - unk_0x28;
    int strength = unk_0x54 + unk_0x58;
    float shareKilled;
    float shareAll;
    if (strength > 0) {
        shareKilled = (float)(razedSecond + razedFirst) / (float)strength;
        shareAll = (float)(lostFirstValue + lostSecondValue + razedSecond + razedFirst) / (float)strength;
    } else {
        shareAll = 0.0f;
        shareKilled = 0.0f;
    }
    int fighting = 0;
    bool over = (double)shareKilled >= 0.12;
    if (m_inFight == 0) {
        if (over) {
            m_inFight = 1;
            unk_0xc0 += lostFirstValue + razedFirst;
            m_fightShare += shareAll;
            unk_0xc4 += lostSecondValue + razedSecond;
            *(short *)&unk_0xc8 += (short)(killedFirst + lostFirst);
            *((short *)&unk_0xc8 + 1) += (short)(killedSecond + lostSecond);
            fighting = 1;
        }
    } else if (over) {
        unk_0xc0 += lostFirstValue + razedFirst;
        unk_0xc4 += lostSecondValue + razedSecond;
        *(short *)&unk_0xc8 += (short)(killedFirst + lostFirst);
        *((short *)&unk_0xc8 + 1) += (short)(killedSecond + lostSecond);
        m_fightShare += shareAll;
        fighting = m_inFight;
    } else {
        if ((double)m_fightShare >= 0.15) {
            int a0 = (unsigned int)current[110] - unk_0x6c[0];
            int a1 = (unsigned int)current[111] - unk_0x6c[1];
            int a2 = (unsigned int)current[112] - unk_0x6c[2];
            int a3 = (unsigned int)current[113] - unk_0x6c[3];
            int a4 = (unsigned int)current[114] - unk_0x6c[4];
            int a5 = (unsigned int)current[115] - unk_0x6c[5];
            int a6 = (unsigned int)current[116] - unk_0x6c[6];
            int a7 = (unsigned int)current[117] - unk_0x6c[7];
            int b0 = (unsigned int)current[126] - unk_0x9c[0];
            int b1 = (unsigned int)current[127] - unk_0x9c[1];
            int b2 = (unsigned int)current[128] - unk_0x9c[2];
            int b3 = (unsigned int)current[129] - unk_0x9c[3];
            int b4 = (unsigned int)current[130] - unk_0x9c[4];
            int b5 = (unsigned int)current[131] - unk_0x9c[5];
            int b6 = (unsigned int)current[132] - unk_0x9c[6];
            int b7 = (unsigned int)current[133] - unk_0x9c[7];
            float s0 = (float)(a0 + b0) / (float)strength;
            float s1 = (float)(a1 + b1) / (float)strength;
            float s2 = (float)(a2 + b2) / (float)strength;
            float s3 = (float)(b3 + a3) / (float)strength;
            float s4 = (float)(b4 + a4) / (float)strength;
            float s5 = (float)(b5 + a5) / (float)strength;
            float s6 = (float)(b6 + a6) / (float)strength;
            float best = 0.0f;
            if (s0 > 0.0f)
                best = s0;
            unsigned char type = s0 > 0.0f;
            if (best < s1) {
                type = 2;
                best = s1;
            }
            if (best < s2) {
                type = 3;
                best = s2;
            }
            if (best < s3) {
                type = 4;
                best = s3;
            }
            if (best < s4) {
                type = 5;
                best = s4;
            }
            if (best < s5) {
                type = 6;
                best = s5;
            }
            if (best < s6) {
                type = 7;
                best = s6;
            }
            if (best < (float)(a7 + b7) / (float)strength)
                type = 8;
            addEvent(0xb, (float)type, m_fightShare, 0);
        }
        m_inFight = 0;
        unk_0xc0 = 0;
        unk_0xc4 = 0;
        unk_0xc8 = 0;
        m_fightShare = 0;
    }
    unk_0x1c = (int)m_player->m_attributes[43];
    unk_0x20 = (int)m_player->m_attributes[172];
    unk_0x24 = (int)m_player->m_attributes[155];
    unk_0x28 = (int)m_player->m_attributes[153];
    unk_0x2c = (int)m_player->m_attributes[20];
    unk_0x30 = (int)m_player->m_attributes[170];
    unk_0x34 = (int)m_player->m_attributes[154];
    unk_0x38 = (int)m_player->m_attributes[152];
    unk_0x54 = (int)m_player->m_attributes[164];
    unk_0x58 = (int)m_player->m_attributes[165];
    if (fighting == 0) {
        for (int i = 0; i < 8; i++)
            unk_0x6c[i] = (unsigned int)m_player->m_attributes[110 + i];
        for (int i = 0; i < 8; i++)
            unk_0x9c[i] = (unsigned int)m_player->m_attributes[126 + i];
    }
}

// Folded by the linker with UnitAIModule's identical getter (0x4dddb0, written
// in game/ai/unitaimodule.cpp): no code of its own.
int PlayerHistory::getPointCount()
{
    return m_pointCount;
}

// path.cpp: the paths of the moving objects. The path is the one its checks
// pass (0x7fdab0 on). Partly reconstructed: the list a world keeps at its
// +0xc (UnitPath, game/baseworld.h; the class is not known), which the
// world's constructor and destructor reach, the distance to a patrol's
// path (0x7fdee0), the move of a moving object's motion (0x7ff800,
// 0x7ff920), and what the search for a way and the patrol's copy need: a
// path's room, points, length, copy and words (0x7fd5d0 to 0x7fda20,
// 0x7feb80, 0x7ff6a0, 0x7ffae0), a body's last path (0x7fdf60, 0x7fdff0)
// and what a group's move needs of a body's path (its destructor, its path
// let go, reset and set: 0x7fd590, 0x7fd990, 0x7fec10, 0x7ff730 to
// 0x7ff790), and the saves of a path and of a body's path (at 0x7fec90
// and 0x7ff1b0); everything else is not.

#include "game/baseworld.h"

#include <float.h>
#include <stdlib.h>
#include <string.h>

#include "motion.h"
#include "move_obj.h"
#include "Decomp/Placeholders.h"
#include "engine/strings/strings.h"
#include "game/game.h"
#include "m_s_obj.h"
#include "ucs2utf8.h"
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

// The number of the next path (0xafd180), from 0.
int g_nextPathNumber;

// The point a path gives for an index out of its range (0xafd190): (0, 0,
// 0).
static Vector3 s_noPoint;

// A copy byte by byte as an indexed loop (inline: the executable expands it,
// the source addressed by its distance from the target; lever ch).
static inline void copyBytesIndexed(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x7fd480
ObjectMovement::ObjectMovement()
{
    m_velocity[0] = 0;
    m_velocity[1] = 0;
    m_velocity[2] = 0;
    m_acceleration[0] = 0;
    m_acceleration[1] = 0;
    m_acceleration[2] = 0;
}

// 0x7fd510
PathData::PathData()
{
    m_number = g_nextPathNumber;
    m_next = NULL;
    m_linkType = 0;
    m_waypointLevel = 0;
    m_path = 0;
    m_pathId = -1;
    m_waypoint = 0;
    m_state = 0;
    m_range = 0;
    m_targetId = -1;
    m_pauseTime = 0;
    m_continueCounter = 10;
    m_flags[0] = 0;
    g_nextPathNumber++;
}

// 0x7fd580
// Every caller calls this one jump to clear.
UnitPath::~UnitPath() noexcept(false)
{
    clear();
}

// 0x7fd590
PathData::~PathData()
{
    reset();
}

// 0x7fd4b0
UnitPath::UnitPath(int unk)
{
    m_number = unk;
    m_length = 0;
    m_creationTime = 0;
    m_growStep = 4;
    m_referenceCount = 0;
    m_wordCount = 0;
    m_words = NULL;
    m_pointCount = 0;
    m_pointCapacity = 0;
    m_points = NULL;
    m_flags = 6;
    m_next = this;
    m_previous = this;
}

// 0x7fd5d0
// The new buffer is made with new[] and the old one let go of with delete[]
// (0x8d4978, one jump to operator delete; compare.py scores free
// alike).
bool UnitPath::reserve(int more)
{
    if (m_pointCount + more <= m_pointCapacity)
        return true;
    int room = Max(m_pointCapacity + more, m_pointCapacity * 2);
    room = Max(room, m_growStep);
    if (room <= 0)
        return false;
    Vector3 *points = new Vector3[room];
    if (points == NULL)
        return false;
    int i = 0;
    if (m_points != NULL) {
        for (; i < room; i++) {
            if (i >= m_pointCount)
                break;
            points[i] = ((Vector3 *)m_points)[i];
        }
        delete[] static_cast<Vector3 *>(m_points);
    }
    for (; i < room; i++)
        points[i] = s_noPoint;
    m_pointCapacity = room;
    m_points = points;
    return true;
}

// 0x7fd750
bool UnitPath::insertPoint(int index, const Vector3 &point)
{
    if (index < 0 || index > m_pointCount)
        return false;
    if (index > 0) {
        Vector3 *before = &((Vector3 *)m_points)[index - 1];
        if (before->x == point.x && before->y == point.y && before->z == point.z)
            return false;
    }
    if (index < m_pointCount) {
        Vector3 *at = &((Vector3 *)m_points)[index];
        if (at->x == point.x && at->y == point.y && at->z == point.z)
            return false;
    }
    if (!reserve(1))
        return false;
    for (int i = m_pointCount; i > index; i--)
        ((Vector3 *)m_points)[i] = ((Vector3 *)m_points)[i - 1];
    ((Vector3 *)m_points)[index] = point;
    m_pointCount++;
    return true;
}

// 0x7fd860
int UnitPath::appendPoint(const Vector3 &point)
{
    return insertPoint(m_pointCount, point);
}

// 0x7fd880
int UnitPath::prependPoint(const Vector3 &point)
{
    return insertPoint(0, point);
}

// 0x7fd8a0
void UnitPath::computeLength()
{
    m_length = 0.0f;
    for (int i = 0; i < m_pointCount - 1; i++) {
        Vector3 *points = (Vector3 *)m_points;
        Vector3 step = points[i + 1] - points[i];
        m_length += step.length();
    }
}

// 0x7fd940
void UnitPath::clear()
{
    if (m_points != NULL) {
        delete[] static_cast<Vector3 *>(m_points);
        m_points = NULL;
    }
    m_pointCount = 0;
    m_pointCapacity = 0;
    if (m_words != NULL) {
        delete[] static_cast<int *>(m_words);
        m_words = NULL;
    }
    m_wordCount = 0;
    m_referenceCount = 0;
}

// 0x7fd990
void PathData::releasePath()
{
    if (m_pathId != -1 && m_path != NULL && g_game->world.get() != NULL && g_game->world->m_gameState == 0) {
        m_path->m_referenceCount--;
        if (m_path->m_referenceCount <= 0) {
            g_game->world->deletePath(m_path);
            m_path = NULL;
            m_pathId = -1;
        }
    }
}

// 0x7fd9f0
// TODO(decomp): the walk to the last one it leads on to is kept though
// nothing reads where it ends, as in the executable.
int PathData::continuesLeft(int countDown)
{
    PathData *node = this;
    while (node->m_next != NULL)
        node = node->m_next;
    int left = m_continueCounter;
    if (countDown == 1)
        m_continueCounter = left - 1;
    return left;
}

// 0x7fda20
void UnitPath::copyTo(UnitPath *other)
{
    if (other == NULL)
        return;
    for (int i = 0; i < m_pointCount; i++)
        other->appendPoint(((Vector3 *)m_points)[i]);
    if (m_length > 1e-07f)
        other->m_length = m_length;
    else
        other->computeLength();
    other->m_creationTime = m_creationTime;
    other->m_flags = m_flags;
    if (m_wordCount > 0 && m_words != NULL)
        other->setWords((int *)m_words, m_wordCount);
}

// 0x7fdab0
// 0.976: the calls, their arguments and the tests are the executable's, in
// its order; this build gives the frame a cookie and its own slots where the
// executable reuses its argument's slot for the distance and a byte of it
// for a flag (layout only; never run in the browser, whose log is off).
// The logged values passed as temporaries (0.873 with named
// locals); the cookie goes only with the waypoints' index logged as a
// temporary too (`+i`: 0.976).
// Its numbers, its path's (looked up by number when it holds none) and its
// target's logged for a moving object (the log's category 8; the callers
// call it only while that is on).
// TODO(decomp): with no path held, a path the lookup finds is not logged,
// and when it finds none and the log is off the lines meant for a found
// path run on the NULL one (its count read at address 0x28), as the
// executable has it.
void PathData::logState(RGE_Moving_Object *object)
{
    if (object == NULL)
        return;
    if (m_path != NULL) {
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_007fc960(__FILE__, 215, 8,
                                       "  ID=%d, Path=%d, WaypointLevel=%d, Waypoint=%d of %d total, CreationTime=%d",
                                       m_number, m_pathId, m_waypointLevel, m_waypoint, m_path->numPoints(),
                                       m_path->creationTime());
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_007fd010(__FILE__, 216, 8, "    Patrol=%d, Linear=%d", (bool)(m_path->m_flags & 1),
                                       (bool)(m_path->m_flags >> 1 & 1));
        for (int i = 0; i < m_path->m_pointCount; i++) {
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_007f1a80(__FILE__, 218, 8, "    WP[%d]=(%.10f, %.10f, %.10f)", +i,
                                           m_path->getPoint(i)->x, m_path->getPoint(i)->y,
                                           m_path->getPoint(i)->z);
        }
    } else {
        UnitPath *path = g_game->world->findPath(m_pathId);
        if (path == NULL) {
            if (g_syncLogger->FUN_0076bc60(8)) {
                g_syncLogger->FUN_007fc730(
                    __FILE__, 224, 8, "  ID=%d, Path=%d (NULL PATH with invalid lookup), WaypointLevel=%d, Waypoint=%d",
                    m_number, m_pathId, m_waypointLevel, m_waypoint);
            } else {
                if (g_syncLogger->FUN_0076bc60(8))
                    g_syncLogger->FUN_007fc960(
                        __FILE__, 227, 8, "  ID=%d, Path=%d, WaypointLevel=%d, Waypoint=%d of %d total, CreationTime=%d",
                        m_number, m_pathId, m_waypointLevel, m_waypoint, path->numPoints(), path->creationTime());
                if (g_syncLogger->FUN_0076bc60(8))
                    g_syncLogger->FUN_0053ce20(__FILE__, 228, 8, "    NULL PATH, had to be looked up");
                if (g_syncLogger->FUN_0076bc60(8))
                    g_syncLogger->FUN_007fd010(__FILE__, 229, 8, "    Patrol=%d, Linear=%d", (bool)(path->m_flags & 1),
                                               (bool)(path->m_flags >> 1 & 1));
                for (int i = 0; i < path->m_pointCount; i++) {
                    if (g_syncLogger->FUN_0076bc60(8))
                        g_syncLogger->FUN_007f1a80(__FILE__, 231, 8, "    WP[%d]=(%.10f, %.10f, %.10f)", +i,
                                                   path->getPoint(i)->x, path->getPoint(i)->y, path->getPoint(i)->z);
                }
            }
        }
    }
    if (m_next != NULL) {
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_0053d1a0(__FILE__, 235, 8, "    LinkedPathID=%d, Type=%d", m_next->m_pathId, m_linkType);
        else if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_0053ce20(__FILE__, 237, 8, "    No linked pathdata");
    }
    if (g_syncLogger->FUN_0076bc60(8))
        g_syncLogger->FUN_007fd1e0(__FILE__, 240, 8,
                                   "    IncWPNU=%d, TeleToWP=%d, HitTarget=%d, State=%s, Range=%f, PauseTime=%f, "
                                   "ContinueCounter=%d",
                                   (bool)(m_flags[0] & 1), (bool)(m_flags[0] >> 1 & 1), (bool)(m_flags[0] >> 2 & 1),
                                   stateName(), m_range, m_pauseTime, m_continueCounter);
    RGE_Static_Object *target = object->m_owner->m_world->getObject(m_targetId);
    if (target != NULL && m_targetId > -1) {
        if (g_syncLogger->FUN_0076bc60(8)) {
            g_syncLogger->FUN_007fcbd0(__FILE__, 244, 8, "    Target=%d, DistanceToTarget=%.10f", m_targetId,
                                       object->distance_to(target));
            return;
        }
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_0053cfe0(__FILE__, 246, 8, "    Target=%d, invalid target", m_targetId);
    }
}

// 0x7fdee0
float UnitPath::distanceToPath(Vector3 position)
{
    float shortest = FLT_MAX;
    for (int i = 0; i < m_pointCount - 1; i++) {
        Vector3 *points = (Vector3 *)m_points;
        int between;
        float distance = position.distanceToSegment(points[i], points[i + 1], &between);
        shortest = distance < shortest ? distance : shortest;
    }
    return shortest;
}

// 0x7fdf60
int PathData::lastPathNumber()
{
    PathData *next = m_next;
    if (next != NULL) {
        int number;
        do {
            number = next->m_pathId;
            next = next->m_next;
        } while (next != NULL);
        return number;
    }
    return -1;
}

// 0x7fdf80
PathData *PathData::lastNode()
{
    PathData *next = m_next;
    if (next == NULL)
        return NULL;
    PathData *last;
    do {
        last = next;
        next = next->m_next;
    } while (next != NULL);
    return last;
}

// 0x7fdfa0
int PathData::hasPointsLeft()
{
    PathData *last = this;
    UnitPath *path = m_path;
    int number = m_pathId;
    PathData *next = m_next;
    while (next != NULL) {
        last = next;
        next = last->m_next;
        path = last->m_path;
        number = last->m_pathId;
    }
    if (path == NULL && (path = g_game->world->findPath(number)) == NULL)
        return 0;
    if (last->m_waypoint >= path->m_pointCount - 1)
        return 0;
    return 1;
}

// 0x7fdff0
UnitPath *PathData::lastPath()
{
    PathData *next = m_next;
    UnitPath *path = m_path;
    while (next != NULL) {
        path = next->m_path;
        next = next->m_next;
    }
    return path;
}

// 0x7fe010
int UnitPath::hasWord(int word)
{
    for (int i = 0; i < m_wordCount; i++) {
        if (word == static_cast<int *>(m_words)[i])
            return 1;
    }
    return 0;
}

// 0x7fe040
// What save wrote: its number, its points (each put in after the others),
// its length, +0x10, +0x14, +0x1c (1 before 10.1) and its words (from
// 10.15; their count, then all at once into a new buffer when any).
Result UnitPath::load(Stream *infile)
{
    RESULT_CHECK(infile->Read(&m_number, 4));
    int count;
    RESULT_CHECK(infile->Read(&count, 4));
    for (int i = 0; i < count; i++) {
        Vector3 point;
        RESULT_CHECK(infile->Read(&point, 12));
        appendPoint(point);
    }
    RESULT_CHECK(infile->Read(&m_length, 4));
    RESULT_CHECK(infile->Read(&m_creationTime, 4));
    RESULT_CHECK(infile->Read(&m_flags, 4));
    if (g_readVersion >= 10.1f) {
        RESULT_CHECK(infile->Read(&m_referenceCount, 4));
    } else {
        m_referenceCount = 1;
    }
    if (g_readVersion >= 10.15f) {
        int words;
        RESULT_CHECK(infile->Read(&words, 4));
        if (words > 0) {
            m_words = new int[words];
            if (m_words != NULL) {
                RESULT_CHECK(infile->Read(m_words, words * 4));
                m_wordCount = words;
            }
        }
    }
    return Result("", 0);
}

// 0x7fe590
Result PathData::load(Stream *stream)
{
    if (g_readVersion >= 9.44f) {
        RESULT_CHECK(stream->Read(&m_number, 4));
    } else {
        m_number = -1;
    }
    RESULT_CHECK(stream->Read(&m_linkType, 4));
    RESULT_CHECK(stream->Read(&m_waypointLevel, 4));
    RESULT_CHECK(stream->Read(&m_pathId, 4));
    RESULT_CHECK(stream->Read(&m_waypoint, 4));
    if (g_readVersion <= 10.24f) {
        int flag;
        RESULT_CHECK(stream->Read(&flag, 4));
        setFlag(0, flag);
        if (g_readVersion >= 10.2f) {
            RESULT_CHECK(stream->Read(&flag, 4));
            setFlag(1, flag);
        }
        setFlag(1, 0);
    }
    RESULT_CHECK(stream->Read(&m_state, 4));
    RESULT_CHECK(stream->Read(&m_range, 4));
    RESULT_CHECK(stream->Read(&m_targetId, 4));
    RESULT_CHECK(stream->Read(&m_pauseTime, 4));
    RESULT_CHECK(stream->Read(&m_continueCounter, 4));
    if (g_readVersion >= 10.25f)
        RESULT_CHECK(stream->Read(m_flags, 4));
    if (g_readVersion >= 12.1f)
        RESULT_CHECK(stream->Read(&m_repathTime, 4));
    return Result("", 0);
}

// A flag bit of a word by its number (lever cf: the executable shifts a
// copy and tests its low bit).
static inline bool flagBit(unsigned int word, int bit)
{
    return (word >> bit & 1) != 0;
}

// 0x7feb00
// 0.889 with the bits read through flagBit
// (lever cf) and the last ternary in the executable's sense. Left: the
// executable returns the first branch's index on its fall-through, where
// this build jumps to it (the test written either way round: the same);
// layout only, two attempts.
int UnitPath::nextWaypoint(int index, int turn)
{
    if (!flagBit(m_flags, 0))
        return -1;
    unsigned int flags = m_flags;
    if (flagBit(flags, 1)) {
        if (flagBit(flags, 2)) {
            index++;
            if (index < m_pointCount)
                return index;
            if (turn == 1)
                m_flags = flags & ~4;
            return m_pointCount - 2;
        }
        index--;
        if (index >= 0)
            return index;
        if (turn == 1)
            m_flags = flags | 4;
        return 1;
    }
    return index + 1 >= m_pointCount ? 0 : index + 1;
}

// 0x7feb80
int UnitPath::removePoint(int index)
{
    if (index < 0 || index >= m_pointCount)
        return 0;
    m_pointCount--;
    for (int i = index; i < m_pointCount; i++)
        ((Vector3 *)m_points)[i] = ((Vector3 *)m_points)[i + 1];
    return 1;
}

// 0x7febe0
int UnitPath::truncate(int count)
{
    if (count >= 0 && count < m_pointCount && m_pointCount > 0) {
        m_pointCount = count;
        computeLength();
        return 1;
    }
    return 0;
}

// 0x7fec10
void PathData::reset()
{
    releasePath();
    if (m_next != NULL) {
        delete m_next;
        m_next = NULL;
    }
    m_linkType = 0;
    m_waypointLevel = 0;
    m_path = 0;
    m_pathId = -1;
    m_waypoint = 0;
    m_state = 0;
    m_range = 0;
    m_targetId = -1;
    m_pauseTime = 0;
    m_continueCounter = 10;
    m_flags[0] = 0;
}

// 0x7fec90
// Its number, its points (their count, then each), its length, +0x10,
// +0x14, +0x1c and its words (their count, then all at once when any).
Result UnitPath::save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_number, 4));
    RESULT_CHECK(outfile->Write(&m_pointCount, 4));
    for (int i = 0; i < m_pointCount; i++)
        RESULT_CHECK(outfile->Write((char *)m_points + i * 12, 12));
    RESULT_CHECK(outfile->Write(&m_length, 4));
    RESULT_CHECK(outfile->Write(&m_creationTime, 4));
    RESULT_CHECK(outfile->Write(&m_flags, 4));
    RESULT_CHECK(outfile->Write(&m_referenceCount, 4));
    RESULT_CHECK(outfile->Write(&m_wordCount, 4));
    if (m_wordCount > 0)
        RESULT_CHECK(outfile->Write(m_words, m_wordCount * 4));
    return Result("", 0);
}

// 0x7ff1b0
// Same 0.982: the executable calls the success's constructor kept out of line
// (0x4327c0) where this build inlines it; the writes, their order and
// sizes match.
// Its words but the one it leads on to (+0x4) and its path (+0x10): the
// path is kept by its number (+0x14).
Result PathData::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_number, 4));
    RESULT_CHECK(stream->Write(&m_linkType, 4));
    RESULT_CHECK(stream->Write(&m_waypointLevel, 4));
    RESULT_CHECK(stream->Write(&m_pathId, 4));
    RESULT_CHECK(stream->Write(&m_waypoint, 4));
    RESULT_CHECK(stream->Write(&m_state, 4));
    RESULT_CHECK(stream->Write(&m_range, 4));
    RESULT_CHECK(stream->Write(&m_targetId, 4));
    RESULT_CHECK(stream->Write(&m_pauseTime, 4));
    RESULT_CHECK(stream->Write(&m_continueCounter, 4));
    RESULT_CHECK(stream->Write(m_flags, 4));
    RESULT_CHECK(stream->Write(&m_repathTime, 4));
    return Result("", 0);
}

// 0x7ff5f0
void ObjectMovement::setAcceleration(const Vector3 &acceleration, const char *file, int line)
{
    this->acceleration() = acceleration;
}

// 0x7ff610
void ObjectMovement::setAccelerationZ(float acceleration, const char *file, int line)
{
    m_acceleration[2] = acceleration;
}

// 0x7ff630
void PathData::resetFailed()
{
    reset();
    m_state = 6;
}

// 0x7ff650
// 0.93: the executable indexes the word in place; this build takes its
// address first (layout only).
void PathData::setFlag(int bit, int value)
{
    PathData *node = this;
    for (;;) {
        unsigned int word = node->m_flags[bit / 32];
        if (value == 1)
            word |= 1 << (bit & 0x1f);
        else
            word &= ~(1 << (bit & 0x1f));
        node->m_flags[bit / 32] = word;
        node = node->m_next;
        if (node == NULL || bit != 2)
            break;
        value = 1;
    }
}

// 0x7ff6a0
// Exact: the copy through copyBytesIndexed
// (lever ch).
int UnitPath::setWords(const int *words, int count)
{
    if (words == NULL || count <= 0)
        return 0;
    if (m_words != NULL) {
        delete[] static_cast<int *>(m_words);
        m_words = NULL;
    }
    m_wordCount = 0;
    m_words = new int[count];
    if (m_words == NULL)
        return 0;
    copyBytesIndexed(m_words, words, count * sizeof(int));
    m_wordCount = count;
    return 1;
}

// 0x7ff730
void PathData::setNext(PathData *next, int unk)
{
    m_next = next;
    m_linkType = unk;
}

// 0x7ff750
void PathData::followPath(UnitPath *path)
{
    if (path == NULL)
        return;
    releasePath();
    path->m_referenceCount++;
    m_path = path;
    m_pathId = path->m_number;
    m_waypoint = 1;
    m_state = 3;
}

// 0x7ff790
void PathData::setPath(UnitPath *path, float range, int targetId)
{
    if (path == NULL)
        return;
    releasePath();
    path->m_referenceCount++;
    m_path = path;
    m_pathId = path->m_number;
    m_waypoint = 1;
    m_state = 2;
    m_range = range;
    m_targetId = targetId;
    m_continueCounter = 10;
}

// 0x7ff7e0
void ObjectMovement::setVelocity(const Vector3 &velocity, const char *file, int line)
{
    this->velocity() = velocity;
}

// 0x7ff800
void ObjectMovement::setSpeed(float speed, const char *file, int line)
{
    m_velocity[2] = speed;
}

// 0x7ff820
// The state's name, copied into one static buffer (the game's
// CopyText<256>, 0x488530). Exact with the name picked
// first and copied once after the switch: the compiler copies that tail
// into each case (the name loaded into a register, then pushed), as the
// executable has it (was 0.786 with a copy in each case).
const char *PathData::stateName()
{
    static char s_name[256];            // 0xafd1a0
    const char *text;
    switch (m_state) {
    case 0:
        text = "Stopped";
        break;
    case 1:
        text = "Paused";
        break;
    case 2:
        text = "WaitingForPath";
        break;
    case 3:
        text = "Moving";
        break;
    case 4:
        text = "ReachedGoal";
        break;
    case 5:
        text = "GaveUpMoveToNextWaypoint";
        break;
    case 6:
        text = "Failure";
        break;
    default:
        text = "Unknown";
        break;
    }
    CopyText(s_name, text);
    return s_name;
}

// 0x7ff920
int ObjectMovement::move(RGE_Moving_Object *object, float seconds)
{
    if (object == NULL)
        return 0;
    float *speed = &m_velocity[2];
    float newSpeed = object->calcFutureVel(m_velocity[2], m_acceleration[2], seconds, object->getPositionVector());
    setSpeed(newSpeed, __FILE__, __LINE__); // :61
    if (g_syncLogger->FUN_0076bc60(7))
        g_syncLogger->FUN_007fcda0(__FILE__, __LINE__, 7, // :65
                                   "%s(dbId=%d, id=%d) worldTimeDeltaSeconds=%.6f, acceleration=%s, velocity=%.6f",
                                   object->m_master->m_name, (int)object->m_master->m_id, object->getId(), seconds,
                                   String::fromFloat(m_acceleration[2]), *speed);
    if (g_syncLogger->FUN_0076bc60(7))
        g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 7, "  Position = (x=%.10f, y=%.10f, z=%.10f)", // :67
                                   object->getPositionVector().x, object->getPositionVector().y,
                                   object->getPositionVector().z);
    object->moveForward(*speed * seconds);
    return 1;
}

// 0x7ffae0
Vector3 *UnitPath::getPoint(int index)
{
    if (index >= 0 && index < m_pointCount)
        return &((Vector3 *)m_points)[index];
    return &s_noPoint;
}

// com_speed.cpp: the pace of a multiplayer game's turns (com_speed.h).
// Every function of the file but the C runtime's template instance is
// written: the host's adjustment of the pace, the timing of the turns'
// frames, the players' latencies, and the line of numbers the turn timer
// logs.
//
// Original path: not known (provisional). The file runs from 0x5abad0
// to 0x5ac7f0:
// - in front of it lies the provider's table of players
//   (game/comm/com_players.cpp).
// - it starts with an instance of a template of the C runtime's headers
//   (0x5abad0, a copy into a buffer of 0x800 characters, `??$`), then the
//   constructor (0x5abaf0), the destructor (0x5abbd0) and the methods, the
//   reset (0x5ac670) last.
// - from 0x5ac7f0 the instances of SyncLogger's log template open
//   game/comm/com_sync.cpp.
// The names are ours; the methods whose meaning is not settled keep their
// placeholder names.
//
// Not written here, as it comes from a template:
//   0x5abad0               the C runtime's copy into char[0x800]
// Every other function of the file is written.

#include "game/comm/com_speed.h"

#include <stdlib.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "networkspeeddata.h"
#include "engine/core/strformat.h"
#include "turntimer.h"

// Not reconstructed yet.

// The debugging log (0xdda27c) and its printf-like log, whose body this build
// compiles to nothing, folded with the game's other empty functions
// (0x44a090). It is a variadic method of TDebuggingLog, so the log goes on
// the stack as the first argument; declared here as the free function it
// compiles the same as.
extern TDebuggingLog *g_debuggingLog;
void FUN_0044a090(TDebuggingLog *log, const char *format, ...);

// The formatting of one number into a buffer the executable inlines (with
// a size of 0x1000 whatever the buffer's, its argument taken by value, as
// victoryconditions.cpp's).
static inline unsigned int formatNumber(char *buffer, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, "%ld,", 1, arguments);
}

// 0x5abaf0
CommSpeedControl::CommSpeedControl(CommHandler *handler) : m_handler(handler)
{
    reset();
    m_frameTimer = new TurnTimer();
    m_turnTimer = new TurnTimer();
}

// 0x5abbd0
CommSpeedControl::~CommSpeedControl()
{
    if (m_frameTimer != NULL)
        delete m_frameTimer;
    if (m_turnTimer != NULL)
        delete m_turnTimer;
}

// 0x5abc20
void CommSpeedControl::recordLatency(CommPlayerIndexIncludingGaia number, unsigned int latency)
{
    unsigned int index = m_latencyHistoryIndex++;
    m_latencyHistory[number.m_value][index] = latency;
    if (m_latencyHistoryIndex >= 20)
        m_latencyHistoryIndex = 0;
}

// 0x5abc60
// 0.842: the tests and the stores match in order; the executable keeps a
// frame with one word it zeroes and never reads, which no source construct
// tried here gives. TODO(decomp): what the word was.
void CommSpeedControl::applyPendingChange()
{
    if (m_pendingChangeTurn == 0)
        return;
    m_turnsSinceAdjustment = 0;
    if (m_handler->m_turn >= (unsigned int)m_pendingChangeTurn) {
        m_appliedChangeCount++;
        m_bufferFrames = m_pendingBufferFrames;
        m_granularity = m_pendingGranularity;
        m_pendingChangeTurn = 0;
        m_pendingBufferFrames = 0;
        m_pendingGranularity = 0;
    }
}

// 0x5abcd0
// 0.938 (the granularity's clamp as the cap first, then the
// quotient where it is smaller; SendSpeedChange takes its two values as ints,
// the executable's callers pushing them whole): calls, tests and stores
// match in order; this build keeps the frames' pointer in a frame slot and
// orders the granularity's clamp and the change's abs against the calls
// otherwise. Tried: the change in a named local first (0.903), the clamp
// as (std::min) (0.829). Layout only.
// The host's adjustment, from the turn StartSpeedControlTurn on and every
// WaitTurnsBetweenAdjustments turns, while no change waits. The other modes
// than NO_SPEED_CONTROL and NO_LAG compute it: the granularity from the
// highest speed the players report, the frames from the highest latency
// they report, and the turn's length moved by at most MaxDownwardAdjustmentMs
// or MaxUpwardAdjustmentMs.
int CommSpeedControl::adjustSpeed(unsigned int *granularity, unsigned int *bufferFrames, int send)
{
    if (!m_handler->IsHost() || m_pendingChangeTurn != 0)
        return 0;
    NetworkSpeedData *speed = g_networkSpeedData;
    unsigned int turn = m_handler->m_turn + 2;
    if (turn < speed->GetEffectiveValue(NetworkSpeedData::StartSpeedControlTurn))
        return 0;
    if (++m_turnsSinceAdjustment < speed->GetEffectiveValue(NetworkSpeedData::WaitTurnsBetweenAdjustments))
        return 0;
    if (g_networkSpeedData->m_mode == NetworkSpeedData::NO_SPEED_CONTROL) {
        *granularity = speed->m_settings[NetworkSpeedData::NoSpeedControlGranularity].m_value;
        *bufferFrames = speed->m_settings[NetworkSpeedData::NoSpeedControlBufferFrames].m_value;
        setPendingChange(*bufferFrames, *granularity, m_handler->m_turn + 2);
        m_handler->SendSpeedChange(*bufferFrames, *granularity);
        return 1;
    }
    if (g_networkSpeedData->m_mode == NetworkSpeedData::NO_LAG) {
        *granularity = speed->m_settings[NetworkSpeedData::NoLagGranularity].m_value;
        *bufferFrames = speed->m_settings[NetworkSpeedData::NoLagBufferFrames].m_value;
        setPendingChange(*bufferFrames, *granularity, m_handler->m_turn + 2);
        m_handler->SendSpeedChange(*bufferFrames, *granularity);
        return 1;
    }
    // TODO(decomp): the executable asks MinBufferFrames here and drops the
    // answer.
    speed->GetEffectiveValue(NetworkSpeedData::MinBufferFrames);
    unsigned int newGranularity = speed->GetEffectiveValue(NetworkSpeedData::MinBufferGranularity);
    unsigned int latency = speed->GetEffectiveValue(NetworkSpeedData::MinAllowableLatencyMs);
    for (int i = 1; i < 9; i++) {
        if (g_commPlayers.m_players.m_items[i - 1].m_channel.pointer != NULL) {
            if (newGranularity <= m_reportedSpeeds[i])
                newGranularity = m_reportedSpeeds[i];
            if (latency <= m_reportedLatencies[i])
                latency = m_reportedLatencies[i];
        }
    }
    unsigned int minGranularity = speed->GetEffectiveValue(NetworkSpeedData::MinBufferGranularity);
    unsigned int maxGranularity = speed->GetEffectiveValue(NetworkSpeedData::MaxBufferGranularity);
    if (maxGranularity < newGranularity)
        newGranularity = maxGranularity;
    if ((unsigned int)abs((int)(newGranularity - m_granularity))
        < speed->GetEffectiveValue(NetworkSpeedData::MinGranularityChange))
        newGranularity = m_granularity;
    if (minGranularity > newGranularity)
        newGranularity = minGranularity;
    unsigned int frames = (speed->GetEffectiveValue(NetworkSpeedData::LatencyPadding) + latency) / newGranularity;
    unsigned int maxTurnLength = speed->GetEffectiveValue(NetworkSpeedData::MaxAllowableTurnLength);
    unsigned int maxFrames = speed->GetEffectiveValue(NetworkSpeedData::MaxBufferFrames);
    unsigned int fastTurn = speed->GetEffectiveValue(NetworkSpeedData::FastTurnMs);
    unsigned int minFrames = fastTurn / newGranularity + 1;
    unsigned int leastFrames = speed->GetEffectiveValue(NetworkSpeedData::MinBufferFrames);
    if (leastFrames > minFrames)
        minFrames = leastFrames;
    unsigned int newFrames = frames < maxFrames ? frames : maxFrames;
    if (newFrames <= minFrames)
        newFrames = minFrames;
    unsigned int newTurnLength = newGranularity * newFrames;
    unsigned int oldTurnLength = m_granularity * m_bufferFrames;
    unsigned int change = abs((int)(newTurnLength - oldTurnLength));
    unsigned int maxDown = speed->GetEffectiveValue(NetworkSpeedData::MaxDownwardAdjustmentMs);
    unsigned int maxUp = speed->GetEffectiveValue(NetworkSpeedData::MaxUpwardAdjustmentMs);
    if (oldTurnLength > newTurnLength && change > maxDown) {
        unsigned int length = abs((int)(oldTurnLength - maxDown));
        if (length <= fastTurn)
            length = fastTurn;
        newFrames = length / newGranularity;
        if (newFrames <= minFrames)
            newFrames = minFrames;
    } else if (oldTurnLength < newTurnLength && change > maxUp) {
        unsigned int length = abs((int)(oldTurnLength + maxUp));
        if (length >= maxTurnLength)
            length = maxTurnLength;
        newFrames = maxFrames;
        if (length / newGranularity < maxFrames)
            newFrames = length / newGranularity;
    }
    if (newGranularity == m_granularity && newFrames == m_bufferFrames)
        return 0;
    *granularity = newGranularity;
    *bufferFrames = newFrames;
    if (send != 0 && m_speedAdjustEnabled != 0) {
        setPendingChange(newFrames, newGranularity, turn);
        m_handler->SendSpeedChange(newFrames, newGranularity);
    }
    return 1;
}

// 0x5ac0e0
unsigned int CommSpeedControl::takeBufferFrame(unsigned int turn)
{
    if (m_frameWasDue != 0)
        m_frameTimer->endTurn();
    else
        m_frameTimer->restartTurnClock();
    m_frameWasDue = 0;
    if (m_bufferFramesRemaining != 0) {
        m_turnElapsedTime = m_turnTimer->getTimeSinceLastTurn();
        if (m_handler->AreOthersCaughtUp())
            unk_0x20c += m_bufferFramesRemaining;
        m_nextFrameDueTime = (m_bufferFrames - m_bufferFramesRemaining) * m_granularity;
        if (unk_0x134 + m_turnElapsedTime >= m_nextFrameDueTime) {
            m_bufferFramesRemaining--;
            m_frameWasDue = 1;
            return m_granularity;
        }
        if (turn > 6) {
            unk_0x21c++;
            unk_0x220++;
        }
        m_frameWasDue = 0;
    }
    return 0;
}

// 0x5ac1b0
void CommSpeedControl::setSpeedAdjustEnabled(int value)
{
    m_speedAdjustEnabled = value;
}

// 0x5ac1c0
unsigned int CommSpeedControl::getAverageTurnTime()
{
    return m_frameTimer->getAverageTurnLength(
        g_networkSpeedData->GetEffectiveValue(NetworkSpeedData::GranularityAdjustTurnAverage));
}

// 0x5ac1e0
unsigned int CommSpeedControl::getBufferFrames()
{
    return m_bufferFrames;
}

// 0x5ac1f0
unsigned int CommSpeedControl::getGranularity()
{
    return m_granularity;
}

// 0x5ac200
unsigned int CommSpeedControl::adjustGranularity()
{
    m_frameWasDue = 1;
    if (m_handler->isGameUnderway()) {
        unsigned int least = g_networkSpeedData->GetEffectiveValue(NetworkSpeedData::MinBufferGranularity);
        if (m_granularity < least)
            m_granularity = least;
    }
    return m_granularity;
}

// 0x5ac240
// Exact: the loop's index unsigned (with an int index this
// build walks to an end address where the executable counts down from 8).
unsigned char CommSpeedControl::getLatencyCode()
{
    unsigned int highest = 0;
    for (unsigned int i = 1; i < 9; i++) {
        if (g_commPlayers.m_players.m_items[i - 1].hasPlayer() && highest <= m_latencies[i])
            highest = m_latencies[i];
    }
    m_highestLatency = highest;
    unsigned int code = (highest + 5) / 10;
    code = code > 1 ? code : 1;
    return code < 255 ? (unsigned char)code : 255;
}

// 0x5ac2c0
unsigned int CommSpeedControl::getLatency(CommPlayerIndexIncludingGaia number)
{
    if (g_commPlayers.m_players.m_items[number.m_value - 1].m_channel.pointer == NULL)
        return 0xffffffff;
    return m_latencies[number.m_value];
}

// 0x5ac2f0
void CommSpeedControl::startTurn()
{
    m_turnTimer->endTurn();
    unk_0x220 = 0;
    applyPendingChange();
    m_bufferFramesRemaining = m_bufferFrames;
}

// 0x5ac320
void CommSpeedControl::setLatency(CommPlayerIndexIncludingGaia number, unsigned int latency)
{
    unsigned int least = g_networkSpeedData->GetEffectiveValue(NetworkSpeedData::MinAllowableLatencyMs);
    unsigned int most = g_networkSpeedData->GetEffectiveValue(NetworkSpeedData::MaxAllowableLatencyMs);
    if (m_handler->isGameUnderway() && latency < least)
        latency = least;
    if (latency > most)
        latency = most;
    m_latencies[number.m_value] = latency;
    recordLatency(number, latency);
}

// 0x5ac380
void CommSpeedControl::setPendingChange(unsigned int bufferFrames, unsigned int granularity, unsigned int turn)
{
    if (m_pendingChangeTurn == 0) {
        m_pendingBufferFrames = bufferFrames;
        m_pendingGranularity = granularity;
        m_pendingChangeTurn = turn;
    }
}

// 0x5ac3b0
void CommSpeedControl::setReportedSpeed(CommPlayerIndexIncludingGaia number, unsigned char speed, unsigned char latency)
{
    m_reportedSpeeds[number.m_value] = speed;
    m_reportedLatencies[number.m_value] = latency * 10;
}

// 0x5ac3e0
void CommSpeedControl::logSpeedSet(int value)
{
    FUN_0044a090(g_debuggingLog, "Speed set V1=%d", value);
}

// 0x5ac400
void CommSpeedControl::restartFrameTimer()
{
    m_frameTimer->restartTurnClock();
    m_frameWasDue = 0;
}

// 0x5ac420
int CommSpeedControl::FUN_005ac420()
{
    return ++unk_0x1fc;
}

// 0x5ac430
float CommSpeedControl::getTurnSeconds()
{
    return (float)(m_granularity * m_bufferFrames) * 0.001f;
}

// 0x5ac470
// Exact (0.780 otherwise): the loops' indices unsigned, as
// in getLatencyCode.
const char *CommSpeedControl::getSpeedText()
{
    m_speedText[0] = 0;
    for (unsigned int i = 1; i < 9; i++) {
        if (g_commPlayers.m_players.m_items[i - 1].m_channel.pointer != NULL) {
            formatNumber(m_numberText, m_reportedSpeeds[i]);
            strcat_s(m_speedText, m_numberText);
        }
    }
    for (unsigned int i = 1; i < 9; i++) {
        if (g_commPlayers.m_players.m_items[i - 1].hasPlayer()) {
            formatNumber(m_numberText, m_latencies[i]);
            strcat_s(m_speedText, m_numberText);
        }
    }
    for (unsigned int i = 1; i < 9; i++) {
        if (g_commPlayers.m_players.m_items[i - 1].hasPlayer()) {
            formatNumber(m_numberText, m_reportedLatencies[i]);
            strcat_s(m_speedText, m_numberText);
        }
    }
    formatNumber(m_numberText, m_bufferFrames);
    strcat_s(m_speedText, m_numberText);
    formatNumber(m_numberText, m_granularity);
    strcat_s(m_speedText, m_numberText);
    return m_speedText;
}

// 0x5ac670
void CommSpeedControl::reset()
{
    NetworkSpeedData *speed = g_networkSpeedData;
    m_bufferFrames = speed->GetEffectiveValue(NetworkSpeedData::StartingBufferFrames);
    m_startingBufferFrames = m_bufferFrames;
    m_speedAdjustEnabled = 1;
    unk_0x134 = 0;
    m_turnsSinceAdjustment = 0;
    m_appliedChangeCount = 0;
    m_frameWasDue = 0;
    m_bufferFramesRemaining = 0;
    m_granularity = speed->GetEffectiveValue(NetworkSpeedData::StartingBufferGranularity);
    m_startingGranularity = m_granularity;
    unk_0x138 = 0;
    unk_0x128 = 500;
    m_turnElapsedTime = 0;
    m_nextFrameDueTime = 0;
    unk_0x21c = 0;
    unk_0x220 = 0;
    m_pendingChangeTurn = 0;
    m_pendingBufferFrames = 0;
    m_pendingGranularity = 0;
    unsigned int latency = speed->GetEffectiveValue(NetworkSpeedData::MinAllowableLatencyMs);
    for (int i = 0; i < 9; i++) {
        m_latencies[i] = latency;
        unk_0x168[i] = 0;
        unk_0x19e[i] = 0;
        m_reportedSpeeds[i] = 0;
        m_reportedLatencies[i] = 0;
        for (int j = 0; j < 20; j++)
            m_latencyHistory[i][j] = latency;
    }
    m_latencyHistoryIndex = 0;
    m_highestLatency = speed->GetEffectiveValue(NetworkSpeedData::MaxAllowableLatencyMs);
}

// 0x52e1d0 (the linker kept the tactical AI's identical getter)
int CommSpeedControl::getBufferFramesRemaining()
{
    return m_bufferFramesRemaining;
}

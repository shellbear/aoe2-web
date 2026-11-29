// com_speed.h: the pace of a multiplayer game's turns: how many frames the
// commands are buffered, how long a turn lasts, the latency each of the nine
// players had, from the values of NetworkSpeedData (networkspeeddata.h). The
// comm handler keeps one through its +0x9ec. Partly reconstructed:
// com_speed.cpp says what is written.
//
// Original path: not known; game/comm/com_speed.cpp and .h are provisional
// (the file lies between the provider's table of players and
// game/comm/com_sync.cpp). No name of the class survives (it has no virtual
// table); the names are ours.

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"

class CommHandler;
class TurnTimer;

class CommSpeedControl {
public:
    // The starting values, and two timers of the turns.
    CommSpeedControl(CommHandler *handler);                  // 0x5abaf0
    // Deletes the two timers.
    ~CommSpeedControl();                                     // 0x5abbd0

    // A player's latency kept in its row of the last twenty (0x5abc20).
    void recordLatency(CommPlayerIndexIncludingGaia number, unsigned int latency);
    // The pace the host chose for a turn taken once the game reaches that
    // turn (0x5abc60; the adjustments start counting again).
    void applyPendingChange();
    // What the comm handler's doInGameCycle asks of the pace in a
    // multiplayer game: the host's new pace, when it is time to adjust it:
    // the granularity and the frames of the buffer from the players'
    // latencies and reported speeds, kept between NetworkSpeedData's limits,
    // 1 when they changed (sent to the others when `send` and +0x118 are
    // set), else 0 (0x5abcd0); whether a turn's frame is due: the
    // granularity, or 0 to wait (0x5ac0e0); the granularity once the game
    // is under way (0x5ac200); the new turn's measures (0x5ac2f0, 0x5ac400,
    // 0x5ac420).
    int adjustSpeed(unsigned int *granularity, unsigned int *bufferFrames, int send);
    unsigned int takeBufferFrame(unsigned int turn);
    // Sets +0x118 (1 after the reset); BaseGame::setup_comm passes its +0xa4
    // through CommHandler 0x588a70.
    void setSpeedAdjustEnabled(int value);                       // 0x5ac1b0
    // The average length of the last turns (GranularityAdjustTurnAverage of
    // them; 0x5ac1c0), the frames buffered (0x5ac1e0) and the granularity
    // (0x5ac1f0).
    unsigned int getAverageTurnTime();
    unsigned int getBufferFrames();
    unsigned int getGranularity();
    unsigned int adjustGranularity();
    // The highest latency of the players in hundredths of a second,
    // rounded, between 1 and 255; the highest in milliseconds kept
    // (+0x1f8) (0x5ac240).
    unsigned char getLatencyCode();
    // The latency to a player in milliseconds (its entry of m_latencies),
    // -1 for a player without a connection (0x5ac2c0).
    unsigned int getLatency(CommPlayerIndexIncludingGaia number);
    void startTurn();
    // A player's latency measured, kept between NetworkSpeedData's limits
    // (the lower one once the game is under way) (0x5ac320; its
    // CommPlayer's timer).
    void setLatency(CommPlayerIndexIncludingGaia number, unsigned int latency);
    // The pace the host chose and the turn it starts, unless one waits
    // (0x5ac380).
    void setPendingChange(unsigned int bufferFrames, unsigned int granularity, unsigned int turn);
    // What a player reports of itself: its speed and its latency in
    // hundredths of a second (0x5ac3b0).
    void setReportedSpeed(CommPlayerIndexIncludingGaia number, unsigned char speed, unsigned char latency);
    // Only logs the value to the debugging log ("Speed set V1=%d"), whose
    // body is empty in this build; CommHandler 0x57dfe0 passes it on.
    void logSpeedSet(int value);                       // 0x5ac3e0
    void restartFrameTimer();
    int FUN_005ac420();
    // The length of a turn in seconds: the granularity times the frames
    // (0x5ac430).
    float getTurnSeconds();
    // The players' reported speeds, latencies and reported latencies, then
    // the frames and the granularity, as a line of "%ld," (+0x500; the turn
    // timer's log, 0x804b30) (0x5ac470).
    const char *getSpeedText();
    // 0x52e1d0 (folded with the tactical AI's getter, whose name it has):
    // +0x124, the frames left.
    int getBufferFramesRemaining();
    // The values a game starts with: the buffer of frames and its
    // granularity, the allowed latency, no player's latency measured.
    void reset();                                       // 0x5ac670

    char unk_0x0[0x100];
    TurnTimer *m_turnTimer;             // +0x100, a timer of the turns
    TurnTimer *m_frameTimer;             // +0x104, another
    CommHandler *m_handler;             // +0x108
    char unk_0x10c[0xc];
    int m_speedAdjustEnabled;                      // +0x118
    unsigned int m_bufferFrames;             // +0x11c, the frames buffered (StartingBufferFrames)
    int m_pendingBufferFrames;                      // +0x120
    unsigned int m_bufferFramesRemaining;             // +0x124
    int unk_0x128;                      // +0x128, 500 at the reset
    unsigned int m_granularity;             // +0x12c, the granularity (StartingBufferGranularity)
    int m_pendingGranularity;                      // +0x130
    int unk_0x134;                      // +0x134
    int unk_0x138;                      // +0x138
    char unk_0x13c[0x4];
    int m_pendingChangeTurn;                      // +0x140
    unsigned int m_latencies[9];          // +0x144, per player (MinAllowableLatencyMs)
    int unk_0x168[9];                   // +0x168, per player
    short unk_0x18c[9];                 // +0x18c
    short unk_0x19e[9];                 // +0x19e, per player
    unsigned long m_reportedSpeeds[9];         // +0x1b0, per player, the speed it reports
    unsigned long m_reportedLatencies[9];         // +0x1d4, per player, the latency it reports (ms)
    unsigned int m_highestLatency;             // +0x1f8, MaxAllowableLatencyMs
    int unk_0x1fc;                      // +0x1fc
    unsigned int m_startingBufferFrames;             // +0x200, the starting frames again
    unsigned int m_startingGranularity;             // +0x204, the starting granularity again
    int unk_0x208;                      // +0x208
    int unk_0x20c;                      // +0x20c
    int m_turnsSinceAdjustment;                      // +0x210
    unsigned int m_turnElapsedTime;             // +0x214
    unsigned int m_nextFrameDueTime;             // +0x218
    int unk_0x21c;                      // +0x21c
    int unk_0x220;                      // +0x220
    int m_appliedChangeCount;                      // +0x224
    int m_frameWasDue;                      // +0x228
    unsigned int m_latencyHistoryIndex;             // +0x22c, an index into the rows below
    unsigned int m_latencyHistory[9][20];      // +0x230, per player, the last latencies
    char m_speedText[0x800];              // +0x500, a line of text for the log
    char m_numberText[0x400];              // +0xd00, a number written as text
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommSpeedControl, m_turnTimer) == 0x100, "");
static_assert(offsetof(CommSpeedControl, m_handler) == 0x108, "");
static_assert(offsetof(CommSpeedControl, m_speedAdjustEnabled) == 0x118, "");
static_assert(offsetof(CommSpeedControl, m_pendingChangeTurn) == 0x140, "");
static_assert(offsetof(CommSpeedControl, unk_0x18c) == 0x18c, "");
static_assert(offsetof(CommSpeedControl, m_reportedSpeeds) == 0x1b0, "");
static_assert(offsetof(CommSpeedControl, m_highestLatency) == 0x1f8, "");
static_assert(offsetof(CommSpeedControl, m_latencyHistoryIndex) == 0x22c, "");
static_assert(offsetof(CommSpeedControl, m_latencyHistory) == 0x230, "");
static_assert(offsetof(CommSpeedControl, m_speedText) == 0x500, "");
static_assert(sizeof(CommSpeedControl) == 0x1100, "");
#endif

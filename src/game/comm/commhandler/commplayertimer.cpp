// commplayertimer.cpp: the comm players' stopwatch (commplayertimer.h).
// Partly reconstructed: the constructor and clear, which the comm players'
// constructors (a static initialiser) and the comm handler's reset reach,
// and the time measured, which a player's ping shows.
//
// Original path: not known (provisional). The stretch lies between the
// packets' file (game/comm/commpackets.cpp, whose instances of
// engine/serialize/serializers/stdserializer.h end at 0x595d10) and the comm
// players' (game/comm/commhandler/commplayer.cpp, from 0x5963a0). It holds,
// in this order: two constructors that store a reason in their first byte
// and a 64-bit id at +0x8 (0x595fb0, from a CommPlayer, and 0x595ff0, from
// the id; probably CommPlayerDroppedMessage's, by the order of their
// decorated names), the stopwatch's constructor (0x596010), its four
// methods (0x596020 clear, 0x596040 the time measured, 0x596060 start, and
// at 0x596080 stop at a time given), and 0x5960a0 (the constructor of
// CommPlayerInfo, the text and style the interface shows of a player's
// connection; game/comm/commhandler/commplayerinfo.cpp). A file's functions
// come in the order of their decorated names, constructors in front of
// methods, so 0x5960a0 belongs to a file of its own, and the stopwatch's
// methods have names that sort in their order: clear, then the others (lower
// case, as CommPlayer's are).
//
// All of it is written.

#include "game/comm/commhandler/commplayertimer.h"

#include "game/comm/commhandler/commplayer.h"

// 0x595fb0
CommPlayerDroppedMessage::CommPlayerDroppedMessage(unsigned char reason, CommPlayer *player) : m_reason(reason)
{
    m_steamId = player->getChannel()->getOnlineId();
    m_wasHost = player->isHost();
    m_wasLocal = player->isLocal();
    m_player = player;
}

// 0x595ff0
CommPlayerDroppedMessage::CommPlayerDroppedMessage(unsigned char reason, unsigned long long steamId)
    : m_reason(reason), m_steamId(steamId)
{
}

// 0x596010
CommPlayerTimer::CommPlayerTimer()
{
    clear();
}

// 0x596020
void CommPlayerTimer::clear()
{
    m_elapsed = 0;
    m_start = 0;
    m_running = false;
}

// 0x596040
TimeSystem::TimeMs CommPlayerTimer::elapsed() const
{
    if (m_running)
        return TimeSystem::GetMilliseconds() - m_start;
    return m_elapsed;
}

// 0x596060
void CommPlayerTimer::start()
{
    if (!m_running) {
        m_start = TimeSystem::GetMilliseconds();
        m_running = true;
    }
}

// 0x4833c0 (folded with the other getters of a member at +0x4)
TimeSystem::TimeMs CommPlayerTimer::getStartTime() const
{
    return m_start;
}

// 0x596080
void CommPlayerTimer::stopAt(TimeSystem::TimeMs time)
{
    m_elapsed = TimeSystem::GetMilliseconds() - time;
    m_running = false;
}

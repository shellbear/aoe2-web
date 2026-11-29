// mersennetwister.cpp: the Mersenne twister (mersennetwister.h).
//
// The unit runs from 0x42c8e0 to 0x42ca30, between log.cpp and the
// out-of-line copy of copyBytes (0x42ca30, strings.h) in front of
// engine/core/strformat.cpp. Its static initialiser is the 128th
// (0x4100b0), which makes the one global; its data is the table of the
// reload (0xaac530), just in front of strformat.cpp's.

#include "engine/core/mersennetwister.h"

#include <time.h>

// 0x4100b0 (static initialiser 128)
// A generator the unit makes when the program starts (0xacf9b0). Nothing
// draws from it.
static MersenneTwister s_generator;

// 0x42c8e0
MersenneTwister::MersenneTwister() : m_next(m_state), m_end(m_state + N)
{
    time_t now = time(NULL);
    unsigned int value = 0x243f6a88;
    if (now != -1)
        value = static_cast<unsigned int>(now);
    seed(value);
    unk_0x9c8 = false;
}

// 0x42c930
void MersenneTwister::reload()
{
    static unsigned int mag01[2] = {0x0, 0x9908b0df};

    int i;
    for (i = 0; i < N - M; i++) {
        unsigned int y = (m_state[i] & 0x80000000) | (m_state[i + 1] & 0x7fffffff);
        m_state[i] = m_state[i + M] ^ (y >> 1) ^ mag01[y & 0x1];
    }
    for (; i < N - 1; i++) {
        unsigned int y = (m_state[i] & 0x80000000) | (m_state[i + 1] & 0x7fffffff);
        m_state[i] = m_state[i + (M - N)] ^ (y >> 1) ^ mag01[y & 0x1];
    }
    unsigned int y = (m_state[N - 1] & 0x80000000) | (m_state[0] & 0x7fffffff);
    m_state[N - 1] = m_state[M - 1] ^ (y >> 1) ^ mag01[y & 0x1];
    m_next = m_state;
}

// 0x42c9f0
void MersenneTwister::seed(unsigned int seed)
{
    unsigned int x = seed | 1;
    unsigned int *s = m_state;
    for (int j = N; j != 0; j--) {
        *s++ = x;
        x *= 69069;
    }
    m_next = m_end;
}

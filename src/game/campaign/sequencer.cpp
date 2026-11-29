// sequencer.cpp: what plays a campaign's sequence (sequencer.h).
//
// Original path: not known (provisional). The unit runs from 0x55e9b0,
// behind SequenceItem's (game/campaign/sequenceitem.cpp): the constructor,
// the deleting destructor (0x55ea60, the compiler's), the lambda's
// std::function members (0x55eb30 to 0x55eb60), playNext and start.

#include "game/campaign/sequencer.h"

#include <utility>

// 0x55e9b0
Sequencer::Sequencer(const std::vector<ref_ptr<SequenceItem> > &items, std::shared_ptr<void> keep)
    : m_items(items), m_keep(std::move(keep))
{
}

// 0x55eb70, 0x55eb50 (lambda)
void Sequencer::playNext()
{
    if (m_index >= m_items.size()) {
        std::function<void()> onDone = m_onDone;
        onDone();
        return;
    }
    m_items[m_index].pointer->play(
        [this] {
            m_index++;
            playNext();
        },
        m_keep);
}

// 0x55eca0
void Sequencer::start(std::function<void()> onDone)
{
    m_onDone = onDone;
    m_index = 0;
    playNext();
}

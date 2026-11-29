// aftermathsequenceitem.cpp: see aftermathsequenceitem.h.

#include "game/campaign/aftermathsequenceitem.h"

#include "engine/ui/screenstack.h"
#include "game/ui/aftermathscreen.h"
#include "keptoutofline.h"

// 0x5439d0
AftermathSequenceItem::AftermathSequenceItem(const String &text) : m_text(text)
{
}

// 0x543ad0
void AftermathSequenceItem::play(std::function<void()> onDone, std::shared_ptr<void> keep)
{
    g_screenStack->push(new AftermathScreen(*this, onDone));
}

// 0x543a60 (deleting)
KEPT_OUT_OF_LINE_CALLED(AftermathSequenceItem::~AftermathSequenceItem);

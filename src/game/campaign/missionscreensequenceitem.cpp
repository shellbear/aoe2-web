// missionscreensequenceitem.cpp: the step of a campaign's sequence that shows
// a scenario's mission (missionscreensequenceitem.h).
//
// Original path: not known (provisional). The unit runs from 0x550330 to
// MovieSequenceItem's file, behind ForgottenSlideShow's (0x550250).

#include "game/campaign/missionscreensequenceitem.h"

#include "engine/ui/screenstack.h"
#include "game/campaign/tribescenario.h"
#include "game/ui/missionscreen.h"

// 0x550330
MissionScreenSequenceItem::MissionScreenSequenceItem(ref_ptr<TribeScenario> scenario) : m_scenario(scenario)
{
}

// 0x550460
void MissionScreenSequenceItem::play(std::function<void()> onDone, std::shared_ptr<void> keep)
{
    g_screenStack->push(new MissionScreen(this, m_scenario, onDone));
}

// missionscreensequenceitem.h: the step of a campaign's sequence that shows a
// scenario's mission (MissionScreenSequenceItem, by RTTI, derived from
// SequenceItem; 0x1c bytes).
//
// Original path: not known; game/campaign/missionscreensequenceitem.h is
// provisional, after the class. Its deleting destructor (0x5503e0) is the
// compiler's.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/strings/strings.h"
#include "game/campaign/sequenceitem.h"

class TribeScenario;
class DibPicture;

class MissionScreenSequenceItem : public SequenceItem {
public:
    // 0x550330: the step of a scenario.
    MissionScreenSequenceItem(ref_ptr<TribeScenario> scenario);
    // 0x550460: opens the mission screen of the scenario, which calls onDone
    // when it is left.
    void play(std::function<void()> onDone, std::shared_ptr<void> keep) override;

    String unk_0x8;                 // +0x8, empty from the constructor
    // The mission picture the screen draws (none from the constructor; the
    // screen takes its scenario's when that has one).
    DibPicture *m_picture;         // +0x14
    ref_ptr<TribeScenario> m_scenario; // +0x18
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MissionScreenSequenceItem, m_scenario) == 0x18, "");
static_assert(sizeof(MissionScreenSequenceItem) == 0x1c, "");
#endif

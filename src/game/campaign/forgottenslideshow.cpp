// forgottenslideshow.cpp: see forgottenslideshow.h. The unit lies in front of
// MissionScreenSequenceItem's code (0x5501d0, 0x550250).

#include "game/campaign/forgottenslideshow.h"

#include "engine/ui/screenstack.h"
#include "game/ui/forgottenslideshowscreen.h"

// 0x5501d0
ForgottenSlideShow::ForgottenSlideShow(int campaign, int scenario, bool beginning)
    : m_beginning(beginning), m_campaign(campaign), m_scenario(scenario)
{
}

// 0x550250
// Same 0.90 (the temporary for the screen's reference to the function).
void ForgottenSlideShow::play(std::function<void()> onDone, std::shared_ptr<void> keep)
{
    g_screenStack->push(new ForgottenSlideShowScreen(*this, onDone));
}

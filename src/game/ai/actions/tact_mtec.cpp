// tact_mtec.cpp: TRIBE_Action_Make_Tech (tribeactions.h; the file's name is
// provisional, after tact_mob.cpp's). Reconstructed but for the save (slot
// 5, 0x4c4c00: deferred).

#include "game/ai/actions/tribeactions.h"

#include <unordered_map>

#include "actn_obj.h"
#include "engine/core/refcounted.h"
#include "engine/ui/looks.h"
#include "engine/ui/progressbardrawable.h"
#include "engine/ui/rectborder.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/basegame.h"
#include "game/dlc/dlccampaign.h"
#include "game/game.h"
#include "game/baseworld.h"
#include "game/campaign/scenarioserver.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "keptoutofline.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "stat_obj.h"
#include "techtree.h"
#include "engine/serialize/stream.h"
#include "Decomp/Placeholders.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4c4440
TRIBE_Action_Make_Tech::TRIBE_Action_Make_Tech(RGE_Static_Object *building, short tech, int unk)
    : RGE_Action(building, 1)
{
    unk_0x44 = unk;
    m_actionType = 0x67;
    m_tech = tech;
}

// 0x4c44c0
TRIBE_Action_Make_Tech::TRIBE_Action_Make_Tech(Result *result, Stream *stream, RGE_Static_Object *building)
    : RGE_Action(result, stream, building, 1)
{
    if (*result) {
        m_actionType = 0x67;
        *result = stream->Read(&m_tech, 2);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x44, 4);
    }
}

// 0x4c4620, 0x4c4790 (deleting)
TRIBE_Action_Make_Tech::~TRIBE_Action_Make_Tech()
{
    clearAgeProgress();
    if (m_state != 1 && g_game->world->m_gameState == 0) {
        static_cast<WorldPlayer *>(m_object->m_owner)->m_techTree->cancelResearch(m_tech, 1);
        g_game->notify(0x65, m_object->m_owner->m_index, m_tech, 0, 0);
        static_cast<WorldPlayer *>(m_object->m_owner)->researchTechRefused(m_tech, m_object->m_id, -1, unk_0x44);
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x26c, 0, 0);
    }
}

// 0x4c4710 (deleting)
// ui::ProgressBarDrawable's scalar deleting destructor, the compiler's
// (implicit: its border let go), which this file's code made first.
KEPT_OUT_OF_LINE_CALLED(ui::ProgressBarDrawable::~ProgressBarDrawable);

// 0x4c47c0
// 0.927 with the next age's text set in each case (lever u;
// the executable pushes each case's text and shares one call, with no test
// of a -1), where this build keeps three calls (two attempts).
// 0.922 (the tech's type, time and modifier read
// into int locals: the executable sign-extends the short fields at their
// loads): the calls and stores follow the executable's; it keeps the
// temporary counted pointer's destruction under a flag and lays its frame
// out otherwise.
void TRIBE_Action_Make_Tech::showAgeProgress()
{
    PlayerTechTree *tree = static_cast<WorldPlayer *>(m_object->m_owner)->m_techTree;
    int type = tree->m_worldTree->m_techs[m_tech].m_type;
    if ((unsigned short)(m_tech - 101) <= 3)
        type = 2;
    if (!(type & 2) || !m_object->m_owner->isViewedPlayer() || g_gameScreen == NULL)
        return;
    TextPanel *panel = g_gameScreen->m_agePanel;
    tree = static_cast<WorldPlayer *>(m_object->m_owner)->m_techTree;
    float progress = tree->m_techs[m_tech].m_progress;
    int time = tree->m_worldTree->m_techs[m_tech].m_researchTime;
    int modifier = tree->m_techs[m_tech].m_timeModifier;
    ui::ProgressBarDrawable *bar =
        dynamic_cast<ui::ProgressBarDrawable *>(ref_ptr<ui::Drawable>(panel->m_look.m_enabledBackground).pointer);
    if (bar == NULL) {
        switch ((int)g_game->getViewedPlayer()->m_attributes[6]) {
        case 0:
            panel->set_text(0x106a);
            break;
        case 1:
            panel->set_text(0x106b);
            break;
        case 2:
        case 3:
            panel->set_text(0x106c);
            break;
        }
        bar = new ui::ProgressBarDrawable();
        bar->m_insets = ui::Rect(4, 4, 1, 2);
        bar->m_border = new ui::RectBorder(ColorPreset::Get(ColorPreset::Black), 1);
        panel->m_look.SetBackground(bar);
    }
    bar->m_fraction = progress / (float)(time + modifier);
}

// 0x4c4a80
void TRIBE_Action_Make_Tech::clearAgeProgress()
{
    int type = 0;
    PlayerTechTree *tree = static_cast<WorldPlayer *>(m_object->m_owner)->m_techTree;
    if (tree != NULL)
        type = tree->m_worldTree->m_techs[m_tech].m_type;
    if ((unsigned short)(m_tech - 101) <= 3)
        type = 2;
    if ((type & 2) && m_object->m_owner->isViewedPlayer() && g_gameScreen != NULL) {
        TextPanel *panel = g_gameScreen->m_agePanel;
        g_gameScreen->refreshAgePanel();
        panel->m_look.SetBackground(ui::g_nullDrawable.pointer);
        panel->m_look.SetBorder(ui::g_nullBorder.pointer);
    }
}

// 0x4c4b10
void TRIBE_Action_Make_Tech::onMadeFirst(unsigned char start)
{
    if (!start || m_tech < 0)
        return;
    short reason;
    if (static_cast<WorldPlayer *>(m_object->m_owner)->m_techTree->startResearch(m_tech, 1, &reason,
                                                                                  m_object->m_master->m_id)
        == 1) {
        setState(6);
    } else {
        static_cast<WorldPlayer *>(m_object->m_owner)->researchTechRefused(reason, m_tech, m_object->m_id, unk_0x44);
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x26c, 0, 0);
        setState(1);
    }
}

// 0x4c4bb0
void TRIBE_Action_Make_Tech::getProgress(short *tech, short *percent, int unused1, int unused2)
{
    *tech = m_tech;
    if (m_state == 1) {
        *percent = 100;
        return;
    }
    *percent = static_cast<WorldPlayer *>(m_object->m_owner)->m_techTree->getResearchPercent(m_tech);
}

// 0x4c4c00
// The action's, then the technology and +0x44.
Result TRIBE_Action_Make_Tech::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_tech, 2));
    RESULT_CHECK(stream->Write(&unk_0x44, 4));
    return Result("", 0);
}

// 0x4c4e20
int TRIBE_Action_Make_Tech::stop()
{
    setState(1);
    static_cast<WorldPlayer *>(m_object->m_owner)->m_techTree->cancelResearch(m_tech, 1);
    g_game->notify(0x65, m_object->m_owner->m_index, m_tech, 0, 0);
    static_cast<WorldPlayer *>(m_object->m_owner)->researchTechRefused(m_tech, m_object->m_id, -1, unk_0x44);
    m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x26c, 0, 0);
    clearAgeProgress();
    return 1;
}

// 0x4c4eb0
// The scenario's flag 0 (true without one) keeps the handicap of the two
// hardest levels, as TRIBE_Action_Make_Obj's update.
// 0.915: the calls, the tests and the stores follow the executable's, in
// its order; the frame's slots differ and the scenario's flag is kept in a
// register (as in TRIBE_Action_Make_Obj's, 0.913; two forms tried).
char TRIBE_Action_Make_Tech::update()
{
    ref_ptr<DlcCampaignScenario> rules = m_object->m_owner->m_world->getScenarioRules();
    bool hardHandicap = true;
    if (rules.pointer != NULL) {
        const std::unordered_map<DlcCampaignGroupFlag, bool> &flags = rules.pointer->m_campaign->m_group->m_flags.m_values;
        std::unordered_map<DlcCampaignGroupFlag, bool>::const_iterator found = flags.find(static_cast<DlcCampaignGroupFlag>(0));
        hardHandicap = found == flags.end() ? hardHandicap : found->second;
    }
    char done = 0;
    switch (m_state) {
    case 1:
        done = 1;
        break;
    case 6: {
        float step;
        if (g_game->instant_work != 0) {
            step = 1000.0f;
        } else {
            step = m_object->m_owner->m_world->m_worldTimeDeltaSeconds
                   * static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_workRate;
            if (m_object->m_owner->isComputer()) {
                int level = m_object->m_owner->m_world->getGameOptions()->getDifficulty().pointer->m_id;
                if (hardHandicap && level == 1)
                    step = step * 0.95f;
                else if (hardHandicap && level == 2)
                    step = step * 0.875f;
                else if (level == 3)
                    step = step * 0.75f;
                else if (level == 4)
                    step = step * 0.5f;
            }
            showAgeProgress();
        }
        if (!static_cast<WorldPlayer *>(m_object->m_owner)->m_techTree->advanceResearch(m_tech, step)) {
            setState(1);
            g_game->notify(100, m_object->m_owner->m_index, m_tech, m_object->m_id, 0);
            clearAgeProgress();
            static_cast<WorldPlayer *>(m_object->m_owner)->researchDone(m_tech, m_object->m_id, unk_0x44);
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x26c, 0, 0);
            done = 1;
        }
        break;
    }
    }
    return done;
}

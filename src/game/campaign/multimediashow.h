// multimediashow.h: the old campaigns' shows of pictures, text and sound
// (MultiMediaShow, by RTTI, a SequenceItem; 0x78 bytes), played by a
// MultiMediaScreen.
//
// Original path: not known; game/campaign/multimediashow.h is provisional. The
// class name is from RTTI; the member names are ours. Its code lies from 0x550c50
// to 0x551d80, behind MovieSequenceItem's. Each of its files is looked for by
// its name in the campaigns' media; two have a number of the game's resources
// besides, used when there is no such file.

#pragma once

#include <stddef.h>

#include "engine/filesystem/filepath.h"
#include "engine/resource/resourcename.h"
#include "engine/strings/strings.h"
#include "game/campaign/sequenceitem.h"

class DlcCampaignScenario;
class MultiMediaShow;

class MultiMediaShow : public SequenceItem {
public:
    // Every file empty (0x550c50).
    MultiMediaShow();
    ~MultiMediaShow() override;                             // 0x550dd0 (deleting; the compiler's)

    // Opens a MultiMediaScreen of the show, which calls onDone when it ends.
    void play(std::function<void()> onDone, std::shared_ptr<void> keep) override;   // 0x551d80

    ResourceName m_script;          // +0x8, "<name>.mm"
    ResourceName m_pictures;        // +0x20, "<name>.slp"
    FilePath m_panel;               // +0x38, "<name>.sin", a campaign's "backgrd<number>"
    FilePath m_palette;             // +0x48, a campaign's "backgrd<number>.pal"
    FilePath m_blend;               // +0x58, "<name>.bln", a campaign's "cam<number>.bln"
    FilePath m_background;          // +0x68, a campaign's "backgrd<number>"
};

// 0x551960: the show of a name. 0x550ed0: the show of a campaign's scenario's
// beginning or end ("%s%ds%d_%s.mm", beg or end), none for a campaign without
// shows.
ref_ptr<MultiMediaShow> createNamedMultiMediaShow(const String &name);
ref_ptr<SequenceItem> createNumberedMultiMediaShow(DlcCampaignScenario *scenario, bool beginning);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MultiMediaShow, m_script) == 0x8, "");
static_assert(offsetof(MultiMediaShow, m_pictures) == 0x20, "");
static_assert(offsetof(MultiMediaShow, m_panel) == 0x38, "");
static_assert(offsetof(MultiMediaShow, m_palette) == 0x48, "");
static_assert(offsetof(MultiMediaShow, m_blend) == 0x58, "");
static_assert(offsetof(MultiMediaShow, m_background) == 0x68, "");
static_assert(sizeof(MultiMediaShow) == 0x78, "");
#endif

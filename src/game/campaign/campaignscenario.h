// campaignscenario.h: a scenario of a campaign's file (CampaignScenario, by
// RTTI): where its data lies in the file, its name and the name of its
// scenario file. A campaign (game/campaign/campaign.h) reads its file's list
// of them after the header.
//
// Original path: not known; game/campaign/campaignscenario.cpp is
// provisional (campaignscenario.cpp says where the file lies). The class name
// is from RTTI; mSize, mOffset and oldStructPadding are the Definitive
// Edition's (the texts of the checked reads); the other names are ours.
// Partly reconstructed: the constructor, the reading and the writing.

#pragma once

#include <stddef.h>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class Campaign;

// The versions of a campaign's file, its first four bytes ("1.00" and
// "2.00", as an int). Static data of this header, not constants: each file
// that includes it has its copy and loads it (0xaad4e4 and 0xaad4e8 are
// game/campaign/campaign.cpp's, 0xaad4ec and 0xaad4f0 campaignscenario.cpp's).
static int CAMPAIGN_FILE_VERSION_1_00 = 0x30302e31;
static int CAMPAIGN_FILE_VERSION_2_00 = 0x30302e32;

// 0x30 bytes. The destructor is the compiler's (0x54ba60 deleting, in
// game/campaign/campaign.cpp's span, which makes them).
class CampaignScenario : public RefCounted {
public:
    // The scenario of an index in a campaign (in game/campaign/campaign.cpp's
    // span, which makes them).
    CampaignScenario(Campaign *campaign, int index);                // 0x54b5a0

    // Reads the scenario's entry in its campaign's file: the place of its
    // data, then its names, in fixed buffers of 255 bytes and two bytes of
    // padding after them in a file of version 1.00, as Strings in 2.00.
    Result read(int fileVersion, Stream *stream);                   // 0x54fc70
    // And written, as version 2.00 keeps it (the campaign editor's save).
    Result write(Stream *stream);                                   // 0x54ff80

    int m_size;                 // +0x8, "mSize", of its data in the file
    int m_offset;               // +0xc, "mOffset", where its data starts
    String m_name;              // +0x10
    String m_fileName;          // +0x1c, the scenario file's name
    Campaign *m_campaign;       // +0x28
    int m_index;                // +0x2c, in the campaign
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CampaignScenario, m_size) == 0x8, "");
static_assert(offsetof(CampaignScenario, m_offset) == 0xc, "");
static_assert(offsetof(CampaignScenario, m_name) == 0x10, "");
static_assert(offsetof(CampaignScenario, m_fileName) == 0x1c, "");
static_assert(offsetof(CampaignScenario, m_campaign) == 0x28, "");
static_assert(offsetof(CampaignScenario, m_index) == 0x2c, "");
static_assert(sizeof(CampaignScenario) == 0x30, "");
#endif

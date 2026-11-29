// campaignfile.h: the kind of file of campaigns and its extensions: ".cpn",
// ".cpx", ".cpx2" and ".aoe2campaign" (the default one), all in CAMPAIGN.
//
// Original path: game/filetypes/scenario/campaignfile.cpp (the Definitive
// Edition's binary passes Game/FileTypes/Scenario/CampaignFile.cpp). The
// class names are from RTTI. The extensions' constructors are inline: the
// kind's constructor expands them. Partly reconstructed (campaignfile.cpp).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/filetypes/gamefileextension.h"
#include "game/filetypes/gamefiletype.h"

class Campaign;
class DlcPackage;
class UniqueFile;

// The info of a campaign of the player's own: a file's, and the campaign read
// from it (0x58 bytes; the virtual table 0x9ca610, the constructor 0x5e8440,
// inline: the destructor is the compiler's).
class CampaignFileInfo : public GameFileInfo {
public:
    CampaignFileInfo(std::vector<ref_ptr<DlcPackage>> packages, FilePath path, ref_ptr<GameFileExtension> extension,
                     TFileDetails details, ref_ptr<Campaign> campaign);  // 0x5e8440

    ref_ptr<Campaign> m_campaign;                                   // +0x50
};

class CampaignFileExtension : public GameFileExtension {
public:
    CampaignFileExtension(GameFileType *type, String extension, LocalizedString description);  // 0x5e8340

    Result readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info) override;          // slot 2, 0x5e9380
    // The game's data packages a campaign of this extension needs, for a
    // file that does not list them (game/campaign/campaign.cpp).
    virtual Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) = 0;    // slot 5
};

class CampaignFileExtension_Cpn : public CampaignFileExtension {
public:
    CampaignFileExtension_Cpn(GameFileType *type) : CampaignFileExtension(type, ".cpn", s_description) {}
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;   // 0x5e9840

    static const LocalizedString s_description;                     // 0xaadb1c
};

class CampaignFileExtension_Cpx : public CampaignFileExtension {
public:
    CampaignFileExtension_Cpx(GameFileType *type) : CampaignFileExtension(type, ".cpx", s_description) {}
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;   // 0x5e9a70

    static const LocalizedString s_description;                     // 0xaadb30
};

class CampaignFileExtension_Cpx2 : public CampaignFileExtension {
public:
    CampaignFileExtension_Cpx2(GameFileType *type) : CampaignFileExtension(type, ".cpx2", s_description) {}
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;   // 0x5e9940

    static const LocalizedString s_description;                     // 0xaadb44
};

// The unified campaign: its dependencies are in the file.
class CampaignFileExtension_Aoe2Campaign : public CampaignFileExtension {
public:
    CampaignFileExtension_Aoe2Campaign(GameFileType *type)
        : CampaignFileExtension(type, ".aoe2campaign", s_description)
    {
    }
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;   // 0x5e97d0

    static const LocalizedString s_description;                     // 0xaadb58
};

class CampaignFileType : public GameFileType {
public:
    // Makes its four extensions. (The deleting destructor, 0x5e8bc0, is the
    // compiler's.)
    CampaignFileType();                                             // 0x5e8630

    std::vector<ref_ptr<GameFileInfo>> findFiles(int unk) override; // slot 2, 0x5e9260
    // The packages a campaign's file needs (0x5e9ea0), and the campaign
    // read from its file (0x5e9bc0); `this` is not read. They take the
    // file's path (findCustomCampaigns makes a path alone for them).
    Result readCampaignPackages(const FilePath &path, std::vector<ref_ptr<DlcPackage>> *packages);
    Result readCampaign(const FilePath &path, ref_ptr<Campaign> *campaign);
    // 0x5e8c30: the campaigns of the player's own: of each extension, the
    // files whose packages are at least of a subscription state, read.
    std::vector<ref_ptr<GameFileInfo>> findCustomCampaigns(int minimum);

    std::vector<ref_ptr<RefCounted>> unk_0x34;  // +0x34, not known yet
};

// The kind (0xaf2738), made by Engine::create.
extern ref_ptr<CampaignFileType> g_campaignFileType;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CampaignFileInfo, m_campaign) == 0x50, "");
static_assert(sizeof(CampaignFileInfo) == 0x58, "");
static_assert(sizeof(CampaignFileExtension) == 0x40, "");
static_assert(offsetof(CampaignFileType, unk_0x34) == 0x34, "");
static_assert(sizeof(CampaignFileType) == 0x40, "");
#endif

// randommapfileextension.h: the extensions of random map scripts: ".rms",
// ".rms2" (which needs the expansions' data), ".def" and ".inc" (the
// scripts' include files).
//
// Original path: game/filetypes/randommap/randommapfileextension.cpp (the
// Definitive Edition's binary passes Game/FileTypes/RandomMap/
// RandomMapFileExtension.cpp). The class names are from RTTI. Partly
// reconstructed (randommapfileextension.cpp).

#pragma once

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/filetypes/gamefileextension.h"

class GameFileType;

// An extension whose files are in RANDOM_MAP_SCRIPTS.
class RmsExtension : public GameFileExtension {
public:
    RmsExtension(GameFileType *type, String extension, LocalizedString description);   // 0x5e2a70

    Result readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info) override;                                    // slot 2, 0x5e3230
    // The game's data packages a file of this extension needs.
    virtual Result getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) = 0;   // slot 5
};

class RmsExtension_Def : public RmsExtension {
public:
    RmsExtension_Def(GameFileType *type);                                                    // 0x5e2b70
    Result getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;   // 0x5e3060
};

class RmsExtension_Inc : public RmsExtension {
public:
    RmsExtension_Inc(GameFileType *type);                                                    // 0x5e2c40
    Result getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;   // 0x5e3060
};

class RmsExtension_Rms2 : public RmsExtension {
public:
    RmsExtension_Rms2(GameFileType *type);                                                   // 0x5e2d10
    Result getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;   // 0x5e3100
};

class RmsExtension_Rms : public RmsExtension {
public:
    RmsExtension_Rms(GameFileType *type);                                                    // 0x5e2de0
    Result getDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;   // 0x5e3060
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RmsExtension) == 0x40, "");
static_assert(sizeof(RmsExtension_Rms) == 0x40, "");
#endif

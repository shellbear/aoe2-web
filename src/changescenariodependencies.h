// changescenariodependencies.h: the developers' tool that writes a scenario
// again with other packages it needs (ChangeScenarioDependencies, by RTTI;
// vtable 0x9dee18, 4 slots), which the scenario editor's list's "Modify
// Scenario Dependencies" runs through the tool manager on the file chosen.
//
// Original path: not known; changescenariodependencies.h is provisional. Its
// code (0x7769d0 to 0x777750 or so, beside the other tools') lies outside
// the code decomp/scope.tsv puts in scope: the developers' tools are
// replaced (docs/reconstruction.md), and platform/web/subsystems.cpp defines
// what the browser does with it (nothing). The member names are ours.

#pragma once

#include <stddef.h>

#include <string>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "game/filetypes/fileupgrade.h"
#include "game/settings/gameoptions.h"

class ChangeScenarioDependencies : public ToolTask {
public:
    // The scenario's path and the packages it is to need (0x7769d0).
    ChangeScenarioDependencies(const FilePath &path, ref_ptr<DlcOptions> dlcOptions);
    // The destructor is the compiler's: the menu's lambda keeps one on its
    // stack and expands it. Slot 1 is the deleting destructor (0x776ef0).
    // Slot 2 (0x777630): the scenario read, given the packages, and written
    // again.
    bool run(const ToolTaskOptions &options) override;
    // Slot 3 (0x7771e0).
    std::string getName() const override;

    FilePath m_path;                    // +0x8
    ref_ptr<DlcOptions> m_dlcOptions;   // +0x18
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ChangeScenarioDependencies, m_path) == 0x8, "");
static_assert(offsetof(ChangeScenarioDependencies, m_dlcOptions) == 0x18, "");
static_assert(sizeof(ChangeScenarioDependencies) == 0x1c, "");
#endif

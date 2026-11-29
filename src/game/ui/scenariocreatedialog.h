// scenariocreatedialog.h: the dialog that makes a new scenario
// (ScenarioCreateDialog, by RTTI; vtable 0x9d8a60, 60 slots): the scenario
// editor's "Create Scenario". It shows a form of the scenario's options, the
// data set, the packages of the data set and the start mode, which it reads
// from the player's profile's options and writes back to them; its OK
// saves the profile and runs the function it was given (Game's lambda opens
// the editor on an empty map).
//
// Original path: not known; game/ui/scenariocreatedialog.h is provisional.
// Its functions lie in game/ui/scenariocreatedialog.cpp (0x6fe630 to
// 0x6ffdc0). The names of its members and methods are ours.

#pragma once

#include <stddef.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "engine/reflect/pending.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/formfield.h"
#include "engine/ui/textpanel.h"

class DlcPackage;
class GameDataSet;
class ScenarioCreateOptions;

class ScenarioCreateDialog : public DialogPanel {
public:
    // The dialog in a parent, 0x253 by 0x224, set up from "dlg_main_popup"
    // (50017), for the options of a new scenario, and the function its OK
    // runs once it is gone.
    ScenarioCreateDialog(Panel *parent, const ref_ptr<ScenarioCreateOptions> &options,
                         const std::function<void()> &created);                  // 0x6fe630
    ~ScenarioCreateDialog() override;                                            // 0x6fe790 (0x6fe940 deleting)

    // The choices put into the options: the start mode, the data set and
    // the packages whose boxes are ticked.
    void applyChoices();                                                          // 0x6fe970
    // The options made valid, then shown: the data set's line and the start
    // mode's.
    void showOptions();                                                           // 0x6feb80
    // Cancel: the dialog deleted (a jump to close).
    void cancel();                                                                // 0x6febe0
    // A data set chosen: when it is installed, the options take it without
    // packages and the form is made again; else the Steam store's question,
    // and the options' data set chosen again.
    void selectDataSet(GameDataSet *dataSet);                                     // 0x6febf0
    // OK: the choices kept, the profile saved, the dialog deleted, then the
    // function it was given run.
    void ok();                                                                    // 0x6feda0
    // Makes the form: its title, the data sets the player has, the packages
    // of the options' data set (the base game's ticked and fixed, those not
    // installed off and fixed), the start modes, the description, OK and
    // Cancel.
    void layout();                                                                // 0x6feeb0
    // Deletes the dialog (the linker folded the code with other files'
    // `delete this`, at 0x5c79a0).
    void close();

    ref_ptr<ScenarioCreateOptions> m_options;                   // +0x248, the profile's
    std::function<void()> m_created;                            // +0x250
    std::unique_ptr<TextPanel> m_title;                         // +0x278
    ref_ptr<ui::FormFieldDropDown> m_dataSetField;              // +0x27c
    ref_ptr<ui::FormFieldDropDown> m_startModeField;            // +0x280
    std::unique_ptr<TextPanel> m_description;                   // +0x284
    std::unique_ptr<ButtonPanel> m_okButton;                    // +0x288
    std::unique_ptr<ButtonPanel> m_cancelButton;                // +0x28c
    // The packages of the data set and the box of each.
    std::vector<std::pair<ref_ptr<DlcPackage>, ref_ptr<ui::FormFieldButton>>> m_packages; // +0x290
    ref_ptr<ui::Form> m_form;                                   // +0x29c
};

// The scenario editor's screen opened on a scenario the player picks
// (the main menu's "Edit Scenario" and the editor's Open): a load screen of
// the scenarios whose choice opens the editor on it (Game::openScenarioEditor),
// showing a failure in a message (0x6ffdc0). The panel the choice deletes
// (the editor's screen; 0 from the main menu) comes as a number.
void FUN_006ffdc0(int parent);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScenarioCreateDialog, m_options) == 0x248, "");
static_assert(offsetof(ScenarioCreateDialog, m_created) == 0x250, "");
static_assert(offsetof(ScenarioCreateDialog, m_title) == 0x278, "");
static_assert(offsetof(ScenarioCreateDialog, m_dataSetField) == 0x27c, "");
static_assert(offsetof(ScenarioCreateDialog, m_startModeField) == 0x280, "");
static_assert(offsetof(ScenarioCreateDialog, m_description) == 0x284, "");
static_assert(offsetof(ScenarioCreateDialog, m_okButton) == 0x288, "");
static_assert(offsetof(ScenarioCreateDialog, m_cancelButton) == 0x28c, "");
static_assert(offsetof(ScenarioCreateDialog, m_packages) == 0x290, "");
static_assert(offsetof(ScenarioCreateDialog, m_form) == 0x29c, "");
static_assert(sizeof(ScenarioCreateDialog) == 0x2a0, "");
#endif

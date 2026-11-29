// scenariocreatedialog.cpp: the dialog that makes a new scenario
// (ScenarioCreateDialog, scenariocreatedialog.h).
//
// Original path: not known; game/ui/scenariocreatedialog.cpp is provisional.
// The file runs from 0x6fe630 (the constructor) to 0x6ffdc0 (the editor's
// Open) and the vector instances behind it. Its texts are the static
// initialisers 458 and 459 (0x423eb0, 0x423e50) and the keys around them.
//
// In the file but not written here, as the compiler or the templates make
// them:
//   0x6fe3e0               std::vector<std::pair<ref_ptr<DlcPackage>,
//                          ref_ptr<ui::FormFieldButton>>>'s _Emplace_reallocate
//   0x6fe8d0               ui::Form's deleting destructor (formfield.h)
//   0x6fe940               the dialog's deleting destructor
//   0x6ffb90 to 0x6ffdb0   the std::function members of the lambdas (_Copy,
//                          _Do_call, _Target_type), but 0x6ffc80, the load
//                          screen's lambda's _Do_call, written at 0x6ffdc0's
//                          annotation
//   0x6fffd0, 0x700170     instances of std::vector's templates

#include "game/ui/scenariocreatedialog.h"

#include "Decomp/Placeholders.h"

#include <stddef.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "engine/strings/formatargument.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/formfield.h"
#include "engine/ui/textpanel.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "game/settings/gameoptions.h"
#include "game/settings/playerprofile.h"
#include "game/ui/steamstoreprompt.h"
#include "engine/result.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/styledpanel.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/game.h"
#include "game/ui/filescreen.h"

// At 0xaae374: the dialog's name.
const char *s_scenarioCreateDialogName = "ScenarioCreateDialog";
// At 0xaae378 and 0xaae37c: the keys of the data set's label and of the
// title.
const char *s_dataSetLabelKey = "IDS_GAME_DATA_SET_LABEL";
const char *s_scenarioOptionsTitleKey = "IDS_SCENARIO_OPTIONS_DIALOG_TITLE";
// 0x423eb0 (static initialiser 458)
// At 0xaae380, in front of the start modes' keys (0xaae394 to 0xaae3a0).
static LocalizedString s_descriptionText("IDS_SCENARIO_CREATE_DIALOG_DESCRIPTION");
// At 0xaae394 to 0xaae3a0: the start mode's label and its three modes.
const char *s_startModeLabelKey = "IDS_SCENARIO_START_MODE_LABEL";
const char *s_startModeNormalKey = "IDS_SCENARIO_START_MODE_NORMAL";
const char *s_startModeTestAllUnitsKey = "IDS_SCENARIO_START_MODE_TEST_ALL_UNITS";
const char *s_startModeFillPaladinsKey = "IDS_SCENARIO_START_MODE_FILL_PALADINS";
// 0x423e50 (static initialiser 459)
// At 0xaae3a4.
static LocalizedString s_requiredPackageText("IDS_REQUIRED_PACKAGE");

// The localized text of a key, or "". Inline.
static inline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// A text of the string tables, "" when there is none. Inline.
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a localized string: its text as it is, or the text of its
// number, or of its key ("" for none). Inline (the helper
// gamesetupscreen.cpp has).
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *key;
    if (text.m_id == -2) {
        key = text.m_keyOrText.cString();
        if (text.m_keyOrText.Length() == 0)
            return "";
    } else {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        key = DAT_00ada368;
    }
    const char *found = g_localization->GetString(key);
    return found != NULL ? found : "";
}

// 0x6fe630
ScenarioCreateDialog::ScenarioCreateDialog(Panel *parent, const ref_ptr<ScenarioCreateOptions> &options,
                                           const std::function<void()> &created)
    : DialogPanel(s_scenarioCreateDialogName, parent, ui::Position(0x253, 0x224)), m_options(options),
      m_created(created)
{
    setup("dlg_main_popup", 0xc361);
    layout();
}

// 0x6fe790
ScenarioCreateDialog::~ScenarioCreateDialog()
{
}

// 0x6fe970
// Compares at 0.87: the same calls, tests and stores in order; the
// difference is the frame's slots and where the loop keeps its bounds.
void ScenarioCreateDialog::applyChoices()
{
    m_options.pointer->mScenarioStartMode = m_startModeField.pointer->m_control.get()->GetChoiceValue();
    std::vector<ref_ptr<DlcPackage>> packages;
    for (std::pair<ref_ptr<DlcPackage>, ref_ptr<ui::FormFieldButton>> &entry : m_packages) {
        if (entry.second.pointer->m_control.get()->m_state != 0)
            packages.push_back(entry.first);
    }
    int id = m_dataSetField.pointer->m_control.get()->GetChoiceValue();
    ref_ptr<const GameDataSet> dataSet(g_dataSets.Find(id));
    ref_ptr<DlcOptions> dlcOptions(new DlcOptions(dataSet, packages));
    m_options.pointer->m_dlcOptions = dlcOptions;
}

// 0x6feb80
void ScenarioCreateDialog::showOptions()
{
    m_options.pointer->makeValid();
    m_dataSetField.pointer->m_control.get()->SetChoiceByValue(
        m_options.pointer->m_dlcOptions.pointer->m_dataSet.pointer->m_id);
    m_startModeField.pointer->m_control.get()->SetChoiceByValue(m_options.pointer->mScenarioStartMode);
}

// 0x6febe0
// Cancel: the dialog deleted.
void ScenarioCreateDialog::cancel()
{
    close();
}

// 0x6febf0
// TODO(decomp): the executable calls DlcOptions' constructor kept out of
// line (0x5ec180); it is inline in gameoptions.h.
void ScenarioCreateDialog::selectDataSet(GameDataSet *dataSet)
{
    SteamApp::SubscriptionState state = dataSet->GetSubscriptionState();
    if (state >= SteamApp::INSTALLED) {
        ref_ptr<DlcOptions> dlcOptions(
            new DlcOptions(ref_ptr<const GameDataSet>(dataSet), std::vector<ref_ptr<DlcPackage>>()));
        m_options.pointer->m_dlcOptions = dlcOptions;
        layout();
        return;
    }
    promptDataSetFromStore(this, state);
    m_dataSetField.pointer->m_control.get()->SetChoice(
        m_options.pointer->m_dlcOptions.pointer->m_dataSet.pointer->m_id);
}

// 0x6feda0
void ScenarioCreateDialog::ok()
{
    applyChoices();
    static_cast<void>(static_cast<bool>(m_options.pointer->save()));
    std::function<void()> created = m_created;
    close();
    created();
}

// 0x6feeb0, 0x6ffbf0 (lambda), 0x6ffc00 (lambda), 0x6ffc10 (lambda)
// The form in the dialog's text colours swapped (its labels in the second
// style): the title; the data sets the player has, each choosing itself;
// the packages of the options' data set, each a box with its icon (the
// base game's named as required, ticked and fixed; one not installed
// unticked and fixed; the others ticked when the options have them); the
// start modes (hidden); the description in two rows' height; OK and
// Cancel. Then the options shown.
// Compares at 0.83: the calls and their arguments are the executable's in
// order (0x6ffc00's tail jump to ok() is reported as a call difference);
// the executable zeroes the layout's 0x40 bytes before its constructor
// (formfield.h); the rest is the frame's slots (0x110 bytes against 0xf0).
// FormLayout::createDropDown
// returns its field by value and the members take it by the swapping move
// assignment, as the executable does at every caller; the frame's slots
// differ with it (layout only).
// FontSet's fill is std::array::fill in
// textpanel.h (the executable's count-down loop, which lifts the
// in-game dialogs' constructors); here the compiler expands
// FontSet(int) where the executable calls its out-of-line copy
// (0x472500): the inliner's choice, not the source.
void ScenarioCreateDialog::layout()
{
    set_use_bevels(true);
    std::swap(m_labelStyle, m_inverseLabelStyle);
    if (m_form.pointer != NULL)
        m_form.pointer->m_fields.RemoveAll();
    m_form = new ui::Form();
    ui::FormLayout layout(this, m_form.pointer);
    layout.set_rect(ui::Rect(0x1e, 0xf, m_rect.width - 0x73, m_rect.height - 0x4b));
    {
        std::unique_ptr<TextPanel> title = layout.createHeading(localizedString(s_scenarioOptionsTitleKey));
        m_title.swap(title);
    }
    m_dataSetField = layout.createDropDown(localizedString(s_dataSetLabelKey), NULL);

    std::vector<ref_ptr<GameDataSet>> dataSets = GameDataSet::GetSubscribed(1);
    for (ref_ptr<GameDataSet> &entry : dataSets) {
        GameDataSet *dataSet = entry.pointer;
        if (dataSet->GetSubscriptionState() != SteamApp::HIDDEN)
            m_dataSetField.pointer->AddLine(dataSet->GetDLCIcon(1, 0).pointer,
                                            localizedString(dataSet->m_description),
                                            [dataSet, this] { selectDataSet(dataSet); }, dataSet->m_id);
    }

    GameDataSet *dataSet = const_cast<GameDataSet *>(m_options.pointer->m_dlcOptions.pointer->m_dataSet.pointer);
    m_packages.clear();
    std::vector<ref_ptr<DlcPackage>> packages = dataSet->GetPackages(1);
    String required(" %s", FormatArgument(localizedText(s_requiredPackageText)));
    for (ref_ptr<DlcPackage> &entry : packages) {
        ref_ptr<DlcPackage> package = entry;
        int expansion = package.pointer->m_isExpansion;
        ref_ptr<ui::FormFieldButton> box =
            layout.createButton((localizedText(package.pointer->m_name) + (expansion == 0 ? String(required) : String()))
                                .cString(),
                            NULL, false, package.pointer->GetIcon(1, 0).pointer);
        if (expansion == 0) {
            ButtonPanel *button = box.pointer->m_control.get();
            button->set_state(button->m_stateCount - 1);
            box.pointer->set_enabled(false);
        } else if (package.pointer->GetSubscriptionState() != SteamApp::INSTALLED) {
            box.pointer->set_enabled(false);
            box.pointer->m_control.get()->set_state(0);
        } else {
            std::vector<ref_ptr<DlcPackage>> &chosen = m_options.pointer->m_dlcOptions.pointer->m_packages;
            std::vector<ref_ptr<DlcPackage>>::iterator found = chosen.begin();
            std::vector<ref_ptr<DlcPackage>>::iterator last = chosen.end();
            while (found != last && found->pointer != package.pointer)
                ++found;
            ButtonPanel *button = box.pointer->m_control.get();
            button->set_state(found != last ? button->m_stateCount - 1 : 0);
        }
        m_packages.push_back(std::make_pair(package, box));
    }

    m_startModeField = layout.createDropDown(localizedString(s_startModeLabelKey), NULL);
    m_startModeField.pointer->m_control.get()->AddLine(localizedString(s_startModeNormalKey), 0);
    m_startModeField.pointer->m_control.get()->AddLine(localizedString(s_startModeTestAllUnitsKey), 1);
    m_startModeField.pointer->m_control.get()->AddLine(localizedString(s_startModeFillPaladinsKey), 2);
    m_startModeField.pointer->set_visible(false);
    layout.next();

    m_description.reset(create_text(this, localizedText(s_descriptionText), 0x1e, layout.m_y, m_rect.width - 0x73,
                                    layout.m_rowHeight * 2, FontSetOf(11), true, false, true, -1, false));
    layout.createButtons(&m_okButton, localizedText(0x2413), &m_cancelButton,
                         localizedText(0xfa2));
    m_okButton->m_onClick = [this] { ok(); };
    m_cancelButton->m_onClick = [this] { cancel(); };
    set_use_bevels(false);
    std::swap(m_labelStyle, m_inverseLabelStyle);
    showOptions();
}

// Folded with other files' `delete this` at 0x5c79a0 (the identical code
// kept once), so it has no address of its own to compare.
void ScenarioCreateDialog::close()
{
    delete this;
}

// 0x6ffdc0, 0x6ffc80 (lambda), 0x44a090 (lambda)
// The editor's Open (and the main menu's Edit Scenario): the open screen of
// the scenarios pushed; a scenario chosen deletes the panel given (the
// editor's screen, none from the main menu) and opens the editor on it
// (Game::openScenarioEditor), a failure shown on the screen on top; Back does
// nothing more. The panel comes as a number (its callers' casts).
// 0.783: the calls, their arguments and the stores are the executable's;
// it makes the arguments' temporaries in another order (the two ref_ptrs,
// then the empty vector, then the two functions; this build the vector
// first), which renumbers the exception states and the flags of the
// temporaries the new-expression destroys, and it expands the vector's
// destruction where this build calls it.
void FUN_006ffdc0(int parent)
{
    g_screenStack->push(new OpenFileScreen(
        ref_ptr<GameFileType>(g_scenarioFileType.pointer), ref_ptr<const GameFileInfo>(),
        [parent](const ref_ptr<const GameFileInfo> &file, bool) {
            const GameFileInfo *info = file.pointer;
            if (reinterpret_cast<Panel *>(parent) != NULL)
                delete reinterpret_cast<Panel *>(parent);
            Result result = g_game->openScenarioEditor(info->m_path, 0, 0);
            if (!result)
                g_screenStack->getTop()->popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
        },
        [] {}, std::vector<ref_ptr<DlcPackage> >()));
}

// campaigneditorscreen.cpp: the campaign editor (CampaignEditorScreen, see
// campaigneditorscreen.h): its texts, the constructor (0x6a4260) and the
// methods.
//
// Original path: not known; game/ui/campaigneditorscreen.cpp is provisional,
// after the class, whose name is from RTTI. The names of everything here are
// ours. The unit runs from the std::functions' builders and the instances of
// templates it uses (0x6a38d0 to 0x6a4170, written by the compiler; DlcColumns's
// 0x6a4170 is written in filescreen.cpp), through the constructor (0x6a4260),
// the extraction's lambda (0x6a4c60), the destructor (0x6a4f70), the lambdas'
// _Copy, _Do_call and _Target_type (0x6a4fd0 to 0x6a5870, the compiler's),
// to the methods (0x6a5880 to 0x6a6e40). The lambdas' bodies are the methods
// they call; the two predicates (0x6a5450, 0x6a54d0) are written where they
// are made. Not written: the instance of TextPanel::Line::get_data for
// GameFileInfo that lies here (0x63dcd0, a template).

#include "game/ui/campaigneditorscreen.h"

#include <stddef.h>
#include <stdlib.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/core/strformat.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/formfield.h"
#include "engine/ui/labelpanel.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/textstyle.h"
#include "engine/ui/uicolor.h"
#include "game/campaign/campaign.h"
#include "game/campaign/campaignscenario.h"
#include "game/dlc/dlcpackage.h"
#include "game/filetypes/gamefileextension.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/scenario/campaignfile.h"
#include "game/filetypes/scenario/scenariofiletype.h"

// The interface's design width (0xaace8c, 1366), the content's width
// (0xaace9c, 1024) and the size of its buttons (0xaace7c and 0xaace80, 150
// by 30): data of the interface's files, which src/Decomp/Data.cpp defines.
extern int g_buttonWidth;
extern int g_buttonHeight;
extern int g_designWidth;
extern int DAT_00aace9c;

// A width scaled by a fraction (game/ui/filescreen.cpp).
int FUN_006a3b50(int value, int numerator, int denominator);

// 0x422b70 (static initialiser 428)
// The texts, in the order of the executable's data (0xaae098 to 0xaae0d4).
static LocalizedString s_existingCampaignText("IDS_CAMPAIGN_EDITOR_EXISTING_CAMPAIGN");
// 0x422bd0 (static initialiser 429)
// Read by 0x6a5c60.
static LocalizedString s_newCampaignText("IDS_CAMPAIGN_EDITOR_NEW_CAMPAIGN");
// 0x422c30 (static initialiser 430)
// Read by 0x6a6ad0.
static LocalizedString s_savedText("IDS_CAMPAIGN_EDITOR_s_WAS_SUCCESSFULLY_SAVED");

// The text of a number of the string tables, or "". Inline: the executable
// expands it at every use (as filescreen.cpp's copy).
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a localized string: its text as it is, or the text of its
// number, or of its key ("" for none). Inline (filescreen.cpp's helper).
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return StyledPanel::GetString(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *found = g_localization->GetString(text.m_keyOrText.cString());
    return found != NULL ? found : "";
}

// The same, a number's text made as localizedText(int) makes it: the
// variant the drop-down list's lines and the new name's number expand.
// Forced inline: the executable expands it in 0x6a5c60 too, where this
// build would call it.
static __forceinline const char *localizedKeyText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *key;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        key = DAT_00ada368;
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        key = text.m_keyOrText.cString();
    }
    const char *found = g_localization->GetString(key);
    return found != NULL ? found : "";
}

// A button's hot key, without Shift, Control or Alt (filescreen.cpp's).
static inline void setHotKey(ButtonPanel *button, int key)
{
    button->m_hotKey = key;
    button->m_hotKeyShift = 0;
    button->m_hotKeyControl = 0;
    button->m_hotKeyAlt = 0;
}

// What a list's or a drop-down list's function is set with: the lambda is
// made into a std::function and the member copies it (std::function's copy
// assignment, 0x4667c0; filescreen.cpp's helper).
template <class Function>
struct FunctionType {
    typedef Function type;
};
template <class Function>
static inline void setFunction(Function &member, const typename FunctionType<Function>::type &function)
{
    member = function;
}

// A line's data as a counted file's info. Forced inline: the executable
// expands it with its named result's flag (0x6a67d0).
static __forceinline ref_ptr<GameFileInfo> fileOfLine(TextPanel::Line *line)
{
    ref_ptr<GameFileInfo> file(static_cast<GameFileInfo *>(line->m_data.pointer));
    return file;
}

// 0x6a4260
//
// The title (11201) across the top, the file name's label (11202) and the
// campaigns' (the key's) side by side under it, each half the content wide,
// with the file name's input (its text 11210) and the campaigns' drop-down
// list under them; then the scenarios' label (11207) and list (300 high,
// the content wide), the campaign's label (11208) and list (five buttons
// high, a button narrower), and the buttons Add, Remove, Up, Down and Save
// down the campaign list's right, Back under them. The drop-down list's
// choice opens a campaign; the scenarios' list's double click adds one.
// Same 0.79 with the tab order as a braced list (the
// executable builds the vector from an initializer_list, with no array of
// its own and so no stack cookie; 0.64 otherwise): the texts, positions, creators and
// functions follow the executable's in order and the screen draws as the
// game's (checked in the browser); the rest is the frame (the executable
// packs the half width, the heights and the buttons' x into one slot, its
// frame 0x78 bytes against 0x9c here). Layout only.
CampaignEditorScreen::CampaignEditorScreen() : ScreenPanel(NULL), m_columns(NULL)
{
    m_changed = false;
    setup("scr4", 0xc386, 0);
    m_labelStyle = ui::TextStyle(ui::Color(g_uiColors[ColorPreset::Black]),
                                 ui::Color(g_uiColors[ColorPreset::White]), ui::TextStyle::Normal);
    int width = DAT_00aace9c - 200;
    int right = g_designWidth / 2 + 0x14;
    int half = width / 2 - 0x14;

    create_text(localizedText(0x2bc1), ui::Position(0x10f, 0x34), width);
    create_label(LocalizedString(0x2bc2), ui::Position(0x10f, 0x66), half);
    create_label(s_existingCampaignText, ui::Position(right, 0x66), half);
    m_campaigns = create_drop_down(ui::Position(right, 0x7e), half);
    setFunction(m_campaigns->m_onSelect, [this](int choice) { onCampaignChosen(choice); });
    m_nameInput = static_cast<EditPanel *>(create_input(ui::Position(0x10f, 0x7e), half));
    m_nameInput->setText(get_text(0x2bca));

    int y = m_nameInput->m_rect.height + 0x7e;
    y += create_label(LocalizedString(0x2bc7), ui::Position(0x10f, y), 200)->m_rect.height;
    m_scenarioList = create_list(ui::Rect(0x10f, y, width, 300));
    setFunction(m_scenarioList->m_onRelease, [this](int) { addScenario(); });
    m_columns.setUpColumns(m_scenarioList, 2);
    m_scenarioList->set_column(m_columns.getColumnCount(), FUN_006a3b50(width, 2, 3), "");
    create_auto_scrollbar(m_scenarioList);
    m_scenarioList->unk_0x194 = m_columns.getColumnCount();

    y += m_scenarioList->m_rect.height;
    y += create_label(LocalizedString(0x2bc8), ui::Position(0x10f, y), 200)->m_rect.height;
    int listWidth = width - g_buttonWidth;
    m_campaignList = create_list(ui::Rect(0x10f, y, listWidth, g_buttonHeight * 5));
    m_columns.setUpColumns(m_campaignList, 2);
    m_campaignList->set_column(m_columns.getColumnCount(), FUN_006a3b50(listWidth, 5, 8), "");
    create_auto_scrollbar(m_campaignList);
    m_campaignList->unk_0x194 = m_columns.getColumnCount();

    int x = m_campaignList->m_rect.x + m_campaignList->m_rect.width;
    int buttonY = m_campaignList->m_rect.y;
    ButtonPanel *add = create_button(LocalizedString(0x2bc5), ui::Position(x, buttonY), [this] { addScenario(); });
    buttonY += add->m_rect.height;
    ButtonPanel *remove =
        create_button(LocalizedString(0x2bc6), ui::Position(x, buttonY), [this] { removeScenario(); });
    buttonY += remove->m_rect.height;
    ButtonPanel *up = create_button(LocalizedString(0x2bd5), ui::Position(x, buttonY), [this] { moveScenarioUp(); });
    buttonY += up->m_rect.height;
    ButtonPanel *down =
        create_button(LocalizedString(0x2bd6), ui::Position(x, buttonY), [this] { moveScenarioDown(); });
    buttonY += down->m_rect.height;
    ButtonPanel *save = create_button(LocalizedString(0x2bc4), ui::Position(x, buttonY), [this] { saveCampaign(); });
    ButtonPanel *back = create_button(m_backText,
                                      ui::Position(listWidth / 2 + 0x10f, buttonY + g_buttonHeight + save->m_rect.height),
                                      [this] { onBackClicked(); });
    setHotKey(back, 0x1b);

    set_tab_order({m_campaigns, save, m_scenarioList, add, remove, m_campaignList, back});

    fillScenarioList();
    fillCampaignDropDown();
    m_changed = false;
}

// 0x6a4f70 is the vtable's slot 0, the deleting destructor; the destructor
// itself is the compiler's (ScreenPanel's, 0x489dc0).
CampaignEditorScreen::~CampaignEditorScreen() = default;

// 0x6a5880
void CampaignEditorScreen::addScenario()
{
    int index = m_scenarioList->get_selection();
    if (index == -1)
        return;
    ref_ptr<GameFileInfo> file(static_cast<GameFileInfo *>(m_scenarioList->get_line(index)->m_data.pointer));
    m_scenarioList->remove_line(index);
    addScenarioLine(m_campaignList, file);
    m_changed = true;
}

// 0x6a5950
void CampaignEditorScreen::addScenarioLine(ListPanel *list, const ref_ptr<GameFileInfo> &file)
{
    TextPanel::Line *line = list->create_line().pointer;
    m_columns.fillLine(line, file.pointer->m_packages, true, file.pointer->m_path.m_fileName, file);
    const char *kind = localizedText(file.pointer->m_extension.pointer->m_description);
    line->m_columns[m_columns.getColumnCount() + 1].pointer->set_text(String(kind));
}

// 0x6a5a80, 0x6a4c60 (lambda)
// The extraction runs in a lambda that returns at the first failure (its
// copy of the missing scenarios is the lambda's): each scenario written out
// of its campaign into the scenarios' place, then its file's info read and
// listed.
// Same 0.97 with the lambda named (the executable keeps it
// to the end and calls it, where an immediately called lambda is
// expanded). compare.py reports the call to the lambda as a difference: it
// does not resolve the lambda's name.
void CampaignEditorScreen::extractMissingScenarios(const std::vector<CampaignScenario *> &missing)
{
    auto extract = [this, missing]() -> Result {
        for (CampaignScenario *scenario : missing) {
            {
                Result extracted = scenario->m_campaign->extractScenario(scenario->m_index);
                if (extracted.failure)
                    return extracted;
            }
            ref_ptr<GameFileInfo> file;
            {
                Result read =
                    g_scenarioFileType.pointer->getFileInfo(FilePath(StoragePoint::SCENARIO, scenario->m_fileName), &file);
                if (read.failure)
                    return read;
            }
            addScenarioLine(m_scenarioList, file);
        }
        return Result();
    };
    Result result = extract();
    if (!result.failure) {
        openCampaign(ref_ptr<Campaign>(missing[0]->m_campaign), true);
    } else {
        popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
    }
}

// 0x6a5c60
// The campaigns there are, each a line of its file's name and its info;
// then the new campaign's line put first, and chosen.
// Same 0.89 with localizedKeyText forced inline (as the
// executable expands it): the calls in order; the executable also expands
// the campaigns' vector's destructor, which this build calls. The library's
// inlining only.
void CampaignEditorScreen::fillCampaignDropDown()
{
    m_campaigns->ClearChoice();
    std::vector<ref_ptr<GameFileInfo> > campaigns = g_campaignFileType.pointer->findCustomCampaigns(1);
    for (ref_ptr<GameFileInfo> &campaign : campaigns) {
        TextPanel::Line *line = m_campaigns->CreateLine();
        line->set_data(ref_ptr<RefCounted>(campaign.pointer));
        line->m_columns[0].pointer->set_text(String(campaign.pointer->m_path.m_fileName.cString()));
    }
    TextPanel::Line *line = m_campaigns->CreateLine(0);
    line->m_columns[0].pointer->set_text(String(localizedKeyText(s_newCampaignText)));
    m_campaigns->SetChoice(0);
    openCampaign(ref_ptr<Campaign>(), false);
    set_focus_child(m_campaigns);
}

// 0x6a5f00
void CampaignEditorScreen::fillScenarioList()
{
    std::vector<ref_ptr<GameFileInfo> > files = g_scenarioFileType.pointer->findFiles(1);
    m_scenarioList->remove_all_lines();
    for (ref_ptr<GameFileInfo> &file : files)
        addScenarioLine(m_scenarioList, file);
}

// 0x6a6020, 0x6a5450 (lambda)
// The campaign's scenarios found by their file's name (in any case) in the
// scenarios' list. When some are not there (and the question was not asked
// yet), the question names them: Yes extracts them (extractMissingScenarios), No opens
// the campaign without them. Otherwise the scenarios found move into the
// campaign's list, in the campaign's order, and the campaign is as saved.
// Same 0.80 (the lambda 0.89): the search's lambda
// captures the scenario's name directly, the answers capture the campaign
// itself, the found line's file is counted from its data in place: the
// calls and tests in order; the rest is frame slots (the executable keeps
// the campaign's address in a slot of its own, and the question's text in
// the slot of the search's name) and the missing count's test (sar and
// test there, a mask test here). Two attempts at the frame, layout only.
void CampaignEditorScreen::openCampaign(const ref_ptr<Campaign> &campaign, bool asked)
{
    clearCampaignScenarios();
    if (campaign.pointer == NULL) {
        m_nameInput->setText(makeNewCampaignName().cString());
        return;
    }
    m_nameInput->setText(campaign.pointer->m_path.m_fileName.cString());
    std::vector<CampaignScenario *> missing;
    std::vector<TextPanel::Line *> found;
    for (unsigned int i = 0; i < campaign.pointer->m_scenarios.size(); i++) {
        CampaignScenario *scenario = campaign.pointer->m_scenarios[i].pointer;
        int index = m_scenarioList->find_line_if([fileName = scenario->m_fileName](const TextPanel::Line *line) {
            // The executable's lines are not const; the predicate's type is.
            return const_cast<TextPanel::Line *>(line)->get_data<GameFileInfo>().pointer->m_path.m_fileName.EqualsNoCase(fileName);
        });
        if (index == -1)
            missing.push_back(scenario);
        else
            found.push_back(m_scenarioList->get_line(index));
    }
    if (!asked && missing.size() != 0) {
        String question("%s References the following missing scenario files, Extract them?:\n",
                        campaign.pointer->m_path.m_fileName.cString());
        for (CampaignScenario *scenario : missing)
            question += scenario->m_fileName + "\n";
        String text(question.cString());
        popupYesNoDialog(text, [this, campaign, missing] { extractMissingScenarios(missing); },
                         [this, campaign] { openCampaign(campaign, true); });
    } else {
        for (TextPanel::Line *line : found) {
            ref_ptr<GameFileInfo> file(static_cast<GameFileInfo *>(line->m_data.pointer));
            m_scenarioList->remove_line(line);
            addScenarioLine(m_campaignList, file);
        }
        m_changed = false;
    }
}

// 0x6a64f0
// The name for a new campaign: the first of "New Campaign", "New
// Campaign1", "New Campaign2"... with the campaigns' extension that no file
// has in the campaigns' place, given with the extension (the executable
// returns the path's name as it is). Same 0.985 with
// the path's loop as the executable has it (no name of its own, the
// number unsigned); the rest is the localized text's registers.
String CampaignEditorScreen::makeNewCampaignName()
{
    FilePath path(StoragePoint::CAMPAIGN,
                  localizedText(s_newCampaignText) + g_campaignFileType.pointer->getNewFileExtension());
    unsigned int number = 1;
    while (path.exists())
        path = FilePath(StoragePoint::CAMPAIGN, localizedKeyText(s_newCampaignText) + String("%d", number++) +
                                                    g_campaignFileType.pointer->getNewFileExtension());
    return path.m_fileName;
}

// 0x6a67d0
// Same 0.96 with the line's data taken through fileOfLine,
// whose named result the executable keeps with a flag; the rest is
// registers.
void CampaignEditorScreen::clearCampaignScenarios()
{
    for (int i = 0; i < (int)m_campaignList->m_lines.size(); i++)
        addScenarioLine(m_scenarioList, fileOfLine(m_campaignList->get_line(i)));
    m_campaignList->remove_all_lines();
}

// 0x6a68b0
void CampaignEditorScreen::moveScenarioDown()
{
    m_campaignList->move_line(m_campaignList->get_selection(), 1, true);
}

// 0x6a68d0
void CampaignEditorScreen::moveScenarioUp()
{
    m_campaignList->move_line(m_campaignList->get_selection(), -1, true);
}

// 0x6a68f0
// A changed campaign asks first (11209, the file name in it): the first
// button saves, the second closes the screen, the third does nothing.
// Same 0.99 with the format's argument passed plain, not
// wrapped in FormatArgument, which compiles to an extra copy.
void CampaignEditorScreen::onBackClicked()
{
    if (!m_changed) {
        delete this;
        return;
    }
    popupYesNoCancelDialog(String(localizedText(0x2bc9), m_nameInput->getTextNow()),
                           [this] { saveCampaign(); }, [this] { delete this; }, [] {});
}

// 0x6a6ad0
// The chosen line's campaign (none for the new campaign's line) opened; a
// changed campaign asks first: the first button saves, the second opens the
// chosen one, the third does nothing.
// Same 0.86 with the plain format argument, as onBackClicked; the chosen line's data is read through
// get_data<GameFileInfo> (0x63dcd0) as here.
void CampaignEditorScreen::onCampaignChosen(int choice)
{
    ref_ptr<GameFileInfo> file = m_campaigns->GetChosenLine()->get_data<GameFileInfo>();
    ref_ptr<Campaign> campaign;
    if (file.pointer != NULL)
        campaign = static_cast<CampaignFileInfo *>(file.pointer)->m_campaign;
    if (!m_changed) {
        openCampaign(campaign, false);
    } else {
        popupYesNoCancelDialog(String(localizedText(0x2bc9), m_nameInput->getTextNow()),
                               [this, choice] { saveCampaign(); },
                               [this, campaign] { openCampaign(campaign, false); }, [] {});
    }
}

// 0x6a6d70
void CampaignEditorScreen::removeScenario()
{
    int index = m_campaignList->get_selection();
    if (index == -1)
        return;
    ref_ptr<GameFileInfo> file(static_cast<GameFileInfo *>(m_campaignList->get_line(index)->m_data.pointer));
    m_campaignList->remove_line(index);
    addScenarioLine(m_scenarioList, file);
}

// 0x6a6e40, 0x6a54d0 (lambda)
// The name given (11212 when there is none) gets the campaigns' default
// extension when it has none; one the campaigns do not have is refused with
// the failure's text. A campaign of no scenarios is refused too (11211).
// The campaign is made of the files of its scenarios, in the list's order,
// and of the packages they need (each once, in the order met), and written
// (Campaign's constructor writes it). Its line in the drop-down list (a new
// one, of a new info of the file, when there is none of the name) is
// chosen, the name shown as given, and the save reported.
// Same 0.77 (the lambda 0.95): the calls, tests and messages in order;
// the executable calls its out-of-line check of a Result (0x6a5bd0, kept
// out of line in this span and folded with two others) where this build
// expands FatalOnFailure, and builds the new line's info's arguments on the
// stack in another order. TODO(decomp): a second look.
void CampaignEditorScreen::saveCampaign()
{
    String name(m_nameInput->getTextNow());
    if (name.Length() == 0) {
        popupOKDialog(localizedText(0x2bcc), NULL, std::function<void()>());
        return;
    }
    ref_ptr<GameFileExtension> extension(g_campaignFileType.pointer->getDefaultExtension());
    ref_ptr<CampaignFileExtension> found;
    String given = GetExtension(name);
    if (given.Length() == 0) {
        found = static_cast<CampaignFileExtension *>(extension.pointer);
        SetExtension(name, extension.pointer->m_extension.cString());
    } else {
        Result result = g_campaignFileType.pointer->FindExtension(given, &found);
        if (result.failure) {
            popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
            return;
        }
    }
    unsigned int count = m_campaignList->m_lines.size();
    if (count == 0) {
        popupOKDialog(localizedText(0x2bcb), NULL, std::function<void()>());
        return;
    }
    std::vector<FilePath> files;
    files.reserve(count);
    std::vector<ref_ptr<DlcPackage> > packages;
    for (unsigned int i = 0; i < count; i++) {
        ref_ptr<GameFileInfo> file = m_campaignList->get_line(i)->get_data<GameFileInfo>();
        files.push_back(file.pointer->m_path);
        std::vector<ref_ptr<DlcPackage> > needed = file.pointer->m_packages;
        for (ref_ptr<DlcPackage> &package : needed) {
            std::vector<ref_ptr<DlcPackage> >::iterator known = packages.begin();
            while (known != packages.end() && known->pointer != package.pointer)
                ++known;
            if (known == packages.end())
                packages.push_back(package);
        }
    }
    Result result;
    ref_ptr<Campaign> campaign(new Campaign(result, FilePath(StoragePoint::CAMPAIGN, name), GetBaseName(name), files,
                                            packages));
    if (result.failure) {
        popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
        return;
    }
    int index = m_campaigns->FindLine([this, name](const TextPanel::Line *const &line) {
        GameFileInfo *file = ref_ptr<GameFileInfo>(static_cast<GameFileInfo *>(line->m_data.pointer)).pointer;
        if (file == NULL)
            return false;
        return file->m_path.m_fileName.EqualsNoCase(name);
    });
    ref_ptr<TextPanel::Line> line;
    if (index != -1) {
        line = m_campaigns->GetLine(index);
    } else {
        ref_ptr<CampaignFileExtension> lineExtension;
        FatalOnFailure(g_campaignFileType.pointer->FindExtension(campaign.pointer->m_path.getExtension(), &lineExtension));
        TFileDetails details;
        FatalOnFailure(campaign.pointer->m_path.getInfo(&details));
        ref_ptr<CampaignFileInfo> info(new CampaignFileInfo(campaign.pointer->getDependencies(), campaign.pointer->m_path,
                                                            ref_ptr<GameFileExtension>(lineExtension.pointer), details,
                                                            campaign));
        line = m_campaigns->CreateLine();
        static_cast<ui::FormLine *>(line.pointer)->set_column_text(0, campaign.pointer->m_path.m_fileName.cString());
        line.pointer->set_data(ref_ptr<RefCounted>(info.pointer));
    }
    m_campaigns->SetChoice(line.pointer);
    m_nameInput->setText(name.cString());
    String saved(localizedText(s_savedText), name.cString());
    popupOKDialog(saved.cString(), NULL, std::function<void()>());
    m_changed = false;
}

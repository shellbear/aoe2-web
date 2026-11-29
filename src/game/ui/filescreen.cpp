// filescreen.cpp: the screen a file of the game is chosen on (OpenFileScreen,
// see filescreen.h): the constructor (0x6f6ff0) and the methods.
//
// Original path: not known; game/ui/filescreen.cpp is provisional, after the
// class, whose name is from RTTI. The names of everything here are ours. The
// unit is the constructor at 0x6f6ff0 (3,168 bytes); behind it the class's
// destructor (0x6f7c50), the lambdas the constructor and the delete make
// out of line (0x6f7d40 to 0x6f8150: their _Copy, _Do_call and
// _Target_type) and the methods (0x6f8160 to 0x6f8bf0); in front of it
// (0x6f5cb0 to 0x6f6df0) the std::functions' builders and the instances of
// templates the file uses (TextPanel's find_line_of_data and
// remove_line_of_data for GameFileInfo, 0x6f5e10 and 0x6f5df0; the sort's
// _Sort_unchecked, 0x6f6df0), in the compiler's order of decorated names.
// 0x6f8e40 (2,096 bytes) lies behind the methods; nothing on the way to a
// game reaches it yet.
//
// The two functions of it that are templates are not written either: the
// std::function's instantiation of the predicate the constructor hands to
// TextPanel::find_line_if (0x6f61d0, 0x6f7ef0). DlcColumns's functions
// (0x5d20a0 to 0x5d25e0, and 0x6a4170 among the campaign editor's code;
// the class is not identified) are written here, where it is declared.

#include "game/ui/filescreen.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/buttonrow.h"
#include "engine/ui/labelpanel.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "engine/core/strformat.h"
#include "engine/result.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/savegame/savegamefileheader.h"
#include "game/settings/gameoptions.h"
#include "game/ui/statusmessage.h"
#include "game/ui/steamstoreprompt.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// The stubs write this, so that the compiler keeps the calls to them.
static volatile int s_stubCall;
// And they read this, so that it cannot fold what they return.
static volatile int s_stubValue;

// The left and the width of the screens' content area (0xaace94, 171, and
// 0xaace9c, 1024): 171 is half of the design width less the content's and the
// content is 1024 wide (screens are 1366 by 768, engine/ui/screenpanel.cpp).
// Data of the interface's files, not identified; src/Decomp/Data.cpp defines
// them until they are.
extern int DAT_00aace94;
extern int DAT_00aace9c;

// A width scaled by a fraction (0x6a3b50: value * numerator / denominator, a
// free function of game/ui, whose file is not identified).
int FUN_006a3b50(int value, int numerator, int denominator);

// The text of a number of the string tables, or "" (-2 for none). Inline:
// the executable expands it at every use (as gamesetupscreen_status.cpp's and
// mainmenuscreen.cpp's copies).
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The localized text of a key, or "". Inline.
static inline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// The text of a localized string: its text as it is, or the text of its
// number, or of its key ("" for none). Inline (the helper
// mainmenuscreen.cpp has).
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return StyledPanel::GetString(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    return localizedString(text.m_keyOrText.cString());
}

// The description of the kind of file the screen shows (0x499ce0).
static inline LocalizedString &fileDescription(const ref_ptr<GameFileType> &fileType)
{
    return fileType.pointer->getDescription();
}

// A button's hot key, without Shift, Control or Alt. Inline: the
// executable expands it, through one load of the button.
static inline void setHotKey(ButtonPanel *button, int key)
{
    button->m_hotKey = key;
    button->m_hotKeyShift = 0;
    button->m_hotKeyControl = 0;
    button->m_hotKeyAlt = 0;
}

// The place of a row's button: the executable hands StyledPanel::create_button
// the rectangle ui::ButtonRowRect gives it, which reads only that rectangle's
// corner. The parameter may have been a ui::Rect in the original (the code is
// the same); game/ui/styledpanel.h declares it as a Position, so this is the
// corner.
static inline const ui::Position &buttonPosition(const ui::Rect &rect)
{
    return *reinterpret_cast<const ui::Position *>(&rect);
}

// What a list's function is set with: the lambda is made into a std::function
// and the member copies it (std::function's copy assignment, 0x4667c0). The
// helper is mainmenuscreen.cpp's; the executable expands it here too.
template <class Function>
struct FunctionType {
    typedef Function type;
};
template <class Function>
static inline void setFunction(Function &member, const typename FunctionType<Function>::type &function)
{
    member = function;
}

// 0x423900 (static initialiser 443)
// The screen's texts, in the order of the executable's data (0xaae270 to
// 0xaae2ac). "Back" is the third button's (9306). The title, the list's label
// and the details' list's label each take the file type's description.
static LocalizedString s_backText(9306);
// 0x4238a0 (static initialiser 444)
static LocalizedString s_fileTypeText("IDS_LOAD_SCREEN_LOAD_stypename");
// 0x423840 (static initialiser 445)
static LocalizedString s_fileListLabel("IDS_LOAD_SCREEN_LIST_LABEL_stypename_FILES");
// 0x4237e0 (static initialiser 446)
static LocalizedString s_detailListLabel("IDS_LOAD_SCREEN_DETAIL_LIST_LABEL_stypename");
// 0x423790 (static initialiser 447)
// 0xaae2c0 and 0xaae2d4: the delete's question (9418, "%s" the file's name)
// and the list's status message (1203).
static LocalizedString s_deleteQuestion(0x24ca);
// 0x423950 (static initialiser 448)
static LocalizedString s_statusText(0x4b3);

// A LocalizedString made of a text, as the executable's temporary: its own
// constructor copies the String into the member at +0x8 (the code the
// constructor of one expands). engine/reflect/pending.h does not declare that
// constructor yet, so this is a class of the same layout (no member of its
// own) with it; create_label takes it as a LocalizedString.
class ScreenText : public LocalizedString {
public:
    explicit ScreenText(const String &text) { m_keyOrText = text; }
};


// Defined here.

DlcColumns::DlcColumns(void *unk_0x0) : unk_0x0(unk_0x0), m_packageColumnsVisible(true)
{
}

// 0x5d2160
// Same as 0x5d2220's loop: the executable calls the vector's destructor
// here (0x44db50).
int DlcColumns::getPackageColumn(DlcPackage *package)
{
    if (package->m_isExpansion == 0)
        return -1;
    std::vector<ref_ptr<DlcPackage> > packages = package->m_dataSet.pointer->GetPackages(1);
    int column = 0;
    for (const ref_ptr<DlcPackage> &other : packages) {
        if (other.pointer->m_isExpansion != 0) {
            if (other.pointer == package)
                return column + 1;
            column++;
        }
    }
    return -1;
}

// 0x5d2220
// One more than the most packages of an expansion's kind (+0xc set) a data
// set has, of the data sets subscribed to at all. Written here, as
// the next (the save screen reaches both). Same 0.79: the calls and tests
// in order; the executable expands the packages' vector's destructor,
// this build calls it (the compiler's inlining of a library call).
int DlcColumns::getColumnCount()
{
    unsigned int columns = 0;
    for (GameDataSet *dataSet = g_dataSets.GetFirst(); dataSet != NULL; dataSet = g_dataSets.GetNext(dataSet)) {
        if (dataSet->GetSubscriptionState() >= 1) {
            std::vector<ref_ptr<DlcPackage> > packages = dataSet->GetPackages(1);
            unsigned int count = 0;
            for (const ref_ptr<DlcPackage> &package : packages) {
                if (package.pointer->m_isExpansion != 0)
                    count++;
            }
            columns = Max(columns, count);
        }
    }
    return columns + 1;
}

// 0x5d2380
// The data set's icon is taken through a move assignment (the copy it
// returns dropped), the packages' through set_background's by-value copy:
// the executable's counts.
// Same 0.84: the calls, tests and counts in order; the executable copies
// its three arguments into locals of its frame first (layout only; two
// attempts, left).
void DlcColumns::setLineIcons(TextPanel::Line *line, const std::vector<ref_ptr<DlcPackage> > &packages, bool mark)
{
    ref_ptr<GameDataSet> newest;
    for (const ref_ptr<DlcPackage> &package : packages) {
        ref_ptr<GameDataSet> dataSet = package.pointer->m_dataSet;
        if (newest.pointer == NULL || dataSet.pointer->m_id > newest.pointer->m_id)
            newest = dataSet;
    }
    ref_ptr<ui::Drawable> icon;
    if (newest.pointer != NULL)
        icon = newest.pointer->GetDLCIcon(mark, 0);
    line->m_columns[0].pointer->m_background = icon;
    if (m_packageColumnsVisible) {
        for (const ref_ptr<DlcPackage> &package : packages) {
            int column = getPackageColumn(package.pointer);
            if (column != -1)
                line->m_columns[column].pointer->set_background(package.pointer->GetIcon(mark, 0));
        }
    }
}

// 0x5d25e0
// The packages' columns 24 wide and untitled, `extra` more behind them.
void DlcColumns::setUpColumns(ListPanel *list, int extra)
{
    unsigned int count = getColumnCount();
    list->set_column_count(count + extra);
    for (unsigned int column = 0; column < count; column++)
        list->set_column(column, 0x18, "");
}

// 0x6a3b50
// Its file is not identified (it lies in front of DlcColumns's 0x6a4170,
// among the campaign editor's code); written here, where it is declared,
// as the save screen reaches it.
int FUN_006a3b50(int value, int numerator, int denominator)
{
    return value * numerator / denominator;
}

// 0x6a4170
// The name is copied as a text (a String made of its characters).
void DlcColumns::fillLine(TextPanel::Line *line, const std::vector<ref_ptr<DlcPackage> > &packages, bool mark,
                              const String &name, const ref_ptr<GameFileInfo> &data)
{
    setLineIcons(line, packages, mark);
    line->m_columns[getColumnCount()].pointer->set_text(String(name.cString()));
    line->set_data(data.pointer);
}

// 0x6f7c50 (deleting)
// The compiler's destructor, left implicit (no declaration in the class): the
// executable has only the deleting one, with no virtual table store, scored
// against it (it destroys the members in the order above).
KEPT_OUT_OF_LINE_CALLED(OpenFileScreen::~OpenFileScreen);

// 0x6f6ff0
//
// The screen of a kind of file: a text of the kind (empty: its format is the
// empty static) at the left of the content area, a label of the same under it
// (half the area wide), a label of 130 at the area's right (13542) with the
// check box that narrows the list beside it, the list of the files (300 high),
// the label of the details' list under it (the one text with a key), the
// details' list (200 high) and the row of three buttons under them: open,
// delete and back. The screen's tab order is the list and the three buttons;
// the list has the focus. Its list is filled from the kind of file before it
// looks for the file it was given, which it then chooses and scrolls to.
//
// The four functions it hands out: the list's chosen line (the release of a
// line, and the open button) opens a file, its double click shows the file's
// details, the delete button deletes one and the back button cancels. Their
// bodies are other functions of the file (0x6f88c0, 0x6f88b0, 0x6f8690 and
// 0x6f85d0); the check box's is empty in the executable (0x43a3d0 is only
// `ret 4`), so it is here too.
//
// Same 0.77: the calls and their arguments in order (the
// back button's help before its hot key, the heights' maximum on copies of
// them); the frame and the unwinding states differ (the executable keeps
// fewer temporaries alive). Layout only; left after several attempts.
// Nullscan's double nulls here are std::function's tidy
// (`impl = 0` twice) after each handler is set, which this build makes
// too, only scheduled apart: no source form.
// The file list's y is set below the label row (below: the details
// and buttons would stand 26 pixels too high otherwise), the same calls.
//
// Not written exactly: the predicate of the file the screen was given
// (0x6f7ef0, 160 bytes) is written from what it compares (the path of the file
// a line stands for, in the line's background, with the given file's), and its
// address is left out of the comment above the function.
OpenFileScreen::OpenFileScreen(const ref_ptr<GameFileType> &fileType, const ref_ptr<const GameFileInfo> &file,
                               std::function<void(const ref_ptr<const GameFileInfo> &, bool)> onChoose,
                               std::function<void()> onCancel, const std::vector<ref_ptr<DlcPackage> > &packages)
    : ScreenPanel(NULL),
      m_columns(NULL),
      m_onChoose(std::move(onChoose)),
      m_onCancel(std::move(onCancel)),
      m_packages(packages),
      m_fileType(fileType)
{
    setup("scr4", 0xc386, 0);
    m_labelStyle = ui::TextStyle(ui::Color(g_uiColors[ColorPreset::Black]),
                                 ui::Color(g_uiColors[ColorPreset::Black]), ui::TextStyle::Normal);
    int left = DAT_00aace94 + 0x64;
    int width = DAT_00aace9c - 0xc8;

    int y = create_text(String(localizedText(s_fileTypeText), localizedText(fileDescription(m_fileType))).cString(),
                        ui::Position(left, 0x34), width)->m_rect.height + 0x43;

    create_label(ScreenText(String(localizedText(s_fileListLabel), localizedText(fileDescription(m_fileType)))),
                 ui::Position(left, y), FUN_006a3b50(width, 1, 2));

    m_checkBoxLabel = create_label(LocalizedString(0x34e6), ui::Position(0x39f, y), 0x82);
    m_checkBoxLabel->m_style.m_horizontalAlignment = ui::Alignment::Horizontal::Right;
    m_checkBox = create_check_box(
        ui::Position(m_checkBoxLabel->m_rect.x + m_checkBoxLabel->m_rect.width + 0xf, y), [](bool) {});

    // Y moves past the label row before the list is made (the
    // executable keeps y + 2 + the row's height in esi, makes the list there
    // and adds the list's height to it, 0x6f74f3..0x6f7626); adding
    // only the list's height puts the details' label,
    // list and the buttons 26 pixels higher than the original's (seen in
    // a screenshot compared with the original's, shotdiff.py).
    int rowHeight = Max(int(m_checkBoxLabel->m_rect.height), int(m_checkBox->m_rect.height));
    y = y + 2 + rowHeight;
    m_fileList = create_list(ui::Rect(left, y, width, 0x12c));
    m_columns.setUpColumns(m_fileList, 2);
    m_fileList->set_column(m_columns.getColumnCount(), FUN_006a3b50(width, 0xb, 0x10), "");
    create_auto_scrollbar(m_fileList);
    setFunction(m_fileList->m_onRelease, [this](int) { onOpenClicked(); });
    setFunction(m_fileList->m_onDoubleClick, [this](int) { onFileListDoubleClicked(); });

    y += m_fileList->m_rect.height;
    y += create_label(ScreenText(String(localizedText(s_detailListLabel), localizedText(fileDescription(m_fileType)))),
                      ui::Position(left, y), width)->m_rect.height;
    m_detailList = create_list(ui::Rect(left, y, width, 0xc8));
    create_auto_scrollbar(m_detailList);

    int buttonY = y + 0xf + m_detailList->m_rect.height;

    {
        ui::Rect rect = ui::ButtonRowRect(0, 3, buttonY);
        m_openButton = create_button(LocalizedString(0xfa1), buttonPosition(rect), [this] { onOpenClicked(); });
    }
    {
        ui::Rect rect = ui::ButtonRowRect(1, 3, buttonY);
        m_deleteButton = create_button(LocalizedString(0x24c9), buttonPosition(rect), [this] { onDeleteClicked(); });
        setHotKey(m_deleteButton, 0x2e);
    }
    {
        ui::Rect rect = ui::ButtonRowRect(2, 3, buttonY);
        m_backButton = create_button(s_backText, buttonPosition(rect), [this] { onBackClicked(); });
        m_backButton->set_help_info(PanelHelp(localizedText(0xfa2), -1));
        setHotKey(m_backButton, 0x1b);
    }

    fillFileList();
    if (m_fileList->m_lines.size() != 0)
        m_fileList->set_selection(0);
    showFileDetails();
    if (file.pointer != NULL) {
        int index = m_fileList->find_line_if(
            [file](const TextPanel::Line *const &line) {
                const GameFileInfo *wanted = file.pointer;
                const GameFileInfo *listed = static_cast<const GameFileInfo *>(line->m_data.pointer);
                return listed->m_path.m_storagePoint == wanted->m_path.m_storagePoint
                       && listed->m_path.m_fileName == wanted->m_path.m_fileName;
            });
        if (index != -1) {
            m_fileList->set_selection(index);
            m_fileList->select_line(1, index, true);
        }
    }
    set_focus_child(m_fileList);

    Panel *panels[4];
    panels[0] = m_fileList;
    panels[1] = m_openButton;
    panels[2] = m_deleteButton;
    panels[3] = m_backButton;
    set_tab_order(std::vector<Panel *>(panels, panels + 4));
}

// 0x6f8160
// Same 0.89: the calls in order; the executable destroys the result out
// of line (0x42bab0), which this build expands (as savegamefileinfo.cpp's
// openForWriting notes).
void OpenFileScreen::deleteFile(const ref_ptr<const GameFileInfo> &file)
{
    Result result = file.pointer->m_path.deleteFile();
    if (!result) {
        popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
    } else {
        m_fileList->remove_line_of_data(file);
        showFileDetails();
        set_focus_child(m_fileList);
    }
}

// 0x6f8250
// Under a status message (0x4b3): the list emptied, the kind's files of at
// least the first subscription state found, those the packages given do
// not provide left out (when packages are given), sorted, the newest
// first, and a line made for each: its packages (a saved game of the mode
// 5 shows its newest package instead), marked unless the file is a
// multiplayer one, its name and, in the column after them, its time. A
// multiplayer saved game's line shows no packages' columns.
void OpenFileScreen::fillFileList()
{
    StatusMessage status(localizedText(s_statusText), NULL);
    m_fileList->remove_all_lines();
    std::vector<ref_ptr<GameFileInfo> > found = m_fileType.pointer->findFiles(1);
    std::vector<ref_ptr<GameFileInfo> > files;
    for (ref_ptr<GameFileInfo> &file : found) {
        if (m_packages.size() == 0 || DlcPackage::providesAll(m_packages, file.pointer->m_packages))
            files.push_back(file);
    }
    std::sort(files.begin(), files.end(), NewestFileFirst());
    for (ref_ptr<GameFileInfo> &file : files) {
        TextPanel::Line *line = m_fileList->create_line().pointer;
        bool showsColumns = m_columns.m_packageColumnsVisible;
        std::vector<ref_ptr<DlcPackage> > packages;
        if (file.pointer == NULL || dynamic_cast<SaveGameFileInfo *>(file.pointer) != NULL) {
            ref_ptr<SaveGameFileInfo> saved(static_cast<SaveGameFileInfo *>(file.pointer));
            if (saved.pointer->m_extension.pointer->isMultiplayer())
                m_columns.m_packageColumnsVisible = false;
            if (saved.pointer->m_header.m_gameOptions.pointer->mGameMode == 5)
                packages.push_back(saved.pointer->getNewestPackage());
        }
        m_columns.fillLine(line, packages.size() == 0 ? file.pointer->m_packages : packages,
                               !file.pointer->m_extension.pointer->isMultiplayer(), file.pointer->m_path.m_fileName,
                               file);
        line->m_columns[m_columns.getColumnCount() + 1].pointer->text = file.pointer->m_details.created.toText();
        m_columns.m_packageColumnsVisible = showsColumns;
    }
}

// 0x6f85d0
void OpenFileScreen::onBackClicked()
{
    std::function<void()> onCancel = m_onCancel;
    delete this;
    onCancel();
}

// 0x6f8690, 0x6f7e70 (lambda), 0x6f7ee0 (lambda)
// The question names the file; yes deletes it, no gives the list the
// focus again. Both answers hold the file.
void OpenFileScreen::onDeleteClicked()
{
    TextPanel::Line *line = m_fileList->get_selected_line().pointer;
    if (line == NULL)
        return;
    ref_ptr<GameFileInfo> file = line->get_data<GameFileInfo>();
    String question(localizedText(s_deleteQuestion), file.pointer->m_path.m_fileName.cString());
    popupYesNoDialog(question, [this, file] { deleteFile(ref_ptr<const GameFileInfo>(file.pointer)); },
                     [this, file] { set_focus_child(m_fileList); });
}

// 0x6f88b0
void OpenFileScreen::onFileListDoubleClicked()
{
    showFileDetails();
}

// 0x6f88c0
// What a file needs: a multiplayer file, or one whose packages are all
// installed, opens. Another is asked for in the Steam store: a saved game
// of the mode 5 by its newest package when that is not installed (and
// opens when it is), any other file by the packages it needs.
// Same 0.82: the calls, tests and counts in order. The executable makes
// the file's pointer as a temporary of the line's data it then copies
// (as the save screen's SaveFileScreen::getLineFile: a converting copy, which this
// build's ref_ptr does not have), and keeps one call for the two prompts
// of the file's own packages. Two attempts; left.
void OpenFileScreen::onOpenClicked()
{
    TextPanel::Line *line = m_fileList->get_selected_line().pointer;
    if (line == NULL)
        return;
    ref_ptr<GameFileInfo> file(static_cast<GameFileInfo *>(line->m_data.pointer));
    if (!file.pointer->m_extension.pointer->isMultiplayer()
        && file.pointer->getSubscriptionState() != SteamApp::INSTALLED) {
        ref_ptr<DlcPackage> package;
        bool lacking = true;
        if (file.pointer != NULL && dynamic_cast<SaveGameFileInfo *>(file.pointer) == NULL) {
            promptPackagesFromStore(this, file.pointer->m_packages);
            return;
        }
        {
            ref_ptr<SaveGameFileInfo> saved(static_cast<SaveGameFileInfo *>(file.pointer));
            if (saved.pointer->m_header.m_gameOptions.pointer->mGameMode == 5) {
                package = saved.pointer->getNewestPackage();
                if (package.pointer != NULL && package.pointer->GetSubscriptionState() == SteamApp::INSTALLED)
                    lacking = false;
            }
        }
        if (lacking) {
            if (package.pointer == NULL) {
                promptPackagesFromStore(this, file.pointer->m_packages);
            } else {
                std::vector<ref_ptr<DlcPackage> > packages;
                packages.push_back(package);
                promptPackagesFromStore(this, packages);
            }
            return;
        }
    }
    std::function<void(const ref_ptr<const GameFileInfo> &, bool)> onChoose = m_onChoose;
    bool checked = m_checkBox->m_state != 0;
    delete this;
    onChoose(reinterpret_cast<const ref_ptr<const GameFileInfo> &>(file), checked);
}

// 0x6f8bf0
// The details are shown from a copy of them (the executable's loop runs
// over a temporary copy, as the save screen's).
// Same 0.85: the calls in order; the executable keeps unwinding flags for
// the file's pointer (made as in onOpenClicked) and its frame differs.
// Two attempts; left.
void OpenFileScreen::showFileDetails()
{
    TextPanel::Line *line = m_fileList->get_selected_line().pointer;
    bool chosen = line != NULL;
    m_deleteButton->set_enabled(chosen);
    m_openButton->set_enabled(chosen);
    std::vector<std::pair<String, String> > details;
    bool showsCheckBox = false;
    if (line != NULL) {
        ref_ptr<GameFileInfo> file(static_cast<GameFileInfo *>(line->m_data.pointer));
        if (file.pointer->m_extension.pointer->m_storagePoint != StoragePoint::MP_SAVEGAMES)
            showsCheckBox = file.pointer->m_extension.pointer->isSavedGame();
        file.pointer->getDetails(&details);
    }
    m_detailList->clear();
    for (const std::pair<String, String> &detail : std::vector<std::pair<String, String> >(details)) {
        FormatArgument name(detail.first.cString());
        FormatArgument value(detail.second.cString());
        FormatArgument *arguments[] = {&name, &value};
        String text("%s : %s", 2, arguments);
        m_detailList->append_text(text.cString(), std::vector<TextFontChange>());
    }
    m_checkBoxLabel->set_visible(showsCheckBox);
    m_checkBox->set_visible(showsCheckBox);
}

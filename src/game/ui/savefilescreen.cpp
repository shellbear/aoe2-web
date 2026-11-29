// savefilescreen.cpp: the screen a game is saved on (SaveFileScreen, see
// savefilescreen.h).
//
// Original path: not known; game/ui/savefilescreen.cpp is provisional, after
// the class, whose name is from RTTI. The names of everything here are ours.
// The unit is the constructor at 0x6fc5f0 (2,688 bytes); behind it the
// destructor (0x6fd070) and the deleting one (0x6fd130), the members of the
// lambdas' std::functions (0x6fd160 to 0x6fd580: their _Copy, _Do_call and
// _Target_type, the compiler's), and the methods (0x6fd590 to 0x6fe1d0). In
// front of it, 0x6fc200 to 0x6fc570 build the std::functions of lambdas of
// this file and others (0x6fc430, 0x6fc570 are this file's: the delete's and
// the overwrite's yes).
//
// The lambdas' bodies are their _Do_call (0x6fd290 and the like); those that
// only call a method are jumps there, folded where they are the same code:
// the save button's and the field's Enter share 0x6fd290, the back button's
// and the field's Escape are folded with another file's `delete this`
// (0x5c79a0).
//
// The delete (0x6fd590, 0x6fdbf0) is written as
// the open file screen's.

#include "game/ui/savefilescreen.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/pathutils.h"
#include "engine/localization/localizationmanager.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/buttonrow.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/labelpanel.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/textstyle.h"
#include "engine/ui/uicolor.h"
#include "game/filetypes/gamefileextension.h"
#include "game/filetypes/gamefiletype.h"
#include "game/ui/statusmessage.h"

// Not reconstructed yet.

// The interface's design width (0xaace8c, 1366; src/Decomp/Data.cpp).
extern int g_designWidth;

// A width scaled by a fraction (0x6a3b50, filescreen.cpp says more).
int FUN_006a3b50(int value, int numerator, int denominator);

// The text of a number of the string tables, or "". Inline (filescreen.cpp's
// helper).
static inline const char *localizedText(int id)
{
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

// The text of a localized string, expanded (filescreen.cpp's helper).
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

// The place of a row's button (filescreen.cpp's helper).
static inline const ui::Position &buttonPosition(const ui::Rect &rect)
{
    return *reinterpret_cast<const ui::Position *>(&rect);
}

// A lambda made into a std::function and copied into a member (std::
// function's copy assignment, 0x4667c0; filescreen.cpp's helper).
template <class Function>
struct FunctionType {
    typedef Function type;
};
template <class Function>
static inline void setFunction(Function &member, const typename FunctionType<Function>::type &function)
{
    member = function;
}

// A LocalizedString made of a text (filescreen.cpp's ScreenText).
class SaveScreenText : public LocalizedString {
public:
    explicit SaveScreenText(const String &text) { m_keyOrText = text; }
};

// 0x423ce0 (static initialiser 451)
// The screen's texts, in the order of the executable's data (0xaae2e8 to
// 0xaae360). The last one is a number: 1203, as filescreen.cpp's (static
// initialiser 457).
static LocalizedString s_invalidExtension("IDS_SAVE_SCREEN_ERROR_s_ID_NOT_VALID_EXTENSION_FOR_s_FILES_s_IS_THE_NEW_TYPE");
// 0x423c80 (static initialiser 452)
static LocalizedString s_enterFileName("IDS_SAVE_SCREEN_ERROR_PLEASE_ENTER_A_FILENAME");
// 0x423da0 (static initialiser 453)
static LocalizedString s_title("IDS_SAVE_SCREEN_TITLE_SAVE_s");
// 0x423c20 (static initialiser 454)
static LocalizedString s_overwrite("IDS_SAVE_SCREEN_DO_YOU_WANT_TO_OVERWRITE_EXISTING_stype_FILE_sfilenme");
// 0x423d40 (static initialiser 455)
static LocalizedString s_fileNameLabel("IDS_SAVE_SCREEN_FILE_NAME_LABEL");
// 0x423bc0 (static initialiser 456)
static LocalizedString s_detailListLabel("IDS_LOAD_SCREEN_DETAIL_LIST_LABEL_stypename");
// 0x423e00 (static initialiser 457)
static LocalizedString s_statusText(0x4b3);

// 0x6fc5f0
//
// A title of the kind (55 from the top, 800 wide, centred in the design
// width), the label and the field of the name under it, the list of the
// files (280 high, its scroll bar), the label of the details' list, the
// details' list (200 high) and the row of three buttons: save, delete
// (the Delete key) and back (Escape). The list's double click saves, its
// choice shows the file's details; both put the file's name in the field.
// The list is filled before the field gets the given file's name; the
// field has the focus, the tab order is the field, the list and the three
// buttons.
SaveFileScreen::SaveFileScreen(const ref_ptr<GameFileType> &fileType, const ref_ptr<const GameFileInfo> &file,
                               std::function<void(const String &)> onSave)
    : ScreenPanel(NULL), m_columns(NULL), m_onSave(std::move(onSave)), m_pause(1, 0), m_fileType(fileType)
{
    setup("scr2", 0xc384, 0);
    m_labelStyle = ui::TextStyle(ui::Color(), ui::Color(), ui::TextStyle::Normal);
    int columnWidth = FUN_006a3b50(0x320, 0xb, 0x10);
    int left = (g_designWidth - 0x320) / 2;

    m_title = create_text(String(localizedText(s_title), localizedText(fileDescription(m_fileType))).cString(),
                          ui::Position(left, 0x37), 0x320);
    int y = m_title->m_rect.height + 0x37;
    y += create_label(s_fileNameLabel, ui::Position(left, y), 0x320)->m_rect.height;
    m_nameEdit = static_cast<EditPanel *>(create_input(ui::Position(left, y), 0x320));
    setFunction(m_nameEdit->m_onEnter, [this] { onSaveClicked(); });
    setFunction(m_nameEdit->m_onEscape, [this] { delete this; });

    y += 0xf + m_nameEdit->m_rect.height;
    m_fileList = create_list(ui::Rect(left, y, 0x320, 0x118));
    m_fileScrollBar = create_auto_scrollbar(m_fileList);
    m_columns.setUpColumns(m_fileList, 2);
    m_fileList->set_column(m_columns.getColumnCount(), columnWidth, "");
    setFunction(m_fileList->m_onRelease, [this](int) {
        setNameFromSelection();
        onSaveClicked();
    });
    setFunction(m_fileList->m_onSelect, [this](int) {
        setNameFromSelection();
        showFileDetails();
    });

    y += m_fileList->m_rect.height;
    y += create_label(SaveScreenText(String(localizedText(s_detailListLabel),
                                            localizedText(fileDescription(m_fileType)))),
                      ui::Position(left, y), 0x320)
             ->m_rect.height;
    m_detailList = create_list(ui::Rect(left, y, 0x320, 0xc8));
    create_auto_scrollbar(m_detailList);

    int buttonY = y + 0xf + m_detailList->m_rect.height;
    m_saveButton = create_button(LocalizedString(0xfa1), buttonPosition(ui::ButtonRowRect(0, 3, buttonY)),
                                 [this] { onSaveClicked(); });
    m_deleteButton = create_button(LocalizedString(0x24c9), buttonPosition(ui::ButtonRowRect(1, 3, buttonY)),
                                   [this] { onDeleteClicked(); });
    m_deleteButton->m_hotKey = 0x2e;
    m_deleteButton->m_hotKeyShift = 0;
    m_deleteButton->m_hotKeyControl = 0;
    m_deleteButton->m_hotKeyAlt = 0;
    m_backButton = create_button(LocalizedString(0xfa2), buttonPosition(ui::ButtonRowRect(2, 3, buttonY)),
                                 [this] { delete this; });
    m_backButton->set_help_info(PanelHelp(localizedText(0xfa2), -1));
    m_backButton->m_hotKey = 0x1b;
    m_backButton->m_hotKeyShift = 0;
    m_backButton->m_hotKeyControl = 0;
    m_backButton->m_hotKeyAlt = 0;

    m_fileList->set_column_count(m_columns.getColumnCount() + 1);
    m_columns.setUpColumns(m_fileList, 2);
    fillFileList();
    if (file.pointer != NULL)
        m_nameEdit->setText(file.pointer->m_path.m_fileName.cString());
    set_focus_child(m_nameEdit);
    set_tab_order({m_nameEdit, m_fileList, m_saveButton, m_deleteButton, m_backButton});
    showFileDetails();
}

// 0x6fd070, 0x6fd130 (deleting)
// The deleting destructor (slot 0, 0x6fd130) is the compiler's.
SaveFileScreen::~SaveFileScreen()
{
    g_panelSystem->deletePanel("Cancel Dialog");
}

// 0x6fd590
// As the open file screen's 0x6f8160, without its details and focus.
void SaveFileScreen::deleteFile(const ref_ptr<GameFileInfo> &file)
{
    Result result = file.pointer->m_path.deleteFile();
    if (!result)
        popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
    else
        m_fileList->remove_line_of_data(file);
}

// 0x6fd6a0
// The name's extension must be one of the kind's (the caller made sure):
// a failure ends the program. The save function is copied first, since the
// screen is deleted before it runs.
void SaveFileScreen::saveFile(const String &name)
{
    ref_ptr<GameFileExtension> extension;
    FatalOnFailure(m_fileType.pointer->FindExtension(GetExtension(name), &extension));
    std::function<void(const String &)> onSave = m_onSave;
    delete this;
    onSave(name);
}

// 0x6fd830
void SaveFileScreen::setNameFromSelection()
{
    ref_ptr<GameFileInfo> file = getLineFile(m_fileList->get_selected_line().pointer);
    if (file.pointer != NULL)
        m_nameEdit->setText(file.pointer->m_path.m_fileName.cString());
}

// A value assigned as the executable assigns it: copied (String's 0x432970),
// never moved.
template <class T>
static __forceinline void copyAssign(T &to, const T &from)
{
    to = from;
}

// 0x6fd8e0
// Under a status message (the empty text): the list emptied, the kind's
// files of at least the first subscription state found and sorted, the
// newest first, and a line made for each: its packages, its name and, in
// the column after them, its time. The field is emptied last.
void SaveFileScreen::fillFileList()
{
    StatusMessage status(localizedText(s_statusText), NULL);
    m_fileList->remove_all_lines();
    std::vector<ref_ptr<GameFileInfo> > files = m_fileType.pointer->findFiles(1);
    std::sort(files.begin(), files.end(), NewestFileFirst());
    for (ref_ptr<GameFileInfo> &file : files) {
        TextPanel::Line *line = m_fileList->create_line().pointer;
        m_columns.fillLine(line, file.pointer->m_packages, 1, file.pointer->m_path.m_fileName, file);
        copyAssign(line->m_columns[m_columns.getColumnCount() + 1].pointer->text, file.pointer->m_details.created.toText());
    }
    m_nameEdit->setText(String().cString());
}

// A line's data as a saved game's file (TextPanel::Line::get_data, which
// the executable expands here).
static __forceinline ref_ptr<GameFileInfo> fileOf(TextPanel::Line *line)
{
    return ref_ptr<GameFileInfo>(static_cast<GameFileInfo *>(line->m_data.pointer));
}

// 0x6fdb40
// Exact: the line's data through fileOf, the executable's
// expanded get_data (0.835 with a named copy returned).
ref_ptr<GameFileInfo> SaveFileScreen::getLineFile(TextPanel::Line *line)
{
    if (line == NULL)
        return ref_ptr<GameFileInfo>();
    return fileOf(line);
}

// 0x6fdbf0, 0x6fd390 (lambda)
// The question (9418) names the file; its text is copied once more before
// it is asked. Yes deletes the file, no does nothing.
// Same 0.86: the calls and their arguments in order; the frame differs
// (where the format's argument and the lambda's copy lie). Layout only;
// left (0.84 with the argument passed as a plain value). (tools/compare.py matches the lambda's body by its shape, and the
// overwrite's lambda has the same: its call target shows as differing.)
void SaveFileScreen::onDeleteClicked()
{
    ref_ptr<GameFileInfo> file = getLineFile(m_fileList->get_selected_line().pointer);
    if (file.pointer != NULL) {
        String formatted(localizedText(0x24ca), FormatArgument(file.pointer->m_path.m_fileName.cString()));
        String question(formatted.cString());
        popupYesNoDialog(question, [this, file] { deleteFile(file); }, [] {});
    }
}

// 0x6fdde0, 0x6fd2c0 (lambda)
// An empty name is refused; a name without an extension gets the kind's
// default one, one with another extension than the kind's is refused (the
// message names it, the kind and the default extension). A name the list
// has (the line's file's name, without regard to case) is saved after a
// question.
// Exact: the refusal's format takes its arguments as plain
// values (0.88 with them made first as named FormatArguments).
void SaveFileScreen::onSaveClicked()
{
    String name(m_nameEdit->getTextNow());
    if (name.Length() == 0) {
        popupOKDialog(localizedText(s_enterFileName), NULL, std::function<void()>());
        return;
    }
    String extension = GetExtension(name);
    if (extension.Length() > 0) {
        if (!m_fileType.pointer->hasExtension(extension)) {
            popupOKDialog(String(s_invalidExtension.GetText(), extension.cString(), fileDescription(m_fileType).GetText(),
                                 m_fileType.pointer->getDefaultExtension()->m_extension.cString())
                              .cString(),
                          NULL, std::function<void()>());
            return;
        }
    } else
        SetExtension(name, m_fileType.pointer->getDefaultExtension()->m_extension.cString());
    int line = m_fileList->find_line_if([&name](const TextPanel::Line *const &line) {
        ref_ptr<GameFileInfo> file(static_cast<GameFileInfo *>(line->m_data.pointer));
        return file.pointer->m_path.m_fileName.EqualsNoCase(name.cString());
    });
    if (line != -1)
        popupYesNoDialog(String(s_overwrite.GetText(), fileDescription(m_fileType).GetText(),
                                name.cString()),
                         [this, name] { saveFile(name); }, [] {});
    else
        saveFile(name);
}

// 0x6fe1d0
// The details' list shows a line "name : value" for each of the chosen
// file's details.
// Same 0.893 (the format's arguments passed as plain
// values): the calls in order; the frame differs, and the executable
// keeps a flag for the copy of the details the loop runs over (not
// understood: TODO(decomp)). Two attempts; left.
void SaveFileScreen::showFileDetails()
{
    ref_ptr<GameFileInfo> file = getLineFile(m_fileList->get_selected_line().pointer);
    m_detailList->clear();
    m_deleteButton->set_enabled(file.pointer != NULL);
    if (file.pointer != NULL) {
        std::vector<std::pair<String, String> > details;
        file.pointer->getDetails(&details);
        for (const std::pair<String, String> &detail : std::vector<std::pair<String, String> >(details)) {
            String text("%s : %s", detail.first.cString(), detail.second.cString());
            m_detailList->append_text(text.cString(), std::vector<TextFontChange>());
        }
    }
}

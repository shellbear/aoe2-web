// savefilescreen.h: the screen a game is saved on (SaveFileScreen, by RTTI):
// what the in-game menu's Save opens (GameScreen::openSaveScreen). A title
// that names the kind of file, a label and the field of the file's name,
// the list of the files of the kind already there, a label and the list of
// the chosen file's details, and three buttons (save, delete, back). Enter
// in the field saves, Escape and the back button take the screen away.
//
// Original path: not known; game/ui/savefilescreen.cpp is provisional, after
// the class. The class name is from RTTI (the vtable at 0x9d8808, slot 0 at
// 0x6fd130); every other name here is ours. Partly reconstructed: the file
// says what it leaves.
//
// The class's own virtual table overrides one slot: the destructor (slot 0,
// 0x6fd130; the destructor itself is 0x6fd070); every other slot is
// ScreenPanel's. What the constructor stores gives its members, at these
// offsets:
//   +0x27c  the columns of the file list (DlcColumns, filescreen.h)
//   +0x288  what the name is saved with              (std::function)
//   +0x2b0  the title                                (TextPanel *)
//   +0x2b4  the name's field                         (EditPanel *)
//   +0x2b8  the files' list                          (ListPanel *)
//   +0x2bc  the details' list                        (ListPanel *)
//   +0x2c0  the files' list's scroll bar             (ScrollBarPanel *)
//   +0x2c4  the save button                          (ButtonPanel *)
//   +0x2c8  the back button                          (ButtonPanel *)
//   +0x2cc  the delete button                        (ButtonPanel *)
//   +0x2d0  the pause the screen holds while it lives (PauseRequest, pauserequest.h)
//   +0x2e4  the kind of file the list shows          (ref_ptr)
// 0x2e8 bytes (GameScreen's new).

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/core/refcounted.h"
#include "engine/strings/strings.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/textpanel.h"
#include "game/ui/filescreen.h"
#include "pauserequest.h"

class ButtonPanel;
class EditPanel;
class GameFileInfo;
class GameFileType;
class ListPanel;
class ScrollBarPanel;
class TextPanel;

class SaveFileScreen : public ScreenPanel {
public:
    // 0x6fc5f0 (2,688 bytes). The members above and the screen's texts; the
    // field shows the name of `file` when there is one (the game's current
    // saved game).
    SaveFileScreen(const ref_ptr<GameFileType> &fileType, const ref_ptr<const GameFileInfo> &file,
                   std::function<void(const String &)> onSave);
    // 0x6fd070 (slot 0, the deleting one, 0x6fd130): the cancel dialog
    // deleted, then the members.
    ~SaveFileScreen() override;

    // 0x6fd590: the confirmed delete of a file: the file deleted, then its
    // line taken out of the list; a failure is shown instead.
    void deleteFile(const ref_ptr<GameFileInfo> &file);
    // 0x6fd6a0: saves under a name: the screen deleted, then the name handed
    // to the save function (a copy of it, the screen being gone).
    void saveFile(const String &name);
    // 0x6fd830: the chosen line's file's name put in the field.
    void setNameFromSelection();
    // 0x6fd8e0: the list filled with the kind's files, the newest first, the
    // field emptied.
    void fillFileList();
    // 0x6fdb40: the file a line of the list stands for (none for no line).
    ref_ptr<GameFileInfo> getLineFile(TextPanel::Line *line);
    // 0x6fdbf0: the delete button: asks whether to delete the chosen file.
    void onDeleteClicked();
    // 0x6fdde0: the save button (and Enter in the field, and a double click
    // in the list): the name checked, given the kind's extension, and saved,
    // after a question when a file of that name is listed.
    void onSaveClicked();
    // 0x6fe1d0: the chosen file's details shown; the delete button enabled
    // when a file is chosen.
    void showFileDetails();

    DlcColumns m_columns;                           // +0x27c
    std::function<void(const String &)> m_onSave;   // +0x288
    TextPanel *m_title;                             // +0x2b0
    EditPanel *m_nameEdit;                          // +0x2b4
    ListPanel *m_fileList;                          // +0x2b8
    ListPanel *m_detailList;                        // +0x2bc
    ScrollBarPanel *m_fileScrollBar;                // +0x2c0
    ButtonPanel *m_saveButton;                      // +0x2c4
    ButtonPanel *m_backButton;                      // +0x2c8
    ButtonPanel *m_deleteButton;                    // +0x2cc
    PauseRequest m_pause;                            // +0x2d0
    ref_ptr<GameFileType> m_fileType;               // +0x2e4
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SaveFileScreen, m_columns) == 0x27c, "");
static_assert(offsetof(SaveFileScreen, m_onSave) == 0x288, "");
static_assert(offsetof(SaveFileScreen, m_title) == 0x2b0, "");
static_assert(offsetof(SaveFileScreen, m_nameEdit) == 0x2b4, "");
static_assert(offsetof(SaveFileScreen, m_fileList) == 0x2b8, "");
static_assert(offsetof(SaveFileScreen, m_detailList) == 0x2bc, "");
static_assert(offsetof(SaveFileScreen, m_fileScrollBar) == 0x2c0, "");
static_assert(offsetof(SaveFileScreen, m_saveButton) == 0x2c4, "");
static_assert(offsetof(SaveFileScreen, m_backButton) == 0x2c8, "");
static_assert(offsetof(SaveFileScreen, m_deleteButton) == 0x2cc, "");
static_assert(offsetof(SaveFileScreen, m_pause) == 0x2d0, "");
static_assert(offsetof(SaveFileScreen, m_fileType) == 0x2e4, "");
static_assert(sizeof(SaveFileScreen) == 0x2e8, "");
#endif

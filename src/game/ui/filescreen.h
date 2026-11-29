// filescreen.h: the screen a file of the game is chosen on (OpenFileScreen, by
// RTTI): the screen the scenario setup opens to pick the scenario a game
// plays. A list of the files the kind of file offers, a list of the details of
// the chosen one, a check box that narrows the list, a text that says which
// kind of file it is, and three buttons (open, delete, back).
//
// Original path: not known; game/ui/filescreen.cpp is provisional, after the
// class. The class name OpenFileScreen is from RTTI (the vtable at 0x9d81c8,
// slot 0 at 0x6f7c50); every other name here is ours. The constructor and
// the methods are reconstructed: the file says what it leaves.
//
// The class's own virtual table overrides one slot: the destructor (slot 0,
// 0x6f7c50); every other slot is ScreenPanel's. What the constructor stores
// gives its members, at these offsets:
//   +0x27c  the columns of the file list (DlcColumns, 8 bytes; see below)
//   +0x284  the files' list                       (ListPanel *)
//   +0x288  the open button                       (ButtonPanel *)
//   +0x28c  the back button                       (ButtonPanel *)
//   +0x290  the delete button                     (ButtonPanel *)
//   +0x294  the check box                         (ButtonPanel *)
//   +0x298  the check box's label                 (LabelPanel *)
//   +0x29c  the details' list                     (ListPanel *)
//   +0x2a0  what a chosen file is told to         (std::function)
//   +0x2c8  what a cancelled choice is told to    (std::function)
//   +0x2f0  the packages the game has             (std::vector)
//   +0x2fc  the kind of file the list shows       (ref_ptr)
// The constructor takes the kind of file, the file to start on (none from the
// scenario setup), the two functions, and the packages.

#pragma once

#include <stddef.h>

#include <functional>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/textpanel.h"
#include "game/filetypes/gamefiletype.h"

class ButtonPanel;
class DlcPackage;
class GameFileInfo;
class GameFileType;
class LabelPanel;
class ListPanel;

// The columns of a file list, one for each package the game's data sets
// offer: 8 bytes, a pointer and a flag. The class is not identified (its
// constructor 0x5d20a0 takes a pointer and sets the flag; 0x5d2220 counts the
// columns, 0x5d25e0 sets them up in a list, 0x6a4170 adds a line to one). The
// campaign editor's screen has one at the same offset (0x6a45xx), so the class
// is shared; its name here is ours.
class DlcColumns {
public:
    DlcColumns(void *unk_0x0);                                          // 0x5d20a0
    // 0x5d2160: the column of an expansion's package (its place among its
    // data set's installed expansions, after the first column), -1 for a
    // package of the base game's kind (+0xc clear) or one not found.
    int getPackageColumn(DlcPackage *package);
    // The number of the packages' columns.
    int getColumnCount();                                                 // 0x5d2220
    // 0x5d2380: the line's pictures: the first column the icon of the data
    // set of the highest number the packages belong to, then, when the
    // columns are shown (m_packageColumnsVisible), each package's icon in its column;
    // `mark` marks them as GetIcon does.
    void setLineIcons(TextPanel::Line *line, const std::vector<ref_ptr<DlcPackage> > &packages, bool mark);
    // Sets the list's columns up: `extra` more after the packages' (24 wide
    // and untitled), which the caller then titles itself.
    void setUpColumns(ListPanel *list, int extra);                      // 0x5d25e0
    // 0x6a4170: fills a line of the list: the packages' pictures
    // (setLineIcons, `mark` as there), the name in the column after them,
    // and the line's data (the file).
    void fillLine(TextPanel::Line *line, const std::vector<ref_ptr<DlcPackage> > &packages, bool mark,
                      const String &name, const ref_ptr<GameFileInfo> &data);

    void *unk_0x0;              // +0x0
    bool m_packageColumnsVisible;               // +0x4
};

// The order of the files in the screens' lists: the newest first (by the
// time the file system gives, the details' +0x10). One type for both
// screens: the sort's instance (std::sort inlined, its _Sort_unchecked at
// 0x6f6df0) lies in filescreen.cpp's span and the save screen calls it too.
// The name is ours.
struct NewestFileFirst {
    bool operator()(const ref_ptr<GameFileInfo> &a, const ref_ptr<GameFileInfo> &b) const
    {
        return b.pointer->m_details.created < a.pointer->m_details.created;
    }
};

class OpenFileScreen : public ScreenPanel {
public:
    // 0x6f6ff0 (3,168 bytes). The members above, and the screen's texts.
    OpenFileScreen(const ref_ptr<GameFileType> &fileType, const ref_ptr<const GameFileInfo> &file,
                   std::function<void(const ref_ptr<const GameFileInfo> &, bool)> onChoose,
                   std::function<void()> onCancel, const std::vector<ref_ptr<DlcPackage> > &packages);
    // Its destructor (slot 0) is the compiler's, left implicit: the
    // executable has only the deleting one, 0x6f7c50, with no virtual table
    // store.

    // 0x6f8160: the confirmed delete of a file: the file deleted, its line
    // taken out of the list and the details shown again; a failure is
    // shown instead.
    void deleteFile(const ref_ptr<const GameFileInfo> &file);
    // 0x6f8250: the list filled with the kind's files that the packages
    // given allow (all for none), the newest first.
    void fillFileList();
    // 0x6f85d0: the back button: the screen deleted, then the cancel
    // function called (a copy of it, the screen being gone).
    void onBackClicked();
    // 0x6f8690: the delete button: asks whether to delete the chosen file.
    void onDeleteClicked();
    // 0x6f88b0: the list's double click: a jump to showFileDetails.
    void onFileListDoubleClicked();
    // 0x6f88c0: the open button (and the release of a line): a file whose
    // packages are not installed asks for them in the Steam store; another
    // deletes the screen and is handed to the choice function, with the
    // check box's state.
    void onOpenClicked();
    // 0x6f8bf0: the chosen file's details shown; the open and delete
    // buttons enabled when a file is chosen, the check box shown for a
    // saved game outside the multiplayer saves' place.
    void showFileDetails();

    DlcColumns m_columns;                   // +0x27c
    ListPanel *m_fileList;                  // +0x284
    ButtonPanel *m_openButton;              // +0x288
    ButtonPanel *m_backButton;              // +0x28c
    ButtonPanel *m_deleteButton;            // +0x290
    ButtonPanel *m_checkBox;                // +0x294
    LabelPanel *m_checkBoxLabel;            // +0x298
    ListPanel *m_detailList;                // +0x29c
    std::function<void(const ref_ptr<const GameFileInfo> &, bool)> m_onChoose;  // +0x2a0
    std::function<void()> m_onCancel;       // +0x2c8
    std::vector<ref_ptr<DlcPackage> > m_packages;   // +0x2f0
    ref_ptr<GameFileType> m_fileType;       // +0x2fc
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DlcColumns, unk_0x0) == 0x0, "");
static_assert(offsetof(DlcColumns, m_packageColumnsVisible) == 0x4, "");
static_assert(sizeof(DlcColumns) == 0x8, "");
static_assert(offsetof(OpenFileScreen, m_columns) == 0x27c, "");
static_assert(offsetof(OpenFileScreen, m_fileList) == 0x284, "");
static_assert(offsetof(OpenFileScreen, m_openButton) == 0x288, "");
static_assert(offsetof(OpenFileScreen, m_backButton) == 0x28c, "");
static_assert(offsetof(OpenFileScreen, m_deleteButton) == 0x290, "");
static_assert(offsetof(OpenFileScreen, m_checkBox) == 0x294, "");
static_assert(offsetof(OpenFileScreen, m_checkBoxLabel) == 0x298, "");
static_assert(offsetof(OpenFileScreen, m_detailList) == 0x29c, "");
static_assert(offsetof(OpenFileScreen, m_onChoose) == 0x2a0, "");
static_assert(offsetof(OpenFileScreen, m_onCancel) == 0x2c8, "");
static_assert(offsetof(OpenFileScreen, m_packages) == 0x2f0, "");
static_assert(offsetof(OpenFileScreen, m_fileType) == 0x2fc, "");
static_assert(sizeof(OpenFileScreen) == 0x300, "");
#endif

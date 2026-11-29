// styledpanel.h: a panel drawn in a style of the game's interface
// (StyledPanel, by RTTI): its background picture or bevel, the colours of
// its texts, its cursor and the pictures of its buttons, all read from an
// interface skin (a .sin file, sinfile.h); the panels it makes for itself
// (texts, buttons, lists, scroll bars, sliders), and the scaling of the
// rectangles of its children from the size it is designed for. The screens
// and the dialogs are styled panels.
//
// Original path: not known; engine/ui/styledpanel.h is provisional, after the
// class. It is the TEasy_Panel of the original Age of Empires reworked: the
// same info file (the skin), the same create_ functions and popup dialogs;
// the names of those are TEasy_Panel's, the other names are ours. Its
// functions lie in engine/ui/styledpanel.cpp, from 0x48c840 to 0x491db0.
// Partly reconstructed: styledpanel.cpp lists what is written.
//
// The four fonts a text is made with (FontSet) and the text panels are in
// textpanel.h.

#pragma once

#include <stddef.h>

#include <array>
#include <functional>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/textstyle.h"

class ButtonPanel;
class DropDownPanel;
class LabelPanel;
class ListPanel;
class MessageDialog;
class PicturePanel;
class ScrollBarPanel;
class TShape;
class VerticalSliderPanel;

class StyledPanel : public Panel {
public:
    // A panel drawing into its parent's render area, or the game's for a
    // panel without a parent. Its design size is the position's maximum
    // size.
    StyledPanel(Panel *parent, const PanelPosition &position, const char *name);    // 0x48cc50
    // Lets go of the wait cursor and of the font and the background.
    ~StyledPanel() override;                                                        // 0x48d1d0 (0x48d2a0 deleting)

    // Whether the rectangles of the children are scaled (set_design_position).
    // Inline: 0x47a580 is the copy kept out of line (DialogPanel's file, the
    // first that needed the virtual table).
    bool scales_children() override { return m_scalesChildren; }                    // slot 13, 0x47a580
    // A rectangle in the panel's design units, scaled and placed.
    void set_design_position(int x, int y, int width, int height) override;         // slot 14, 0x4916c0
    // The background: the skin's picture, tiled, centred or stretched, or
    // Panel's; and the bevel over it.
    void draw_background(ui::DrawContext &context) override;                            // slot 16, 0x490490
    // The rollover help of the child under the mouse, in the help text.
    int handle_update() override;                                                   // slot 17, 0x490890
    // A press anywhere drops the help text's text; the mouse moving over the
    // panel sets the cursor.
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x4907c0
    int handle_mouse_move(int x, int y, int control, int shift) override;           // slot 28, 0x490800
    // A panel that takes text turns the input method on while it has the
    // focus.
    void on_focus(unsigned char focused) override;                                      // slot 48, 0x490a30
    // A popup dialog's buttons close it.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x48d430

    // The creators of TEasy_Panel's form: the panel made in *out, and true.
    virtual bool create_vert_slider(Panel *parent, Panel **out, int positions, int lineStep, int pageStep, int x,
                                    int y, int width, int height);                 // slot 52, 0x490250
    // Slot 53 is not of that form: it returns the button it makes (a
    // picture button at a rectangle in design units, with a sound; the
    // diplomacy dialog's stance buttons pass 0 for unk1 and notifyId).
    virtual ButtonPanel *create_picture_button(Panel *parent, int unk1, int x, int y, int width, int height,
                                               int sound, int notifyId);           // slot 53, 0x48f440
    virtual bool create_input(Panel *parent, Panel **out, int initialText, int maxLength, int kind, int x, int y, int width,
                              int height, int font);                           // slot 54, 0x48edd0
    // The two create_picture overloads are declared in the other order than
    // their slots: this compiler gives overloaded virtuals their slots in
    // reverse order of declaration (declared the slots' way, the
    // name's form takes slot 55 and LoadSlide calls 0xdc, the executable
    // 0xe0 at 0x6b2d1c).
    // Slot 56 is not of that form either: it returns the picture panel it
    // makes, of a shape's name or resource, at a rectangle in design units,
    // showing the frames from `first` to `last` (one frame when `last` is
    // not after it), over the panel's background picture or a colour.
    virtual PicturePanel *create_picture(Panel *parent, const char *name, int resourceId, int x, int y, int width,
                                         int height, int first, int last, unsigned int frameTime,
                                         char backgroundKind, unsigned char backgroundColor); // slot 56, 0x48f330
    // Slot 55 returns the picture panel it makes too, of a shape it does not
    // own, as slot 56 does.
    virtual PicturePanel *create_picture(Panel *parent, TShape *shape, int x, int y, int width, int height,
                                         int first, int last, unsigned int frameTime, char backgroundKind,
                                         unsigned char backgroundColor);        // slot 55, 0x48f1c0
    virtual bool create_time_line(Panel *parent, Panel **out, int x, int y, int width, int height, int font1,
                                  int font2, int font3, int font4, int unk1, int unk2); // slot 57, 0x490130
    // Places a child at a rectangle given in the panel's design units.
    virtual void set_child_position(Panel *child, int x, int y, int width, int height); // slot 58, 0x491040

    // The skin's bevel colours.
    std::array<ui::Color, 6> &GetBevelColors();                                     // 0x48d2d0
    // A text of the string tables by its number ("" for none, -2).
    static const char *GetString(int id);                                           // 0x48d2e0
    void SetBevelColors(const std::array<ui::Color, 6> &colors);                    // 0x48d330
    // The colours of the texts with the focus, of the labels the panel
    // makes, of the texts in a state, and of the texts.
    void SetFocusColors(const ui::Color &foreground, const ui::Color &background);  // 0x48d360
    void SetLabelColors(const ui::Color &foreground, const ui::Color &background);  // 0x48d390
    void SetLabelStyle(ui::TextStyle::Style style);                                 // 0x48d3c0
    void SetStateColors(const ui::Color &foreground, const ui::Color &background);  // 0x48d3d0
    void SetTextColors(const ui::Color &foreground, const ui::Color &background);   // 0x48d400

    // Gives a text the panel's text colours (style DropShadow).
    void apply_text_colors(TextPanel *text);                                        // 0x48d550
    // Lets go of the wait cursor (set_wait_cursor) for the normal one.
    void clear_wait_cursor();                                                       // 0x48d590
    // In help mode (the wait cursor is shown) a press drops the cursor and,
    // for the left button, shows the help of the panel under the mouse in a
    // dialog; true when it did.
    int context_help(unsigned char button, int x, int y);                         // 0x48d630
    // A help dialog of a panel's name, a text and the sound of a help (the
    // same argument order as THelpDialog's constructor, 0x6ad4e0).
    void show_help(const char *name, const char *text, int id, int x, int y);       // 0x48d7b0
    // Makes a text panel: a child of `parent` at a rectangle in design
    // units, with the fonts of its four states, aligned to the left or
    // centred, wrapped to its width or not, showing `text` or, when
    // `textId` is not negative, the text of that number with `text` as its
    // arguments.
    TextPanel *create_text(Panel *parent, const char *text, int x, int y, int width, int height,
                           const FontSet &fonts, bool centred, bool unk, bool wordWrap, int textId,
                           bool isTech);                                              // 0x48ff40
    // The same in the panel, at a rectangle, aligned to the left.
    TextPanel *create_text(const char *text, const ui::Rect &rect, const FontSet &fonts); // 0x48ddc0
    // The text of a number of the string tables, in the font of an index:
    // the panel made in *out.
    bool create_text(Panel *parent, Panel **out, int textId, int x, int y, int width, int height, int font,
                     bool centred, bool unk, bool wordWrap);                        // 0x48fcc0
    // The same of a text, in the font of an index, for a text panel of a
    // number.
    bool create_text(Panel *parent, Panel **out, const char *text, int x, int y, int width, int height,
                     const int &font, bool centred, bool unk, bool wordWrap, int textId, bool isTech); // 0x48fdb0
    // The same without the text's number.
    bool create_text(Panel *parent, Panel **out, const char *text, int x, int y, int width, int height, int font,
                     bool centred, bool unk, bool wordWrap);                        // 0x48fe60
    // A text of a number of the string tables, in a set of fonts given.
    TextPanel *create_text(Panel *parent, int textId, int x, int y, int width, int height, const FontSet &fonts,
                           bool centred, bool unk, bool wordWrap, int helpId, bool isTech); // 0x48fed0
    // Makes a scroll bar for a text panel, 20 wide (create_scrollbar), which
    // the text panel owns.
    ScrollBarPanel *create_auto_scrollbar(TextPanel *text);                         // 0x48d840
    // The same for a width: a scroll bar of `width` that the text panel owns.
    ScrollBarPanel *create_auto_scrollbar(TextPanel *text, int width);              // 0x48d870
    // A check box at a point in design units, of the interface's check box
    // size (0xaace84 by 0xaace88), which calls `toggled` with its state.
    ButtonPanel *create_check_box(const ui::Position &position, std::function<void(bool)> toggled); // 0x48d8a0
    // A drop-down list at a point in design units, 24 high, in the font 11.
    DropDownPanel *create_drop_down(const ui::Position &position, int width);       // 0x48d940
    // An input field at a point in design units, 24 high.
    Panel *create_input(const ui::Position &position, int width);                   // 0x48d960
    // A label of a text key at a point in design units, 24 high, in the font
    // 11, left and centred.
    LabelPanel *create_label(const LocalizedString &text, const ui::Position &position, int width); // 0x48d9b0
    // A list of a rectangle in design units, in the font 11.
    ListPanel *create_list(const ui::Rect &rect);                                   // 0x48db40
    // A text of a width at a point in design units, 50 high, in the font 1,
    // centred.
    TextPanel *create_text(const char *text, const ui::Position &position, int width); // 0x48db60
    // A text panel of a panel, of a rectangle and a set of fonts, with the
    // panel's bevel and the interface's darker background.
    TextPanel *create_text(Panel *parent, const ui::Rect &rect, const FontSet &fonts); // 0x48dc20
    // A button of the interface's size at a point in design units, of a
    // text key (its key, its number or its text).
    ButtonPanel *create_button(const LocalizedString &text, const ui::Position &position,
                               const std::function<void()> &pressed);               // 0x48dd20
    // A text button of the string tables' texts (the second's, when it is
    // not 0, for its second state; the first's otherwise), made as the one
    // below, which runs `pressed` when it is pressed (its m_onClick). It
    // pops 0x50 bytes: ten numbers and the function.
    ButtonPanel *create_button(Panel *parent, int textId, int textId2, int x, int y, int width, int height,
                               int font, int sound, int notifyId, std::function<void()> pressed); // 0x48ddf0
    // Makes a text button: a child of `parent` at a rectangle in design
    // units, with a text (and one for its second state, when not null) in a
    // font of the font manager, the panel's text colours, a sound of the
    // game's sound effects (-1 for none), and what it tells its parent; on a
    // solid background, and with the panel's bevel when it uses bevels.
    ButtonPanel *create_button(Panel *parent, const char *text, const char *text2, int x, int y, int width,
                               int height, int font, int sound, int notifyId);     // 0x48df30
    // Makes a check box: a button of two states, at a rectangle in design
    // units, with the button pictures' frames 0 and 2 for its two states, a
    // sound and what it tells its parent as create_button's, and the
    // panel's bevel when it uses bevels.
    ButtonPanel *create_check_box(Panel *parent, int x, int y, int width, int height, int sound,
                                  int notifyId);                                    // 0x48e2c0
    // Makes a drop-down list at a rectangle in design units, in the panel's
    // colours, bevels and button pictures; its list shows the background of
    // `background` (of `parent` when null) under the interface's
    // background colour. The font is looked up and not used.
    DropDownPanel *create_drop_down(Panel *parent, int x, int y, int width, int height, int font,
                                    Panel *background);                             // 0x48e5b0
    // Makes an input field at a rectangle in design units: a panel of the
    // executable's EditPanel (0x248 bytes, its constructor 0x486840), in the
    // font 11. The three numbers and four flags are not understood yet
    // (0x48d960 passes 0, -1, 0 and false, false, true, false).
    Panel *create_input(Panel *parent, int initialText, int maxLength, int kind, const ui::Rect &rect, bool useIme, bool imeOpen,
                        bool rememberImeOpen, bool isPassword);                                      // 0x48ec10
    // Makes a list at a rectangle in design units, in a font of the font
    // manager (10 for -1) and the panel's colours.
    ListPanel *create_list(Panel *parent, int x, int y, int width, int height, int font); // 0x48ef90
    // Makes a scroll bar at a rectangle in design units, for a text panel
    // (null for none), which then owns it; `positions` is its number of
    // positions.
    ScrollBarPanel *create_scrollbar(Panel *parent, TextPanel *list, int positions, int x, int y, int width,
                                     int height);                                   // 0x48fa90
    // Makes a vertical slider at a rectangle in design units: `positions`
    // positions, moved by `lineStep` (its arrows) and by `pageStep` (a
    // page).
    VerticalSliderPanel *create_vert_slider(Panel *parent, int positions, int lineStep, int pageStep, int x, int y,
                                            int width, int height);                 // 0x490280
    // The scale of the panel's width and height from its design size (1 when
    // it does not scale).
    float get_x_scale();                                                            // 0x4906f0
    float get_y_scale();                                                            // 0x490740
    // The background picture, and the skin's popup information: the .sin
    // file's name and its resource id (set_popup_info).
    TShape *get_background_picture();                                               // 0x490790
    const char *get_popup_info_name();                                              // 0x4907a0
    int get_popup_info_id();                                                        // 0x4907b0
    // Shows a message over the screen, and calls `closed` when it is closed.
    // The second argument is not read.
    void popupOKDialog(const char *text, const char *unused, std::function<void()> closed); // 0x490a60
    // The message boxes the other dialogs show: one of three buttons (the
    // message box's kind 4: OK, Cancel and No), each calling a function, or
    // one of two (kind 2), the text of the string tables' number `textId`
    // or as it is. `name` names the panel in the panel system, and so picks
    // its skin; "YesNoCancelDialog" or "YesNoDialog" for none.
    void popupYesNoCancelDialog(const String &text, const std::function<void()> &onOK,
                                const std::function<void()> &onCancel,
                                const std::function<void()> &onNo);                 // 0x490b60
    void popupYesNoCancelDialog(int textId, const char *name);                      // 0x490c40
    void popupYesNoCancelDialog(const char *text, const char *name);                // 0x490c60
    void popupYesNoDialog(int textId, const char *name);                            // 0x490d50
    MessageDialog *popupYesNoDialog(const char *text, const char *name);            // 0x490da0
    // The `unused` argument is not read.
    MessageDialog *popupYesNoDialog(const char *text, const char *unused, const char *name); // 0x490e60
    void popupYesNoDialog(const String &text, std::function<void()> onYes, std::function<void()> onNo); // 0x490f20
    // Deletes the font and lets go of the background picture.
    void release_resources();                                                       // 0x4910a0
    // A point, a rectangle and a size in design units, scaled to the panel.
    ui::Position scale_position(const ui::Position &position);                      // 0x4910f0
    ui::Rect scale_rect(const ui::Rect &rect);                                      // 0x491190
    ui::Position scale_size(const ui::Position &size);                              // 0x4911e0
    // How the background picture is drawn: 0 and 2 tiled, 1 centred, 3 not
    // at all (Panel's background), other values from the corner.
    void set_background_mode(int mode);                                             // 0x491240
    void set_design_size(const ui::Position &size);                                 // 0x491250
    // The text panel the rollover help of the children is shown in, and
    // whether it stays shown without a help.
    void set_help_text(TextPanel *text, bool alwaysShown);                          // 0x491270
    // Whether the rectangles of the children are scaled to the panel's size
    // when it is drawn (MessageDialog::setup clears it).
    void set_scaling(bool scaling);                                                 // 0x491290
    // The background picture, of a file (".slp" added) or else of a
    // resource; false when there is none.
    bool set_background(const char *name, int resourceId, int storagePoint);           // 0x4912a0
    // The pictures of the buttons, of a shape file (".shp" added when the
    // name has no extension) or else of a resource.
    void set_button_pics(const char *name, int resourceId);                         // 0x4914c0
    // Margins kept out of the scaled area.
    void set_margins(bool on, int left, int top, int right, int bottom);           // 0x491720
    void set_popup_info(const char *name, int id);                                  // 0x491760
    void set_use_bevels(bool use);                                                  // 0x491790
    void set_draw_bevel(bool draw);                                                 // 0x4917a0
    // Reads the panel's skin (a .sin file of a name, or a resource) and
    // takes its background, palette, cursor, colours and button pictures.
    void set_info_file(const char *name, int resourceId, int storagePoint);         // 0x4917b0
    // Shows the wait cursor over the panel.
    void set_wait_cursor();                                                         // 0x491c20
    // Gives a text the styles of the panel's labels.
    void set_label_styles(TextPanel *text);                                         // 0x491cc0

    ui::Position m_designSize;                      // +0x130
    int m_marginLeft;                               // +0x138
    int m_marginRight;                              // +0x13c
    int m_marginTop;                                // +0x140
    int m_marginBottom;                             // +0x144
    bool m_scalesChildren;                          // +0x148
    bool m_scaling;                                 // +0x149, true
    int m_backgroundMode;                           // +0x14c
    ref_ptr<TShape> m_backgroundPicture;            // +0x150
    ref_ptr<RefCounted> m_cursors;                  // +0x154, the skin's cursors
    bool m_useBevels;                               // +0x158
    bool m_drawBevel;                               // +0x159
    ui::Color m_textColor;                          // +0x15c
    ui::Color m_textBackgroundColor;                // +0x164
    ui::Color unk_0x16c;                            // +0x16c
    ui::Color m_focusColor;                         // +0x174
    ui::Color m_focusBackgroundColor;               // +0x17c
    ui::Color m_stateColor;                         // +0x184
    ui::Color m_stateBackgroundColor;               // +0x18c
    ui::TextStyle m_labelStyle;                     // +0x194
    ui::TextStyle m_inverseLabelStyle;                        // +0x1ac
    String m_popupInfoName;                         // +0x1c4
    int m_popupInfoId;                              // +0x1d0
    ref_ptr<TShape> m_buttonPics;                   // +0x1d4
    bool m_takesText;                               // +0x1d8, the input method follows the focus
    bool m_waitCursor;                              // +0x1d9
    bool m_fontShared;                              // +0x1da
    HGDIOBJ m_font;                                 // +0x1dc
    ui::Color unk_0x1e0;                            // +0x1e0
    bool m_helpTextAlwaysShown;                    // +0x1e8
    TextPanel *m_helpText;                          // +0x1ec
    PanelHelp m_shownRolloverHelp;                            // +0x1f0, the help shown last
    bool unk_0x200;                                 // +0x200, true
    std::array<ui::Color, 6> m_bevelColors;         // +0x204
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(StyledPanel, m_designSize) == 0x130, "");
static_assert(offsetof(StyledPanel, m_marginLeft) == 0x138, "");
static_assert(offsetof(StyledPanel, m_scalesChildren) == 0x148, "");
static_assert(offsetof(StyledPanel, m_backgroundMode) == 0x14c, "");
static_assert(offsetof(StyledPanel, m_backgroundPicture) == 0x150, "");
static_assert(offsetof(StyledPanel, m_useBevels) == 0x158, "");
static_assert(offsetof(StyledPanel, m_textColor) == 0x15c, "");
static_assert(offsetof(StyledPanel, m_labelStyle) == 0x194, "");
static_assert(offsetof(StyledPanel, m_popupInfoName) == 0x1c4, "");
static_assert(offsetof(StyledPanel, m_buttonPics) == 0x1d4, "");
static_assert(offsetof(StyledPanel, m_font) == 0x1dc, "");
static_assert(offsetof(StyledPanel, m_helpText) == 0x1ec, "");
static_assert(offsetof(StyledPanel, m_shownRolloverHelp) == 0x1f0, "");
static_assert(offsetof(StyledPanel, m_bevelColors) == 0x204, "");
static_assert(sizeof(StyledPanel) == 0x234, "");
#endif

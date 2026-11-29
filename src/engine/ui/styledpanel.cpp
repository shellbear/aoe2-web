// styledpanel.cpp: a panel drawn in a style of the game's interface
// (styledpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x48c840 to 0x491db0: the cursors' file (engine/ui/standardcursors.cpp,
// whose last function is a template instance at 0x48c7b0) lies in front,
// TextPanel's file (engine/ui/textpanel.cpp) behind. The compiler emitted the
// functions in the order of their decorated names: the constructors (FontSet's
// two kept out of line, SinFile's, the class's own), the destructors (that of
// a FormattedText, SinFile's and the class's), the deleting destructor, then
// the members, those with a capital initial first. The names fit that order,
// except the creators: the old ones with an out parameter (the virtual ones)
// and the newer ones that return the panel share TEasy_Panel's names, which
// the order does not explain for all of them. TODO(decomp): 0x48c6a0, which
// only create_drop_down calls (std::vector<ref_ptr<ui::Drawable> >'s
// construction from a range, for its initializer list), and 0x48c7b0, which
// it calls, are probably this unit's: the template instances it is the first
// to need, in front of its constructors. The unit would then start at
// 0x48c6a0.
//
// FontSet's two constructors kept out of line at the unit's start (0x48c840
// and 0x48c940) are written and claimed first. In the unit but
// not written here, as the compiler writes it: 0x48d2a0 (the deleting
// destructor). The destructors
// of a FormattedText and of a SinFile (0x48d080, 0x48d0e0) are claimed with
// KEPT_OUT_OF_LINE_CALLED.
//
// Written here, in address order (the score tools/compare.py gives each):
// the short creators that return the panel (0x48d870 to 0x48dd20), the
// input field's full creator (0x48ec10), the input field with an out
// parameter (0x48edd0, slot 54), the forms of create_text (0x48fcc0 to
// 0x48fed0), the time line with an out parameter (0x490130, slot 57), the
// vertical slider with one (0x490250, slot 52), the popup dialogs
// (0x490b60 to 0x490f20), set_child_position (0x491040, slot 58), and the
// help's context_help and show_help (0x48d630, 0x48d7b0: show_help is exact;
// context_help's PanelHelp and its branches sit four bytes apart from the
// executable's, which keeps the same instructions).
//
// The creators the options of the main menu use are written (0x48d840,
// 0x48ddf0 to 0x48ef90, 0x48fa90, 0x490280). Their looks (looks.h) differ
// from the executable's in two ways that come from looks.h: here /sdl zeroes
// a button's look (ButtonLook) where it is a local, which the executable
// does not (create_button, create_check_box); and the drop-down list's look
// (DropDownLook) is destroyed in place, where the executable calls its
// destructor (0x47b030, create_drop_down). (Tried: declaring that
// destructor and defining it in dropdownpanel.cpp gives create_drop_down 0.902
// to 0.932 but costs TechTreeScreen's constructor, which the executable
// expands it in, 0.816 to 0.813; reverted.) The pointers that hold a new
// drawable while a look takes it are named locals here, temporaries in the
// executable (as in buttonlook.cpp): /sdl zeroes them first here.
//
// Things the compare tool scores below 0.90, with the difference understood:
// create_button of a LocalizedString (0x48dd20) and create_input (0x48ec10)
// keep the button or field size in arguments this build reads later; the
// same values are passed.

#include "engine/ui/styledpanel.h"

#include "game/ui/timelinepanel.h"

#include <stddef.h>
#include <string.h>

#include <array>
#include <new>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "x87.h"
#include "engine/core/errors.h"
#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/cursor.h"
#include "engine/render/cursorset.h"
#include "engine/render/mousepointer.h"
#include "engine/render/palette.h"
#include "engine/render/shape.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/border.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/inputpanel.h"
#include "engine/ui/layereddrawable.h"
#include "engine/ui/labelpanel.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/looks.h"
#include "engine/ui/messagedialog.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelbackgrounddrawable.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/picturepanel.h"
#include "engine/ui/rectborder.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/shapeimagedrawable.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/standardcursors.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/textstyle.h"
#include "game/game.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/helpdialog.h"
#include "game/ui/helptext.h"
#include "paletteresource.h"
#include "sinfile.h"
#include "keptoutofline.h"

// The interface's size of a check box (0xaace84, 0xaace88): data of an
// engine/ui file of the interface's sizes that is not identified yet (in
// front of the screen's design size, 0xaace8c; 24 by 24). Defined in
// src/Decomp/Data.cpp when that file is known. The buttons' size (0xaace7c,
// 150, and 0xaace80, 30) is defined there already.
extern int g_buttonWidth;
extern int g_buttonHeight;
extern int g_checkBoxWidth;
extern int g_checkBoxHeight;

// Defined here.

namespace {

// The formatting into a buffer the executable inlines everywhere, with a
// size of 0x1000 whatever the buffer's (as engine/result.cpp's FormatPlace).
inline unsigned int FormatPath(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// A text of the string tables by its number, "" for none (the body of
// GetString, 0x48d2e0, which the creators below expand rather than call).
inline const char *StringOfId(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

} // namespace

// 0x48c840
// Every state in the font of the index the caller holds (textpanel.h),
// fetched again for each state: the default's fonts first (FontSet(), kept
// out of line below). Same 0.793: the executable calls FontSet() (0x48c940)
// where this compiler expands the inline constructor it delegates to; the
// four fetches and stores are the executable's in order (written out: the
// loop form scored 0.743). Rule 2: inlining only. `#pragma
// inline_depth` around it keeps FontSet() out of line only at depth 0,
// which calls the four ref_ptr assignments too (0.646); depths 1 to 3 change
// nothing. No other form found (one try).
FontSet::FontSet(EachState each) : FontSet()
{
    m_fonts[0] = g_fontManager->GetFont(each.index);
    m_fonts[1] = g_fontManager->GetFont(each.index);
    m_fonts[2] = g_fontManager->GetFont(each.index);
    m_fonts[3] = g_fontManager->GetFont(each.index);
}

// 0x48c940
// FontSet's default constructor (textpanel.h: every state in the font 9),
// kept out of line here and called by the one above and by the screens'
// constructors (the history's, the tech tree's, its pop-up help's setup,
// the objectives dialog's).
KEPT_OUT_OF_LINE_CALLED(FontSet::FontSet);

// 0x48ca10
// SinFile's constructor (sinfile.h): every member's own. Inline in the
// original, where the compiler kept this one copy out of line; every caller
// calls it, so it is defined here.
SinFile::SinFile()
{
}

// 0x48cc50
StyledPanel::StyledPanel(Panel *parent, const PanelPosition &position, const char *name)
    : Panel(name, parent, parent != NULL ? parent->m_renderArea : g_game->draw_area, position),
      m_designSize(0, 0),
      m_scaling(true),
      m_backgroundMode(0)
{
    set_design_size(ui::Position(position.m_maxWidth, position.m_maxHeight));
    m_marginLeft = 0;
    m_marginRight = 0;
    m_marginTop = 0;
    m_marginBottom = 0;
    m_scalesChildren = false;
    m_useBevels = false;
    m_drawBevel = false;
    m_textColor = g_uiColors[ColorPreset::White];
    m_textBackgroundColor = g_uiColors[ColorPreset::Black];
    m_focusColor = g_uiColors[ColorPreset::Beige];
    m_focusBackgroundColor = g_uiColors[ColorPreset::Black];
    m_stateColor = g_uiColors[ColorPreset::White];
    m_stateBackgroundColor = g_uiColors[ColorPreset::Black];
    m_labelStyle.m_forgroundColor = g_uiColors[ColorPreset::White];
    m_labelStyle.m_backgroundColor = g_uiColors[ColorPreset::Black];
    m_labelStyle.m_style = ui::TextStyle::DropShadow;
    m_inverseLabelStyle.m_forgroundColor = g_uiColors[ColorPreset::Black];
    m_inverseLabelStyle.m_backgroundColor = g_uiColors[ColorPreset::White];
    m_inverseLabelStyle.m_style = ui::TextStyle::DropShadow;
    m_popupInfoName = "";
    m_popupInfoId = -1;
    m_takesText = false;
    m_waitCursor = false;
    m_fontShared = false;
    m_font = NULL;
    unk_0x1e0 = g_uiColors[ColorPreset::Black];
    m_helpText = NULL;
    m_helpTextAlwaysShown = false;
    unk_0x200 = true;
}

// 0x48d080
// FormattedText's destructor (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(FormattedText::~FormattedText);

// 0x48d0e0
// SinFile's destructor, likewise.
KEPT_OUT_OF_LINE_CALLED(SinFile::~SinFile);

// 0x48d1d0, 0x48d2a0 (deleting)
StyledPanel::~StyledPanel()
{
    clear_wait_cursor();
    release_resources();
}

// 0x48d2d0
std::array<ui::Color, 6> &StyledPanel::GetBevelColors()
{
    return m_bevelColors;
}

// 0x48d2e0
const char *StyledPanel::GetString(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x48d330
void StyledPanel::SetBevelColors(const std::array<ui::Color, 6> &colors)
{
    m_bevelColors = colors;
}

// 0x48d360
void StyledPanel::SetFocusColors(const ui::Color &foreground, const ui::Color &background)
{
    m_focusColor = foreground;
    m_focusBackgroundColor = background;
}

// 0x48d390
void StyledPanel::SetLabelColors(const ui::Color &foreground, const ui::Color &background)
{
    m_labelStyle.m_forgroundColor = foreground;
    m_labelStyle.m_backgroundColor = background;
}

// 0x48d3c0
void StyledPanel::SetLabelStyle(ui::TextStyle::Style style)
{
    m_labelStyle.m_style = style;
}

// 0x48d3d0
void StyledPanel::SetStateColors(const ui::Color &foreground, const ui::Color &background)
{
    m_stateColor = foreground;
    m_stateBackgroundColor = background;
}

// 0x48d400
void StyledPanel::SetTextColors(const ui::Color &foreground, const ui::Color &background)
{
    m_textColor = foreground;
    m_textBackgroundColor = background;
}

// 0x48d430
// The buttons of the popup dialogs close them.
int StyledPanel::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL && from->m_name.cString() != NULL) {
        if (strcmp(from->m_name.cString(), "OKDialog") == 0) {
            if (action == 0 || action == 1)
                g_panelSystem->deletePanel("OKDialog");
            return 1;
        }
        if (strcmp(from->m_name.cString(), "YesNoDialog") == 0) {
            if (action == 0 || action == 1)
                g_panelSystem->deletePanel("YesNoDialog");
            return 1;
        }
        if (strcmp(from->m_name.cString(), "YesNoCancelDialog") == 0) {
            if (action == 0 || action == 1 || action == 2)
                g_panelSystem->deletePanel("YesNoCancelDialog");
            return 1;
        }
    }
    return Panel::action(from, action, value1, value2);
}

// 0x48d550
void StyledPanel::apply_text_colors(TextPanel *text)
{
    if (text != NULL) {
        text->set_colors(m_textColor, m_textBackgroundColor);
        text->m_styles[0].m_style = ui::TextStyle::DropShadow;
        text->m_styles[1].m_style = ui::TextStyle::DropShadow;
    }
}

// 0x48d590
// 0.954 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak).
__declspec(safebuffers) void StyledPanel::clear_wait_cursor()
{
    if (m_waitCursor) {
        m_waitCursor = false;
        ref_ptr<Cursor> cursor = StandardCursors::Get()->GetCursor(0);
        m_cursor = cursor;
    }
}

// 0x48d630
// The wait cursor is dropped (and the normal cursor put back) by the first
// press; with the left button the help of the panel under the mouse follows,
// in a dialog. (tools/compare.py: same 0.75, 106 instructions against the
// executable's 109: this build puts the help four bytes further down the
// frame and lays the two branches out the other way round; the calls and the
// values are the same.) 0.766 with the cursor assigned from the
// temporary, released at once as the executable does (not a named local
// kept to the end). Left: the help, which the executable builds zeroed and
// moves a String temporary into (tried: an assignment then the number,
// 0.769 with eleven instructions more; not kept).
int StyledPanel::context_help(unsigned char button, int x, int y)
{
    if (m_waitCursor != true)
        return 0;
    m_waitCursor = false;
    m_cursor = StandardCursors::Get()->GetCursor(0);
    if (button == 1) {
        PanelHelp help("", -1);
        if (get_help_info(help, x, y))
            show_help(m_name.cString(), help.text.cString(), help.id, x, y);
    }
    return 1;
}

// 0x48d7b0
// Nothing is shown for an empty text. (The executable news the dialog: the
// memset before the constructor is /sdl's, and the null test the new's.)
void StyledPanel::show_help(const char *name, const char *text, int id, int x, int y)
{
    if (text == NULL || *text == '\0')
        return;
    new THelpDialog(this, name, text, id, x, y);
}

// 0x48d840
ScrollBarPanel *StyledPanel::create_auto_scrollbar(TextPanel *text)
{
    ScrollBarPanel *scrollBar = create_scrollbar(text, text, 0, 0, 0, 20, 0);
    text->set_scroll_bar(scrollBar, true);
    return scrollBar;
}

// 0x48d870
// The same as the creator above for a width, written again rather than
// called: the executable inlines neither.
ScrollBarPanel *StyledPanel::create_auto_scrollbar(TextPanel *text, int width)
{
    ScrollBarPanel *scrollBar = create_scrollbar(text, text, 0, 0, 0, width, 0);
    text->set_scroll_bar(scrollBar, true);
    return scrollBar;
}

// 0x48d8a0
// The interface's check box: the size at 0xaace84 by 0xaace88, the sound 28.
ButtonPanel *StyledPanel::create_check_box(const ui::Position &position, std::function<void(bool)> toggled)
{
    ButtonPanel *button = create_check_box(this, position.x, position.y, g_checkBoxWidth, g_checkBoxHeight, 0x1c, 0);
    button->m_onToggle = toggled;
    return button;
}

// 0x48d940
DropDownPanel *StyledPanel::create_drop_down(const ui::Position &position, int width)
{
    return create_drop_down(this, position.x, position.y, width, 0x18, 0xb, NULL);
}

// 0x48d960
Panel *StyledPanel::create_input(const ui::Position &position, int width)
{
    return create_input(this, 0, -1, 0, ui::Rect(position.x, position.y, width, 0x18), false, false, true, false);
}

// 0x48d9b0
// The label's style: the panel's label style, the font 11, left and centred,
// on one line.
LabelPanel *StyledPanel::create_label(const LocalizedString &text, const ui::Position &position, int width)
{
    return new LabelPanel(this, LabelStyle(text, ui::Rect(position.x, position.y, width, 0x18), m_labelStyle,
                                           g_fontManager->GetFont(0xb), ui::Alignment::Horizontal::Left,
                                           ui::Alignment::Vertical::Center, false));
}

// 0x48db40
ListPanel *StyledPanel::create_list(const ui::Rect &rect)
{
    return create_list(this, rect.x, rect.y, rect.width, rect.height, 0xb);
}

// 0x48db60
// The font 1, centred, 50 high.
TextPanel *StyledPanel::create_text(const char *text, const ui::Position &position, int width)
{
    TextPanel *panel = create_text(text, ui::Rect(position.x, position.y, width, 0x32), FontSetOf(1));
    panel->set_alignment(0, 0, 0);
    return panel;
}

// 0x48dc20
// A wrapped text, without one yet, with the panel's bevel In and the
// interface's darker background behind it.
TextPanel *StyledPanel::create_text(Panel *parent, const ui::Rect &rect, const FontSet &fonts)
{
    TextPanel *panel =
        create_text(parent, "", rect.x, rect.y, rect.width, rect.height, fonts, false, false, true, -1, false);
    panel->m_look.SetBorder(new ui::BevelledBorder(ui::BevelledBorder::In2, GetBevelColors()));
    panel->m_look.SetBackground(new ui::SolidColorDrawable(g_uiColors[ColorPreset::Black50]));
    return panel;
}

// 0x48dd20
// The text of the key: its own, of the string table's number, or of its key
// in the localization. (tools/compare.py: same 0.815 (the
// key's test in the executable's sense, ifflip), 48 instructions against
// the executable's 60: the executable reads the button's size into argument
// slots before the text is chosen, which this build leaves to the call; the
// same values are passed.)
ButtonPanel *StyledPanel::create_button(const LocalizedString &text, const ui::Position &position,
                                        const std::function<void()> &pressed)
{
    const char *string;
    if (!text.m_isLocalized) {
        string = text.m_keyOrText.cString();
    }
    else if (text.m_id == -2) {
        if (text.m_keyOrText.Length() != 0) {
            const char *localized = g_localization->GetString(text.m_keyOrText.cString());
            string = localized != NULL ? localized : "";
        }
        else {
            string = "";
        }
    }
    else {
        string = GetString(text.m_id);
    }
    ButtonPanel *button = create_button(this, string, NULL, position.x, position.y, g_buttonWidth, g_buttonHeight,
                                        0, 0, 0);
    button->set_on_click(pressed);
    return button;
}

// 0x48ddc0
TextPanel *StyledPanel::create_text(const char *text, const ui::Rect &rect, const FontSet &fonts)
{
    return create_text(this, text, rect.x, rect.y, rect.width, rect.height, fonts, false, false, false, -1, false);
}

// 0x48ddf0
// The texts are of 0x77 characters at most.
ButtonPanel *StyledPanel::create_button(Panel *parent, int textId, int textId2, int x, int y, int width,
                                        int height, int font, int sound, int notifyId,
                                        std::function<void()> pressed)
{
    char text[0x78];
    char text2[0x78];
    get_string(textId, text, sizeof(text));
    get_string(textId2 != 0 ? textId2 : textId, text2, sizeof(text2));
    ButtonPanel *button = create_button(parent, text, text2, x, y, width, height, font, sound, notifyId);
    button->set_on_click(pressed);
    return button;
}

// 0x48df30
ButtonPanel *StyledPanel::create_button(Panel *parent, const char *text, const char *text2, int x, int y,
                                        int width, int height, int font, int sound, int notifyId)
{
    ref_ptr<SoundTrigger> trigger;
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    if (sound != -1)
        trigger = g_gameSoundEffectsManager->GetSound(sound);
    ButtonLook style;
    if (m_useBevels) {
        style.SetBorders(FUN_00470b00(1, m_bevelColors, 1, 2));
        style.SetBackground(new ui::SolidColorDrawable(g_uiColors[ColorPreset::Black50]));
    }
    {
        ref_ptr<ui::Drawable> background = new ui::SolidColorDrawable(g_uiColors[ColorPreset::Black50]);
        style.m_disabledOverlay = background;
    }
    ButtonPanel *button = new ButtonPanel(parent, rect, style, trigger, notifyId);
    button->set_game_sound(sound);
    button->SetTextInfo(text, g_fontManager->GetFont(font), -1, -1);
    if (text2 != NULL)
        button->set_text(1, text2);
    for (int state = 0; state < 9; state++) {
        button->SetTextColors(state, m_textColor, m_textBackgroundColor);
        button->SetHighlightColors(state, m_focusColor, m_focusBackgroundColor);
    }
    button->SetTextColors(1, m_stateColor, m_stateBackgroundColor);
    button->SetHighlightColors(1, m_focusColor, m_focusBackgroundColor);
    return button;
}

// 0x48e2c0
// Its text is a space, in the font 0.
ButtonPanel *StyledPanel::create_check_box(Panel *parent, int x, int y, int width, int height, int sound,
                                           int notifyId)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    ref_ptr<SoundTrigger> trigger;
    if (sound != -1)
        trigger = g_gameSoundEffectsManager->GetSound(sound);
    ButtonLook style;
    if (m_useBevels)
        style.SetBorders(FUN_00470b00(1, m_bevelColors, 5, 2));
    ButtonPanel *button = new ButtonPanel(parent, rect, style, trigger, notifyId);
    if (m_buttonPics.pointer != NULL) {
        button->set_picture(0, m_buttonPics, 0);
        button->set_picture(1, m_buttonPics, 2);
    }
    button->set_game_sound(sound);
    button->set_face_count(2);
    button->SetTextInfo(" ", g_fontManager->GetFont(0), -1, -1);
    button->SetTextColors(0, m_textColor, m_textBackgroundColor);
    button->SetHighlightColors(0, m_focusColor, m_focusBackgroundColor);
    button->SetTextColors(1, m_textColor, m_textBackgroundColor);
    button->SetHighlightColors(1, m_focusColor, m_focusBackgroundColor);
    return button;
}

// 0x48e5b0
// The look: the chosen line on the focus colour, in the focus background
// colour over the text colour; with button pictures, the button in their
// frame 14, the scroll bar in their frames 8, 10 and 12 and the text in an
// inner bevel; the list over the background of `background` (or of the
// parent) under the interface's background colour, the text's border while
// disabled a rectangle of the last bevel colour. The drop-down list's button
// is 20 wide.
DropDownPanel *StyledPanel::create_drop_down(Panel *parent, int x, int y, int width, int height, int font,
                                             Panel *background)
{
    if (background == NULL)
        background = parent;
    // TODO(decomp): the font is looked up twice (10 for -1, then as given)
    // and neither is used.
    g_fontManager->GetFont(font != -1 ? font : 10);
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    g_fontManager->GetFont(font);
    DropDownLook style;
    {
        ref_ptr<ui::Drawable> chosen = new ui::SolidColorDrawable(m_focusColor);
        style.m_chosenLineBackground = chosen;
    }
    if (m_useBevels) {
        std::array<ref_ptr<ui::Border>, 4> borders = FUN_00470b00(0, m_bevelColors, 1, 2);
        style.m_buttonLook.SetBorders(borders);
        style.m_scrollBarLook.SetBorders(0, m_bevelColors);
    }
    style.m_textStyles[0].m_forgroundColor = m_textColor;
    style.m_textStyles[0].m_backgroundColor = m_textBackgroundColor;
    style.m_textStyles[1].m_forgroundColor = m_focusBackgroundColor;
    style.m_textStyles[1].m_backgroundColor = m_textColor;
    style.m_textStyles[2] = ui::TextStyle(m_bevelColors[5], g_uiColors[ColorPreset::Black], ui::TextStyle::Normal);
    if (m_buttonPics.pointer != NULL) {
        style.m_scrollBarLook.SetBackgrounds(m_buttonPics, -1, 8, 10, 12);
        style.m_buttonLook.SetBackground(new ui::ShapeImageDrawable(m_buttonPics, 14, ui::ImagePlacement{0, 1, 1}));
        ref_ptr<ui::Border> border = new ui::BevelledBorder(ui::BevelledBorder::In2, m_bevelColors);
        style.m_textLook.m_enabledBorder = border;
    }
    ui::Drawable *listBackground = new ui::LayeredDrawable(
        {new ui::PanelBackgroundDrawable(background),
         new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50]))});
    {
        ref_ptr<ui::Drawable> held = listBackground;
        style.m_textLook.m_enabledBackground = held;
    }
    {
        ref_ptr<ui::Drawable> held = listBackground;
        style.m_scrollBarLook.m_background = held;
    }
    {
        ref_ptr<ui::Border> disabled = new ui::RectBorder(m_bevelColors[5], 2);
        style.m_textLook.m_disabledBorder = disabled;
    }
    DropDownPanel *dropDown = new DropDownPanel(parent, rect, style, ui::Position(20, rect.height), 20, 20, 20);
    dropDown->move_to_top();
    return dropDown;
}

// 0x48ec10
// The input field's full creator: an EditPanel made from the rectangle
// scaled first, its window set up in the font 11 (initialText is the first text,
// maxLength the most characters, kind the kind, the whole text selected on focus
// but in a multiline field, isPassword a password), then given the panel's bevel,
// colours and the interface's darker background. The three flags of the
// input method stay set only when the string table's text 100 is "1" (a
// language that types through one).
Panel *StyledPanel::create_input(Panel *parent, int initialText, int maxLength, int kind, const ui::Rect &rect, bool useIme,
                                 bool imeOpen, bool rememberImeOpen, bool isPassword)
{
    ui::Rect scaled = scale_rect(rect);
    EditPanel *input = new EditPanel(parent, scaled);
    input->setup(g_fontManager->GetFont(0xb), maxLength, reinterpret_cast<const char *>(initialText), kind, kind != 7, isPassword);
    if (m_useBevels)
        input->setBorder(new ui::BevelledBorder(ui::BevelledBorder::In2, m_bevelColors));
    input->setColors(m_textColor, m_textBackgroundColor);
    input->m_background = new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50]));
    const char *text = get_text(100);
    if (text == NULL || *text != '1') {
        useIme = false;
        imeOpen = false;
        rememberImeOpen = false;
    }
    input->setImeOptions(useIme, imeOpen, rememberImeOpen);
    return input;
}

// 0x48edd0
// The input field's form with an out parameter (slot 54): a TInputPanel of
// the scaled rectangle in the font (10 when it is -1), the interface's
// colours and its focus colours; the panel is made in *out and true returned.
// The executable reads the panel back from *out at each use. (TODO(decomp):
// what the three numbers of the form are; the first is passed as the text.)
bool StyledPanel::create_input(Panel *parent, Panel **out, int initialText, int maxLength, int kind, int x, int y, int width,
                               int height, int font)
{
    ui::Rect scaled = scale_rect(ui::Rect(x, y, width, height));
    int fontIndex = font == -1 ? 10 : font;
    ui::Font *inputFont = g_fontManager->GetFont(fontIndex);
    TInputPanel *&input = reinterpret_cast<TInputPanel *&>(*out);
    input = new TInputPanel(parent, scaled);
    ui::Color foreground(g_uiColors[ColorPreset::White]);
    input->setup(inputFont, NULL, &foreground, static_cast<short>(maxLength), ref_ptr<SoundTrigger>(),
                 reinterpret_cast<const char *>(initialText), kind);
    if (m_useBevels)
        input->m_look.SetBorder(new ui::BevelledBorder(ui::BevelledBorder::In2, m_bevelColors));
    input->set_colors(m_textColor, m_textBackgroundColor);
    input->m_styles[1].m_forgroundColor = m_focusColor;
    input->m_styles[1].m_backgroundColor = m_focusBackgroundColor;
    return true;
}

// 0x48ef90
// The chosen line on the focus colour, in the focus background colour over
// the text colour; the list in an inner bevel when the panel uses bevels.
ListPanel *StyledPanel::create_list(Panel *parent, int x, int y, int width, int height, int font)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    ui::Font *listFont = g_fontManager->GetFont(font != -1 ? font : 10);
    ListPanel *list = new ListPanel(parent, rect);
    list->set_font(listFont);
    if (m_useBevels)
        list->m_look.SetBorder(new ui::BevelledBorder(ui::BevelledBorder::In2, m_bevelColors));
    list->set_background(new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
    list->set_colors(m_textColor, m_textBackgroundColor);
    list->m_styles[1].m_forgroundColor = m_focusBackgroundColor;
    list->m_styles[1].m_backgroundColor = m_textColor;
    {
        ref_ptr<ui::Drawable> chosen = new ui::SolidColorDrawable(m_focusColor);
        list->m_background = chosen;
    }
    return list;
}

// 0x48f1c0
// A picture panel of a shape it does not own, at a rectangle in design
// units, as slot 56 makes one of a name.
PicturePanel *StyledPanel::create_picture(Panel *parent, TShape *shape, int x, int y, int width, int height,
                                          int first, int last, unsigned int frameTime, char backgroundKind,
                                          unsigned char backgroundColor)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    PicturePanel *picture = new PicturePanel(parent, rect, ResourceName());
    picture->setShape(shape, -1);
    if (last > first)
        picture->setAnimation(first, last, frameTime);
    else
        picture->setFrame(first);
    picture->setBackground(m_backgroundPicture.pointer);
    picture->setBackgroundKind(backgroundKind, backgroundColor);
    return picture;
}

// 0x48f330
PicturePanel *StyledPanel::create_picture(Panel *parent, const char *name, int resourceId, int x, int y,
                                          int width, int height, int first, int last, unsigned int frameTime,
                                          char backgroundKind, unsigned char backgroundColor)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    PicturePanel *picture = new PicturePanel(m_renderArea, parent, rect, name, resourceId, 1);
    if (last > first)
        picture->setAnimation(first, last, frameTime);
    else
        picture->setFrame(first);
    picture->setBackground(m_backgroundPicture.pointer);
    picture->setBackgroundKind(backgroundKind, backgroundColor);
    return picture;
}

// 0x48f440
// A picture button: with button pictures and no `unk1`, the frames 4
// (normal, and with the interface's half black over it while highlighted)
// and 6 (pressed, the same); else the interface's half black. Bevelled
// when the panel uses bevels. Without button pictures, a text "X" in its
// second state over " " in the font 0.
ButtonPanel *StyledPanel::create_picture_button(Panel *parent, int unk1, int x, int y, int width, int height,
                                                int sound, int notifyId)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    ref_ptr<SoundTrigger> trigger;
    trigger = g_gameSoundEffectsManager->GetSound(sound);
    ButtonLook style;
    if (m_buttonPics.pointer != NULL && unk1 == 0) {
        ref_ptr<ui::Drawable> normal = new ui::ShapeImageDrawable(m_buttonPics, 4, ui::ImagePlacement{0, 1, 1});
        ref_ptr<ui::Drawable> pressed = new ui::ShapeImageDrawable(m_buttonPics, 6, ui::ImagePlacement{0, 1, 1});
        ref_ptr<ui::Drawable> shade = new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50]));
        style.SetStateBackground(0, normal.pointer);
        ref_ptr<ui::LayeredDrawable> highlighted = new ui::LayeredDrawable(std::vector<ref_ptr<ui::Drawable> >());
        highlighted.pointer->AddDrawable(normal.pointer);
        highlighted.pointer->AddDrawable(shade.pointer);
        style.SetStateBackground(2, highlighted.pointer);
        style.SetStateBackground(1, pressed.pointer);
        ref_ptr<ui::LayeredDrawable> pressedHighlighted =
            new ui::LayeredDrawable(std::vector<ref_ptr<ui::Drawable> >());
        pressedHighlighted.pointer->AddDrawable(pressed.pointer);
        pressedHighlighted.pointer->AddDrawable(shade.pointer);
        style.SetStateBackground(3, pressedHighlighted.pointer);
    } else {
        style.SetBackground(new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
    }
    if (m_useBevels)
        style.SetBorders(FUN_00470b00(1, m_bevelColors, 1, 2));
    ButtonPanel *button = new ButtonPanel(parent, rect, style, trigger, notifyId);
    button->set_game_sound(sound);
    if (m_buttonPics.pointer == NULL) {
        button->SetTextInfo(" ", g_fontManager->GetFont(0), -1, -1);
        button->set_text(1, "X");
    }
    button->SetTextColors(0, m_textColor, m_textBackgroundColor);
    button->SetHighlightColors(0, m_focusColor, m_focusBackgroundColor);
    button->SetTextColors(1, m_textColor, m_textBackgroundColor);
    button->SetHighlightColors(1, m_focusColor, m_focusBackgroundColor);
    return button;
}

// 0x48fa90
// The scroll bar's buttons in the button pictures' frames 8, 10 and 12,
// bevelled when the panel uses bevels, on the interface's background colour.
ScrollBarPanel *StyledPanel::create_scrollbar(Panel *parent, TextPanel *list, int positions, int x, int y,
                                              int width, int height)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    ScrollBarPanel *scrollBar = new ScrollBarPanel(parent, rect);
    scrollBar->setup(NULL, NULL, NULL, NULL, rect.width, rect.height, list, positions, ScrollBarPanel::VERTICAL);
    ScrollBarLook style;
    if (list != NULL)
        list->set_scroll_bar(scrollBar, true);
    if (m_buttonPics.pointer != NULL)
        style.SetBackgrounds(m_buttonPics, -1, 8, 10, 12);
    if (m_useBevels)
        style.SetBorders(0, m_bevelColors);
    {
        ref_ptr<ui::Drawable> held = new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50]));
        style.m_background = held;
    }
    scrollBar->SetVisualStyle(style);
    return scrollBar;
}

// 0x48fcc0
// A text of the string tables' text of a number, in a font index: the panel
// is made in *out and true is returned.
bool StyledPanel::create_text(Panel *parent, Panel **out, int textId, int x, int y, int width, int height, int font,
                              bool centred, bool unk, bool wordWrap)
{
    *out = create_text(parent, StringOfId(textId), x, y, width, height, FontSetOf(font), centred, unk, wordWrap, -1,
                       false);
    return true;
}

// 0x48fdb0
// The same with the text and a text panel's number: the fonts are made from
// the font index, and the panel is put in *out.
bool StyledPanel::create_text(Panel *parent, Panel **out, const char *text, int x, int y, int width, int height,
                              const int &font, bool centred, bool unk, bool wordWrap, int textId, bool isTech)
{
    *out = create_text(parent, text, x, y, width, height, FontSet(FontSet::EachState{font}), centred, unk, wordWrap,
                       textId, isTech);
    return true;
}

// 0x48fe60
// The same text without its number: the four copies of the font index, the
// first passed by reference (exact once 0x48fdb0 makes its FontSet
// through the out-of-line constructor 0x48c840; this build would expand
// that one, 0x48fdb0, here otherwise).
bool StyledPanel::create_text(Panel *parent, Panel **out, const char *text, int x, int y, int width, int height,
                              int font, bool centred, bool unk, bool wordWrap)
{
    int fonts[4] = {font, font, font, font};
    return create_text(parent, out, text, x, y, width, height, fonts[0], centred, unk, wordWrap, -1, false);
}

// 0x48fed0
TextPanel *StyledPanel::create_text(Panel *parent, int textId, int x, int y, int width, int height,
                                    const FontSet &fonts, bool centred, bool unk, bool wordWrap, int helpId,
                                    bool isTech)
{
    return create_text(parent, StringOfId(textId), x, y, width, height, fonts, centred, unk, wordWrap, helpId,
                       isTech);
}

// The executable copies the fonts into a temporary it tracks with a flag
// word, as an inline function's return object.
static __forceinline FontSet copyFonts(const FontSet &fonts)
{
    return FontSet(fonts);
}

// 0x48ff40
// With a number (of a unit type, or of a technology when isTech), the text is
// a help text whose tags are filled in from it (game/ui/helptext.h).
// 0.884 with the flag passed as a temporary (+isTech, lever
// cc); the rest not read yet.
TextPanel *StyledPanel::create_text(Panel *parent, const char *text, int x, int y, int width, int height,
                                    const FontSet &fonts, bool centred, bool unk, bool wordWrap, int textId,
                                    bool isTech)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    TextPanel *panel = new TextPanel(parent, rect);
    panel->set_fonts(copyFonts(fonts));
    panel->set_alignment(!centred, !unk, 0);
    panel->set_word_wrap(wordWrap);
    if (textId < 0)
        panel->set_text(text, std::vector<TextFontChange>());
    else
        panel->set_formatted_text(FormatHelpText(text, textId, +isTech));
    set_label_styles(panel);
    return panel;
}

// 0x490130
// A time line (TimeLinePanel): the panel made in *out, with the four fonts
// 13 when their indexes are not given (-1, or below for the second to the
// fourth).
bool StyledPanel::create_time_line(Panel *parent, Panel **out, int x, int y, int width, int height, int font1,
                                   int font2, int font3, int font4, int unk1, int unk2)
{
    Time_Line_Panel *timeLine = new Time_Line_Panel(parent);
    *out = timeLine;
    ui::Font *panelFont = g_fontManager->GetFont(font1 != -1 ? font1 : 13);
    ui::Font *labelFont = g_fontManager->GetFont(font2 >= -1 ? font2 : 13);
    ui::Font *tickFont = g_fontManager->GetFont(font3 >= -1 ? font3 : 13);
    ui::Font *textFont = g_fontManager->GetFont(font4 >= -1 ? font4 : 13);
    timeLine->setup(x, y, width, height, panelFont, labelFont, tickFont, textFont, 0, 0, 0, 0, 0, 0, 0);
    timeLine->build();
    return true;
}

// 0x490250
// The creator's form with an out parameter: the slider is made in it.
bool StyledPanel::create_vert_slider(Panel *parent, Panel **out, int positions, int lineStep, int pageStep, int x,
                                     int y, int width, int height)
{
    *out = create_vert_slider(parent, positions, lineStep, pageStep, x, y, width, height);
    return true;
}

// 0x490280
// Made as a scroll bar (create_scrollbar), with no text panel.
VerticalSliderPanel *StyledPanel::create_vert_slider(Panel *parent, int positions, int lineStep, int pageStep,
                                                     int x, int y, int width, int height)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    VerticalSliderPanel *slider = new VerticalSliderPanel(parent, rect);
    slider->setup(NULL, NULL, 0, positions, lineStep, pageStep, 1, 0);
    ScrollBarLook style;
    if (m_buttonPics.pointer != NULL)
        style.SetBackgrounds(m_buttonPics, -1, 8, 10, 12);
    if (m_useBevels)
        style.SetBorders(0, m_bevelColors);
    {
        ref_ptr<ui::Drawable> held = new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50]));
        style.m_background = held;
    }
    slider->SetVisualStyle(style);
    return slider;
}

// 0x490490
// The picture of the skin, tiled (modes 0 and 2), centred (1), or at the
// corner and centred again (any other); without one, Panel's background.
void StyledPanel::draw_background(ui::DrawContext &context)
{
    if (!m_visible)
        return;
    TShape *picture = m_backgroundPicture.pointer;
    if (picture != NULL && m_backgroundMode != 3) {
        POINT size = picture->GetSize(0);
        switch (m_backgroundMode) {
        default: {
            ShapeDrawOptions options;
            picture->shape_draw(context.GetDrawArea(), m_rect.x, m_rect.y, 0, NULL, &options);
        }
            // falls through
        case 1: {
            short x = (short)(m_rect.width / 2 - size.x / 2 + m_rect.x);
            short y = (short)(m_rect.height / 2 - size.y / 2 + m_rect.y);
            ShapeDrawOptions options;
            picture->shape_draw(context.GetDrawArea(), x, y, 0, NULL, &options);
            break;
        }
        case 0:
        case 2:
            for (int y = 0; y < m_rect.height; y += size.y) {
                for (int x = 0; x < m_rect.width; x += size.x) {
                    ShapeDrawOptions options;
                    picture->shape_draw(context.GetDrawArea(), m_rect.x + x, m_rect.y + y, 0, NULL, &options);
                }
            }
            break;
        }
    }
    else
        Panel::draw_background(context);
    if (m_useBevels && m_drawBevel) {
        ui::BevelledBorder border(ui::BevelledBorder::In3, m_bevelColors);
        border.Draw(&context, get_rect());
    }
}

// 0x4906f0
// 0.90: the executable subtracts the two margins one after the other; this
// build adds them first (tried: two separate subtractions).
float StyledPanel::get_x_scale()
{
    if (!m_scaling)
        return 1.0f;
    int width = m_rect.width;
    if (m_scalesChildren)
        width = width - m_marginRight - m_marginLeft;
    return (float)width / (float)m_designSize.x;
}

// 0x490740
// 0.90: the executable subtracts the two margins one after the other; this
// build adds them first (tried: two separate subtractions).
float StyledPanel::get_y_scale()
{
    if (!m_scaling)
        return 1.0f;
    int height = m_rect.height;
    if (m_scalesChildren)
        height = height - m_marginBottom - m_marginTop;
    return (float)height / (float)m_designSize.y;
}

// 0x490790
TShape *StyledPanel::get_background_picture()
{
    return m_backgroundPicture.pointer;
}

// 0x4907a0
const char *StyledPanel::get_popup_info_name()
{
    return m_popupInfoName.cString();
}

// 0x4907b0
int StyledPanel::get_popup_info_id()
{
    return m_popupInfoId;
}

// 0x4907c0
// A popup's help is asked for first.
int StyledPanel::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (context_help(button, x, y))
        return 1;
    return Panel::handle_mouse_down(button, x, y, control, shift);
}

// 0x490800
// The wait cursor stays over the whole panel.
int StyledPanel::handle_mouse_move(int x, int y, int control, int shift)
{
    int handled = Panel::handle_mouse_move(x, y, control, shift);
    if (m_waitCursor)
        g_mousePointer->setCursor(StandardCursors::Get()->GetCursor(6));
    return handled;
}

// 0x490890
// The help of the panel under the mouse, or of its nearest parent that has
// one, goes into the help text, with the help's sound when it changes; with
// none, the help text is emptied (and hidden unless it is always shown).
int StyledPanel::handle_update()
{
    Panel *panel = get_child_under_mouse();
    if (m_helpText != NULL) {
        if (panel == NULL)
            panel = this;
        while (panel->m_rolloverHelp.text.Length() == 0 && panel->m_rolloverHelp.id == -1) {
            panel = panel->m_parent;
            if (panel == NULL) {
                m_helpText->set_visible(m_helpTextAlwaysShown);
                m_helpText->set_text(String().cString(), std::vector<TextFontChange>());
                m_shownRolloverHelp.id = -1;
                m_shownRolloverHelp.text.Clear(false);
                return Panel::handle_update();
            }
        }
        PanelHelp &help = panel->m_rolloverHelp;
        if (!(help.text == m_shownRolloverHelp.text) || help.id != m_shownRolloverHelp.id) {
            m_shownRolloverHelp.text = help.text;
            m_shownRolloverHelp.id = help.id;
            if (m_shownRolloverHelp.id != -1)
                g_gameSoundEffectsManager->cueSound(m_shownRolloverHelp.id, 0, 0);
        }
        m_helpText->set_formatted_text(FormatHelpText(m_shownRolloverHelp.text.cString(), 0, false));
        m_helpText->set_visible(1);
    }
    return Panel::handle_update();
}

// 0x490a30
void StyledPanel::on_focus(unsigned char focused)
{
    if (m_takesText) {
        if (focused)
            g_panelSystem->EnableIme();
        else
            g_panelSystem->DisableIme();
    }
}

// 0x490a60
// A message dialog of the text ("OkDialog" without one); the second argument
// is not read.
void StyledPanel::popupOKDialog(const char *text, const char *unused, std::function<void()> closed)
{
    bool empty = text == NULL || *text == '\0';
    const char *message = empty ? "OkDialog" : text;
    MessageDialog *dialog = new MessageDialog(message, this);
    dialog->setup(m_popupInfoName.cString(), m_popupInfoId, 0, message, 1, unk_0x200);
    dialog->m_deleteOnClose = true;
    dialog->m_closed[0] = std::move(closed);
}

// 0x490b60
// A message box of three buttons, each closing it and running a function.
void StyledPanel::popupYesNoCancelDialog(const String &text, const std::function<void()> &onOK,
                                         const std::function<void()> &onCancel,
                                         const std::function<void()> &onNo)
{
    MessageDialog *dialog = new MessageDialog("YesNoDialog", this);
    dialog->setup(m_popupInfoName.cString(), m_popupInfoId, 4, text.cString(), 1, unk_0x200);
    dialog->m_closed[0] = onOK;
    dialog->m_closed[1] = onCancel;
    dialog->m_closed[2] = onNo;
}

// 0x490c40
// The text is the string tables' text of the number, the name the dialog's.
void StyledPanel::popupYesNoCancelDialog(int textId, const char *name)
{
    popupYesNoCancelDialog(get_text(textId), name);
}

// 0x490c60
// A message box of three buttons, named by the caller (YesNoCancelDialog
// when it gives no name).
void StyledPanel::popupYesNoCancelDialog(const char *text, const char *name)
{
    MessageDialog *dialog;
    if (name == NULL || *name == '\0')
        dialog = new MessageDialog("YesNoCancelDialog", this);
    else
        dialog = new MessageDialog(name, this);
    dialog->setup(m_popupInfoName.cString(), m_popupInfoId, 4, text, 1, unk_0x200);
}

// 0x490d50
// The text is the string tables' text of the number, into a buffer of 512
// characters.
void StyledPanel::popupYesNoDialog(int textId, const char *name)
{
    char text[0x200];
    get_string(textId, text, sizeof(text));
    popupYesNoDialog(text, name);
}

// 0x490da0
// A message box of two buttons, which it hands back (the caller may give it
// functions). The test as a bool first, as the executable's sete
// (boolscan): 0.962.
MessageDialog *StyledPanel::popupYesNoDialog(const char *text, const char *name)
{
    bool unnamed = name == NULL || *name == '\0';
    const char *dialogName = unnamed ? "YesNoDialog" : name;
    MessageDialog *dialog = new MessageDialog(dialogName, this);
    dialog->setup(m_popupInfoName.cString(), m_popupInfoId, 2, text, 1, unk_0x200);
    return dialog;
}

// 0x490e60
// The same; the second argument is not read (the test as a bool first,
// 0.962).
MessageDialog *StyledPanel::popupYesNoDialog(const char *text, const char *unused, const char *name)
{
    bool unnamed = name == NULL || *name == '\0';
    const char *dialogName = unnamed ? "YesNoDialog" : name;
    MessageDialog *dialog = new MessageDialog(dialogName, this);
    dialog->setup(m_popupInfoName.cString(), m_popupInfoId, 2, text, 1, unk_0x200);
    return dialog;
}

// 0x490f20
// A message box of two buttons, each closing it and running a function.
void StyledPanel::popupYesNoDialog(const String &text, std::function<void()> onYes, std::function<void()> onNo)
{
    MessageDialog *dialog = new MessageDialog("YesNoDialog", this);
    dialog->setup(m_popupInfoName.cString(), m_popupInfoId, 2, text.cString(), 1, unk_0x200);
    dialog->m_closed[0] = onYes;
    dialog->m_closed[1] = onNo;
}

// 0x491040
void StyledPanel::set_child_position(Panel *child, int x, int y, int width, int height)
{
    ui::Rect rect(x, y, width, height);
    ui::Rect scaled = scale_rect(rect);
    child->set_fixed_position(scaled);
}

// 0x4910a0
void StyledPanel::release_resources()
{
    if (m_font != NULL) {
        if (!m_fontShared)
            DeleteObject(m_font);
        m_font = NULL;
    }
    m_backgroundPicture = NULL;
}

// 0x4910f0
// With margins, the point moves by the margin on the left and the top.
ui::Position StyledPanel::scale_position(const ui::Position &position)
{
    if (!m_scalesChildren) {
        get_x_scale();
        get_y_scale();
    }
    ui::Position scaled;
    // x87: the scale's product and the margin's sum rounded once (fmuls,
    // fadds, fstps), then converted.
    scaled.y = (int)(float)(X87(get_y_scale()) * (float)position.y + (float)m_marginTop);
    scaled.x = (int)(float)(X87(get_x_scale()) * (float)position.x + (float)m_marginLeft);
    return scaled;
}

// 0x491190
// The rectangle's corner and size are read as two positions.
ui::Rect StyledPanel::scale_rect(const ui::Rect &rect)
{
    return ui::Rect(scale_position(rect.getPosition()), scale_size(rect.getSize()));
}

// 0x4911e0
ui::Position StyledPanel::scale_size(const ui::Position &size)
{
    ui::Position scaled;
    scaled.y = (int)(get_y_scale() * (float)size.y);
    scaled.x = (int)(get_x_scale() * (float)size.x);
    return scaled;
}

// 0x491240
void StyledPanel::set_background_mode(int mode)
{
    m_backgroundMode = mode;
}

// 0x491250
void StyledPanel::set_design_size(const ui::Position &size)
{
    m_designSize = size;
}

// 0x491270
void StyledPanel::set_help_text(TextPanel *text, bool alwaysShown)
{
    m_helpText = text;
    m_helpTextAlwaysShown = alwaysShown;
}

// 0x491290
void StyledPanel::set_scaling(bool scaling)
{
    m_scaling = scaling;
}

// 0x4912a0
// A file in a storage point is looked for by its name alone. (Passing
// whether the skin has a storage point as this argument would be wrong:
// the storage point 1 hides the 1366 by 768 pictures, and the old 800 by 600
// resources are tiled instead.)
bool StyledPanel::set_background(const char *name, int resourceId, int storagePoint)
{
    m_backgroundPicture = NULL;
    if (name != NULL && *name != '\0' && _stricmp(name, "none") != 0) {
        String file(name);
        SetExtension(file, ".slp");
        if (storagePoint != 0) {
            int slash = file.FindReverse('\\');
            if (slash != -1)
                file.RemoveFirst(slash + 1);
        }
        m_backgroundPicture = TShape::LoadShared(file.cString(), resourceId, (StoragePoint)storagePoint);
    }
    else if (resourceId != 0)
        m_backgroundPicture = TShape::LoadShared("", resourceId, (StoragePoint)0x12);
    return m_backgroundPicture.pointer != NULL;
}

// 0x4914c0
void StyledPanel::set_button_pics(const char *name, int resourceId)
{
    m_buttonPics = NULL;
    if (name != NULL && *name != '\0' && _stricmp(name, "none") != 0) {
        char file[MAX_PATH];
        FormatPath(file, strchr(name, '.') == NULL ? "%s.shp" : "%s", name);
        m_buttonPics = TShape::LoadShared(file, resourceId, (StoragePoint)0x12);
    }
    else if (resourceId != -1)
        m_buttonPics = TShape::LoadShared("", resourceId, (StoragePoint)0x12);
}

// 0x4916c0
void StyledPanel::set_design_position(int x, int y, int width, int height)
{
    ui::Rect rect = scale_rect(ui::Rect(x, y, width, height));
    set_fixed_position(rect);
}

// 0x491720
void StyledPanel::set_margins(bool on, int left, int top, int right, int bottom)
{
    m_marginLeft = left;
    m_marginRight = right;
    m_marginTop = top;
    m_marginBottom = bottom;
    m_scalesChildren = on;
}

// 0x491760
void StyledPanel::set_popup_info(const char *name, int id)
{
    m_popupInfoName = name;
    m_popupInfoId = id;
}

// 0x491790
void StyledPanel::set_use_bevels(bool use)
{
    m_useBevels = use;
}

// 0x4917a0
void StyledPanel::set_draw_bevel(bool draw)
{
    m_drawBevel = draw;
}

// 0x4917b0
// Nothing changes when the skin cannot be read. A failure to load its cursors
// is only a warning.
void StyledPanel::set_info_file(const char *name, int resourceId, int storagePoint)
{
    SinFile skin;
    if (skin.load(storagePoint, String(name), resourceId)) {
        set_use_bevels(true);
        set_draw_bevel(false);
        set_background(skin.m_backgroundResourceName.getFilePath().m_fileName.cString(),
                       skin.m_backgroundResourceName.m_resourceId,
                       (int)skin.m_backgroundResourceName.getFilePath().m_storagePoint);
        m_palette = PaletteResource::Load(skin.m_paletteResourceName);
        Result result = CursorSet::Load(reinterpret_cast<ref_ptr<CursorSet> *>(&m_cursors), g_game->draw_system,
                                        skin.m_cursorResourceName, g_game->palette);
        if (!result)
            Warning(result.description().c_str());
        SetBevelColors(skin.m_bevelColors);
        SetTextColors(skin.m_textForgroundColor, skin.m_textBackgroundColor);
        SetFocusColors(skin.m_textFocusForgroundColor, skin.m_textFocusBackgroundColor);
        SetStateColors(skin.m_textStateForgroundColor, skin.m_textStateBackgroundColor);
        SetLabelColors(skin.m_textForgroundColor, skin.m_textBackgroundColor);
        SetLabelStyle(ui::TextStyle::DropShadow);
        m_inverseLabelStyle = ui::TextStyle(m_labelStyle.m_backgroundColor, m_labelStyle.m_forgroundColor,
                                  ui::TextStyle::DropShadow);
        set_button_pics(skin.m_buttonPicsResourceName.getFilePath().m_fileName.cString(),
                        skin.m_buttonPicsResourceName.m_resourceId);
        set_popup_info(skin.m_popupInfoResourceName.getFilePath().m_fileName.cString(),
                       skin.m_popupInfoResourceName.m_resourceId);
    }
}

// 0x491c20
// 0.952 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak).
__declspec(safebuffers) void StyledPanel::set_wait_cursor()
{
    m_waitCursor = true;
    ref_ptr<Cursor> cursor = StandardCursors::Get()->GetCursor(6);
    m_cursor = cursor;
}

// 0x491cc0
// The normal style is the labels'; the highlighted one has the focus colours.
// 0.692: the executable builds the three styles in an array of its own (each
// built in a temporary and copied in, 16 bytes then 8) and copies the whole
// array into the text's (four 16-byte moves and an 8-byte one). Tried
// and reverted: the array assigned from a braced list (0.571, built in
// place), a named std::array then assigned (0.571), the same with each style
// copied from its temporary through a reference (0.608).
void StyledPanel::set_label_styles(TextPanel *text)
{
    if (text != NULL) {
        ui::TextStyle styles[3] = {m_labelStyle,
                                   ui::TextStyle(m_focusColor, m_focusBackgroundColor, m_labelStyle.m_style),
                                   ui::TextStyle()};
        for (int i = 0; i < 3; i++)
            text->m_styles[i] = styles[i];
    }
}

// techtreescreen.cpp: the tech tree screen (techtreescreen.h).
//
// Original path: not known (provisional). The file lies at 0x704ab0 to
// 0x711e50, the functions in address order; 0x700e60 (close) is folded with
// the slide show's own at the same offsets and so lies before the file.
// Not written here: the std::function instances of the lambdas (the compiler's).
// The deleting destructors (0x707e60 the screen's, 0x707e90 the pop-up
// help's) are claimed at the destructors. The destructors of a
// building entry and a column that draw's unwinding calls (the compiler's)
// are claimed after the pop-up help's. ButtonLook's copy
// constructor (0x704a30) is claimed below.
// DlcPackageCivilization::getDescription's copy kept out of line (0x707ec0)
// is written as civilizationDescription.
//
// Scores: the functions below 0.90 have their calls, arguments and stores in
// order; what is left is registers and frame slots, the loops the executable
// writes with moving pointers and byte offsets (the tables here are indexed).
// Where the executable reads the tables (m_buildings, m_columns)
// and the colours again at each use, the source indexes them at each use
// too, not through a pointer taken once. Checked in the browser.

#define _CRT_SECURE_NO_WARNINGS

#include "game/ui/techtreescreen.h"

#include <stdlib.h>
#include <string.h>

#include <vector>

#include "colortable.h"
#include "keptoutofline.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/render/palette.h"
#include "engine/render/shape.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/layereddrawable.h"
#include "engine/ui/nullborder.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/textdrawable.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/dlc/civilization.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/limitedcivpool.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/settings/hotkeyhandler.h"
#include "game/ui/gamescreen.h"
#include "game/ui/helptext.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "masterplayer.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "techtree.h"
#include "techtreelayout.h"
#include "tmasterobject.h"
#include "ucs2utf8.h"

// The colours the screen keeps, palette indices in m_colors.
enum {
    TREE_LINE_BASE = 0xf,          // +0xd90
    TREE_AGE_BASE = 0x17,          // +0xdb0
    TREE_UNDER_BASE = 0x1d,        // +0xdc8
    TREE_STATE_GRAY = 0x22,        // +0xddc, the states' backgrounds
    TREE_STATE_BLUE = 0x23,        // +0xde0
    TREE_STATE_ORANGE = 0x24,      // +0xde4
    TREE_STATE_RED = 0x25,         // +0xde8
    TREE_STATE_PURPLE = 0x26,      // +0xdec
    TREE_LINES = 0x28,             // +0xdf4
    TREE_HIGHLIGHT = 0x29,         // +0xdf8
};

// The text of a number in the player's language ("" for none).
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The executable clears the placement tables with an inline rep stosd each
// where this build's memset is one call: a loop over the ints.
static inline void clearInts(int *table, int count)
{
    for (int i = 0; i < count; i++)
        table[i] = 0;
}

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline clear (xmm stores), where memset or `= {}` is a
// call.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// The formatting into a buffer (of 0x1000 characters whatever its size) that
// the executable expands inside the constructor, where showHelpAt calls
// game.cpp's out-of-line copy (0x630650).
static __forceinline unsigned int formatInline(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

static __forceinline unsigned int formatInline(char *buffer, const char *format, FormatArgument a0,
                                               FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

// A temporary's address (the executable draws the help's background in a
// temporary context of the area, which lives to the end of the statement and
// which /sdl does not zero; standard C++ does not let the address of a
// temporary be taken).
static inline ui::DrawContext *temporary(ui::DrawContext &&context)
{
    return &context;
}

// A copy of a rectangle (the executable passes the background's draw a copy
// of the help's rectangle, not the member).
static inline ui::Rect copyOf(const ui::Rect &rect)
{
    return rect;
}

// 0x6adfb0
// Deletes a panel through a pointer to it, which it clears.
void TribePopUpHelp::deleteChild(TextPanel **panel)
{
    if (panel != NULL && *panel != NULL) {
        delete *panel;
        *panel = NULL;
    }
}

// The same name as the panel: whether it is the program's close question.
static __forceinline bool isCloseDialog(Panel *panel)
{
    return panel != NULL && panel->m_name.cString() != NULL
        && strcmp(panel->m_name.cString(), "CloseProgramDialog") == 0;
}

// 0x700e60
// Folded with the slide show's, which keeps its function at the same offset.
void TechTreeScreen::close()
{
    std::function<void()> onClose = m_onClose;
    delete this;
    onClose();
}

// 0x7049f0
// The names are copied by the game's CopyText
// (0x7cbb40, truncating), not the C runtime's strcpy_s, and the help's
// halves by SafeCopyText (0x7cbc40), not strncpy_s: a behaviour fix (a name
// of 120 characters or more, or none, no longer stops the program).
template
void CopyText<0x78>(char (&buffer)[0x78], const char *text);

// 0x704a10
template
void CopyText<0x800>(char (&buffer)[0x800], const char *text, unsigned int count);

// 0x704a30
// ButtonLook's copy constructor (the compiler's), kept out of line: the
// constructor's copy of the drop-down's look calls it for the button look.
KEPT_OUT_OF_LINE_CALLED(ButtonLook::ButtonLook);

// A button's hot key, without Shift, Control or Alt. Inline: the
// executable expands it, through one load of the button.
static inline void setHotKey(ButtonPanel *button, int key)
{
    button->m_hotKey = key;
    button->m_hotKeyShift = 0;
    button->m_hotKeyControl = 0;
    button->m_hotKeyAlt = 0;
}

// A value assigned as the executable assigns it: made first, then copied
// in (std::function's 0x4667c0), never moved.
template <class T>
static __forceinline void copyAssign(T &to, const T &from)
{
    to = from;
}

// 0x704ab0
// With FontSetOf (textpanel.h) the exception
// states match the executable's to 0x45; there the executable calls the
// button look's copy (0x477d50) inside the drop-down look's copy and the
// default FontSet() (0x48c940) at four sites, where this build expands
// both (the inliner's budget); every later state is numbered apart.
// The back button's lambda (its body at 0x700df0 jumps to close), the dropped
// player's (at 0x707f40, to onPlayerDropped).
// Score below the bar by its size: the exception states of the many
// temporaries come out in other slots (calls, arguments and stores in order).
// The two formats expanded here (formatInline) as the executable
// has them. The fonts made as FontSet(index) (the
// size the executable's): FontSet(int) expanded with the default
// constructor it delegates to called out of line (0x48c940), as the
// executable has it, where a default FontSet then fill() expanded both.
// The age names' fonts as temporaries,
// FontSet::fill as std::array::fill (its count-down loop), the
// civilization's name in the help text's fonts (HelpFonts, 0x491db0;
// not FontSet(10)), the back button's hot key through one load and its
// function copied in, and the buildings' shape name in the buffer the
// constructor clears at its start (else taken for a civilization line
// nothing wrote).
// What is left is the frame (the slots of the temporaries). The
// scale's switch with a case 0 of its own (the executable's four-entry jump
// table; the score moves less than 0.001).
// The shapes' bounds tested `== true`, the executable's `cmp al, 1`.
// The legend's fonts in both loops as
// FontSet(FontSet::Expanded{0xd}), as the executable expands them.
// The one call only in the binary is
// ButtonLook's copy (0x704a30) inside the drop-down style's copy, which the
// executable calls and this build expands (MSVC's inlining budget; the
// copy's other members are expanded on both sides); the civilizations'
// loop with its end read once drops (0.823).
// TODO(decomp): the second table of the area's sizes (+0xdfc is only ever 1
// here) is kept as the executable has it.
TechTreeScreen::TechTreeScreen(std::function<void()> onClose, GameOptions *options, WorldPlayer *player, int colorIndex,
                               int civilization)
    : ScreenPanel("Tech Tree Screen"), m_onClose(static_cast<std::function<void()> &&>(onClose)), m_buildingCount(0),
      m_buildings(NULL), m_columnCount(0), m_columns(NULL), m_layout(NULL), m_newLayout(NULL), m_player(NULL),
      m_civilization(-1), m_firstBuilding(NULL), m_lastBuilding(NULL), m_firstColumn(NULL), m_lastColumn(NULL),
      unk_0x2f0(0), unk_0x2f4(0), m_areaWidth(0), m_areaHeight(0), m_areaX(0), m_areaY(0), unk_0x880(0), unk_0x884(0),
      m_treeWidth(0), m_treeHeight(0), m_scale(0), m_closeDialogShown(0), m_keyScrolling(0), m_keyScrollTime(0),
      m_mouseScrollTime(0), m_mouseScrolling(0), unk_0x8a8(0), m_scrollStep(0), m_scrollInterval(0), unk_0x8b4(0),
      m_scrolled(0), m_scrollDirection(0), unk_0x8c0(0), m_playerViewX(-1.0f), m_playerViewY(-1.0f), m_helpItem(NULL),
      m_helpShown(0), m_helpVisible(0), m_helpTime(0), m_helpWaiting(0), m_helpWidth(0x113), m_helpMinHeight(0x28),
      m_mouseX(0), m_mouseY(0), unk_0x8f0(0), m_highlight(0), m_highlightItem(NULL), m_buildingHeight(0),
      m_buildingWidth(0), m_itemHeight(0), m_itemWidth(0), unk_0x90c(0), unk_0x910(0), m_iconX(0), m_iconY(0),
      m_backFrame(0), m_backWidth(0), m_agesFrame(0), m_agesWidth(0), m_agesEndWidth(0), m_legendX(0), m_legendY(0),
      m_legendLine(0), m_legendTextX(0), m_legendTextY(0), m_legendTextWidth(0), m_legendTextHeight(0),
      m_legendTextStep(0), m_legendLastY(0), m_legendLastX(0), m_civNameWidth(0), m_civNameHeight(0), m_civNameX(0),
      m_civNameY(0), m_labelWidth(0), m_labelHeight(0), m_labelX(0), m_labelY(0), m_dropDownWidth(0),
      m_dropDownHeight(0), m_dropDownX(0), m_dropDownY(0), m_ageTextX(0), m_ageTextEnd(0), m_ageTextY(0),
      m_scrollX(-0xab), m_scrollMaximum(-0xab), m_scrollY(0), m_lineGap(0), m_treeLeft(0), m_treeRight(0), m_valid(0),
      m_age(-1), m_font(0xc), m_techShape(NULL), m_unitShape(NULL), m_buildingShape(NULL), m_frames(NULL),
      m_arrows(NULL), unk_0xcc8(NULL), m_scrollRight(NULL), m_scrollLeft(NULL), m_help_(NULL), m_civLabel(NULL),
      m_screenSizeClass(1), m_options(options), m_pause(1, 0)
{
    BaseWorld *world = g_game->world.get();
    char shapeName[0x80];
    shapeName[0] = 0;
    setup("scr6", 0xc357, 0);
    ref_ptr<Palette> *palette = find_palette();
    int colorTable;
    if (player == NULL || player->m_civilization.pointer->m_id == 0) {
        int shown = civilization != -1 ? civilization : 0xf;
        m_layout = static_cast<World *>(world)->makeTechTreeLayout(shown);
        m_layout->setAllStatuses(5, 3);
        m_civilization = shown;
        unsigned int index = colorIndex;
        colorTable = world->m_colorTables[index < world->m_colorTables.size() ? index : 0].pointer->m_playerColorBase;
    } else {
        m_player = player;
        m_layout = static_cast<World *>(world)->makeTechTreeLayout(player->m_civilization.pointer->m_id);
        m_layout->setPlayerStatuses(m_player);
        m_civilization = m_player->m_civilization.pointer->m_id;
        colorTable = m_player->m_displayColor->m_playerColorBase;
    }
    m_playerColor = colorTable;

    clearInts(m_placedBuildings, sizeof(m_placedBuildings) / sizeof(int));
    clearInts(m_placedUnits, sizeof(m_placedUnits) / sizeof(int));
    clearInts(m_placedResearches, sizeof(m_placedResearches) / sizeof(int));
    for (int i = 0; i < 6; i++)
        m_ageLines[i] = 0;
    for (int i = 0; i < 6; i++)
        m_ageNames[i][0] = 0;
    for (int i = 0; i < 5; i++)
        m_legend[i] = NULL;
    for (int i = 0; i < 2; i++)
        m_legendTexts[i] = NULL;

    unsigned int color = 0x849cde;
    m_colors[0x0] = palette->pointer->findNearest(color);
    color = 0xb5ceef;
    m_colors[0x1] = palette->pointer->findNearest(color);
    color = 0xff8c8c;
    m_colors[0x2] = palette->pointer->findNearest(color);
    color = 0xe3ccc0;
    m_colors[0x3] = palette->pointer->findNearest(color);
    color = 0xffad6b;
    m_colors[0x4] = palette->pointer->findNearest(color);
    color = 0x9ce7bd;
    m_colors[0x5] = palette->pointer->findNearest(color);
    color = 0xeb6bff;
    m_colors[0x6] = palette->pointer->findNearest(color);
    color = 0xce73ff;
    m_colors[0x8] = palette->pointer->findNearest(color);
    color = 0xffad6b;
    m_colors[0x9] = palette->pointer->findNearest(color);
    color = 0xcc1a00;
    m_colors[0xa] = palette->pointer->findNearest(color);
    color = 0xe7e700;
    m_colors[0xb] = palette->pointer->findNearest(color);
    color = 0x8000;
    m_colors[0xc] = palette->pointer->findNearest(color);
    color = 0x0;
    m_colors[0xf] = palette->pointer->findNearest(color);
    color = 0xffffff;
    m_colors[0xd] = palette->pointer->findNearest(color);
    color = 0xfffbf0;
    m_colors[0xe] = palette->pointer->findNearest(color);
    color = 0xffba01;
    m_colors[0x10] = palette->pointer->findNearest(color);
    color = 0xcfcfcf;
    m_colors[0x11] = palette->pointer->findNearest(color);
    color = 0xb9b9b9;
    m_colors[0x12] = palette->pointer->findNearest(color);
    color = 0xa3a3a3;
    m_colors[0x13] = palette->pointer->findNearest(color);
    color = 0x8c8c8c;
    m_colors[0x14] = palette->pointer->findNearest(color);
    color = 0x767676;
    m_colors[0x15] = palette->pointer->findNearest(color);
    color = 0x606060;
    m_colors[0x16] = palette->pointer->findNearest(color);
    color = 0xac947b;
    m_colors[0x17] = palette->pointer->findNearest(color);
    color = 0x99826b;
    m_colors[0x18] = palette->pointer->findNearest(color);
    color = 0x957b60;
    m_colors[0x19] = palette->pointer->findNearest(color);
    color = 0x8e7055;
    m_colors[0x1a] = palette->pointer->findNearest(color);
    color = 0x735c48;
    m_colors[0x1b] = palette->pointer->findNearest(color);
    color = 0x5c4c44;
    m_colors[0x1c] = palette->pointer->findNearest(color);
    m_colors[0x1d] = m_colors[0xa];
    m_colors[0x1e] = m_colors[0x12];
    m_colors[0x20] = m_colors[0xb];
    m_colors[0x1f] = m_colors[0xc];
    m_colors[0x21] = m_colors[0xd];
    m_colors[0x22] = m_colors[0x0];
    m_colors[0x23] = m_colors[0x1];
    m_colors[0x24] = m_colors[0x4];
    m_colors[0x25] = m_colors[0x2];
    m_colors[0x26] = m_colors[0x6];
    m_colors[0x27] = m_colors[0x5];
    m_colors[0x28] = m_colors[0xf];
    m_colors[0x29] = m_colors[0xd];

    // The two buttons that scroll, and the one that goes back.
    int buttonX = m_rect.width / 2 - 100;
    int buttonY = m_rect.height - 0x16;
    m_scrollRight = create_button(this, "", NULL, buttonX, buttonY, 0x32, 0x14, 9, 0, 0);
    m_scrollRight->set_visible(1);
    m_scrollRight->move_to_top();
    buttonX += 0x3c;
    m_scrollLeft = create_button(this, "", NULL, buttonX, buttonY, 0x32, 0x14, 9, 0, 0);
    m_scrollLeft->set_visible(1);
    m_scrollLeft->move_to_top();
    buttonX += 0x3c;
    m_backButton = create_button(this, 0x4e85, 0, buttonX, m_rect.height - 0x16, 100, 0x14, 9, 0, 0, std::function<void()>());
    m_backButton->set_help_info(PanelHelp(localizedText(0x4e85), -1));
    m_backButton->set_visible(1);
    m_backButton->move_to_top();
    setHotKey(m_backButton, 0x1b);
    copyAssign(m_backButton->m_onClick, std::function<void()>([this] { close(); }));

    // The ages' names, at the tree's two ends.
    for (int age = 0; age < 5; age++) {
        for (int line = 0; line < 2; line++) {
            m_ageLeft[age][line].reset(create_text(this, -2, 2, 2, 0x96, 0x19, FontSetOf(FontSet::Expanded{0xb}), true, false, true, -1, false));
            m_ageLeft[age][line]->set_visible(1);
            m_ageLeft[age][line]->move_to_top();
            m_ageLeft[age][line]->set_colors(ui::Color(), ui::Color());
            m_ageLeft[age][line]->m_styles[0].m_style = ui::TextStyle::Normal;

            m_ageRight[age][line].reset(create_text(this, -2, 2, 2, 0x96, 0x19, FontSetOf(FontSet::Expanded{0xb}), true, false, true, -1, false));
            m_ageRight[age][line]->set_visible(1);
            m_ageRight[age][line]->move_to_top();
            m_ageRight[age][line]->set_colors(ui::Color(), ui::Color());
            m_ageRight[age][line]->m_styles[0].m_style = ui::TextStyle::Normal;
        }
    }
    m_ageLeft[0][0]->set_text(0x4e8e);
    m_ageLeft[1][0]->set_text(0x4e8f);
    m_ageLeft[2][0]->set_text(0x4e90);
    m_ageLeft[3][0]->set_text(0x4e91);
    m_ageLeft[0][1]->set_text(0x4e92);
    m_ageLeft[1][1]->set_text(0x4e92);
    m_ageLeft[2][1]->set_text(0x4e92);
    m_ageLeft[3][1]->set_text(0x4e92);
    m_ageRight[0][0]->set_text(0x4e8e);
    m_ageRight[1][0]->set_text(0x4e8f);
    m_ageRight[2][0]->set_text(0x4e90);
    m_ageRight[3][0]->set_text(0x4e91);
    m_ageRight[0][1]->set_text(0x4e92);
    m_ageRight[1][1]->set_text(0x4e92);
    m_ageRight[2][1]->set_text(0x4e92);
    m_ageRight[3][1]->set_text(0x4e92);

    // The legend.
    for (int i = 0; i < 5; i++) {
        FontSetOf fonts(FontSet::Expanded{0xd});
        m_legend[i] = create_text(this, -2, 2, -0x16, 0xa0, 0x19, fonts, false, false, false, -1, false);
        m_legend[i]->move_to_top();
        m_legend[i]->m_styles[0].m_style = ui::TextStyle::Normal;
        m_legend[i]->set_colors(ui::Color(), ui::Color());
    }
    m_legend[0]->set_text(0x4ea1);
    m_legend[1]->set_text(0x4e99);
    m_legend[2]->set_text(0x4e9a);
    m_legend[3]->set_text(0x4e98);
    m_legend[4]->set_text(0x4e97);
    for (int i = 0; i < 2; i++) {
        FontSetOf fonts(FontSet::Expanded{0xd});
        m_legendTexts[i] = create_text(this, -2, 2, -0x16, 0xa0, 0x19, fonts, false, false, false, -1, false);
        m_legendTexts[i]->move_to_top();
        m_legendTexts[i]->m_styles[0].m_style = ui::TextStyle::Normal;
        m_legendTexts[i]->set_colors(ui::Color(), ui::Color());
    }
    m_legendTexts[0]->set_formatted_text(FormatHelpText(localizedText(0x4e9c), 0, false));
    m_legendTexts[1]->set_formatted_text(FormatHelpText(localizedText(0x4ea0), 0, false));

    // The civilization's name, and the list of the civilizations.
    m_civName.reset(create_text(this, -2, 2, 0x14, 100, 0x14, HelpFonts(), false, false, true, -1, false));
    m_civName->set_visible(1);
    m_civName->set_colors(ui::Color(), ui::Color());
    m_civName->move_to_top();
    m_civName->m_styles[0].m_style = ui::TextStyle::Normal;
    m_civLabel = create_text(this, -2, 2, 0x14, 0xc8, 0x19, FontSetOf(0xa), false, false, true, -1, false);
    m_civLabel->set_visible(0);
    m_civLabel->set_colors(ui::Color(), ui::Color());
    m_civLabel->move_to_top();
    m_civLabel->m_styles[0].m_style = ui::TextStyle::Normal;
    m_civLabel->set_text(0x4e9d);

    m_backShape = TShape::LoadShared("techback.slp", 0xc4a5, StoragePoint(0x12));
    m_agesShape = TShape::LoadShared("techages.slp", 0xc4a6, StoragePoint(0x12));

    m_civDropDown.reset(create_drop_down(this, 2, 0x14, 0xc8, 0x19, 10, NULL));
    DropDownLook style = m_civDropDown->m_style;
    m_civDropDown->SetColumnCount(2);
    m_civDropDown->SetColumn(0, 0x18);
    ref_ptr<ui::LayeredDrawable> background(new ui::LayeredDrawable(std::vector<ref_ptr<ui::Drawable> >()));
    {
        ref_ptr<ui::Drawable> image = ui::g_imageFactoryManager->GetImage(
            FilePath(StoragePoint::TEXTURES, String("ui\\tech-tree-parchment-drop-down-background.png")).Resolve().cString());
        static_cast<ui::ImageDrawable *>(image.pointer)->SetPlacement(ui::ImagePlacement());
        background.pointer->AddDrawable(image.pointer);
        background.pointer->AddDrawable(new ui::SolidColorDrawable(g_uiColors[ColorPreset::Black50]));
    }
    style.m_textLook.SetBackground(background.pointer);
    m_civDropDown->SetStyle(style);
    m_civDropDown->set_visible(1);
    m_civDropDown->SetListLimit(0);
    m_civDropDown->move_to_top();

    std::vector<ref_ptr<Civilization> > civilizations = const_cast<GameDataSet *>(m_options.pointer->mrefDlcOptions.pointer->m_dataSet.pointer)->GetCivilizations(1);
    for (std::vector<ref_ptr<Civilization> >::iterator it = civilizations.begin(); it != civilizations.end(); ++it) {
        ref_ptr<Civilization> entry = *it;
        char standing[0x80];
        char name[0x80];
        char line[0x80];
        name[0] = 0;
        standing[0] = 0;
        line[0] = 0;
        if (m_player != NULL) {
            int id = entry.pointer->m_id;
            if (m_player->m_civilization.pointer->m_id == id) {
                g_game->get_string(0x4e9e, standing, 0x80);
            } else {
                int count = static_cast<int>(world->m_players.size());
                for (int i = 1; i < count && i < 9; i++) {
                    if (m_player->m_diplomacy[i] == 4 && world->m_players[i].get()->m_civilization.pointer->m_id == id) {
                        g_game->get_string(0x4e9f, standing, 0x80);
                        break;
                    }
                }
            }
        }
        g_game->getTypedStringWithValue(0x69, 2, 0, name, 0x80);
        formatInline(line, "%s%s", name, standing);
        TextPanel::Line *added = m_civDropDown->CreateLine();
        bool inPool = m_options.pointer->mrefLimitedCivPool.pointer != NULL
            && m_options.pointer->mrefLimitedCivPool.pointer->contains(entry.pointer, SteamApp::SubscriptionState(1));
        ref_ptr<ui::Drawable> icon = entry.pointer->GetIcon(1, inPool);
        added->m_columns[0].pointer->set_background(icon);
        added->m_columns[1].pointer->set_text(String(StyledPanel::GetString(entry.pointer->m_nameId)));
        added->m_value = entry.pointer->m_id;
    }
    m_civDropDown->SetChoice(0);

    // The pop-up help.
    m_helpWidth = 0x154;
    m_helpMinHeight = 0x32;
    makePopUpHelp(this, &m_help_, 0, 0, 0x154, 0x32, 0xc, NULL, NULL, NULL, NULL, 10, 10);
    m_help_->set_visible(0);
    m_highlight = 0;
    m_help_->move_to_top();
    m_help_->setTextColors(ui::Color(0, false), ui::Color(0xe7e700, false));
    m_help_->m_background = new ui::SolidColorDrawable(ui::Color(0xfffbf0, false));
    std::array<ui::Color, 6> bevels = {{ui::Color(0xcfcfcf, false), ui::Color(0xb9b9b9, false), ui::Color(0xa3a3a3, false),
                                        ui::Color(0x8c8c8c, false), ui::Color(0x767676, false), ui::Color(0x606060, false)}};
    m_help_->m_border = new ui::BevelledBorder(ui::BevelledBorder::Out3, bevels);

    ui::Font *font = g_fontManager->GetFont(m_font);
    if (font == NULL) {
        m_font = 10;
        font = g_fontManager->GetFont(10);
    }
    m_fontWidth = font->m_width;
    m_fontHeight = font->m_height;
    if (get_text(0x62) != NULL) {
        const char *smallFonts = get_text(0x62);
        if (*smallFonts == '1')
            m_fontHeight -= 2;
    }
    set_focus_child(m_backButton);
    if (m_player != NULL) {
        m_playerViewX = m_player->m_viewX;
        m_playerViewY = m_player->m_viewY;
    }

    if (g_gameScreen == NULL) {
        m_techShape = TShape::Load("btntech.shp", 0xc629, StoragePoint(0x12));
        m_unitShape = TShape::Load("ico_unit.shp", 0xc62a, StoragePoint(0x12));
        int culture = 2;
        formatInline(shapeName, "ico_bld%d.shp", culture);
        m_buildingShape = TShape::Load(shapeName, 0xc612, StoragePoint(0x12));
    } else {
        m_techShape = g_gameScreen->getTechShape();
        m_unitShape = g_gameScreen->getUnitShape();
        m_buildingShape = g_gameScreen->getBuildingShape();
    }
    m_arrows = TShape::Load("arrows.slp", 0xcf0c, StoragePoint(0x12));
    if (m_arrows != NULL) {
        m_scrollRight->set_picture(0, ref_ptr<TShape>(m_arrows), 1);
        m_scrollRight->m_drawType = 6;
        m_scrollRight->set_text(0, "");
        m_scrollLeft->set_picture(0, ref_ptr<TShape>(m_arrows), 0);
        m_scrollLeft->m_drawType = 6;
        m_scrollLeft->set_text(0, "");
    }
    m_frames = TShape::Load("technodex.slp", 0xcfd6, StoragePoint(0x12));
    m_backWidth = 0x96;
    m_labelWidth = 0xe6;
    m_labelHeight = 0x19;
    m_dropDownWidth = 0xe6;
    m_dropDownHeight = 0x19;
    m_backFrame = 0;
    m_agesFrame = 0;
    int shapeWidth;
    int shapeHeight;
    if (m_backShape.pointer->shape_bounds(0, &shapeWidth, &shapeHeight) == true)
        m_backWidth = shapeWidth;
    int agesWidth = 0x1c2;
    if (m_agesShape.pointer->shape_bounds(m_agesFrame, &shapeWidth, &shapeHeight) == true)
        agesWidth = shapeWidth;
    m_agesWidth = agesWidth;
    if (m_agesShape.pointer->shape_bounds(m_agesFrame * 5 + 3, &shapeWidth, &shapeHeight) == true) {
        m_agesEndWidth = shapeWidth;
    } else {
        m_agesEndWidth = 0x93;
        shapeWidth = 0x93;
    }
    m_ageTextY = 0x21;
    m_ageTextEnd = 0x98;
    m_ageTextX = 0x204;
    m_dropDownY = 0x55;
    m_dropDownX = 0xec;
    m_labelY = 0x41;
    m_labelX = 0xec;
    m_civNameY = 0x78;
    m_civNameX = 0xd3;
    m_civNameHeight = 0x1ae;
    m_civNameWidth = 0x109;
    m_legendLastY = 0xf;
    m_legendLastX = -0x28;
    m_legendTextHeight = 0x28;
    m_legendTextWidth = 0x50;
    m_legendTextStep = 0x5a;
    m_legendTextY = 0x210;
    m_legendTextX = 0xd8;
    m_legendLine = 0x16;
    m_legendY = 0x23b;
    m_legendX = 0x167;
    m_treeRight = shapeWidth;
    m_treeLeft = m_agesWidth + shapeWidth;
    m_buildingHeight = 0x40;
    m_buildingWidth = 0x40;
    m_itemHeight = 0x40;
    m_itemWidth = 0x40;
    unk_0x90c = 0x24;
    unk_0x910 = 0x24;
    m_iconX = 0xe;
    m_iconY = 3;
    m_help_->setShapes(m_buildingShape, m_techShape, m_unitShape, m_frames, 0x24, 0x24);
    m_areaWidth = get_area_size().x;
    m_areaHeight = get_area_size().y;
    m_areaX = m_rect.x;
    m_areaY = m_rect.y;
    switch (m_screenSizeClass) {
    case 1:
        m_scale = 768.0f / 600.0f;
        break;
    case 2:
        m_scale = 1024.0f / 600.0f;
        break;
    case 3:
        m_scale = 1200.0f / 600.0f;
        break;
    case 0:
        m_scale = 1.0f;
        break;
    default:
        m_scale = 1.0f;
        break;
    }
    unk_0x8a8 = 32.0f;
    m_scrollStep = 32.0f;
    m_scrollInterval = 27.0f;
    m_valid = showCivilization();
    unk_0x8f0 = TimeSystem::GetMilliseconds();
    if (CommHandler::get() != NULL)
        m_playerDropped.connect(&CommHandler::get()->m_playerDropped,
                                [this](const CommPlayerDroppedMessage &message) { onPlayerDropped(message); });
}

// TechTreeItem's members the compiler makes, kept out of line here and
// called by getSpeed (its table's copies): the copy constructor, the
// default constructor, the destructor and the copy assignment.

// 0x7072f0
KEPT_OUT_OF_LINE_CALLED(TechTreeItem::TechTreeItem);

// 0x707530
KEPT_OUT_OF_LINE_CALLED(TechTreeItem::TechTreeItem);

// 0x707ab0
KEPT_OUT_OF_LINE_CALLED(TechTreeItem::~TechTreeItem);

// 0x707c40
KEPT_OUT_OF_LINE_CALLED(TechTreeItem::operator=);

// 0x7075a0
TribePopUpHelp::TribePopUpHelp(Panel *parent)
    : Panel(parent, PanelPosition()), m_hasLinks(0), m_linkCount(0), m_buildingShape(NULL), m_unitShape(NULL),
      m_techShape(NULL), m_frameHeight(0), m_iconWidth(0), m_iconHeight(0), m_iconX(0), m_iconY(0), m_textWidth(0),
      m_text(NULL), m_font(g_fontManager->GetFont(0xc))
{
    for (int i = 0; i < 4; i++) {
        m_links[i].m_id = -1;
        m_links[i].m_mode = 0;
        m_links[i].m_item = NULL;
        m_links[i].m_x = -1;
        m_links[i].m_y = -1;
    }
}

// 0x707810, 0x707e60 (deleting)
TechTreeScreen::~TechTreeScreen()
{
    if (m_player != NULL && m_playerViewX >= 0.0f && m_playerViewY >= 0.0f)
        m_player->setViewPosition(m_playerViewX, m_playerViewY, 0);
    if (m_buildings != NULL) {
        free(m_buildings);
        m_buildings = NULL;
    }
    if (m_columns != NULL) {
        free(m_columns);
        m_columns = NULL;
    }
    if (m_layout != NULL) {
        delete m_layout;
        m_layout = NULL;
    }
    for (TechTreeBuildingNode *node = m_firstBuilding; node != NULL;) {
        TechTreeBuildingNode *next = node->m_next;
        free(node);
        node = next;
    }
    m_firstBuilding = NULL;
    for (TechTreeColumnNode *node = m_firstColumn; node != NULL;) {
        TechTreeColumnNode *next = node->m_next;
        free(node);
        node = next;
    }
    m_firstColumn = NULL;
    if (m_frames != NULL) {
        delete m_frames;
        m_frames = NULL;
    }
    if (unk_0xcc8 != NULL) {
        delete unk_0xcc8;
        unk_0xcc8 = NULL;
    }
}

// 0x707b10, 0x707e90 (deleting)
// The executable's range ran on into the compiler's unwinding helper at
// 0x707be0 (see the top of the file); decomp/starts.tsv ends it there
// (exact).
TribePopUpHelp::~TribePopUpHelp()
{
    deleteChild(&m_text);
    m_buildingShape = NULL;
    m_unitShape = NULL;
    m_techShape = NULL;
    m_frames = NULL;
}

// 0x7077a0
// A building entry's destructor (the compiler's: its item's help text),
// kept out of line for draw's unwinding (its local `building`).
KEPT_OUT_OF_LINE_CALLED(TechTreeBuildingEntry::~TechTreeBuildingEntry);

// 0x707be0
// A column's destructor (the compiler's: its 25 items, 0x707ab0 each), kept
// out of line for draw's unwinding (its local `column`).
KEPT_OUT_OF_LINE_CALLED(TechTreeColumn::~TechTreeColumn);

static __declspec(noinline) const char *__fastcall civilizationDescription(const DlcPackageCivilization *entry);

// 0x707ec0
// DlcPackageCivilization::getDescription's copy kept out of line, which
// showCivilization calls (its `this` in ecx: __fastcall gives the same call).
static const char *__fastcall civilizationDescription(const DlcPackageCivilization *entry)
{
    return entry->getDescription();
}

// 0x707f70
int TechTreeScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from == NULL)
        return Panel::action(NULL, action, value1, value2);
    if (action == 1) {
        int moved;
        if (from == m_scrollRight) {
            int step = static_cast<int>(m_scrollStep * 16.0f);
            if (step > 0x200)
                step = 0x200;
            moved = scrollBy(step);
            m_scrollDirection = 1;
        } else {
            if (from != m_scrollLeft)
                goto notButton;
            int step = static_cast<int>(m_scrollStep * 16.0f);
            if (step > 0x200)
                step = 0x200;
            moved = scrollBy(-step);
            m_scrollDirection = 2;
        }
        if (moved > 0) {
            m_mouseY = 0;
            m_mouseX = 0;
            m_highlightItem = NULL;
            m_highlight = 0;
            m_helpItem = NULL;
            m_helpWaiting = 0;
            if (m_helpVisible == 1) {
                m_help_->set_visible(0);
                m_helpVisible = 0;
            }
            m_helpShown = 0;
            placePanels();
        }
        return 1;
    }
notButton:
    if (action == 0 && from == m_civDropDown.get()) {
        int civilization = m_civDropDown->GetChoiceValue();
        if (m_civilization != civilization) {
            if (m_player == NULL) {
                m_newLayout = static_cast<World *>(g_game->world.get())->makeTechTreeLayout(civilization);
                if (m_newLayout != NULL) {
                    TechTreeLayout *old = m_layout;
                    if (old != NULL)
                        delete old;
                    m_civilization = civilization;
                    m_layout = m_newLayout;
                    m_layout->setAllStatuses(5, 3);
                    m_newLayout = NULL;
                }
            } else if (m_player->m_civilization.pointer->m_id == civilization) {
                m_newLayout = static_cast<World *>(g_game->world.get())->makeTechTreeLayout(civilization);
                if (m_newLayout != NULL) {
                    TechTreeLayout *old = m_layout;
                    if (old != NULL) {
                        delete old;
                        m_layout = NULL;
                    }
                    m_civilization = m_player->m_civilization.pointer->m_id;
                    m_layout = m_newLayout;
                    m_layout->setPlayerStatuses(m_player);
                    m_newLayout = NULL;
                }
            } else {
                m_newLayout = static_cast<World *>(g_game->world.get())->makeTechTreeLayout(civilization);
                if (m_newLayout != NULL) {
                    TechTreeLayout *old = m_layout;
                    if (old != NULL)
                        delete old;
                    m_civilization = civilization;
                    m_layout = m_newLayout;
                    m_layout->setAllStatuses(5, 3);
                    m_newLayout = NULL;
                }
            }
            m_valid = showCivilization();
        }
    }
    if (isCloseDialog(from)) {
        g_screenStack->push("Tech Tree Screen");
        g_panelSystem->deletePanel("CloseProgramDialog");
        if (action != 0) {
            m_closeDialogShown = 0;
            return 1;
        }
        g_game->closeProgramWindow();
        return 1;
    }
    return Panel::action(from, action, value1, value2);
}

// A pair of buildings fixColumnLines draws closer together: the columns from
// the first to the second at the first's place, everything right of them moved
// left by the gap. The executable has the block twice, once for each pair.
static __forceinline void closeBuildingPair(TechTreeScreen *screen, int firstGroup, int secondGroup)
{
    int first = -1;
    int second = -1;
    for (int i = 0; i < screen->m_buildingCount; i++) {
        int id = screen->m_buildings[i].m_item.m_groupId;
        if (id == firstGroup)
            first = i;
        if (id == secondGroup)
            second = i;
        if (first >= 0 && second >= 0)
            break;
    }
    if (first < 0 || second < 0)
        return;
    int firstX = screen->m_buildings[first].m_item.m_x;
    int gap = screen->m_buildings[second].m_item.m_x - firstX;
    if (gap <= 0)
        return;
    for (int i = first; i <= second; i++)
        screen->m_buildings[i].m_item.m_x = firstX;
    for (int i = second + 1; i < screen->m_buildingCount; i++) {
        screen->m_buildings[i].m_item.m_x -= gap;
        for (int age = 0; age < 5; age++) {
            for (int slot = 0; slot < 5; slot++) {
                int type = screen->m_columns[i].m_items[age][slot].m_type;
                if (type == 4 || type == 3 || type == 5)
                    screen->m_columns[i].m_items[age][slot].m_x -= gap;
            }
        }
    }
    screen->m_treeWidth += 0x14 - gap;
}

// 0x708290
// Below the bar: the calls, tests and stores in order; frame slots and
// registers differ (the tables indexed again at each use and the
// two pairs written out).
// Comparisons written with their operands in the executable's order;
// the age and slot loops swapped do not help (0.885).
void TechTreeScreen::fixColumnLines()
{
    int buildingHeight = m_buildingHeight;
    int itemHeight = m_itemHeight;
    for (int i = 0; i < m_buildingCount; i++) {
        if (m_buildings[i].m_shown == 1 && m_buildings[i].m_item.m_id >= 0) {
            int columns = countBuildingColumns(m_buildings[i].m_item.m_id);
            if (columns % 2 == 0)
                m_buildings[i].m_item.m_x += (m_buildingWidth + 3) / 2;
        }
    }

    // The sections, each building's and its column's the same.
    int section = 1;
    int group = m_buildings[0].m_group;
    for (int i = 0; i < m_buildingCount; i++) {
        int current = m_buildings[i].m_group;
        if (group != current)
            section++;
        m_buildings[i].m_section = section;
        m_columns[i].m_section = section;
        group = current;
    }

    // Each building's lines of columns: from its top to below its lowest item.
    int firstId = m_buildings[0].m_id;
    int top = -1;
    int bottom = -1;
    for (int i = 0; i < m_buildingCount && firstId == m_buildings[i].m_id; i++) {
        if (m_buildings[i].m_shown == 1) {
            top = m_buildings[i].m_item.m_y;
            bottom = buildingHeight + top;
        }
    }
    for (int i = 0; i < m_buildingCount; i++) {
        if (firstId != m_buildings[i].m_id) {
            firstId = m_buildings[i].m_id;
            top = -1;
            bottom = -1;
            for (int j = i; j < m_buildingCount && firstId == m_buildings[j].m_id; j++) {
                if (m_buildings[j].m_shown == 1) {
                    top = m_buildings[j].m_item.m_y;
                    bottom = buildingHeight + top;
                    if (top < 0) {
                        top = -1;
                        bottom = -1;
                    }
                    break;
                }
            }
        }
        int lowest = -1;
        if (m_buildings[i].m_shown == 1 && m_buildings[i].m_item.m_lineMode == 6) {
            lowest = m_buildings[i].m_item.m_y + buildingHeight;
        } else {
            for (int age = 0; age < 5; age++) {
                for (int slot = 0; slot < 5; slot++) {
                    int y = m_columns[i].m_items[age][slot].m_y + itemHeight;
                    if (lowest < y)
                        lowest = y;
                }
            }
        }
        if (m_buildings[i].m_shown == 1) {
            m_buildings[i].m_left = top;
            m_buildings[i].m_right = lowest;
            m_columns[i].m_left = top;
        } else {
            m_buildings[i].m_left = bottom;
            m_buildings[i].m_right = lowest;
            m_columns[i].m_left = bottom;
        }
        m_columns[i].m_right = lowest;
    }

    // Two pairs of buildings stand closer together than the rest would have
    // them: everything right of the pair moves left.
    closeBuildingPair(this, 0x256, 0xec);
    closeBuildingPair(this, 0x48, 0x9b);
}

// 0x708a30
int TechTreeScreen::scrollBy(int amount)
{
    int old = m_scrollX;
    m_scrollX = amount + old;
    ui::Position size = get_screen_size();
    m_scrollX = clampScroll(m_scrollX, m_scrollMinimum, m_scrollMaximum);
    return abs(old - m_scrollX);
}

// 0x708aa0
// 0.821 (getAgeHeight returns its height as the
// unsigned short the executable returns): the calls, tests and stores match
// in order; this build keeps the columns' count in a register across the
// call (it sees that getAgeHeight leaves it alone) where the executable
// reads it again at each column. Tried: getAgeHeight's body hidden
// from this file (the count is then read again: so the executable's
// compiler did not see the callee as free of effects), noinline and inline
// on getAgeIndex and getAgeHeight: no source form found (layout only).
void TechTreeScreen::computeAgeLines()
{
    float total = 0.0f;
    float scale = m_scale;
    float gap = scale * 6.0f + scale;
    for (int age = 0; age < m_layout->m_ageCount; age++) {
        TechTreeAge *entries = m_layout->m_ages;
        float largest = 0.0f;
        for (int i = 0; i < m_columnCount; i++) {
            unsigned short height = getAgeHeight(&entries[age], &m_columns[i]);
            if (largest < height)
                largest = height;
        }
        total = largest * m_scale + (gap + total);
        m_ageLines[age + 1] = static_cast<int>(total);
    }
    m_ageLines[0] = 0;
}

// 0x708ba0
void TechTreeScreen::getLinkIconPlace(int width, int height, int count, int *x, int *y)
{
    *x = (width + 0x1e) * count + 0x1e;
    *y = height + 8;
}

// 0x708bd0
int TechTreeScreen::countAgeColumns(TechTreeAge *age)
{
    int total = 0;
    if (age == NULL)
        return 0;
    for (int i = 0; i < age->buildings.count; i++)
        total += countBuildingColumns(age->buildings.items[i]);
    return total;
}

// Folded at 0x43eb40 (written in game/ai/taiscript.cpp).
int TechTreeScreen::getItemsPerColumn()
{
    return 1;
}

// 0x708c20
int TechTreeScreen::countBuildingColumns(int id)
{
    int perColumn = getItemsPerColumn();
    TechTreeBuilding *building = m_layout->findBuilding(id);
    if (building == NULL)
        return 0;
    int items = m_layout->getColumnItems(building);
    int columns = items / perColumn + 1;
    if (items % perColumn <= 0)
        columns = items / perColumn;
    if (columns <= 0)
        columns = 1;
    return columns;
}

// 0x708c70
// Returns an unsigned short, as the executable (its early return moves the
// height's low word); the last sum is narrowed here in 16-bit operations
// where the executable keeps 32-bit ones (0.951).
unsigned short TechTreeScreen::getAgeHeight(TechTreeAge *age, TechTreeColumn *column)
{
    unsigned int height = 0;
    int count = 0;
    if (column->m_age == age->id)
        height = (m_buildingHeight + 8) * column->m_row;
    int index = getAgeIndex(age);
    if (index < 0)
        return height;
    for (int slot = 0; slot < 5; slot++) {
        int type = column->m_items[index][slot].m_type;
        if (type == 4 || type == 3 || type == 5)
            count++;
    }
    return (m_itemHeight + 8) * count + height;
}

// 0x708d50
// Comparisons written with their operands in the executable's order;
// the rest is the frame. The left clamp as a ternary (ints,
// same value).
int TechTreeScreen::showHelpAt(int x, int y)
{
    if (m_help_ == NULL)
        return 0;
    TechTreeItem *item = findItemAt(x, y);
    if (item == NULL) {
        m_helpShown = 0;
        return 0;
    }
    unsigned int linkCount = item->m_links.count;
    int height = item->m_type == 1 ? m_buildingHeight : m_itemHeight;
    if (m_helpShown == 1 && item == m_helpItem)
        return 1;
    char text[0x800];
    char first[0x800];
    char second[0x800];
    text[0] = 0;
    first[0] = 0;
    second[0] = 0;
    get_string(item->m_nameId + 21000, text, 0x800);
    char *cost = strstr(text, "(<cost>");
    if (cost != NULL) {
        unsigned int length = cost - text;
        CopyText(first, text, length);
        first[length] = 0;
        CopyText(second, cost, 0x800 - length);
        text[0] = 0;
        formatMessage(text, "%s\n%s", static_cast<const char *>(first), static_cast<const char *>(second));
    }
    char needs[0x80];
    char shown[0x800];
    needs[0] = 0;
    shown[0] = 0;
    if (linkCount != 0)
        get_string(0x697b, needs, 0x80);
    formatMessage(shown, "%s%s", static_cast<const char *>(text), static_cast<const char *>(needs));
    int id = item->m_id;
    if (id == 0x26d)
        id = 0x6d;
    m_help_->setText(shown, id, item->m_type == 4);
    int iconX;
    int iconY;
    if (linkCount != 0)
        getLinkIconPlace(0x40, 0x40, linkCount, &iconX, &iconY);
    int width = m_helpWidth;
    int helpHeight = m_help_->m_text->get_total_height() + 0x14;
    if (helpHeight > m_areaHeight)
        helpHeight = static_cast<int>(static_cast<float>(m_areaHeight));
    if (m_helpMinHeight > helpHeight)
        helpHeight = static_cast<int>(static_cast<float>(m_helpMinHeight));
    int itemX = m_scrollX + item->m_x + m_areaX;
    int itemY = item->m_y;
    int below = m_scrollY + itemY + m_areaY + height + 2;
    int right = m_areaWidth + m_areaX;
    int helpX = right - width;
    if (itemX - 2 <= right)
        helpX = itemX - width - 2;
    helpX = helpX >= m_areaX ? helpX : m_areaX;
    int helpY = below;
    if (m_areaHeight + m_areaY < static_cast<int>((linkCount != 0 ? 0x46 : 0) + helpHeight + below))
        helpY = itemY - helpHeight - 2;
    if (helpY < m_areaY)
        helpY = m_areaY + 2;
    m_help_->place(helpX, helpY, width, helpHeight, linkCount != 0 ? &item->m_links : NULL);
    m_helpItem = item;
    m_helpShown = 1;
    return 1;
}

// 0x709120
int TechTreeScreen::isResearchPlaced(int id)
{
    int result = 0;
    for (int i = 0; i < 0x96; i++) {
        if (m_placedResearches[i] == id) {
            result = 1;
            break;
        }
    }
    return result;
}

// 0x709160
int TechTreeScreen::isUnitPlaced(int id)
{
    int result = 0;
    for (int i = 0; i < 0x96; i++) {
        if (m_placedUnits[i] == id) {
            result = 1;
            break;
        }
    }
    return result;
}

// 0x7091a0
// The recursive call's result kept and the loop left (break)
// where the source returned it, so that the compiler no longer turns the
// recursion into a loop (and drops the getAgeIndex calls for the unread
// first argument with it). The list's count
// tested `>= 1` before the loop, the executable's `cmp al, 1; jb`: 1.000.
int TechTreeScreen::canPlaceResearch(int, int, int, int slot, TechTreeColumnNode *column, TechTreeBuilding *building,
                                      TechTreeAge *age, TechTreeResearch *research)
{
    if (column == NULL || building == NULL || age == NULL || research == NULL || static_cast<unsigned int>(slot) > 4)
        return 0;
    int index = getAgeIndex(age);
    if (index < 0 || column->m_buildingId != building->id)
        return 0;
    int free = column->m_types[index][slot] == 0;
    if (research->researches.count >= 1) {
        for (int i = 0; i < research->researches.count; i++) {
            TechTreeResearch *next = m_layout->findResearch(research->researches.items[i]);
            if (next == NULL)
                continue;
            TechTreeBuilding *upper = m_layout->findBuilding(m_layout->getBuilding(next));
            if (upper != NULL && upper->id == building->id) {
                int nextAge = m_layout->getAge(next);
                if (age->id == nextAge) {
                    free = canPlaceResearch(getAgeIndex(age), slot, research->id, slot + 1, column, building, age, next);
                } else {
                    TechTreeAge *later = m_layout->findAge(nextAge);
                    if (later != NULL)
                        free = canPlaceResearch(getAgeIndex(age), 0, research->id, 0, column, building, later, next);
                }
                break;
            }
        }
    }
    return free;
}

// 0x709310
// As canPlaceResearch, the result kept and the loop left so that
// the recursion stays a call (the executable tail-merges
// the two calls into one; this build keeps two). The count tested
// `>= 1` before the loop, as in canPlaceResearch: 0.971.
int TechTreeScreen::canPlaceUnit(int, int, int, int slot, TechTreeColumnNode *column, TechTreeBuilding *building,
                                  TechTreeAge *age, TechTreeUnit *unit)
{
    if (column == NULL || building == NULL || age == NULL || unit == NULL || static_cast<unsigned int>(slot) > 4)
        return 0;
    int index = getAgeIndex(age);
    if (index < 0 || column->m_buildingId != building->id)
        return 0;
    int free = column->m_types[index][slot] == 0;
    if (unit->units.count >= 1) {
        for (int i = 0; i < unit->units.count; i++) {
            int id = unit->units.items[i];
            // Two units only some civilizations' towers lead to.
            if (id == 0xcf ? m_civilization != 0x14 : (id == 0x483 && m_civilization != 0x1f))
                continue;
            TechTreeUnit *next = m_layout->findUnit(id);
            if (next == NULL)
                continue;
            TechTreeBuilding *upper = m_layout->findBuilding(m_layout->getBuilding(next));
            if (upper != NULL && upper->id == building->id) {
                int nextAge = m_layout->getAge(next);
                if (age->id == nextAge) {
                    free = canPlaceUnit(getAgeIndex(age), slot, unit->id, slot + 1, column, building, age, next);
                } else {
                    TechTreeAge *later = m_layout->findAge(nextAge);
                    if (later != NULL)
                        free = canPlaceUnit(getAgeIndex(age), 0, unit->id, 0, column, building, later, next);
                }
                break;
            }
        }
    }
    return free;
}

// 0x7094a0
int TechTreeScreen::clearTree()
{
    clearInts(m_placedBuildings, sizeof(m_placedBuildings) / sizeof(int));
    clearInts(m_placedUnits, sizeof(m_placedUnits) / sizeof(int));
    clearInts(m_placedResearches, sizeof(m_placedResearches) / sizeof(int));
    m_ageLines[0] = 0;
    m_ageLines[1] = 0;
    m_ageLines[2] = 0;
    m_ageLines[3] = 0;
    m_ageLines[4] = 0;
    m_ageLines[5] = 0;
    m_treeWidth = 0;
    m_treeHeight = 0;
    unk_0x2f0 = 0;
    unk_0x2f4 = 0;
    m_scrolled = 0;
    unk_0x8b4 = 0;
    if (m_buildings != NULL) {
        free(m_buildings);
        m_buildings = NULL;
    }
    if (m_columns != NULL) {
        free(m_columns);
        m_columns = NULL;
    }
    for (TechTreeBuildingNode *node = m_firstBuilding; node != NULL;) {
        TechTreeBuildingNode *next = node->m_next;
        free(node);
        node = next;
    }
    m_firstBuilding = NULL;
    m_lastBuilding = NULL;
    for (TechTreeColumnNode *node = m_firstColumn; node != NULL;) {
        TechTreeColumnNode *next = node->m_next;
        free(node);
        node = next;
    }
    m_firstColumn = NULL;
    m_lastColumn = NULL;
    return 1;
}

// 0x7095c0
// (the executable's fifth argument, the age, is not read)
// The lines' flag as `count > 0` (the executable's cmp/sbb/neg on
// the unsigned count), the loop's bound tests in its order and the parent's
// branch first (same 1.000).
TechTreeBuildingNode *TechTreeScreen::makeBuildingNode(int group, int number, TechTreeBuilding *building, int shown,
                                                       TechTreeAge *)
{
    TechTreeBuildingNode *node = static_cast<TechTreeBuildingNode *>(calloc(1, 0x60));
    node->m_id = building->id;
    node->m_status = building->status;
    node->m_lineMode = building->lineMode;
    node->m_number = number;
    node->m_hasLines = building->buildings.count > 0;
    unsigned char lines = building->buildings.count;
    node->m_lines[0] = -1;
    node->m_lines[1] = -1;
    node->m_lines[2] = -1;
    node->m_lines[3] = -1;
    node->m_lines[4] = -1;
    for (int i = 0; i < 5 && i < lines; i++)
        node->m_lines[i] = building->buildings.items[i];
    int upper = m_layout->getUpperBuilding(building);
    int upperAge;
    if (upper >= 0) {
        node->m_hasParent = 1;
        node->m_parent = upper;
        TechTreeBuilding *parent = m_layout->findBuilding(upper);
        upperAge = parent != NULL ? m_layout->getAge(parent) : -1;
    } else {
        node->m_hasParent = 0;
        node->m_parent = -1;
        upperAge = -1;
    }
    node->m_parentAge = upperAge;
    node->m_group = group;
    node->m_row = building->locationInAge;
    node->m_columnCount = 0;
    node->m_shown = shown;
    node->m_age = m_layout->getAge(building);
    node->m_columns[0] = NULL;
    node->m_columns[1] = NULL;
    node->m_columns[2] = NULL;
    node->m_columns[3] = NULL;
    node->m_columns[4] = NULL;
    node->m_next = NULL;
    return node;
}

// 0x7096e0
// The executable reads the font's metrics once, for nothing.
// The executable clears the metrics inline (three movups, a movq and a
// dword); memset and `= {}` are calls in this build, a byte loop is the
// inline clear (exact).
int TechTreeScreen::makePopUpHelp(TechTreeScreen *parent, TribePopUpHelp **out, int x, int y, int width, int height,
                                  int fontIndex, TShape *buildings, TShape *technologies, TShape *frames, TShape *units,
                                  int, int)
{
    *out = new TribePopUpHelp(parent);
    char size[12];
    size[0] = 0;
    g_game->get_string(0x65, size, 10);
    if (size[0] != 0)
        atoi(size);
    TEXTMETRICW metrics;
    clearBytes(&metrics, sizeof(metrics));
    ui::Font *font = g_fontManager->GetFont(fontIndex);
    if (font != NULL) {
        (*out)->m_font = font;
        HDC dc = parent->get_render_area()->AcquireDC("TribePopUpHelp::popup_text");
        if (dc != NULL) {
            SelectObject(dc, (*out)->m_font.pointer->m_font);
            GetTextMetricsW(dc, &metrics);
            parent->get_render_area()->ReleaseDC("TribePopUpHelp::popup_text");
        }
    } else {
        font = g_fontManager->GetFont(10);
        (*out)->m_font = font;
        HDC dc = parent->get_render_area()->AcquireDC("TribePopUpHelp::popup_text");
        if (dc != NULL) {
            SelectObject(dc, font->m_font);
            GetTextMetricsW(dc, &metrics);
            parent->get_render_area()->ReleaseDC("TribePopUpHelp::popup_text");
        }
    }
    (*out)->setup(x, y, width, height, font, 0, 0, 0, 0, NULL);
    (*out)->m_buildingShape = buildings;
    (*out)->m_unitShape = units;
    (*out)->m_techShape = technologies;
    (*out)->m_frames = frames;
    (*out)->m_frameWidth = 0x40;
    (*out)->m_frameHeight = 0x40;
    (*out)->m_iconWidth = 0x24;
    (*out)->m_iconHeight = 0x24;
    (*out)->m_iconX = 0xe;
    (*out)->m_iconY = 3;
    return 1;
}

// 0x709940
TechTreeColumnNode *TechTreeScreen::makeColumnNode(int index, TechTreeBuilding *building, TechTreeBuildingNode *owner,
                                                   int kind)
{
    TechTreeColumnNode *node = static_cast<TechTreeColumnNode *>(calloc(1, 0x538));
    node->m_index = index;
    node->m_buildingNumber = owner->m_number;
    node->m_buildingId = building->id;
    node->m_kind = kind;
    node->m_building = owner;
    node->m_age = m_layout->getAge(building);
    node->m_row = building->locationInAge;
    node->m_buildingIndex = -1;
    addColumnToBuilding(owner, node);
    owner->m_columnCount++;
    for (int age = 0; age < 5; age++) {
        for (int slot = 0; slot < 5; slot++) {
            node->m_statuses[age][slot] = 1;
            node->m_types[age][slot] = 0;
            node->unk_0x144[age][slot] = -1;
            node->m_requiredResearches[age][slot] = -1;
            node->m_ids[age][slot] = -1;
            node->m_lineModes[age][slot] = 0;
            node->m_hasNext[age][slot] = 0;
            node->m_nextParents[age][slot] = -1;
            node->m_nextSlots[age][slot] = -1;
            node->m_nextIds[age][slot] = -1;
            node->m_isChild[age][slot] = 0;
            node->m_childOf[age][slot] = -1;
            node->m_childNumbers[age][slot] = -1;
        }
    }
    node->m_next = NULL;
    return node;
}

// 0x709a70
// The widest ratio is 1366.0f / 768.0f divided at run time, as the
// executable does (/fp:strict), and the narrow screen tested first as
// `ratio < wide`: a NaN ratio (a zero-sized screen) takes the wide branch,
// as in the executable (0.976; the rest is a flag word the
// executable zeroes for the size's temporary).
void TechTreeScreen::layoutToScreen()
{
    ui::Position size = get_screen_size();
    float wide = 1366.0f / 768.0f;
    float ratio = static_cast<float>(size.x) / static_cast<float>(size.y);
    int width = static_cast<int>(ratio * 768.0f);
    if (ratio < wide) {
        float margin = (static_cast<float>(size.y) * wide - static_cast<float>(size.x)) * 0.5f;
        int maximum = static_cast<int>(margin - 171.0f);
        m_scrollMaximum = maximum;
        m_scrollMinimum = static_cast<int>(-(static_cast<float>(m_treeWidth - width) - margin));
        setScrollX(static_cast<int>(static_cast<float>(maximum)));
    } else {
        m_scrollMaximum = -0xab;
        m_scrollMinimum = width - m_treeWidth;
    }
    placePanels();
}

// 0x709b70
// The close dialog looked for among the children with the focus
// (Panel's +0x128, as the executable), not the screen's dialogs; the
// result returned. 0.917: the calls and tests in order; the
// executable keeps GetAsyncKeyState's address in a register and the branch
// of the right edge in another place (layout). The time test as
// `>= 0x1b`, the executable's constant.
int TechTreeScreen::scrollByMouse()
{
    short direction = 0;
    bool scrolled = false;
    HWND window = m_renderArea->m_window;
    if (GetForegroundWindow() != window || !reinterpret_cast<char *>(&g_game->prog_info->unk_0x390)[1] || !get_focus()) {
        m_mouseScrolling = 0;
        return 0;
    }
    ScreenPanel *screen = get_screen();
    if (screen->get_mouse_panel() != NULL && get_screen()->get_mouse_panel() != this) {
        m_mouseScrolling = 0;
        return 0;
    }
    if (m_keyScrolling != 0) {
        m_mouseScrolling = 0;
        return 0;
    }
    if (isCloseDialog(m_focusChain.GetFirst())) {
        m_mouseScrolling = 0;
        return 0;
    }
    RECT rect;
    GetWindowRect(m_renderArea->m_window, &rect);
    POINT point;
    g_game->getCursorInScreen(&point);
    int margin = 0;
    RGE_Prog_Info *info = g_game->prog_info;
    bool over = false;
    if (GetAsyncKeyState(1) >= 0 && GetAsyncKeyState(2) >= 0) {
        margin = info->scrollEdgeMargin;
        if (point.y <= rect.bottom - margin) {
            if (point.x < rect.left + margin) {
                direction = -1;
                over = true;
            } else if (point.x > rect.right - margin) {
                direction = 1;
                over = true;
            }
        }
    }
    if (over) {
        DWORD now = TimeSystem::GetMilliseconds();
        unsigned int elapsed = now - m_mouseScrollTime;
        if (m_mouseScrolling == 0 || elapsed >= 0x1b) {
            scrolled = true;
            int step = static_cast<int>((static_cast<float>(elapsed) / m_scrollInterval) * m_scrollStep);
            if (step > 0x80)
                step = 0x80;
            if (m_mouseScrolling == 0)
                m_mouseScrolling = 1;
            m_scrolled = 0;
            unk_0x8b4 = 0;
            if (direction == -1) {
                m_scrolled = scrollBy(step);
                m_scrollDirection = 1;
                m_mouseScrollTime = now;
                scrolled = true;
            } else {
                if (direction == 1) {
                    int moved = scrollBy(-step);
                    m_scrollDirection = 2;
                    m_scrolled = moved;
                }
                m_mouseScrollTime = now;
            }
        }
    } else {
        m_mouseScrolling = 0;
    }
    if (scrolled && m_scrolled > 0) {
        m_helpItem = NULL;
        m_highlight = 0;
        m_highlightItem = NULL;
        m_helpWaiting = 0;
        m_mouseX = 0;
        m_mouseY = 0;
        if (m_helpVisible == 1) {
            m_help_->set_visible(0);
            m_helpVisible = 0;
        }
        placePanels();
    }
    return m_mouseScrolling;
}

// 0x709e40
// Each of the two passes (the pictures in the lock, then the texts in the
// device context) copies every item: the executable's by-value arguments.
void TechTreeScreen::draw()
{
    TechTreeBuildingEntry building;
    TechTreeColumn column;
    ScreenPanel::draw();
    if (m_valid == 0)
        return;
    int areaX = m_areaX;
    int areaWidth = m_areaWidth;
    int areaY = m_areaY;
    int areaHeight = m_areaHeight;
    drawBackgroundArt();
    g_shapeDrawOptions.m_playerColor = static_cast<unsigned char>(m_playerColor);
    HGDIOBJ oldFont = NULL;
    drawLines();
    for (int pass = 1; pass < 3; pass++) {
        if (pass == 1) {
            if (m_renderArea->Lock("TechTreeScreen::draw_node_pic") == NULL)
                continue;
        } else if (pass == 2) {
            if (m_renderArea->AcquireDC("TechTreeScreen::draw_node_text") == NULL)
                continue;
            ui::Font *font = g_fontManager->GetFont(m_font);
            SetBkMode(m_renderArea->m_dc, 1);
            oldFont = SelectObject(m_renderArea->m_dc, font->m_font);
            HDC dc = m_renderArea->m_dc;
            SetTextColor(dc, g_uiColors[ColorPreset::Black].ToColorRef());
        }
        for (int i = 0; i < m_buildingCount; i++) {
            building = m_buildings[i];
            if (building.m_shown == 1 && areaX <= m_buildingWidth + m_scrollX + building.m_item.m_x
                && m_scrollX + building.m_item.m_x <= areaWidth + areaX
                && areaY <= m_buildingHeight + m_scrollY + building.m_item.m_y
                && m_scrollY + building.m_item.m_y <= areaHeight + areaY) {
                if (pass == 1)
                    drawNodePicture(building.m_item);
                else
                    drawNodeText(building.m_item);
            }
        }
        for (int i = 0; i < m_columnCount; i++) {
            column = m_columns[i];
            for (int age = 0; age < 5; age++) {
                for (int slot = 0; slot < 5; slot++) {
                    TechTreeItem *item = &column.m_items[age][slot];
                    if (item->m_type != 0 && item->m_type != 6 && areaX <= m_itemWidth + m_scrollX + item->m_x
                        && m_scrollX + item->m_x <= areaWidth + areaX && areaY <= m_itemHeight + m_scrollY + item->m_y
                        && m_scrollY + item->m_y <= areaHeight + areaY) {
                        if (pass == 1)
                            drawNodePicture(*item);
                        else
                            drawNodeText(*item);
                    }
                }
            }
        }
        if (pass == 1) {
            m_renderArea->Unlock("TechTreeScreen::draw_node_pic");
        } else if (pass == 2) {
            SelectObject(m_renderArea->m_dc, oldFont);
            m_renderArea->ReleaseDC("TechTreeScreen::draw_node_text");
        }
    }
    drawHighlight();
    for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child))
        dynamic_cast<TextPanel *>(child);
    m_scrollDirection = 0;
    unk_0x8c0 = 0;
}

// 0x70a8d0
// 0.870 (the background drawn in a temporary context
// with a copy of the rectangle, the shape by a switch, `i < 4`). The
// status switch with a body per case and case 5 apart from the default
// gives the executable's jump table, and the text offset read after the
// shape's switch. Left: the executable keeps the line kind
// 1/3/2/0 to double at the draw where this build folds the doubling into the
// constants, and stores the text offset on every path out (layout only).
// Tried: the kind and brightness declared at function scope, the frame
// as `kind * 2 + bright` or `bright + kind + kind`: still folded (0.862).
// The border drawn on a copy of the rectangle as the executable
// passes one; the kind `volatile` drops it (0.841).
void TribePopUpHelp::draw()
{
    int textOffset = 0;
    m_background.pointer->Draw(temporary(ui::DrawContext(m_renderArea)), copyOf(m_rect));
    int iconX = m_iconX;
    int iconY = m_iconY;
    if (m_renderArea->Lock("TribePopUpHelp::draw") != NULL) {
        if (m_hasLinks == 1) {
            for (int i = 0; i < m_linkCount; i++) {
                TribePopUpHelpItem *link = &m_links[i];
                TechTreeItem *item = link->m_item;
                if (item == NULL)
                    continue;
                int bright;
                switch (item->m_status) {
                case 2:
                    bright = 1;
                    break;
                case 3:
                    bright = 1;
                    break;
                case 4:
                    bright = 1;
                    break;
                case 5:
                    bright = 0;
                    break;
                default:
                    bright = 0;
                    break;
                }
                int kind;
                switch (item->m_lineMode) {
                case 2:
                case 3:
                    kind = 1;
                    break;
                case 4:
                    kind = 2;
                    break;
                case 7:
                    kind = 3;
                    break;
                default:
                    kind = 0;
                    break;
                }
                TShape *shape;
                switch (link->m_mode) {
                case 1:
                    shape = m_buildingShape;
                    break;
                case 3:
                    shape = m_unitShape;
                    break;
                case 4:
                    shape = m_techShape;
                    break;
                default:
                    shape = NULL;
                    break;
                }
                textOffset = m_iconY;
                if (shape != NULL && m_frames != NULL && m_frameHeight + link->m_x < m_rect.width + m_rect.x
                    && m_frameWidth + link->m_y < m_rect.height + m_rect.y) {
                    m_frames->shape_draw(m_renderArea, link->m_x, link->m_y, bright + kind * 2, 0, &g_shapeDrawOptions);
                    shape->shape_draw(m_renderArea, iconX + link->m_x, link->m_y + iconY, item->m_iconFrame, 0,
                                      &g_shapeDrawOptions);
                }
            }
        }
        m_renderArea->Unlock("TribePopUpHelp::draw");
    }
    ui::DrawContext context(m_renderArea);
    if (m_hasLinks == 1) {
        for (int i = 0; i < m_linkCount && i < 4; i++) {
            TribePopUpHelpItem *link = &m_links[i];
            if (link->m_item == NULL)
                continue;
            context.SetFont(m_font);
            context.SetTextColor(ui::Color(0xffffff, false));
            const char *line = link->m_item->m_line1;
            ui::DrawStringInRect(&context, line, strlen(line),
                                 ui::Rect(link->m_x, textOffset + 0x26 + link->m_y, m_frameHeight, 0x14), 1);
            line = link->m_item->m_line2;
            ui::DrawStringInRect(&context, line, strlen(line),
                                 ui::Rect(link->m_x, textOffset + 0x24 + m_font.pointer->m_height + link->m_y,
                                          m_frameHeight, 0x14),
                                 1);
        }
    }
    m_border.pointer->Draw(&context, ui::Rect(m_rect));
}

// 0x70acf0
// TODO(decomp): the 1-pixel line at the screen's top and left, in the viewed
// player's outline colour, is the executable's, not a bug here: frame 0 of
// techages.slp (50342.slp) has outline commands in its first row (0x5e, 350
// pixels) and at the start of its other rows (0x4e), the view leaves the
// global options' m_outline set (view.cpp, the end of the frame's
// terrain, 0x101) and nothing here clears it, so render32 draws them. Kept. Measured in
// the browser: row 0 from x 0 to 350 and column 0 from row 0 to 767, red for a
// red player, blue for a blue one.
// The age's colour a byte picked by a switch with its own case 0
// (the executable's five-entry jump table). The
// band's top and right taken before its bottom, as the executable reads
// them. Case 0 a body of its own, apart from
// the default's (lever bh: the table then starts at 0): 0.997.
void TechTreeScreen::drawBackgroundArt()
{
    if (m_renderArea->Lock("TechTreeScreen::draw_background_art") == NULL)
        return;
    int i = 0;
    if (m_backShape.pointer == NULL) {
        unsigned char ages = m_layout->m_ageCount;
        while (i < ages) {
            int top = m_ageLines[i] + m_areaY + m_scrollY;
            int right = m_areaWidth + m_areaX;
            int bottom;
            if (i == ages - 1)
                bottom = m_areaHeight;
            else
                bottom = m_ageLines[i + 1] + m_scrollY;
            unsigned char color;
            switch (i) {
            case 0:
                color = static_cast<unsigned char>(m_colors[TREE_AGE_BASE]);
                break;
            default:
                color = static_cast<unsigned char>(m_colors[TREE_AGE_BASE]);
                break;
            case 1:
                color = m_colors[TREE_AGE_BASE + 1];
                break;
            case 2:
                color = m_colors[TREE_AGE_BASE + 2];
                break;
            case 3:
                color = m_colors[TREE_AGE_BASE + 3];
                break;
            case 4:
                color = m_colors[TREE_AGE_BASE + 4];
                break;
            }
            m_renderArea->FillRect(m_areaX, top, right, m_areaY + bottom, static_cast<unsigned char>(color));
            i++;
            ages = m_layout->m_ageCount;
        }
    } else {
        int left = m_scrollX + m_areaX;
        int count = m_treeWidth / m_backWidth + 1;
        int top = m_scrollY + m_areaY;
        for (; i < count; i++)
            m_backShape.pointer->shape_draw(m_renderArea, m_backWidth * i + left, top, m_backFrame, 0, &g_shapeDrawOptions);
        m_renderArea->FillRect(left, top, left + 0xaa, 0x2ff, m_colors[TREE_LINE_BASE]);
    }
    if (m_agesShape.pointer != NULL) {
        int age = 4;
        if (m_age >= 0)
            age = m_age;
        m_agesShape.pointer->shape_draw(m_renderArea, m_areaX + m_scrollX, m_areaY + m_scrollY, m_agesFrame, 0,
                                        &g_shapeDrawOptions);
        m_agesShape.pointer->shape_draw(m_renderArea, m_agesWidth + m_areaX + m_scrollX, m_areaY + m_scrollY,
                                        age + m_agesFrame * 5 + 3, 0, &g_shapeDrawOptions);
        m_agesShape.pointer->shape_draw(m_renderArea, m_treeWidth - m_agesEndWidth + m_areaX + m_scrollX,
                                        m_areaY + m_scrollY, age + m_agesFrame * 5 + 3, 0, &g_shapeDrawOptions);
    }
    m_renderArea->Unlock("TechTreeScreen::draw_background_art");
}

// 0x70af70
// The item a line leaves from kept and tested
// before the next is (the executable's test of it), and the two ends of a
// straight line taken by `top >= nextTop`. Left: registers and slots.
// The previous item's lookup tested `!= 1` first (ifflip; 0.878).
void TechTreeScreen::drawHighlight()
{
    if (m_highlight == 0 || m_highlightItem == NULL || m_highlightItem->m_y < 0 || m_highlightItem->m_x < 0)
        return;
    if (m_renderArea->Lock("TechTreeScreen::draw_highlight") == NULL)
        return;
    TechTreeItem *item = m_highlightItem;
    int width;
    int height;
    if (item->m_type == 1) {
        width = m_buildingWidth;
        height = m_buildingHeight;
    } else {
        width = m_itemWidth;
        height = m_itemHeight;
    }
    while (item != NULL) {
        int top = item->m_y + m_areaY + m_scrollY;
        int bottom = height + top;
        int left = m_scrollX + item->m_x + m_areaX;
        m_renderArea->FillRect(left - 2, top - 2, width + 1 + left, top - 1, m_colors[TREE_HIGHLIGHT]);
        m_renderArea->FillRect(left - 2, bottom, width + 1 + left, bottom + 1, m_colors[TREE_HIGHLIGHT]);
        m_renderArea->FillRect(left - 2, top - 2, left - 1, bottom + 1, m_colors[TREE_HIGHLIGHT]);
        m_renderArea->FillRect(left + width, top - 2, left + width + 1, bottom + 1, m_colors[TREE_HIGHLIGHT]);
        TechTreeItem *current = item;
        if (item->m_hasPrevious == 1) {
            if (item->m_hasBuilding == 1 && (item->m_type == 4 || item->m_type == 3)) {
                item = findItem(item->m_buildingId, 1);
            } else {
                item = findItem(item->m_prevId, item->m_type);
                if (item != NULL && item->m_type == 1
                    && (item->m_groupId == 0x256 || item->m_groupId == 0xeb || item->m_groupId == 0x48
                        || item->m_groupId == 0x318 || item->m_groupId == 0x1e7))
                    item = NULL;
            }
        } else if (item->m_hasBuilding == 1 && (item->m_type == 4 || item->m_type == 3)) {
            item = findItem(item->m_buildingId, 1);
        } else {
            item = NULL;
        }
        if (current == NULL)
            continue;
        if (item == NULL)
            break;
        if (item->m_type == 1
            && (item->m_groupId == 0x256 || item->m_groupId == 0xeb || item->m_groupId == 0x48 || item->m_groupId == 0x318
                || item->m_groupId == 0x1e7))
            continue;
        int nextTop = item->m_y + m_areaY + m_scrollY;
        int nextBottom = height + nextTop;
        int nextLeft = item->m_x + m_areaX + m_scrollX;
        int half = width / 2;
        int x = half + left;
        if (left == nextLeft) {
            int lower = top >= nextTop ? top : nextTop;
            int upper = top >= nextTop ? nextTop : top;
            m_renderArea->FillRect(x, height + 2 + upper, x + 1, lower - 2, m_colors[TREE_HIGHLIGHT]);
        } else if (top < nextTop) {
            int y = bottom + 4;
            m_renderArea->FillRect(x, bottom + 2, x + 1, y, m_colors[TREE_HIGHLIGHT]);
            m_renderArea->FillRect(half + left, y, half + 1 + nextLeft, bottom + 5, m_colors[TREE_HIGHLIGHT]);
            m_renderArea->FillRect(nextLeft + half, y, half + 1 + nextLeft, nextTop - 2, m_colors[TREE_HIGHLIGHT]);
        } else {
            int y = nextBottom + 4;
            m_renderArea->FillRect(nextLeft + half, nextBottom + 2, half + 1 + nextLeft, y, m_colors[TREE_HIGHLIGHT]);
            m_renderArea->FillRect(nextLeft + half, y, x + 1, nextBottom + 5, m_colors[TREE_HIGHLIGHT]);
            m_renderArea->FillRect(left + half, y, x + 1, top - 2, m_colors[TREE_HIGHLIGHT]);
        }
    }
    item = m_highlightItem;
    if ((item->m_type == 3 || item->m_type == 4) && item->m_hasBuilding == 0) {
        item = findItem(item->m_groupId, 1);
        while (item != NULL) {
            int top = m_scrollY + item->m_y + m_areaY;
            int bottom = height + top;
            int left = item->m_x + m_areaX + m_scrollX;
            int right = width + 2 + left;
            m_renderArea->FillRect(left - 2, top - 2, right, top - 1, m_colors[TREE_HIGHLIGHT]);
            m_renderArea->FillRect(left - 2, bottom + 1, right, bottom + 2, m_colors[TREE_HIGHLIGHT]);
            m_renderArea->FillRect(left - 2, top - 2, left - 1, bottom + 2, m_colors[TREE_HIGHLIGHT]);
            m_renderArea->FillRect(left + width + 1, top - 2, right, bottom + 2, m_colors[TREE_HIGHLIGHT]);
            TechTreeItem *next = item->m_hasPrevious != 1 ? NULL : findItem(item->m_prevId, item->m_type);
            item = next;
            if (next == NULL)
                break;
            int nextLeft = next->m_x + m_areaX + m_scrollX;
            int nextTop = next->m_y + m_areaY + m_scrollY;
            int nextBottom = height + nextTop;
            int half = width / 2;
            int x = left + half;
            if (left == nextLeft) {
                int lower = top >= nextTop ? top : nextTop;
                int upper = top >= nextTop ? nextTop : top;
                m_renderArea->FillRect(x, height + 2 + upper, x + 1, lower - 2, m_colors[TREE_HIGHLIGHT]);
            } else if (top < nextTop) {
                int y = bottom + 4;
                m_renderArea->FillRect(x, bottom + 2, x + 1, y, m_colors[TREE_HIGHLIGHT]);
                m_renderArea->FillRect(half + left, y, half + nextLeft + 1, bottom + 5, m_colors[TREE_HIGHLIGHT]);
                m_renderArea->FillRect(half + nextLeft, y, half + nextLeft + 1, nextTop - 2, m_colors[TREE_HIGHLIGHT]);
            } else {
                int y = nextBottom + 4;
                m_renderArea->FillRect(half + nextLeft, nextBottom + 2, half + nextLeft + 1, y, m_colors[TREE_HIGHLIGHT]);
                m_renderArea->FillRect(nextLeft + half, y, x + 1, nextBottom + 5, m_colors[TREE_HIGHLIGHT]);
                m_renderArea->FillRect(left + half, y, x + 1, top - 2, m_colors[TREE_HIGHLIGHT]);
            }
        }
    }
    m_renderArea->Unlock("TechTreeScreen::draw_highlight");
}

// 0x70b560
// 0.86 (a screen): the calls, their arguments and the tests in order; the
// executable keeps the loops' counters in other frame slots. Two
// of the bars' counters declared first, where the executable zeroes one
// before the lock (other pairs 0.851 to 0.854).
void TechTreeScreen::drawLines()
{
    int last = 0;
    int previousShown = 0;
    if (m_renderArea->Lock("TechTreeScreen::draw_lines") == NULL)
        return;
    // The lines from an item to the one before it in its column.
    for (int i = 0; i < m_columnCount; i++) {
        for (int age = 0; age < 5; age++) {
            for (int slot = 0; slot < 5; slot++) {
                if (m_columns[i].m_items[age][slot].m_hasPrevious == 1 && m_columns[i].m_items[age][slot].m_prevId >= 0) {
                    TechTreeItem *previous = &m_columns[i].m_items[m_columns[i].m_items[age][slot].m_prevAge][m_columns[i].m_items[age][slot].m_prevSlot];
                    int x = m_itemWidth / 2 + previous->m_x + m_scrollX + m_areaX;
                    m_renderArea->FillRect(x, previous->m_y + m_itemHeight + m_areaY + m_scrollY + 1, x + 1,
                                           m_columns[i].m_items[age][slot].m_y - 1 + m_areaY + m_scrollY, m_colors[TREE_LINES]);
                }
            }
        }
    }

    // The bars across the buildings of a group that have lines of their own.
    TechTreeBuildingEntry *buildings = m_buildings;
    int firstOfGroup = 0;
    int shown = 0;
    int group = buildings[0].m_id;
    for (int i = 0; i < m_buildingCount; i++) {
        int newShown = previousShown;
        if (buildings[i].m_shown == 1) {
            newShown = i;
            shown = i;
            if (group != buildings[i].m_id) {
                shown = previousShown;
                newShown = i;
            }
        }
        previousShown = newShown;
        if (group != buildings[i].m_id) {
            TechTreeBuildingEntry *entry = &buildings[shown];
            if (entry->m_item.m_lineMode == 5) {
                int end = i - 1;
                if (i <= firstOfGroup)
                    end = i;
                int y = entry->m_item.m_y + m_itemHeight + m_scrollY + m_areaY;
                int x = entry->m_item.m_x + m_itemWidth / 2 + m_scrollX + m_areaX;
                m_renderArea->FillRect(x, y + 1, x + 1, y + 4, m_colors[TREE_LINES]);
                TechTreeColumn *columns = m_columns;
                TechTreeColumn *first = &columns[firstOfGroup];
                TechTreeColumn *lastColumn = &columns[end];
                m_renderArea->FillRect(first->m_items[first->m_firstAge][first->m_firstSlot].m_x + m_areaX + m_scrollX
                                           + m_itemWidth / 2,
                                       y + 4,
                                       lastColumn->m_items[lastColumn->m_firstAge][lastColumn->m_firstSlot].m_x + m_areaX
                                           + m_scrollX + m_itemWidth / 2 + 1,
                                       y + 5, m_colors[TREE_LINES]);
                for (int j = firstOfGroup; j <= end; j++) {
                    TechTreeColumn *column = &m_columns[j];
                    TechTreeItem *top = &column->m_items[column->m_firstAge][column->m_firstSlot];
                    int topX = m_areaX + 0x20 + top->m_x + m_scrollX;
                    m_renderArea->FillRect(topX, y + 5, topX + 1, m_areaY - 1 + top->m_y + m_scrollY, m_colors[TREE_LINES]);
                }
            }
            buildings = m_buildings;
            group = buildings[i].m_id;
            firstOfGroup = i;
            if (shown == previousShown)
                shown = previousShown;
            else
                shown = previousShown;
        }
        last = i;
    }
    TechTreeBuildingEntry *entry = &buildings[shown];
    if (entry->m_item.m_lineMode == 5) {
        int y = entry->m_item.m_y + m_itemHeight + m_scrollY + m_areaY;
        int x = m_itemWidth / 2 + entry->m_item.m_x + m_scrollX + m_areaX;
        m_renderArea->FillRect(x, y + 1, x + 1, y + 4, m_colors[TREE_LINES]);
        int half = m_itemWidth / 2;
        TechTreeColumn *first = &m_columns[firstOfGroup];
        TechTreeColumn *lastColumn = &m_columns[last];
        m_renderArea->FillRect(first->m_items[first->m_firstAge][first->m_firstSlot].m_x + m_areaX + m_scrollX + half, y + 4,
                               lastColumn->m_items[lastColumn->m_firstAge][lastColumn->m_firstSlot].m_x + m_areaX
                                   + m_scrollX + half + 1,
                               y + 5, m_colors[TREE_LINES]);
        for (int j = firstOfGroup; j <= last; j++) {
            TechTreeColumn *column = &m_columns[j];
            TechTreeItem *top = &column->m_items[column->m_firstAge][column->m_firstSlot];
            int topX = m_areaX + 0x20 + top->m_x + m_scrollX;
            m_renderArea->FillRect(topX, y + 5, topX + 1, m_areaY - 1 + top->m_y + m_scrollY, m_colors[TREE_LINES]);
        }
    }

    // The lines from a building to the buildings it leads to.
    for (int i = 0; i < m_buildingCount; i++) {
        TechTreeBuildingEntry *from = &m_buildings[i];
        if (from->m_item.m_type == 1 && from->m_hasLines == 1 && from->m_id != 0x48 && from->m_id != 0x318
            && from->m_id != 0x256 && from->m_id != 0x1e7 && from->m_id != 0xeb) {
            for (int line = 0; line < 5; line++) {
                if (m_buildings[i].m_lines[line] < 0)
                    break;
                for (int j = 0; j < m_buildingCount; j++) {
                    if (m_buildings[j].m_id == m_buildings[i].m_lines[line] && m_buildings[j].m_shown == 1) {
                        int x = m_buildings[i].m_item.m_x + m_itemWidth / 2 + m_scrollX + m_areaX;
                        int y = m_buildings[i].m_item.m_y + m_itemHeight + m_scrollY + m_areaY;
                        m_renderArea->FillRect(x, y + 1, x + 1, y + 4, m_colors[TREE_LINES]);
                        int half = m_itemWidth / 2;
                        m_renderArea->FillRect(m_buildings[i].m_item.m_x + m_areaX + m_scrollX + half, y + 4,
                                               m_buildings[j].m_item.m_x + m_areaX + m_scrollX + half + 1, y + 5, m_colors[TREE_LINES]);
                        TechTreeBuildingEntry *to = &m_buildings[j];
                        int toX = m_itemWidth / 2 + to->m_item.m_x + m_scrollX + m_areaX;
                        m_renderArea->FillRect(toX, y + 5, toX + 1, m_areaY - 1 + to->m_item.m_y + m_scrollY, m_colors[TREE_LINES]);
                        break;
                    }
                }
            }
        }
    }
    m_renderArea->Unlock("TechTreeScreen::draw_lines");
}

// 0x70bcf0
// The status switch with a body per case and case 5 apart from the
// default (the executable's four-entry jump table, built before the bodies
// merge), the line modes' case 7 after case 3 as its bodies lie
// (0.907). The rest is registers and slots: the executable keeps the item's y
// in memory and computes the right edge apart from the left one (layout).
void TechTreeScreen::drawNodePicture(TechTreeItem item)
{
    if (item.m_y < 0 || item.m_x < 0)
        return;
    int width;
    int height;
    if (item.m_type == 1) {
        width = m_buildingWidth;
        height = m_buildingHeight;
    } else {
        width = m_itemWidth;
        height = m_itemHeight;
    }
    int origin = m_scrollX + m_areaX;
    int left = item.m_x + origin;
    int right = origin + width + item.m_x;
    int iconX = m_iconX;
    int iconY = m_iconY;
    int originY = m_areaY + m_scrollY;
    int top = item.m_y + originY;
    int bottom = originY + height + item.m_y;
    if (right < 0 || left >= m_rect.width)
        return;
    TShape *shape;
    if (item.m_type == 1) {
        if (item.m_id == 0x9b)
            shape = m_techShape;
        else if (item.m_id == 0xea)
            shape = m_techShape;
        else if (item.m_id == 0xeb)
            shape = m_techShape;
        else
            shape = m_buildingShape;
    } else if (item.m_type == 4) {
        shape = m_techShape;
    } else {
        shape = m_unitShape;
    }
    int bright;
    switch (item.m_status) {
    case 2:
        bright = 1;
        break;
    case 3:
        bright = 1;
        break;
    case 4:
        bright = 1;
        break;
    case 5:
        bright = 0;
        break;
    default:
        bright = 0;
        break;
    }
    unsigned char color;
    int kind;
    switch (item.m_lineMode) {
    case 2:
        color = static_cast<unsigned char>(m_colors[TREE_STATE_GRAY]);
        kind = 1;
        break;
    case 3:
        color = static_cast<unsigned char>(m_colors[TREE_STATE_BLUE]);
        kind = 1;
        break;
    case 7:
        color = static_cast<unsigned char>(m_colors[TREE_STATE_GRAY]);
        kind = 3;
        break;
    case 4:
        color = static_cast<unsigned char>(m_colors[TREE_STATE_ORANGE]);
        kind = 2;
        break;
    case 5:
        color = static_cast<unsigned char>(m_colors[TREE_STATE_RED]);
        kind = 0;
        break;
    case 6:
        color = static_cast<unsigned char>(m_colors[TREE_STATE_PURPLE]);
        kind = 0;
        break;
    default:
        kind = 0;
        color = 0;
        break;
    }
    if (m_frames != NULL) {
        if (kind == 3)
            bright = 1;
        m_frames->shape_draw(m_renderArea, left, top, bright + kind * 2, 0, &g_shapeDrawOptions);
        if (shape != NULL && item.m_iconFrame >= 0)
            shape->shape_draw(m_renderArea, iconX + left, iconY + top, item.m_iconFrame, 0, &g_shapeDrawOptions);
        if (item.m_status == 3) {
            m_frames->shape_draw(m_renderArea, left, top, 6, 0, &g_shapeDrawOptions);
            m_techShape->shape_draw(m_renderArea, iconX + left, iconY + top, 0x75, 0, &g_shapeDrawOptions);
        }
    } else {
        m_renderArea->FillRect(left, top, right, bottom, color);
        if (shape != NULL && item.m_iconFrame >= 0)
            shape->shape_draw(m_renderArea, iconX + left, iconY + top, item.m_iconFrame, 0, &g_shapeDrawOptions);
    }
}

// 0x70bfe0
// 0.820: the tests, calls and their arguments match; the executable works
// the box's top and bottom out before the test of the right edge (its
// compiler's scheduling) and keeps them in frame slots. Tried: those two
// computed before the test in the source (0.818, 0.806): kept as it is.
void TechTreeScreen::drawNodeText(TechTreeItem item)
{
    if (item.m_y < 0 || item.m_x < 0)
        return;
    int width;
    int height;
    if (item.m_type == 1) {
        width = m_buildingWidth;
        height = m_buildingHeight;
    } else {
        width = m_itemWidth;
        height = m_itemHeight;
    }
    int origin = m_scrollX + m_areaX;
    int left = item.m_x + origin;
    int right = width + origin + item.m_x;
    if (right < 0 || left >= m_rect.width)
        return;
    int originY = m_areaY + m_scrollY;
    int middle = ((originY + item.m_y) + 0x24 + (originY + height + item.m_y)) / 2;
    ui::DrawContext context(m_renderArea);
    if (strlen(item.m_line2) != 0) {
        ui::Rect rect(left, middle - m_fontHeight, right - left, m_fontHeight);
        ui::DrawStringInRect(&context, item.m_line1, strlen(item.m_line1), rect, 0x101);
        ui::Rect second(left, middle, right - left, m_fontHeight);
        ui::DrawStringInRect(&context, item.m_line2, strlen(item.m_line2), second, 0x101);
    } else {
        int half = m_fontHeight / 2;
        int rectTop = middle - half;
        ui::Rect rect(left, rectTop, right - left, half + middle - rectTop);
        ui::DrawStringInRect(&context, item.m_line1, strlen(item.m_line1), rect, 0x101);
    }
}

// 0x70c210
int TechTreeScreen::clampScroll(int value, int minimum, int maximum)
{
    if (value < minimum)
        value = minimum;
    else if (value > maximum)
        value = maximum;
    return value;
}

// 0x70c230
TechTreeItem *TechTreeScreen::findItem(int id, int type)
{
    TechTreeItem *found = NULL;
    switch (type) {
    case 1:
        for (int i = 0; i < m_buildingCount; i++) {
            if (m_buildings[i].m_shown == 1 && m_buildings[i].m_item.m_groupId == id)
                return &m_buildings[i].m_item;
        }
        return NULL;
    case 3:
        for (int i = 0; i < m_columnCount; i++) {
            for (int age = 0; age < 5; age++) {
                for (int slot = 0; slot < 5; slot++) {
                    TechTreeItem *item = &m_columns[i].m_items[age][slot];
                    if (item->m_type == 3 && item->m_id == id) {
                        found = item;
                        break;
                    }
                }
            }
        }
        break;
    case 4:
        for (int i = 0; i < m_columnCount; i++) {
            for (int age = 0; age < 5; age++) {
                for (int slot = 0; slot < 5; slot++) {
                    TechTreeItem *item = &m_columns[i].m_items[age][slot];
                    if (item->m_type == 4 && item->m_id == id) {
                        found = item;
                        break;
                    }
                }
            }
        }
        break;
    }
    return found;
}

// 0x70c3b0
// The wanted colour's three bytes taken before the loop, and an
// exact match returned before the best is kept (1.000).
unsigned int Palette::findNearest(const unsigned int &color)
{
    int blue = (unsigned char)color;
    int green = (unsigned char)(color >> 8);
    int red = (unsigned char)(color >> 16);
    int best = 0x7fffffff;
    unsigned int found = 0x100;
    for (unsigned int i = 0; i < 0x100; i++) {
        unsigned int entry = m_colours.entries[i];
        int dr = red - (unsigned char)(entry >> 16);
        int dg = green - (unsigned char)(entry >> 8);
        int db = blue - (unsigned char)entry;
        int distance = db * db + dg * dg + dr * dr;
        if (distance < best) {
            if (distance == 0)
                return i;
            best = distance;
            found = i;
        }
    }
    return found;
}

// 0x70c460
// -1 kept in the result from the start, returned for no age and
// replaced by the index only when the loop finds it (0.923); the
// executable still tests the found index against 5 (a cmov) and saves the
// register first (registers only).
int TechTreeScreen::getAgeIndex(TechTreeAge *age)
{
    int result = -1;
    if (age == NULL)
        return result;
    TechTreeAge *entries = m_layout->m_ages;
    int i;
    for (i = 0; i < 5; i++) {
        if (entries[i].id == age->id)
            break;
    }
    if (i < 5)
        result = i;
    return result;
}

// 0x70c4b0
int TechTreeScreen::handle_user_command(WPARAM wParam, LPARAM lParam)
{
    if (wParam == 0x17aa)
        close();
    return Panel::handle_user_command(wParam, lParam);
}

// 0x70c4e0
// As scrollByMouse, the close dialog among the children with the
// focus; whether it scrolled returned. The keys' tests as `> 1`,
// the executable's constant (0.940).
int TechTreeScreen::scrollByKeyboard()
{
    HWND window = m_renderArea->m_window;
    if (GetForegroundWindow() != window || !get_focus() || isCloseDialog(m_focusChain.GetFirst())) {
        m_keyScrolling = 0;
        return 0;
    }
    BYTE keys[256];
    GetKeyboardState(keys);
    bool scrolled = false;
    short direction;
    if (keys[0x25] > 1) {
        direction = -1;
    } else if (keys[0x27] > 1) {
        direction = 1;
    } else {
        m_keyScrolling = 0;
        return 0;
    }
    DWORD now = TimeSystem::GetMilliseconds();
    unsigned int elapsed = now - m_keyScrollTime;
    if (m_keyScrolling == 0 || elapsed >= 0x1b) {
        int step = static_cast<int>((static_cast<float>(elapsed) / m_scrollInterval) * m_scrollStep);
        if (step > 0x80)
            step = 0x80;
        if (m_keyScrolling == 0)
            m_keyScrolling = 1;
        m_scrolled = 0;
        unk_0x8b4 = 0;
        if (direction == -1) {
            m_scrolled = scrollBy(step);
            m_scrollDirection = 1;
        } else if (direction == 1) {
            int moved = scrollBy(-step);
            m_scrollDirection = 2;
            m_scrolled = moved;
        }
        scrolled = true;
        m_keyScrollTime = now;
    }
    if (scrolled && m_scrolled > 0) {
        m_helpWaiting = 0;
        m_helpItem = NULL;
        m_highlight = 0;
        m_highlightItem = NULL;
        m_mouseX = 0;
        m_mouseY = 0;
        if (m_helpVisible == 1) {
            m_help_->set_visible(0);
            m_helpVisible = 0;
        }
        m_helpShown = 0;
        placePanels();
    }
    return scrolled;
}

// 0x70c710
int TechTreeScreen::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (showHelpAt(x, y) == 1) {
        m_helpVisible = 1;
        m_highlight = 1;
        m_highlightItem = m_helpItem;
        m_helpWaiting = 0;
        m_help_->set_visible(1);
    }
    return StyledPanel::handle_mouse_down(button, x, y, control, shift);
}

// 0x70c770
int TechTreeScreen::handle_mouse_move(int x, int y, int control, int shift)
{
    m_helpWaiting = 0;
    if (m_helpVisible == 1 && findItemAt(x, y) != m_helpItem) {
        m_highlight = 0;
        m_highlightItem = NULL;
        m_helpItem = NULL;
        m_helpVisible = 0;
        m_mouseX = 0;
        m_mouseY = 0;
        m_help_->set_visible(0);
    }
    return StyledPanel::handle_mouse_move(x, y, control, shift);
}

// 0x70c800
// The help's wait tested `>= 500`, the executable's constant
// (not `> 499`, same value): exact.
int TechTreeScreen::handle_update()
{
    scrollByMouse();
    scrollByKeyboard();
    POINT point;
    g_game->getCursorInWindow(&point);
    int x = point.x - g_game->prog_info->scrollEdgeMargin;
    int y = point.y;
    if (m_helpWaiting == 0) {
        if (m_mouseX == x && m_mouseY == y) {
            if (m_helpVisible != 1 && findItemAt(x, y) != NULL) {
                m_helpTime = TimeSystem::GetMilliseconds();
                m_helpWaiting = 1;
            }
        } else {
            m_mouseX = x;
            m_mouseY = y;
        }
    } else if (m_helpWaiting == 1 && TimeSystem::GetMilliseconds() - m_helpTime >= 500) {
        showHelpAt(x, y);
        m_helpVisible = 1;
        m_highlight = 1;
        m_highlightItem = m_helpItem;
        m_helpWaiting = 0;
        m_mouseX = x;
        m_mouseY = y;
        m_help_->set_visible(1);
    }
    return StyledPanel::handle_update();
}

// 0x70c920
int TechTreeScreen::buildTree()
{
    if (m_layout != NULL && placeBuildings() > 0 && placeColumns() > 0 && makeTables() != 0) {
        markEmptyColumns();
        splitNames();
        placeItems();
        m_treeHeight = m_ageLines[m_layout->m_ageCount];
        m_treeWidth = m_lineGap + 3 + (m_buildingWidth + 3) * m_buildingCount + m_treeRight + m_treeLeft;
        fixColumnLines();
        for (TechTreeBuildingNode *node = m_firstBuilding; node != NULL;) {
            TechTreeBuildingNode *next = node->m_next;
            free(node);
            node = next;
        }
        m_firstBuilding = NULL;
        for (TechTreeColumnNode *node = m_firstColumn; node != NULL;) {
            TechTreeColumnNode *next = node->m_next;
            free(node);
            node = next;
        }
        m_firstColumn = NULL;
        return 1;
    }
    return 0;
}

// 0x70ca20
void TechTreeScreen::insertBuildingNode(TechTreeBuildingNode *after, TechTreeBuildingNode *node)
{
    if (node == NULL)
        return;
    if (after == NULL) {
        if (m_firstBuilding != NULL) {
            node->m_next = m_firstBuilding;
            m_firstBuilding = node;
            return;
        }
        m_lastBuilding = node;
        m_firstBuilding = node;
        return;
    }
    node->m_next = after->m_next;
    after->m_next = node;
    if (node->m_next == NULL)
        m_lastBuilding = node;
}

// 0x70ca80
void TechTreeScreen::markBuildingPlaced(int id)
{
    for (int i = 0; i < 0x32; i++) {
        if (m_placedBuildings[i] <= 0) {
            m_placedBuildings[i] = id;
            return;
        }
    }
}

// 0x70cac0
// 0.821: the calls, arguments, tests and stores in order; the executable
// branches to push 1 or 2 where this build computes it (setne), and keeps
// the node and the place after it in the parameters' slots. Tried:
// the ternary in both senses, a kind local and two calls (layout only).
TechTreeBuildingNode *TechTreeScreen::addBuilding(int group, int *number, TechTreeBuildingNode *after,
                                                  TechTreeBuilding *building, TechTreeAge *age)
{
    TechTreeBuildingNode *node = NULL;
    if (building == NULL)
        return NULL;
    int columns = countBuildingColumns(building->id);
    int middle = columns - columns / 2;
    if (middle <= 0)
        middle = 1;
    for (int i = 0; i < columns;) {
        i++;
        node = makeBuildingNode(group, *number, building, i == middle ? 1 : 2, age);
        (*number)++;
        insertBuildingNode(after, node);
        after = node;
    }
    return node;
}

// 0x70cb60
void TechTreeScreen::addColumnToBuilding(TechTreeBuildingNode *building, TechTreeColumnNode *column)
{
    if (building != NULL && static_cast<unsigned int>(building->m_columnCount) <= 4)
        building->m_columns[building->m_columnCount] = column;
}

// 0x70cb80
void TechTreeScreen::markResearchPlaced(int id)
{
    for (int i = 0; i < 0x96; i++) {
        if (m_placedResearches[i] <= 0) {
            m_placedResearches[i] = id;
            return;
        }
    }
}

// 0x70cbc0
void TechTreeScreen::markUnitPlaced(int id)
{
    for (int i = 0; i < 0x96; i++) {
        if (m_placedUnits[i] <= 0) {
            m_placedUnits[i] = id;
            return;
        }
    }
}

// 0x70cc00
void TechTreeScreen::insertColumnNode(TechTreeColumnNode *after, TechTreeColumnNode *node)
{
    if (node == NULL)
        return;
    if (after == NULL) {
        if (m_firstColumn != NULL) {
            node->m_next = m_firstColumn;
            m_firstColumn = node;
            return;
        }
        m_lastColumn = node;
        m_firstColumn = node;
        return;
    }
    node->m_next = after->m_next;
    after->m_next = node;
    if (node->m_next == NULL)
        m_lastColumn = node;
}

// The status of an item only one civilization's player may have: researched
// for its player, else what it has.
static inline void setCivilizationStatus(TechTreeScreen *screen, int civilization, int index, int age, int slot,
                                         int given)
{
    if (screen->m_player == NULL || screen->m_player->m_civilization.pointer->m_id != civilization)
        screen->m_columns[index].m_items[age][slot].m_status = 5;
    else if (given != 5)
        screen->m_columns[index].m_items[age][slot].m_status = 2;
}

// The game's mode, read through a temporary handle of the settings.
static __forceinline int currentGameMode()
{
    return g_game->getGameOptions().pointer->mGameMode;
}

// The master objects of a civilization, read again at each use in makeTables.
static __forceinline RGE_Master_Player *civilizationMaster(int civilization)
{
    return static_cast<World *>(g_game->world.get())->m_masterPlayers[civilization];
}

// 0x70cc70
// The column loop's index unsigned (0.958).
int TechTreeScreen::makeTables()
{
    int number = 0;
    if (m_firstBuilding == NULL || m_firstColumn == NULL)
        return 0;
    int civilization = m_player == NULL ? m_civilization : m_player->m_civilization.pointer->m_id;
    int count = 0;
    for (TechTreeBuildingNode *node = m_firstBuilding; node != NULL; node = node->m_next) {
        count++;
        m_buildingCount = count;
    }
    if (count <= 0)
        return 0;
    m_buildings = static_cast<TechTreeBuildingEntry *>(calloc(count, sizeof(TechTreeBuildingEntry)));
    if (m_buildings == NULL)
        return 0;
    int index = 0;
    for (TechTreeBuildingNode *node = m_firstBuilding; node != NULL && index < m_buildingCount; node = node->m_next) {
        m_buildings[index].m_index = index;
        m_buildings[index].m_id = node->m_id;
        m_buildings[index].m_age = node->m_age;
        m_buildings[index].m_row = node->m_row;
        m_buildings[index].m_hasLines = node->m_hasLines;
        for (int i = 0; i < 5; i++)
            m_buildings[index].m_lines[i] = node->m_lines[i];
        m_buildings[index].unk_0x2cc = 0;
        m_buildings[index].m_shown = node->m_shown;
        m_buildings[index].m_group = node->m_group;
        m_buildings[index].m_section = -1;
        m_buildings[index].m_right = -1;
        m_buildings[index].m_left = -1;
        m_buildings[index].m_item.m_index = index;
        m_buildings[index].m_item.m_number = index;
        m_buildings[index].m_item.m_id = node->m_id;
        m_buildings[index].m_item.m_row = node->m_row;
        m_buildings[index].m_item.m_age = node->m_age;
        m_buildings[index].m_item.m_lineMode = node->m_lineMode;
        m_buildings[index].m_item.m_type = node->m_shown;
        m_buildings[index].m_item.unk_0x208 = 1;
        m_buildings[index].m_item.m_links.count = 0;
        m_buildings[index].m_item.m_hasPrevious = node->m_hasParent;
        m_buildings[index].m_item.m_prevId = node->m_parent;
        m_buildings[index].m_item.m_prevSlot = -1;
        m_buildings[index].m_item.m_prevAge = node->m_parentAge;
        m_buildings[index].m_item.m_hasBuilding = 0;
        m_buildings[index].m_item.m_buildingId = -1;
        m_buildings[index].m_item.m_buildingAge = -1;
        m_buildings[index].m_item.m_requiredResearch = -1;
        m_buildings[index].m_item.unk_0x26c = 0;
        m_buildings[index].m_item.m_y = -1;
        m_buildings[index].m_item.m_x = -1;
        m_buildings[index].m_item.unk_0x298 = -1;
        m_buildings[index].m_item.unk_0x29c = -1;
        m_buildings[index].m_item.m_nameId = -1;
        m_buildings[index].m_item.m_nameId = -1;
        m_buildings[index].m_item.m_help = LocalizedString(-2);
        m_buildings[index].m_item.m_helpId = -1;
        m_buildings[index].m_item.m_iconFrame = -1;
        m_buildings[index].m_item.m_name[0] = 0;
        m_buildings[index].m_item.m_fullName[0] = 0;
        m_buildings[index].m_item.m_line1[0] = 0;
        m_buildings[index].m_item.m_line2[0] = 0;
        m_buildings[index].m_item.m_groupId = m_buildings[index].m_item.m_id;
        m_buildings[index].m_item.m_status = node->m_status;
        if (m_civilization == 0x12 && static_cast<unsigned int>(m_buildings[index].m_item.m_groupId - 0xea) <= 2) {
            if (m_player == NULL || m_player->m_civilization.pointer->m_id != 0x12
                || m_player->m_masterObjects[m_buildings[index].m_item.m_groupId]->m_available != 0)
                m_buildings[index].m_item.m_status = 5;
            else
                m_buildings[index].m_item.m_status = 2;
        }
        if (m_civilization == 0x11) {
            if (m_buildings[index].m_item.m_groupId == 0x46)
                m_buildings[index].m_item.m_status = 3;
        }
        if ((m_civilization == 0xf || m_civilization == 0x10 || m_civilization == 0x15) && m_buildings[index].m_item.m_groupId == 0x65)
            m_buildings[index].m_item.m_status = 3;
        int id = m_buildings[index].m_item.m_id;
        if (id >= 0 && id < civilizationMaster(civilization)->m_masterObjectCount
            && civilizationMaster(civilization)->m_masterObjects[id] != NULL) {
            if (m_buildings[index].m_item.m_groupId == 0x9b) {
                m_buildings[index].m_item.m_iconFrame = 0x2e;
                if (m_player != NULL && m_player->m_civilization.pointer->m_id == m_civilization
                    && m_player->m_techTree->getTechState(0xc2) == 3)
                    m_buildings[index].m_item.m_status = 5;
            } else if (m_buildings[index].m_id == 0xea) {
                m_buildings[index].m_item.m_iconFrame = 0x4c;
                if (m_player != NULL && m_player->m_civilization.pointer->m_id == m_civilization
                    && m_player->m_techTree->getTechState(0x8c) == 3)
                    m_buildings[index].m_item.m_status = 5;
            } else if (m_buildings[index].m_id == 0xeb) {
                m_buildings[index].m_item.m_iconFrame = 0x10;
                if (m_player != NULL && m_player->m_civilization.pointer->m_id == m_civilization
                    && m_player->m_techTree->getTechState(0x3f) == 3)
                    m_buildings[index].m_item.m_status = 5;
            } else if (m_buildings[index].m_id == 0xec) {
                m_buildings[index].m_item.m_iconFrame = 0x2a;
                if (m_player != NULL && m_player->m_civilization.pointer->m_id == m_civilization
                    && m_player->m_techTree->getTechState(0x40) == 3)
                    m_buildings[index].m_item.m_status = 5;
            } else {
                // TODO(decomp): +0x1e6 as the game screen reads it, whatever the master's type.
                m_buildings[index].m_item.m_iconFrame = static_cast<TRIBE_Master_Building_Object *>(civilizationMaster(civilization)->m_masterObjects[m_buildings[index].m_item.m_id])->m_graphicsAngle
                    + civilizationMaster(civilization)->m_masterObjects[m_buildings[index].m_item.m_id]->m_iconId;
            }
            m_buildings[index].m_item.m_nameId = civilizationMaster(civilization)->m_masterObjects[m_buildings[index].m_item.m_id]->m_nameStringId;
            m_buildings[index].m_item.m_creationId = civilizationMaster(civilization)->m_masterObjects[m_buildings[index].m_item.m_id]->m_creationStringId;
            m_buildings[index].m_item.m_help = civilizationMaster(civilization)->m_masterObjects[m_buildings[index].m_item.m_id]->m_help;
            m_buildings[index].m_item.m_helpId = civilizationMaster(civilization)->m_masterObjects[m_buildings[index].m_item.m_id]->m_hotkeyId;
            if (m_buildings[index].m_item.m_nameId > 0)
                g_game->get_string(m_buildings[index].m_item.m_nameId, m_buildings[index].m_item.m_name, 0x78);
            if (m_buildings[index].m_item.m_name[0] == 0)
                CopyText(m_buildings[index].m_item.m_name, civilizationMaster(civilization)->m_masterObjects[m_buildings[index].m_item.m_id]->m_name.cString());
            if (m_buildings[index].m_item.m_nameId > 0)
                g_game->get_string(m_buildings[index].m_item.m_nameId + 9000, m_buildings[index].m_item.m_fullName, 0x78);
            if (m_buildings[index].m_item.m_fullName[0] == 0)
                CopyText(m_buildings[index].m_item.m_fullName, civilizationMaster(civilization)->m_masterObjects[m_buildings[index].m_item.m_id]->m_name.cString());
        }
        for (unsigned int i = 0; i < 5; i++) {
            if (node->m_columns[i] == NULL)
                break;
            node->m_columns[i]->m_buildingIndex = index;
        }
        index++;
        number = index;
    }

    count = 0;
    m_columnCount = 0;
    for (TechTreeColumnNode *node = m_firstColumn; node != NULL; node = node->m_next) {
        count++;
        m_columnCount = count;
    }
    if (count <= 0)
        return 0;
    m_columns = static_cast<TechTreeColumn *>(calloc(count, sizeof(TechTreeColumn)));
    if (m_columns == NULL)
        return 0;
    index = 0;
    for (TechTreeColumnNode *node = m_firstColumn; node != NULL && index < m_columnCount; node = node->m_next) {
        m_columns[index].m_index = index;
        m_columns[index].m_buildingIndex = node->m_buildingIndex;
        m_columns[index].unk_0x8 = 0;
        m_columns[index].m_buildingId = node->m_buildingId;
        m_columns[index].m_age = node->m_age;
        m_columns[index].m_row = node->m_row;
        m_columns[index].m_kind = node->m_kind;
        m_columns[index].m_section = -1;
        m_columns[index].m_right = -1;
        m_columns[index].m_left = -1;
        for (int age = 0; age < 5; age++) {
            for (int slot = 0; slot < 5; slot++) {
                int row = -1;
                int itemAge = -1;
                if (node->m_types[age][slot] == 4) {
                    TechTreeResearch *research = m_layout->findResearch(node->m_ids[age][slot]);
                    if (research != NULL) {
                        row = research->locationInAge;
                        itemAge = m_layout->getAge(research);
                    }
                } else if (node->m_types[age][slot] == 3) {
                    TechTreeUnit *unit = m_layout->findUnit(node->m_ids[age][slot]);
                    if (unit != NULL) {
                        row = unit->locationInAge;
                        itemAge = m_layout->getAge(unit);
                    }
                }
                m_columns[index].m_items[age][slot].m_index = index;
                m_columns[index].m_items[age][slot].m_number = number;
                m_columns[index].m_items[age][slot].m_id = node->m_ids[age][slot];
                m_columns[index].m_items[age][slot].m_row = row;
                m_columns[index].m_items[age][slot].m_age = itemAge;
                m_columns[index].m_items[age][slot].m_status = node->m_statuses[age][slot];
                if (node->m_ids[age][slot] == 5 && node->m_types[age][slot] == 3 && m_civilization == 4)
                    setCivilizationStatus(this, 4, index, age, slot, node->m_statuses[age][slot]);
                if (node->m_ids[age][slot] == 0x1b9 && node->m_types[age][slot] == 3) {
                    switch (m_civilization) {
                    case 3:
                    case 7:
                    case 8:
                    case 9:
                    case 10:
                    case 0xc:
                    case 0xd:
                    case 0xe:
                    case 0x11:
                    case 0x12:
                        setCivilizationStatus(this, m_civilization, index, age, slot, node->m_statuses[age][slot]);
                        break;
                    }
                }
                if (m_civilization == 0x12 && node->m_types[age][slot] == 4 && node->m_ids[age][slot] >= 0x3f
                    && (node->m_ids[age][slot] <= 0x40 || node->m_ids[age][slot] == 0x8c))
                    setCivilizationStatus(this, 0x12, index, age, slot, node->m_statuses[age][slot]);
                if (g_game != NULL && node->m_types[age][slot] == 4 && node->m_ids[age][slot] == 0x198
                    && currentGameMode() == 2)
                    m_columns[index].m_items[age][slot].m_status = 3;
                int id = node->m_ids[age][slot];
                TechTreeItem *item = &m_columns[index].m_items[age][slot];
                item->m_type = node->m_types[age][slot];
                item->m_lineMode = node->m_lineModes[age][slot];
                item->unk_0x208 = 2;
                item->m_requiredResearch = node->m_requiredResearches[age][slot];
                item->m_prevAge = node->m_nextSlots[age][slot];
                item->m_prevSlot = node->m_nextIds[age][slot];
                item->m_prevId = node->m_nextParents[age][slot];
                item->m_hasPrevious = node->m_hasNext[age][slot];
                item->unk_0x26c = 0;
                item->m_hasBuilding = node->m_isChild[age][slot];
                item->m_buildingId = node->m_childOf[age][slot];
                item->m_buildingAge = node->m_childNumbers[age][slot];
                item->m_y = -1;
                item->m_x = -1;
                item->unk_0x298 = -1;
                item->unk_0x29c = -1;
                item->m_nameId = -1;
                item->m_help = LocalizedString(-2);
                item->m_helpId = -1;
                item->m_iconFrame = -1;
                item->m_name[0] = 0;
                item->m_fullName[0] = 0;
                item->m_line1[0] = 0;
                item->m_line2[0] = 0;
                unsigned int thing = id;
                item->m_groupId = m_columns[index].m_buildingId;
                if (item->m_type == 3) {
                    RGE_Master_Player *owner = static_cast<World *>(g_game->world.get())->m_masterPlayers[civilization];
                    RGE_Master_Static_Object *object;
                    if (id >= 0 && id < owner->m_masterObjectCount && (object = owner->m_masterObjects[thing]) != NULL) {
                        item->m_iconFrame = object->m_iconId;
                        item->m_nameId = object->m_nameStringId;
                        item->m_creationId = object->m_creationStringId;
                        item->m_help = object->m_help;
                        item->m_helpId = object->m_hotkeyId;
                        if (item->m_nameId > 0)
                            g_game->get_string(item->m_nameId, item->m_name, 0x78);
                        if (item->m_name[0] == 0)
                            CopyText(item->m_name, object->m_name.cString());
                        if (item->m_nameId > 0)
                            g_game->get_string(item->m_nameId + 9000, item->m_fullName, 0x78);
                        if (item->m_fullName[0] == 0)
                            CopyText(item->m_fullName, object->m_name.cString());
                    }
                } else if (item->m_type == 4) {
                    TechTree *techTree = static_cast<World *>(g_game->world.get())->m_techTree;
                    Tech *techs = techTree->m_techs;
                    if (id >= 0 && id < techTree->m_count) {
                        short tech = static_cast<short>(thing);
                        item->m_nameId = techTree->getNameId(tech);
                        item->m_creationId = techTree->getNameId(tech);
                        item->m_help = techTree->getHelp(tech);
                        item->m_helpId = techTree->getTechTreeId(tech);
                        item->m_iconFrame = techs[thing].m_iconId;
                        char text[0x200];
                        text[0] = 0;
                        const char *name;
                        if (item->m_nameId >= 1
                            && (g_game->get_string(item->m_nameId, text, 0x200), text[0] != 0)) {
                            name = text;
                            CopyText(item->m_name, name);
                        } else {
                            name = techTree->getName(tech);
                            if (text[0] != 0 || name != NULL)
                                CopyText(item->m_name, text[0] != 0 ? text : name);
                        }
                        text[0] = 0;
                        if (item->m_nameId >= 1
                            && (g_game->get_string(item->m_nameId + 10000, text, 0x200), text[0] != 0)) {
                            CopyText(item->m_fullName, text);
                        } else {
                            name = techTree->getName(tech);
                            if (text[0] != 0)
                                CopyText(item->m_fullName, text);
                            else if (name != NULL)
                                CopyText(item->m_fullName, name);
                        }
                    }
                }
                number++;
            }
        }
        index++;
    }

    // What the items need.
    for (int i = 0; i < m_columnCount; i++) {
        for (int age = 0; age < 5; age++) {
            for (int slot = 0; slot < 5; slot++) {
                if (m_columns[i].m_items[age][slot].m_id < 0)
                    continue;
                TechTreeCommon links;
                if (m_columns[i].m_items[age][slot].m_type == 4) {
                    if (m_layout->getResearchLinks(&links, m_layout->findResearch(m_columns[i].m_items[age][slot].m_id)) == 1) {
                        m_columns[i].m_items[age][slot].m_links.count = links.slotsUsed;
                        for (int l = 0; l < links.slotsUsed; l++) {
                            m_columns[i].m_items[age][slot].m_links.ids[l] = links.unitResearch[l];
                            m_columns[i].m_items[age][slot].m_links.items[l] = NULL;
                            switch (links.mode[l]) {
                            case 1:
                                m_columns[i].m_items[age][slot].m_links.items[l] = findItem(links.unitResearch[l], 1);
                                m_columns[i].m_items[age][slot].m_links.modes[l] = 1;
                                break;
                            case 2:
                                m_columns[i].m_items[age][slot].m_links.items[l] = findItem(links.unitResearch[l], 3);
                                m_columns[i].m_items[age][slot].m_links.modes[l] = 3;
                                break;
                            case 3:
                                m_columns[i].m_items[age][slot].m_links.items[l] = findItem(links.unitResearch[l], 4);
                                m_columns[i].m_items[age][slot].m_links.modes[l] = 4;
                                break;
                            default:
                                m_columns[i].m_items[age][slot].m_links.items[l] = findItem(-1, 0);
                                m_columns[i].m_items[age][slot].m_links.modes[l] = 0;
                                break;
                            }
                        }
                    }
                } else if (m_columns[i].m_items[age][slot].m_type == 3) {
                    TechTreeUnit *unit = m_layout->findUnit(m_columns[i].m_items[age][slot].m_id);
                    if (m_layout->getUnitLinks(&links, unit) == 1) {
                        m_columns[i].m_items[age][slot].m_links.count = links.slotsUsed;
                        for (int l = 0; l < links.slotsUsed; l++) {
                            m_columns[i].m_items[age][slot].m_links.ids[l] = links.unitResearch[l];
                            m_columns[i].m_items[age][slot].m_links.items[l] = NULL;
                            switch (links.mode[l]) {
                            case 1:
                                m_columns[i].m_items[age][slot].m_links.items[l] = findItem(links.unitResearch[l], 1);
                                m_columns[i].m_items[age][slot].m_links.modes[l] = 1;
                                break;
                            case 2:
                                m_columns[i].m_items[age][slot].m_links.items[l] = findItem(links.unitResearch[l], 3);
                                m_columns[i].m_items[age][slot].m_links.modes[l] = 3;
                                break;
                            case 3:
                                m_columns[i].m_items[age][slot].m_links.items[l] = findItem(links.unitResearch[l], 4);
                                m_columns[i].m_items[age][slot].m_links.modes[l] = 4;
                                break;
                            default:
                                m_columns[i].m_items[age][slot].m_links.items[l] = findItem(-1, 0);
                                m_columns[i].m_items[age][slot].m_links.modes[l] = 0;
                                break;
                            }
                        }
                    } else if (unit->id == 0x218 || unit->id == 0x210 || unit->id == 0x214) {
                        m_columns[i].m_items[age][slot].m_links.ids[0] = 0x15;
                        m_columns[i].m_items[age][slot].m_links.modes[0] = 3;
                        m_columns[i].m_items[age][slot].m_links.items[0] = findItem(0x15, 3);
                        m_columns[i].m_items[age][slot].m_links.count = 1;
                    }
                }
            }
        }
    }
    for (int i = 0; i < m_buildingCount; i++) {
        if (m_buildings[i].m_item.m_id < 0 || m_buildings[i].m_item.m_type != 1)
            continue;
        TechTreeCommon links;
        if (m_layout->getBuildingLinks(&links, m_layout->findBuilding(m_buildings[i].m_item.m_id)) == 1) {
            m_buildings[i].m_item.m_links.count = links.slotsUsed;
            for (int l = 0; l < links.slotsUsed; l++) {
                m_buildings[i].m_item.m_links.ids[l] = links.unitResearch[l];
                m_buildings[i].m_item.m_links.items[l] = NULL;
                if (links.mode[l] == 2) {
                    m_buildings[i].m_item.m_links.items[l] = findItem(links.unitResearch[l], 3);
                    m_buildings[i].m_item.m_links.modes[l] = 3;
                } else if (links.mode[l] == 3) {
                    m_buildings[i].m_item.m_links.items[l] = findItem(links.unitResearch[l], 4);
                    m_buildings[i].m_item.m_links.modes[l] = 4;
                } else {
                    m_buildings[i].m_item.m_links.items[l] = findItem(-1, 0);
                    m_buildings[i].m_item.m_links.modes[l] = 0;
                }
            }
        }
    }
    return 1;
}

#define PLACE_BUILDING(wanted, after, result)                                   \
    building = m_layout->findBuilding(wanted);                              \
    if (building != NULL) {                                                 \
        countBuildingColumns(building->id);                                 \
        age = m_layout->findAge(m_layout->getAge(building));          \
        if (age != NULL) {                                                  \
            result addBuilding(building->id, &number, after, building, age);\
            markBuildingPlaced(wanted);                                     \
        }                                                                   \
    }

#define PLACE_LINE_BUILDING(wanted, after, result)                              \
    building = m_layout->findBuilding(wanted);                              \
    if (building != NULL) {                                                 \
        building->lineMode = 6;                                             \
        countBuildingColumns(building->id);                                 \
        age = m_layout->findAge(m_layout->getAge(building));          \
        if (age != NULL) {                                                  \
            result addBuilding(building->id, &number, after, building, age);\
            markBuildingPlaced(wanted);                                     \
        }                                                                   \
    }

// 0x70e3a0
int TechTreeScreen::placeBuildings()
{
    int number = 0;
    TechTreeAge *age = m_layout->findAge(1);
    if (age == NULL)
        return -1;
    countAgeColumns(age);
    TechTreeBuilding *building = m_layout->findBuilding(0x6d);
    if (building == NULL)
        return -1;
    TechTreeBuildingNode *last = addBuilding(building->id, &number, NULL, building, age);
    markBuildingPlaced(0x6d);
    countBuildingColumns(building->id);
    TechTreeBuildingNode *second = NULL;
    PLACE_BUILDING(0x26d, last, last =)
    PLACE_BUILDING(0x31, last, last =)
    PLACE_BUILDING(0x67, last, last =)
    PLACE_BUILDING(0xd1, last, last =)
    PLACE_BUILDING(0x248, last, last =)
    PLACE_BUILDING(0x232, last, last =)
    PLACE_BUILDING(0x54, last, last =)
    PLACE_BUILDING(0x44, last, last =)
    PLACE_BUILDING(0x32, last, )
    PLACE_BUILDING(0x57, NULL, second =)
    PLACE_BUILDING(0xc, second, second =)
    PLACE_BUILDING(0x65, second, second =)
    PLACE_BUILDING(0x114, second, second =)
    if (m_civilization == 0x18) {
        PLACE_LINE_BUILDING(0x3fd, second, second =)
    }
    PLACE_BUILDING(0x2d, second, second =)
    PLACE_BUILDING(199, second, second =)
    PLACE_LINE_BUILDING(0x256, second, second =)
    PLACE_LINE_BUILDING(0x4f, second, second =)
    PLACE_LINE_BUILDING(0xea, second, second =)
    PLACE_LINE_BUILDING(0xeb, second, second =)
    building = m_layout->findBuilding(0xec);
    if (building != NULL) {
        building->locationInAge = 2;
        building->lineMode = 6;
        countBuildingColumns(building->id);
        age = m_layout->findAge(m_layout->getAge(building));
        if (age != NULL) {
            second = addBuilding(building->id, &number, second, building, age);
            markBuildingPlaced(0xec);
        }
    }
    PLACE_LINE_BUILDING(0x48, second, second =)
    PLACE_LINE_BUILDING(0x318, second, second =)
    PLACE_LINE_BUILDING(0x1e7, second, second =)
    // The executable marks 0xec for 0x75.
    building = m_layout->findBuilding(0x75);
    if (building != NULL) {
        building->lineMode = 6;
        countBuildingColumns(building->id);
        age = m_layout->findAge(m_layout->getAge(building));
        if (age != NULL) {
            second = addBuilding(building->id, &number, second, building, age);
            markBuildingPlaced(0xec);
        }
    }
    PLACE_LINE_BUILDING(0x9b, second, second =)
    PLACE_BUILDING(0x68, second, second =)
    PLACE_BUILDING(0x52, second, second =)
    PLACE_BUILDING(0x46, second, )
    return number;
}

// 0x70ee80
// Same 0.887: the calls, their arguments, the tests and the stores in order
// (no call differs); this build's frame is 16 bytes larger and keeps the
// columns' pointers in other slots and registers (layout only).
// The unit's slot count and the building's research count read once
// (the data's counts never change here):
// 0.891.
int TechTreeScreen::placeColumns()
{
    int index = 0;
    for (TechTreeBuildingNode *node = m_firstBuilding; node != NULL; node = node->m_next) {
        TechTreeColumnNode *column = makeColumnNode(index, m_layout->findBuilding(node->m_id), node, 0);
        index++;
        insertColumnNode(m_lastColumn, column);
    }
    clearInts(m_placedResearches, sizeof(m_placedResearches) / sizeof(int));
    clearInts(m_placedUnits, sizeof(m_placedUnits) / sizeof(int));

    TechTreeColumnNode *first = m_firstColumn;
    TechTreeColumnNode *groupFirst = first;
    TechTreeColumnNode *groupLast = first;
    TechTreeColumnNode *current = first;
    for (TechTreeColumnNode *column = first; column != NULL; column = column->m_next) {
        TechTreeColumnNode *nextLast = column;
        TechTreeColumnNode *nextFirst = groupFirst;
        if (column->m_buildingId != current->m_buildingId) {
            TechTreeBuilding *building = m_layout->findBuilding(current->m_buildingId);
            nextLast = groupLast;
            if (building != NULL) {
                if (building->id == 0x2d) {
                    if (m_civilization == 0xb) {
                        TechTreeColumnNode *second = current->m_next;
                        TechTreeUnit *unit = m_layout->findUnit(0xfa);
                        unit->lineMode = 7;
                        TechTreeAge *age = m_layout->findAge(m_layout->getAge(unit));
                        if (canPlaceUnit(0, 0, -1, 0, second, building, age, unit))
                            placeUnit(0, 0, -1, 0, second, groupLast, NULL, building, age, unit);
                    }
                    if (m_civilization == 0x12) {
                        TechTreeColumnNode *second = current->m_next;
                        TechTreeUnit *unit = m_layout->findUnit(0x33f);
                        unit->lineMode = 7;
                        TechTreeAge *age = m_layout->findAge(m_layout->getAge(unit));
                        if (canPlaceUnit(0, 0, -1, 0, second, building, age, unit))
                            placeUnit(0, 0, -1, 0, second, groupLast, NULL, building, age, unit);
                    }
                }
                do {
                    for (int a = 0; a < m_layout->m_ageCount; a++) {
                        TechTreeAge *age = &m_layout->m_ages[a];
                        if (age == NULL)
                            continue;
                        for (int u = 0; u < building->units.count; u++) {
                            int id = building->units.items[u];
                            TechTreeUnit *unit = m_layout->findUnit(id);
                            if (unit == NULL || isUnitPlaced(id) == 1 || age->id != m_layout->getAge(unit))
                                continue;
                            if (building->id == 0x52) {
                                int unitId = unit->id;
                                if (unit->status == 3) {
                                    if (unitId != 0x14b)
                                        continue;
                                } else if (unitId != 0x14b && unitId != 0x1b8) {
                                    unit->lineMode = 7;
                                }
                            }
                            if (const_cast<GameDataSet *>(m_options.pointer->mrefDlcOptions.pointer->m_dataSet.pointer)->hasCompatiblePackage(0)) {
                                int buildingId = building->id;
                                if (buildingId == 0xc) {
                                    if (unit->id == 0x372) {
                                        if (m_civilization != 0x13)
                                            continue;
                                        unit->lineMode = 7;
                                        buildingId = building->id;
                                    }
                                }
                                if (buildingId == 0x57) {
                                    int unitId = unit->id;
                                    bool theirs = true;
                                    bool special = true;
                                    if (unitId == 0xb9)
                                        theirs = m_civilization == 0x15;
                                    else if (unitId == 0x3f2)
                                        theirs = m_civilization == 0x1b;
                                    else if (unitId == 0x483)
                                        theirs = m_civilization == 0x1f;
                                    else
                                        special = false;
                                    if (special) {
                                        if (!theirs)
                                            continue;
                                        unit->lineMode = 7;
                                    }
                                }
                            }
                            if (building->id == 0x2d) {
                                int unitId = unit->id;
                                if (unitId == 0xfa || unitId == 0x215) {
                                    if (m_civilization != 0xb)
                                        continue;
                                    unit->lineMode = 7;
                                }
                                if (unitId == 0x3ec || unitId == 0x3ee) {
                                    if (m_civilization != 0x18)
                                        continue;
                                    unit->lineMode = 7;
                                }
                                if (unitId == 0x33f || unitId == 0x340) {
                                    if (m_civilization != 0x12)
                                        continue;
                                    unit->lineMode = 7;
                                }
                            }
                            if (building->id == 0x68 && unit->id == 0x307) {
                                if (m_civilization != 0xe)
                                    continue;
                                unit->lineMode = 7;
                            }
                            bool same = false;
                            for (int l = 0; l < unit->common.slotsUsed; l++) {
                                if (unit->common.mode[l] == 2) {
                                    TechTreeUnit *need = m_layout->findUnit(unit->common.unitResearch[l]);
                                    if (need != NULL
                                        && m_layout->getBuilding(need) == m_layout->getBuilding(unit)) {
                                        same = true;
                                        break;
                                    }
                                }
                            }
                            if (same)
                                continue;
                            if (canPlaceUnit(0, 0, -1, 0, groupFirst, building, age, unit))
                                placeUnit(0, 0, -1, 0, groupFirst, groupLast, NULL, building, age, unit);
                        }
                        for (int r = 0; r < building->researches.count; r++) {
                            int id = building->researches.items[r];
                            TechTreeResearch *research = m_layout->findResearch(id);
                            if (research == NULL || isResearchPlaced(id) == 1 || id == 0x68 || id == 0x66 || id == 0x67
                                || age->id != m_layout->getAge(research))
                                continue;
                            if (building->id == 0x52) {
                                int civilization = m_civilization;
                                Civilization *civ = g_civilizations.Find(CivType(civilization));
                                bool own;
                                if (civ->isCivilizationTechnology(research->id, &own) && !own)
                                    continue;
                            }
                            bool same = false;
                            for (int l = 0; l < research->common.slotsUsed; l++) {
                                if (research->common.mode[l] == 3) {
                                    TechTreeResearch *need = m_layout->findResearch(research->common.unitResearch[l]);
                                    if (need != NULL
                                        && m_layout->getBuilding(need) == m_layout->getBuilding(research)) {
                                        same = true;
                                        break;
                                    }
                                }
                            }
                            if (same)
                                continue;
                            if (canPlaceResearch(0, 0, -1, 0, groupFirst, building, age, research))
                                placeResearch(0, 0, -1, 0, groupFirst, groupLast, NULL, building, age, research);
                        }
                    }
                    nextFirst = column;
                    nextLast = column;
                    current = column;
                } while (groupFirst != groupLast && (groupFirst = groupFirst->m_next) != NULL);
            }
        }
        groupFirst = nextFirst;
        groupLast = nextLast;
    }
    while (current != NULL) {
        TechTreeBuilding *building = m_layout->findBuilding(current->m_buildingId);
        for (int a = 0; a < m_layout->m_ageCount; a++) {
            TechTreeAge *age = &m_layout->m_ages[a];
            if (age == NULL)
                continue;
            for (int u = 0; u < building->units.count; u++) {
                int id = building->units.items[u];
                TechTreeUnit *unit = m_layout->findUnit(id);
                if (unit == NULL || isUnitPlaced(id) == 1 || age->id != m_layout->getAge(unit))
                    continue;
                bool same = false;
                for (int l = 0, lCount = unit->common.slotsUsed; l < lCount; l++) {
                    if (unit->common.mode[l] == 2) {
                        TechTreeUnit *need = m_layout->findUnit(unit->common.unitResearch[l]);
                        if (need != NULL && m_layout->getBuilding(need) == m_layout->getBuilding(unit)) {
                            same = true;
                            break;
                        }
                    }
                }
                if (same)
                    continue;
                if (canPlaceUnit(0, 0, -1, 0, groupFirst, building, age, unit))
                    placeUnit(0, 0, -1, 0, groupFirst, NULL, NULL, building, age, unit);
            }
            for (int r = 0, rCount = building->researches.count; r < rCount; r++) {
                int id = building->researches.items[r];
                TechTreeResearch *research = m_layout->findResearch(id);
                if (research == NULL || isResearchPlaced(id) == 1 || id == 0x68 || id == 0x66 || id == 0x67
                    || age->id != m_layout->getAge(research))
                    continue;
                bool same = false;
                for (int l = 0; l < research->common.slotsUsed; l++) {
                    if (research->common.mode[l] == 3) {
                        TechTreeResearch *need = m_layout->findResearch(research->common.unitResearch[l]);
                        if (need != NULL && m_layout->getBuilding(need) == m_layout->getBuilding(research)) {
                            same = true;
                            break;
                        }
                    }
                }
                if (same)
                    continue;
                if (canPlaceResearch(0, 0, -1, 0, groupFirst, building, age, research))
                    placeResearch(0, 0, -1, 0, groupFirst, NULL, NULL, building, age, research);
            }
        }
        groupFirst = groupFirst->m_next;
        current = groupFirst;
    }
    for (TechTreeColumnNode *column = m_firstColumn; column != NULL; column = column->m_next) {
        for (int age = 0; age < 5; age++) {
            bool found = false;
            for (int slot = 0; slot < 5; slot++) {
                if (column->m_ids[age][slot] >= 0) {
                    column->m_isChild[age][slot] = 1;
                    column->m_childOf[age][slot] = column->m_buildingId;
                    column->m_childNumbers[age][slot] = column->m_age;
                    found = true;
                    break;
                }
            }
            if (found)
                break;
        }
    }
    return index;
}

// 0x70f7c0
// A building group whose columns are all empty is marked at its first entry
// only: the executable's loop sets the start to the current entry after the
// first mark, whose number differs, so it stops there (kept).
void TechTreeScreen::markEmptyColumns()
{
    int allEmpty = 1;
    for (int i = 0; i < m_columnCount; i++) {
        int empty = 1;
        for (int age = 0; age < 5; age++) {
            for (int slot = 0; slot < 5; slot++) {
                if (m_columns[i].m_items[age][slot].m_hasPrevious == 0 && m_columns[i].m_items[age][slot].m_id >= 0)
                    empty = 0;
            }
        }
        if (empty == 1)
            m_columns[i].m_empty = empty;
    }
    int group = m_buildings[0].m_id;
    int start = 0;
    for (int i = 0; i < m_buildingCount; i++) {
        if (m_buildings[i].m_id != group) {
            if (allEmpty == 0) {
                start = i;
                group = m_buildings[i].m_id;
            } else {
                while (group == m_buildings[start].m_id) {
                    m_buildings[start].unk_0x2cc = 1;
                    start = i;
                }
                group = m_buildings[start].m_id;
            }
            allEmpty = 1;
        }
        if (m_columns[i].m_empty == 0)
            allEmpty = 0;
    }
}

// 0x70f990
// Below the bar: the tests in order (int flags);
// the executable walks the buildings with a moving pointer and sums the
// places in another order (registers and slots). The sums in the
// executable's order (0.805, no change) and a moving entry pointer (0.787)
// tried; kept as it is.
TechTreeItem *TechTreeScreen::findItemAt(int x, int y)
{
    for (int i = 0; i < m_buildingCount; i++) {
        TechTreeBuildingEntry *entry = &m_buildings[i];
        if (entry->m_shown == 1) {
            int inX = 0;
            int top = entry->m_item.m_y + m_scrollY;
            int left = m_scrollX + entry->m_item.m_x + m_areaX;
            if (left <= x)
                if (x <= left + m_buildingWidth)
                    inX = 1;
            int inY = 0;
            if (top + m_areaY <= y && y <= m_areaY + top + m_buildingHeight)
                inY = 1;
            if (inX == 1 && inY == 1)
                return &entry->m_item;
        }
    }
    for (int i = 0; i < m_columnCount; i++) {
        for (int age = 0; age < 5; age++) {
            for (int slot = 0; slot < 5; slot++) {
                TechTreeItem *item = &m_columns[i].m_items[age][slot];
                int inX = 0;
                int inY = 0;
                if (item->m_type != 0) {
                    int top = m_areaY + item->m_y + m_scrollY;
                    int left = item->m_x + m_areaX;
                    if (m_scrollX + left <= x && x <= m_scrollX + left + m_itemWidth)
                        inX = 1;
                    if (top <= y && y <= m_itemHeight + top)
                        inY = 1;
                    if (inX == 1 && inY == 1)
                        return item;
                }
            }
        }
    }
    return NULL;
}

// 0x70fbc0
int TechTreeScreen::key_down_action(int key, short count, int alt, int control, int shift)
{
    int command = g_game->getHotKeyHandler()->resolveKey(1, key, control, alt, shift);
    if (command == 0x2b)
        close();
    if (key == 0x1b && command != 0x2b)
        close();
    return 0;
}

// 0x70fc10
void TechTreeScreen::onPlayerDropped(const CommPlayerDroppedMessage &)
{
    close();
}

// 0x70fc20
void TechTreeScreen::parent_resized(const ui::Rect &)
{
    layoutToScreen();
}

// 0x70fc30
void TechTreeScreen::placeItems()
{
    computeAgeLines();
    int group = m_buildings[0].m_group;
    m_lineGap = 0x14;
    for (int i = 0; i < m_buildingCount; i++) {
        int gap = m_lineGap;
        if (group != m_buildings[i].m_group) {
            gap += 0x14;
            m_lineGap = gap;
            group = m_buildings[i].m_group;
        }
        m_buildings[i].m_item.m_x = (m_buildingWidth + 3) * i + m_treeLeft + gap;
    }
    group = m_columns[0].m_buildingId;
    m_lineGap = 0x14;
    for (int i = 0; i < m_columnCount; i++) {
        TechTreeColumn *column = &m_columns[i];
        int gap = m_lineGap;
        if (group != column->m_buildingId) {
            gap += 0x14;
            m_lineGap = gap;
            group = column->m_buildingId;
        }
        int x = (m_buildingWidth + 3) * column->m_buildingIndex + column->unk_0x8 * m_itemWidth + m_treeLeft + gap;
        for (int age = 0; age < 5; age++) {
            for (int slot = 0; slot < 5; slot++)
                m_columns[i].m_items[age][slot].m_x = x;
        }
    }
    for (int i = 0; i < m_buildingCount; i++) {
        if (m_buildings[i].m_shown == 1) {
            int index = getAgeIndex(m_layout->findAge(m_buildings[i].m_age));
            float y;
            if (index < 0)
                y = 0.0f;
            else
                y = static_cast<float>((m_buildings[i].m_item.m_row - 1) * (m_buildingHeight + 8));
            m_buildings[i].m_item.m_y = static_cast<int>(static_cast<float>(m_ageLines[index]) + m_scale * (y + 6.0f));
        }
    }
    for (int i = 0; i < m_columnCount; i++) {
        for (int ageIndex = 0; ageIndex < 5; ageIndex++) {
            int top;
            if (getAgeIndex(m_layout->findAge(m_columns[i].m_age)) == ageIndex)
                top = (m_buildingHeight + 8) * m_columns[i].m_row;
            else
                top = 0;
            for (int slot = 0; slot < 5; slot++) {
                TechTreeColumn *column = &m_columns[i];
                TechTreeItem *item = &column->m_items[ageIndex][slot];
                int type = item->m_type;
                if (type == 4 || type == 3 || type == 5) {
                    int index = getAgeIndex(m_layout->findAge(item->m_age));
                    float y;
                    if (index < 0)
                        y = 0.0f;
                    else
                        y = static_cast<float>((m_columns[i].m_items[ageIndex][slot].m_row - 1) * (m_itemHeight + 8))
                            + static_cast<float>(top);
                    y = m_scale * (y + 6.0f);
                    if (index >= 0)
                        y += static_cast<float>(m_ageLines[index]);
                    m_columns[i].m_items[ageIndex][slot].m_y = static_cast<int>(y);
                }
            }
        }
    }
    for (int i = 0; i < m_columnCount; i++) {
        TechTreeColumn *column = &m_columns[i];
        for (int age = 0; age < 5; age++) {
            for (int slot = 0; slot < 5; slot++) {
                if (column->m_items[age][slot].m_type != 0) {
                    column->m_firstAge = age;
                    column->m_firstSlot = slot;
                    goto nextColumn;
                }
            }
        }
    nextColumn:;
    }
}

// 0x710050
// The slot loop's index unsigned, as the executable counts it
// (0.986).
void TechTreeScreen::splitNames()
{
    for (int i = 0; i < m_buildingCount; i++) {
        if (m_buildings[i].m_item.m_type == 1) {
            char *lineBreak = strchr(m_buildings[i].m_item.m_fullName, 10);
            if (lineBreak == NULL) {
                CopyText(m_buildings[i].m_item.m_line1, m_buildings[i].m_item.m_fullName);
            } else {
                strncat(m_buildings[i].m_item.m_line1, m_buildings[i].m_item.m_fullName, lineBreak - m_buildings[i].m_item.m_fullName);
                CopyText(m_buildings[i].m_item.m_line2, lineBreak + 1);
            }
        }
    }
    for (int i = 0; i < m_columnCount; i++) {
        for (int age = 0; age < 5; age++) {
            for (unsigned int slot = 0; slot < 5; slot++) {
                if (m_columns[i].m_items[age][slot].m_type != 0) {
                    char *lineBreak = strchr(m_columns[i].m_items[age][slot].m_fullName, 10);
                    if (lineBreak == NULL) {
                        CopyText(m_columns[i].m_items[age][slot].m_line1, m_columns[i].m_items[age][slot].m_fullName);
                    } else {
                        strncat(m_columns[i].m_items[age][slot].m_line1, m_columns[i].m_items[age][slot].m_fullName, lineBreak - m_columns[i].m_items[age][slot].m_fullName);
                        CopyText(m_columns[i].m_items[age][slot].m_line2, lineBreak + 1);
                    }
                }
            }
        }
    }
}

// 0x710240
// The given column's case
// first and the first placement's branch first, as the executable lays
// them out; the flag an int. Left: the executable tail-merges the two
// recursive calls of each branch into one (this build keeps four).
int TechTreeScreen::placeResearch(int fromAge, int fromSlot, int fromId, int slot, TechTreeColumnNode *first,
                                  TechTreeColumnNode *last, TechTreeColumnNode *column, TechTreeBuilding *building,
                                  TechTreeAge *age, TechTreeResearch *research)
{
    int result = 0;
    if (first == NULL || building == NULL || age == NULL || research == NULL || static_cast<unsigned int>(slot) > 4)
        return 0;
    int index = getAgeIndex(age);
    if (index < 0 || first->m_buildingId != building->id || isResearchPlaced(research->id) == 1)
        return 0;
    if (column != NULL) {
        if (column->m_ids[index][slot] <= 0) {
            if (column->m_kind == 0)
                column->m_kind = 4;
            else if (column->m_kind != 4)
                column->m_kind = 5;
            column->m_ids[index][slot] = research->id;
            column->m_statuses[index][slot] = research->status;
            column->m_lineModes[index][slot] = research->lineMode;
            column->m_nextParents[index][slot] = fromId;
            column->m_nextIds[index][slot] = fromSlot;
            column->m_types[index][slot] = 4;
            column->m_requiredResearches[index][slot] = -1;
            column->m_hasNext[index][slot] = 1;
            column->m_nextSlots[index][slot] = fromAge;
            markResearchPlaced(research->id);
            result = 1;
            for (int between = fromAge + 1; between < index; between++) {
                for (int s = 0; s < 5; s++)
                    column->m_types[between][s] = 6;
            }
            goto placed;
        }
    } else {
        TechTreeColumnNode *node = first;
        while (true) {
            column = node;
            if (column->m_ids[index][slot] <= 0 && column->m_types[index][slot] == 0) {
                if (column->m_kind == 0)
                    column->m_kind = 4;
                else if (column->m_kind != 4)
                    column->m_kind = 5;
                column->m_ids[index][slot] = research->id;
                column->m_statuses[index][slot] = research->status;
                column->m_lineModes[index][slot] = research->lineMode;
                column->m_types[index][slot] = 4;
                column->m_requiredResearches[index][slot] = -1;
                column->m_hasNext[index][slot] = 0;
                column->m_nextParents[index][slot] = -1;
                column->m_nextSlots[index][slot] = -1;
                column->m_nextIds[index][slot] = -1;
                markResearchPlaced(research->id);
                result = 1;
                goto placed;
            }
            if (column == last)
                break;
            column = column->m_next;
            node = column;
            if (column == NULL)
                break;
        }
    }
    result = 0;
placed:
    if (research->researches.count < 1 || column == NULL)
        return result;
    int placedOne = 0;
    for (int i = 0; i < research->researches.count; i++) {
        int id = research->researches.items[i];
        TechTreeResearch *next = m_layout->findResearch(id);
        if (next == NULL)
            continue;
        TechTreeBuilding *upper = m_layout->findBuilding(m_layout->getBuilding(next));
        if (upper == NULL)
            continue;
        int own = research->id;
        // An age's technology leads only to another age's.
        if ((own == 0x68 || own == 0x65 || own == 0x66 || own == 0x67)
            && !(id == 0x68 || id == 0x65 || id == 0x66 || id == 0x67))
            continue;
        if (upper->id != building->id)
            continue;
        if (!placedOne) {
            column->m_hasNext[index][slot] = 1;
            int nextAge = m_layout->getAge(next);
            if (age->id == nextAge) {
                result = placeResearch(getAgeIndex(age), slot, research->id, slot + 1, first, last, column, building,
                                       age, next);
            } else {
                TechTreeAge *later = m_layout->findAge(nextAge);
                if (later != NULL)
                    result = placeResearch(getAgeIndex(age), 0, research->id, 0, first, last, column, building, later,
                                           next);
            }
            placedOne = 1;
        } else {
            if (first != last && last != NULL) {
                int nextAge = m_layout->getAge(next);
                if (age->id == nextAge) {
                    result = placeResearch(getAgeIndex(age), slot, research->id, slot + 1, first->m_next, last, NULL,
                                           building, age, next);
                } else {
                    TechTreeAge *later = m_layout->findAge(nextAge);
                    if (later != NULL)
                        result = placeResearch(getAgeIndex(age), 0, research->id, 0, first->m_next, last, NULL,
                                               building, later, next);
                }
            }
        }
    }
    return result;
}

// 0x710660
// As placeResearch (the column parameter walks
// the columns, as the executable reuses it), and the units of one
// civilization tested as the executable's chain of ifs. That chain marks
// the elite units (7) for the civilization named; the switch before marked
// them for every other civilization (a fix of behaviour: the tree's lines).
int TechTreeScreen::placeUnit(int fromAge, int fromSlot, int fromId, int slot, TechTreeColumnNode *first,
                              TechTreeColumnNode *last, TechTreeColumnNode *column, TechTreeBuilding *building,
                              TechTreeAge *age, TechTreeUnit *unit)
{
    int result = 0;
    if (first == NULL || building == NULL || age == NULL || unit == NULL || static_cast<unsigned int>(slot) > 4)
        return 0;
    int index = getAgeIndex(age);
    if (index < 0 || first->m_buildingId != building->id || isUnitPlaced(unit->id) == 1)
        return 0;
    if (column != NULL) {
        if (column->m_ids[index][slot] <= 0) {
            if (column->m_kind == 0)
                column->m_kind = 3;
            else if (column->m_kind != 3)
                column->m_kind = 5;
            column->m_ids[index][slot] = unit->id;
            column->m_statuses[index][slot] = unit->status;
            column->m_lineModes[index][slot] = unit->lineMode;
            column->m_types[index][slot] = 3;
            column->m_requiredResearches[index][slot] = unit->requiredResearch;
            column->m_nextParents[index][slot] = fromId;
            column->m_hasNext[index][slot] = 1;
            column->m_nextSlots[index][slot] = fromAge;
            column->m_nextIds[index][slot] = fromSlot;
            markUnitPlaced(unit->id);
            result = 1;
            if (unit->id == 0x53)
                column->m_lineModes[index][slot] = 2;
            for (int between = fromAge + 1; between < index; between++) {
                for (int s = 0; s < 5; s++)
                    column->m_types[between][s] = 6;
            }
        }
    } else {
        column = first;
        while (column->m_ids[index][slot] > 0 || column->m_types[index][slot] != 0) {
            if (column == last || (column = column->m_next) == NULL)
                goto placed;
        }
        if (column->m_kind == 0)
            column->m_kind = 3;
        else if (column->m_kind != 3)
            column->m_kind = 5;
        column->m_ids[index][slot] = unit->id;
        column->m_statuses[index][slot] = unit->status;
        column->m_lineModes[index][slot] = unit->lineMode;
        column->m_types[index][slot] = 3;
        column->m_requiredResearches[index][slot] = unit->requiredResearch;
        column->m_hasNext[index][slot] = 0;
        column->m_nextParents[index][slot] = -1;
        column->m_nextSlots[index][slot] = -1;
        column->m_nextIds[index][slot] = -1;
        markUnitPlaced(unit->id);
        result = 1;
        if (unit->id == 0x53)
            column->m_lineModes[index][slot] = 2;
    }
placed:
    if (unit->units.count < 1 || column == NULL)
        return result;
    bool placedOne = false;
    for (int i = 0; i < unit->units.count; i++) {
        int id = unit->units.items[i];
        TechTreeUnit *next = m_layout->findUnit(id);
        if (next == NULL)
            continue;
        TechTreeBuilding *upper = m_layout->findBuilding(m_layout->getBuilding(next));
        if (upper == NULL)
            continue;
        // A unit of a civilization of its own: another's does not follow
        // (the first group); the listed ones follow marked (7) for the
        // civilization named (an if chain, as the executable
        // tests them in turn).
        if (id == 0xcf) {
            if (m_civilization != 0x14)
                continue;
            next->lineMode = 7;
        } else if (id == 0x340) {
            if (m_civilization != 0x12)
                continue;
            next->lineMode = 7;
        } else if (id == 0x215) {
            if (m_civilization != 0xb)
                continue;
            next->lineMode = 7;
        } else if (id == 0x483) {
            if (m_civilization != 0x1f)
                continue;
            next->lineMode = 7;
        } else if (id == 0x212) {
            if (m_civilization == 0x1)
                next->lineMode = 7;
        } else if (id == 0x2fd) {
            if (m_civilization == 0x10)
                next->lineMode = 7;
        } else if (id == 0x230) {
            if (m_civilization == 0x5)
                next->lineMode = 7;
        } else if (id == 0x231) {
            if (m_civilization == 0xc)
                next->lineMode = 7;
        } else if (id == 0x22e) {
            if (m_civilization == 0x8)
                next->lineMode = 7;
        } else if (id == 0x22c) {
            if (m_civilization == 0x9)
                next->lineMode = 7;
        } else if (id == 0x22d) {
            if (m_civilization == 0xa)
                next->lineMode = 7;
        } else if (id == 0x22a) {
            if (m_civilization == 0x4)
                next->lineMode = 7;
        } else if (id == 0x22b) {
            if (m_civilization == 0x3)
                next->lineMode = 7;
        } else if (id == 0x2f5) {
            if (m_civilization == 0x11)
                next->lineMode = 7;
        } else if (id == 0x2d6) {
            if (m_civilization == 0xf)
                next->lineMode = 7;
        } else if (id == 0x2b6) {
            if (m_civilization == 0xb)
                next->lineMode = 7;
        } else if (id == 0x22f) {
            if (m_civilization == 0x6)
                next->lineMode = 7;
        } else if (id == 0x216) {
            if (m_civilization == 0xd)
                next->lineMode = 7;
        } else if (id == 0x229) {
            if (m_civilization == 0x7)
                next->lineMode = 7;
        } else if (id == 0x213) {
            if (m_civilization == 0x2)
                next->lineMode = 7;
        } else if (id == 0x305) {
            if (m_civilization == 0xe)
                next->lineMode = 7;
        } else if (id == 0x33d) {
            if (m_civilization == 0x12)
                next->lineMode = 7;
        } else if (id == 0x364) {
            if (m_civilization == 0x13)
                next->lineMode = 7;
        } else if (id == 0x36b) {
            if (m_civilization == 0x14)
                next->lineMode = 7;
        } else if (id == 0x371) {
            if (m_civilization == 0x15)
                next->lineMode = 7;
        } else if (id == 0x367) {
            if (m_civilization == 0x16)
                next->lineMode = 7;
        } else if (id == 0x36e) {
            if (m_civilization == 0x17)
                next->lineMode = 7;
        } else if (id == 0x3eb) {
            if (m_civilization == 0x18)
                next->lineMode = 7;
        } else if (id == 0x3fa) {
            if (m_civilization == 0x19)
                next->lineMode = 7;
        } else if (id == 0x3f7) {
            if (m_civilization == 0x1a)
                next->lineMode = 7;
        } else if (id == 0x3f4 || id == 0x3f1) {
            if (m_civilization == 0x1b)
                next->lineMode = 7;
        } else if (id == 0x460) {
            if (m_civilization == 0x1c)
                next->lineMode = 7;
        } else if (id == 0x462) {
            if (m_civilization == 0x1c)
                next->lineMode = 7;
        } else if (id == 0x463) {
            if (m_civilization == 0x1d)
                next->lineMode = 7;
        } else if (id == 0x465) {
            if (m_civilization == 0x1d)
                next->lineMode = 7;
        } else if (id == 0x466) {
            if (m_civilization == 0x1e)
                next->lineMode = 7;
        } else if (id == 0x468) {
            if (m_civilization == 0x1e)
                next->lineMode = 7;
        } else if (id == 0x469) {
            if (m_civilization == 0x1f)
                next->lineMode = 7;
        } else if (id == 0x46b) {
            if (m_civilization == 0x1f)
                next->lineMode = 7;
        }
        if (upper->id != building->id)
            continue;
        if (!placedOne) {
            column->m_hasNext[index][slot] = 1;
            int nextAge = m_layout->getAge(next);
            if (age->id == nextAge) {
                result = placeUnit(getAgeIndex(age), slot, unit->id, slot + 1, first, last, column, building, age, next);
            } else {
                TechTreeAge *later = m_layout->findAge(nextAge);
                if (later != NULL)
                    result = placeUnit(getAgeIndex(age), 0, unit->id, 0, first, last, column, building, later, next);
            }
            placedOne = true;
        } else {
            if (first != last && last != NULL) {
                int nextAge = m_layout->getAge(next);
                if (age->id == nextAge) {
                    result = placeUnit(getAgeIndex(age), slot, unit->id, slot + 1, first->m_next, last, NULL, building,
                                       age, next);
                } else {
                    TechTreeAge *later = m_layout->findAge(nextAge);
                    if (later != NULL)
                        result = placeUnit(getAgeIndex(age), 0, unit->id, 0, first->m_next, last, NULL, building, later,
                                           next);
                }
            }
        }
    }
    return result;
}

// 0x710de0
void TechTreeScreen::placePanels()
{
    m_civName->set_fixed_position(ui::Rect(m_civNameX + m_scrollX, m_civNameY + m_scrollY, m_civNameWidth, m_civNameHeight));
    m_civLabel->set_fixed_position(ui::Rect(m_labelX + m_scrollX, m_labelY + m_scrollY, m_labelWidth, m_labelHeight));
    m_civDropDown->set_fixed_position(ui::Rect(m_dropDownX + m_scrollX, m_dropDownY + m_scrollY, m_dropDownWidth, m_dropDownHeight));
    for (int age = 0; age < m_layout->m_ageCount; age++) {
        int y = (m_ageLines[age + 1] - m_ageLines[age]) / 2 + m_ageLines[age] + m_ageTextY;
        m_ageLeft[age][0]->set_fixed_position(ui::Rect(m_scrollX + m_ageTextX, m_scrollY + y, 0x96, 0x19));
        m_ageLeft[age][1]->set_fixed_position(ui::Rect(m_scrollX + m_ageTextX, m_scrollY + 0x11 + y, 0x96, 0x19));
        m_ageRight[age][0]->set_fixed_position(ui::Rect(m_scrollX - m_ageTextEnd + m_treeWidth, m_scrollY + y, 0x96, 0x19));
        m_ageRight[age][1]->set_fixed_position(ui::Rect(m_scrollX - m_ageTextEnd + m_treeWidth, m_scrollY + 0x11 + y, 0x96, 0x19));
    }
    m_legend[0]->set_fixed_position(ui::Rect(m_scrollX + m_legendX, m_scrollY + m_legendY, 0xa0, 0x19));
    m_legend[1]->set_fixed_position(ui::Rect(m_scrollX + m_legendX, m_scrollY + m_legendY + m_legendLine, 0xa0, 0x19));
    m_legend[2]->set_fixed_position(ui::Rect(m_scrollX + m_legendX, m_scrollY + m_legendLine * 2 + m_legendY, 0xa0, 0x19));
    m_legend[3]->set_fixed_position(ui::Rect(m_scrollX + m_legendX, m_legendLine * 3 + m_scrollY + m_legendY, 0xa0, 0x19));
    m_legend[4]->set_fixed_position(ui::Rect(m_legendLastX + m_scrollX + m_legendX, m_legendLastY + m_legendLine * 4 + m_scrollY
                                       + m_legendY,
                                   0xa0, 0x19));
    m_legendTexts[0]->set_fixed_position(ui::Rect(m_scrollX + m_legendTextX, m_scrollY + m_legendTextY, m_legendTextWidth, m_legendTextHeight));
    m_legendTexts[1]->set_fixed_position(ui::Rect(m_legendTextStep + m_scrollX + m_legendTextX, m_scrollY + m_legendTextY,
                                        m_legendTextWidth, m_legendTextHeight));
    DlcPackageCivilization *entry = const_cast<GameDataSet *>(m_options.pointer->mrefDlcOptions.pointer->m_dataSet.pointer)
                                        ->findCivilization(m_civilization);
    const char *name;
    if (entry->m_descriptionId == -2) {
        name = "";
    } else {
        _itoa_s(entry->m_descriptionId, DAT_00ada368, 100, 10);
        name = g_localization->GetString(DAT_00ada368);
        if (name == NULL)
            name = "";
    }
    m_civName->set_formatted_text(FormatHelpText(name, 0, false));
}

// 0x7112a0
// The margins' tests as `>= 0x19` and `>= 10`, the executable's
// constants (0.965); it reads the text panel again for the call.
void TribePopUpHelp::set_fixed_position(const ui::Rect &rect)
{
    Panel::set_fixed_position(rect);
    m_hasLinks = 0;
    if (m_text != NULL) {
        int x = rect.width - 0x19 >= 0x19 ? 0x19 : 0;
        int y = rect.height - 10 >= 10 ? 10 : 0;
        m_text->set_fixed_position(ui::Rect(x, y, m_textWidth, rect.height - 0x14));
    }
}

// 0x711320
void TechTreeScreen::setScrollX(int value)
{
    ui::Position size = get_area_size();
    m_scrollX = clampScroll(value, m_scrollMinimum, m_scrollMaximum);
}

// 0x711370
int TechTreeScreen::setScrollY(int value)
{
    m_scrollY = value;
    if (m_treeHeight - m_areaHeight < -value) {
        value = m_areaHeight - m_treeHeight;
        m_scrollY = value;
    }
    if (value > 0) {
        m_scrollY = 0;
        return 0;
    }
    return value;
}

// 0x7113c0
void TribePopUpHelp::setText(const char *text, int id, bool isTech)
{
    if (m_text != NULL)
        m_text->set_formatted_text(FormatHelpText(text, id, isTech));
}

// 0x711450
void TribePopUpHelp::setTextColors(ui::Color foreground, ui::Color background)
{
    if (m_text != NULL)
        m_text->set_colors(foreground, background);
}

// 0x711470
void TribePopUpHelp::setShapes(TShape *buildings, TShape *units, TShape *technologies, TShape *frames, int iconWidth,
                               int iconHeight)
{
    m_buildingShape = buildings;
    m_unitShape = technologies;
    m_techShape = units;
    m_frames = frames;
    m_frameWidth = 0x40;
    m_frameHeight = 0x40;
    m_iconWidth = 0x24;
    m_iconHeight = 0x24;
    m_iconX = 0xe;
    m_iconY = 3;
}

// 0x7114e0
// The links' count read once before the loop, as the executable
// counts it down (0.991).
void TribePopUpHelp::place(int x, int y, int width, int height, TechTreeItemLinks *links)
{
    m_hasLinks = 0;
    m_linkCount = 0;
    if (links != NULL && links->count != 0) {
        int linkX = x + 0x1e;
        int count = links->count;
        for (int i = 0; i < count; i++) {
            m_links[i].m_id = links->ids[i];
            m_links[i].m_item = links->items[i];
            m_links[i].m_mode = links->modes[i];
            m_links[i].m_x = linkX;
            linkX += 0x5e;
            m_links[i].m_y = y + height;
            m_linkCount++;
        }
        m_hasLinks = 1;
        set_positioning(PanelPosition(0, x, y, 0, 0, width, width, height + 0x46, height, NULL, NULL, NULL, NULL));
        m_text->set_fixed_position(ui::Rect(0x19, 10, m_textWidth, height));
    } else {
        set_fixed_position(ui::Rect(x, y, width, height));
    }
}

// 0x711640
void TechTreeScreen::scrollToSelection(int reset)
{
    int cursorX = -1;
    bool found = false;
    int cursorY = -1;
    int itemX = -1;
    int itemY = -1;
    if (reset == 1) {
        layoutToScreen();
        setScrollY(0);
        placePanels();
        return;
    }
    TechTreeBuildingEntry *shown = NULL;
    if (m_player != NULL && m_player->m_selectedObject != NULL) {
        RGE_Master_Static_Object *master = m_player->m_selectedObject->m_master;
        int id = master->m_id;
        char level = master->m_unitLevel;
        if (level == 2 || level == 10) {
            for (int i = 0; i < m_buildingCount; i++) {
                if (m_buildings[i].m_item.m_groupId == id && m_buildings[i].m_shown == 1) {
                    setScrollX(m_areaWidth / 2 - m_buildings[i].m_item.m_x - m_buildingWidth / 2 - m_areaX);
                    setScrollY(m_areaHeight / 2 - m_buildings[i].m_item.m_y - m_buildingHeight / 2 - m_areaY);
                    shown = &m_buildings[i];
                    break;
                }
            }
        } else {
            for (int i = 0; i < m_columnCount; i++) {
                for (int age = 0; age < 5; age++) {
                    for (int slot = 0; slot < 5; slot++) {
                        if (m_columns[i].m_items[age][slot].m_id == id && m_columns[i].m_items[age][slot].m_type == 3) {
                            setScrollX(m_areaWidth / 2 - m_columns[i].m_items[age][slot].m_x - m_itemWidth / 2 - m_areaX);
                            setScrollY(m_areaHeight / 2 - m_columns[i].m_items[age][slot].m_y - m_itemHeight / 2 - m_areaY);
                            itemX = m_itemWidth / 2 + m_columns[i].m_items[age][slot].m_x + m_scrollX + m_areaX;
                            itemY = m_columns[i].m_items[age][slot].m_y + m_scrollY + m_itemHeight + m_areaY;
                            found = true;
                            break;
                        }
                    }
                }
            }
            cursorX = itemX;
            cursorY = itemY;
        }
    }
    if (!found) {
        if (shown == NULL) {
            for (int i = 0; i < m_buildingCount; i++) {
                if (m_buildings[i].m_item.m_groupId == 0x6d && m_buildings[i].m_shown == 1) {
                    setScrollX(m_areaWidth / 2 - m_buildings[i].m_item.m_x - m_buildingWidth / 2 - m_areaX);
                    setScrollY(m_areaHeight / 2 - m_buildings[i].m_item.m_y - m_buildingHeight / 2 - m_areaY);
                    shown = &m_buildings[i];
                    break;
                }
            }
        }
        if (shown != NULL) {
            cursorX = shown->m_item.m_x + m_buildingWidth / 2 + m_scrollX + m_areaX;
            cursorY = shown->m_item.m_y + m_scrollY + m_areaY + m_buildingHeight;
        }
    }
    if (cursorX >= 0 && cursorY >= 0 && cursorX >= m_areaX && cursorX <= m_areaWidth + m_areaX && cursorY >= m_areaY
        && cursorY <= m_areaHeight + m_areaY)
        SetCursorPos(cursorX, cursorY);
    placePanels();
}

// 0x711a40
void TribePopUpHelp::setup(int x, int y, int width, int height, ui::Font *, int, int, int, int, const char *text)
{
    Panel::set_fixed_position(ui::Rect(x, y, width, height));
    m_border = ui::g_nullBorder;
    int marginX = 0;
    if (width - 0x1c > 0x1b)
        marginX = 0x1c;
    int right = width - 8;
    if (right < marginX)
        right = width;
    int marginY = 0;
    if (height - 0xd > 0xc)
        marginY = 0xd;
    int bottom = height - 8;
    if (bottom < marginY)
        bottom = height;
    m_text = new TextPanel(this, ui::Rect(marginX, marginY, right - marginX, bottom - marginY));
    FontSet fonts;
    fonts.m_fonts[0] = g_fontManager->GetFont(10);
    fonts.m_fonts[1] = g_fontManager->GetFont(0x11);
    fonts.m_fonts[2] = g_fontManager->GetFont(0x12);
    fonts.m_fonts[3] = g_fontManager->GetFont(0x13);
    m_text->set_text(text, std::vector<TextFontChange>());
    m_text->set_fonts(fonts);
    m_textWidth = right - marginX;
    m_text->set_alignment(1, 1, 0);
    m_text->set_word_wrap(true);
    m_text->m_styles[0].m_style = ui::TextStyle::Normal;
}

// 0x711cd0
// The description through the out-of-line copy the executable
// calls, civilizationDescription (0.988).
int TechTreeScreen::showCivilization()
{
    if (m_layout == NULL || m_civilization < 0)
        return 0;
    clearTree();
    DlcPackageCivilization *entry = const_cast<GameDataSet *>(m_options.pointer->mrefDlcOptions.pointer->m_dataSet.pointer)
                                        ->findCivilization(m_civilization);
    m_civName->set_formatted_text(FormatHelpText(civilizationDescription(entry), 0, false));
    m_civDropDown->SetChoiceByValue(m_civilization);
    if (m_player == NULL || m_player->m_civilization.pointer->m_id != m_civilization)
        m_age = -1;
    else
        m_age = static_cast<int>(m_player->m_attributes[6]);
    if (buildTree() != 0) {
        scrollToSelection(1);
        return 1;
    }
    return 0;
}

// 0x711e00
LRESULT TechTreeScreen::wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == 0x10 && m_player != NULL && m_closeDialogShown != 1) {
        m_closeDialogShown = 1;
        popupYesNoDialog(0xc1d, "CloseProgramDialog");
        return 1;
    }
    return Panel::wnd_proc(window, message, wParam, lParam);
}

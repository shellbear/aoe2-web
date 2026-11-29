// historyscreen.cpp: the history screen (historyscreen.h).
//
// Original path: not known (provisional, after the class). The unit runs behind
// the game screen's and in front of the hotkeys' screen: the constructor, the
// deleting destructor (at 0x6cd300, the compiler's), the back button's lambda
// (its slots at 0x6cd380 and 0x6cd3a0, its call folded at 0x6a5390), the action
// and showing a chapter.

#define _CRT_SECURE_NO_WARNINGS

#include "game/ui/historyscreen.h"

#include <stdio.h>
#include <stdlib.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/pathutils.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/shape.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/looks.h"
#include "engine/ui/nullborder.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/picturepanel.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/dlc/civilization.h"
#include "game/ui/helptext.h"
#include "keptoutofline.h"

// The civilization (its CivType) of each of the first 32 chapters (0xaae130),
// whose music the chapter plays.
static int s_chapterCivilizations[32] = {
    0xf,  0x1b, 0x1,  0x1e, 0x7, 0xd, 0x6,  0x19, 0x2, 0x3, 0x11, 0x15, 0x14, 0x13, 0x5,  0x1c,
    0x12, 0x16, 0x1d, 0x1a, 0x10, 0xc, 0x8, 0x18, 0x9, 0x17, 0xe, 0x4,  0xa,  0x1f, 0xb,  0x0,
};
// The sizes of the large and the small picture (0xaae1b0, 0xaae1b8).
static int s_largePictureSize[2] = {0x1ea, 0x107};
static int s_smallPictureSize[2] = {0x118, 0xce};

// The text of a game text's number, "" when there is none.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a key, of a number or the text itself ("" for none): the screen's
// back text.
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return localizedText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *found = g_localization->GetString(text.m_keyOrText.cString());
    return found != NULL ? found : "";
}

// A result let go without a look (its flag set in place).
static inline void ignoreResult(const Result &result)
{
    result.inspected = true;
}

// 0x6cc830
// 0.827 with FontSetOf (textpanel.h): the exception
// states match the executable's but for the named font set: the executable
// calls FontSet() (0x48c940) for it, as at seven other sites (its inliner's
// budget), where this build expands it (six more states). No source form
// keeps one site of an inline constructor out of line; left.
// The same calls, arguments and stores in order; what is left is frame
// slots (the executable shares one slot among its temporaries).
// FontSet's fill is std::array::fill in
// textpanel.h (the executable's count-down loop, which lifts the
// in-game dialogs' constructors); here the compiler expands
// FontSet(int) where the executable calls its out-of-line copy
// (0x472500): the inliner's choice, not the source.
HistoryScreen::HistoryScreen() : ScreenPanel("History Screen"), m_chapter(-1), m_music()
{
    set_info_file("scr_hist", 0xc38e, 0);
    SetLabelColors(ui::Color(g_uiColors[ColorPreset::Black]), ui::Color(g_uiColors[ColorPreset::Black]));
    SetLabelStyle(ui::TextStyle::Normal);
    m_title = create_text(this, "", 0x23c, 0x2e, 0x22c, 0x22, FontSetOf(1), true, false, false, -1, false);
    m_chapters = create_list(this, 0xbc, 0x1f, 0x114, 0x1cc, 0);
    m_chaptersScrollBar = create_auto_scrollbar(m_chapters);
    set_label_styles(m_chapters);
    m_chapters->m_look.SetBorder(ui::g_nullBorder.pointer);
    m_chapters->set_scroll_while_held(false);
    // The highlighted style: black, outlined in gold.
    m_chapters->m_styles[1].m_forgroundColor = g_uiColors[ColorPreset::Black];
    m_chapters->m_styles[1].m_backgroundColor = ui::Color(0xd7ca15, false);
    m_chapters->m_styles[1].m_style = ui::TextStyle::Outlined;
    m_chapters->m_look.SetBackground(ui::g_nullDrawable.pointer);
    m_chapters->set_separators(true, 0);

    String count(localizedText(0x4f56));
    int chapters = atoi(count.cString());
    for (int i = 0; i < chapters; i++)
        m_chapters->add_line(localizedText(0x4f57 + i), i, std::vector<TextFontChange>());

    ResourceName picture(0xc3f2, FilePath((StoragePoint)0, String("hist_pic_32")), 'slp ');
    ResourceName pictureX(0xcfd9, FilePath((StoragePoint)0, String("hist_picx_32")), 'slp ');

    ui::Rect largeRect(0x25c, 0x60, s_largePictureSize[0], s_largePictureSize[1]);
    m_largePicture = new PicturePanel(this, largeRect, picture);
    m_largePictureX = new PicturePanel(this, largeRect, pictureX);
    ui::Rect smallRect(0xb8, 0x202, s_smallPictureSize[0], s_smallPictureSize[1]);
    m_smallPicture = new PicturePanel(this, smallRect, picture);
    m_smallPictureX = new PicturePanel(this, smallRect, pictureX);
    m_largePictureX->set_visible(0);
    m_smallPictureX->set_visible(0);

    m_backButton = create_button(this, localizedText(m_backText), NULL, 0x2f3, 0x2aa, 0xbe, 0x24, 0, 0, 0);
    m_backButton->m_hotKey = 0x1b;
    m_backButton->m_hotKeyShift = 0;
    m_backButton->m_hotKeyControl = 0;
    m_backButton->m_hotKeyAlt = 0;
    m_backButton->set_on_click([this] { delete this; });

    m_text = create_text(this, "", 0x24b, largeRect.height + largeRect.y - 10, 0x20d, 0x154, FontSetOf(0x1a), false, false, true,
                         -1, false);
    FontSet fonts;
    fonts.m_fonts[0] = g_fontManager->GetFont(0x1a);
    fonts.m_fonts[1] = g_fontManager->GetFont(0x21);
    fonts.m_fonts[2] = g_fontManager->GetFont(0x22);
    fonts.m_fonts[3] = g_fontManager->GetFont(0x23);
    m_text->set_fonts(fonts);
    m_text->m_look.SetBackground(ui::g_nullDrawable.pointer);
    int height = m_text->get_snapped_height(0x140);
    ui::Rect rect(m_text->m_rect);
    rect.height = height;
    m_text->set_rect(rect);
    m_textScrollBar = create_auto_scrollbar(m_text);

    ref_ptr<TShape> buttons(TShape::Load("btn_hist.slp", 0xc5b5, (StoragePoint)0x12));
    ScrollBarLook chaptersLook;
    chaptersLook.SetBackgrounds(buttons, 0, 1, 3, 6);
    m_chaptersScrollBar->SetVisualStyle(chaptersLook);
    ScrollBarLook textLook;
    textLook.SetBackgrounds(buttons, 5, 1, 3, 6);
    m_textScrollBar->SetVisualStyle(textLook);

    set_focus_child(m_text);
    m_chapters->set_selection(0);
    HistoryScreen::action(m_chapters, 2, 0, 0);
}

// 0x6cd300 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(HistoryScreen::~HistoryScreen);

// 0x6cd3b0
int HistoryScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from == m_chapters) {
        int chapter = m_chapters->get_selected_value();
        if (chapter != m_chapter)
            showChapter(chapter);
        return 1;
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6cd400
// 0.82: the same calls in order; frame slots and block order are what is left.
// The executable zeroes `text` and the path's String (12 bytes)
// before String's constructor (nullscan); `= String()` and `{}` change
// nothing (0.823). 0.882 with the base name and the path named
// locals of an inner block (named, so /sdl zeroes them; copied into
// FilePath's by-value String, destroyed before the text is shown), the
// chapter bound `<= 31` (cmp 0x1f; ja). Left: frame slots and two EH states
// around the music's ref_ptr.
// The chapter's title is its line's. The text 0x514b + chapter says which
// picture: "kind,large frame,small frame" (frames from 1); kind 1 is
// "hist_pic_32", others "hist_picx_32"; without three numbers there is none.
// The text 0x4fbb + chapter names the file: "history\<its base name>.txt".
void HistoryScreen::showChapter(int chapter)
{
    String title(m_chapters->m_selectedLine != -1 ? m_chapters->get_line_text(m_chapters->m_selectedLine, 0) : "");
    bool blank = title.FindFirstNonSpace() == -1;
    if (chapter == -1 || blank) {
        m_chapter = -1;
        return;
    }
    m_title->set_text(m_chapters->m_selectedLine != -1 ? m_chapters->get_line_text(m_chapters->m_selectedLine, 0) : "",
                      std::vector<TextFontChange>());
    int kind;
    int largeFrame;
    int smallFrame;
    if (sscanf(get_text(chapter + 0x514b), "%d,%d,%d", &kind, &largeFrame, &smallFrame) == 3) {
        largeFrame--;
        smallFrame--;
        if (kind == 1) {
            m_largePictureX->set_visible(0);
            m_smallPictureX->set_visible(0);
            m_largePicture->set_visible(1);
            m_smallPicture->set_visible(1);
            m_largePicture->setFrame(largeFrame);
            m_smallPicture->setFrame(smallFrame);
        } else {
            m_largePicture->set_visible(0);
            m_smallPicture->set_visible(0);
            m_largePictureX->set_visible(1);
            m_smallPictureX->set_visible(1);
            m_largePictureX->setFrame(largeFrame);
            m_smallPictureX->setFrame(smallFrame);
        }
    } else {
        m_largePicture->set_visible(0);
        m_smallPicture->set_visible(0);
        m_largePictureX->set_visible(0);
        m_smallPictureX->set_visible(0);
    }

    String text;
    {
        String baseName = GetBaseName(String(get_text(chapter + 0x4fbb)));
        String path("history\\%s.txt", baseName.cString());
        ignoreResult(text.loadFile(FilePath((StoragePoint)0x21, path)));
    }
    m_text->set_formatted_text(FormatHelpText(text.cString(), 0, false));
    m_title->set_visible(1);
    m_text->set_visible(1);
    m_chapter = chapter;

    const char *music = Civilization::getRandomMusic();
    if ((unsigned int)chapter <= 31)
        music = g_civilizations.Find((CivType)s_chapterCivilizations[chapter])->m_music;
    m_music = g_soundManager->createStreamingSound(
        ResourceName(FilePath((StoragePoint)0x13, String(music))), 1, 0);
    m_music.pointer->start();
}

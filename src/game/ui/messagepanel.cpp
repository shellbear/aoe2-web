// messagepanel.cpp: a panel of lines of messages (messagepanel.h).
//
// Original path: not known (provisional). The file lies at 0x663b20 to about
// 0x664d70; the functions are in address order.

#include "game/ui/messagepanel.h"

#include <stdlib.h>
#include <string.h>

#include "engine/core/timesystem.h"
#include "engine/sound/soundmanager.h"
#include "engine/ui/font.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/pathutils.h"
#include "engine/resource/resourcename.h"
#include "engine/strings/strings.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/textstyle.h"
#include "engine/render/palette.h"
#include "engine/render/shape.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "ucs2utf8.h"

// Defined here.

// The executable clears with an inline rep stos where this build's memset is
// a call: a byte loop.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x663b20
// 0.996: ColorPair's two bytes cleared one by
// one (lever ck) give the executable's constant stores. Left: the base's
// rectangle argument pushed one instruction earlier, layout only.
TMessagePanel::TMessagePanel(Panel *parent, const ui::Font *font, const char *name)
    : Panel(name, parent, parent->m_renderArea, PanelPosition(ui::Rect(0, 0, 0, 0))), m_messageKind(0), m_isShown(0),
      m_shownTime(0), m_messageDuration(10000), m_font(font), m_paletteColors(), m_horizontalAlignment(2), m_verticalAlignment(0), m_wordWrap(0),
      m_iconShape1(NULL), m_iconShape2(NULL), m_iconFrame1(0), m_iconFrame2(0), m_lines(NULL), m_groupPanel1(NULL), m_groupPanel2(NULL)
{
    m_text[0] = '\0';
    m_handleMouseInput = 0;
    set_visible(0);
}

// 0x663d10, 0x663df0 (deleting)
// (Its deleting destructor, 0x663df0, is the compiler's.)
TMessagePanel::~TMessagePanel()
{
    while (m_lines != NULL) {
        Line *line = m_lines;
        m_lines = line->m_next;
        free(line);
    }
}

// 0x663e20
// The message in its colours (the two palette numbers of show_message, a
// player's chat colour for the eight players' numbers, or show_line's
// colours; a black background for kind 2), outlined, in the panel less a
// border of one: centred for kind 1, to the right for kind 5, else placed by
// the layout (+0x35c 4 centred, 3 to the right; +0x360 4 in the middle, 1
// at the bottom; wrapped when +0x364 is set and it is too wide). Then
// show_line's two icons, right to left from the text's place.
// TODO(decomp): the place of the text is worked out for the icons only, and
// clamped at 0 twice (once inline, once by Max), as the executable does.
// 0.74: the calls, their arguments and the tests match; this build folds the
// executable's "0 either way" choices (x and y without an alignment) and
// copies the tail after the kinds 1 and 5 where the executable joins them
// (two attempts; the places of the text are the same).
// The clamps at 0 tested as the executable does (x >= 0 ? x : 0).
// The text's rectangle a named local (the
// executable's frame: context, style, rectangle, size), kind 5 leaving y at
// its 0 (a second `y = 0` let this build copy the tail for it) and `fits` an
// int: 0.778. Left: the frame's slots and registers, and the folded
// "0 either way" choices.
void TMessagePanel::draw()
{
    if (m_isShown == 0 || m_text[0] == '\0')
        return;
    ui::DrawContext context(m_renderArea);
    context.SetFont(m_font);
    ui::Color color;
    ui::Color background;
    if (m_usesPaletteColors != 0) {
        ref_ptr<Palette> *palette = find_palette();
        switch (m_paletteColors.m_first) {
        case 0x15:
            color = ColorPreset::Get(ColorPreset::Player1ChatText);
            break;
        case 0x25:
            color = ColorPreset::Get(ColorPreset::Player2ChatText);
            break;
        case 0xf1:
            color = ColorPreset::Get(ColorPreset::Player3ChatText);
            break;
        case 0xc:
            color = ColorPreset::Get(ColorPreset::Player4ChatText);
            break;
        case 0xfb:
            color = ColorPreset::Get(ColorPreset::Player5ChatText);
            break;
        case 0x75:
            color = ColorPreset::Get(ColorPreset::Player6ChatText);
            break;
        case 0x85:
            color = ColorPreset::Get(ColorPreset::Player7ChatText);
            break;
        case 0xaa:
            color = ColorPreset::Get(ColorPreset::Player8ChatText);
            break;
        default: {
            unsigned int colour = palette->pointer->m_colours.entries[m_paletteColors.m_first];
            color = ui::Color((unsigned char)(colour >> 16), (unsigned char)(colour >> 8), (unsigned char)colour);
            break;
        }
        }
        unsigned int colour = palette->pointer->m_colours.entries[m_paletteColors.m_second];
        background = ui::Color((unsigned char)(colour >> 16), (unsigned char)(colour >> 8), (unsigned char)colour);
    } else {
        color = m_color;
        background = m_backgroundColor;
    }
    if (m_messageKind == 2)
        background = ColorPreset::Get(ColorPreset::Black);

    int width = m_rect.width - 2;
    int height = m_rect.height - 2;
    ui::Position size(0, 0);
    ui::MeasureString(&context, m_text, strlen(m_text), &size);
    unsigned int flags;
    int x;
    int y = 0;
    int textWidth = size.x + 2;
    if (m_messageKind == 1) {
        flags = DT_SINGLELINE | DT_CENTER;
        x = ((m_rect.width - textWidth) >> 1) - 1;
    } else if (m_messageKind == 5) {
        flags = DT_SINGLELINE | DT_RIGHT;
        x = m_rect.width - textWidth - 1;
    } else {
        int textHeight;
        int fits;
        if (m_wordWrap == 0 || size.x <= width) {
            textWidth = size.x + 1;
            flags = DT_SINGLELINE;
            textHeight = size.y + 1;
            fits = 1;
        } else {
            textHeight = m_rect.height;
            flags = DT_WORDBREAK;
            textWidth = m_rect.width;
            fits = 0;
        }
        if (m_horizontalAlignment == 4) {
            flags |= DT_CENTER;
            x = fits ? ((m_rect.width - textWidth) >> 1) - 1 : 0;
        } else if (m_horizontalAlignment == 3) {
            flags |= DT_RIGHT;
            x = fits ? m_rect.width - textWidth - 1 : 0;
        } else {
            x = fits ? 0 : 0;
        }
        if (m_verticalAlignment == 4) {
            flags |= DT_VCENTER;
            y = fits ? ((m_rect.height - textHeight) >> 1) - 1 : 0;
        } else if (m_verticalAlignment == 1) {
            flags |= DT_BOTTOM;
            y = fits ? m_rect.height - textHeight - 1 : 0;
        } else {
            y = fits ? 0 : 0;
        }
    }
    int left = Max(x >= 0 ? x : 0, 0);
    int top = Max(y >= 0 ? y : 0, 0);
    ui::TextStyle style(color, background, ui::TextStyle::Outlined);
    ui::Rect area(m_rect.x + 1, m_rect.y + 1, width, height);
    style.DrawStringInRect(&context, m_text, strlen(m_text), area, flags);
    if (m_iconShape1 != NULL || m_iconShape2 != NULL) {
        if (m_iconShape1 != NULL) {
            SLPFrame *frame = &m_iconShape1->m_frames[m_iconFrame1];
            int frameWidth = frame->width;
            int frameY = frame->hotspotY + top;
            ShapeDrawOptions options;
            m_iconShape1->shape_draw(context.GetDrawArea(), m_rect.x - 4 + (frame->hotspotX - frameWidth) + left,
                                     frameY + 6 + m_rect.y, m_iconFrame1, NULL, &options);
            left = left - frameWidth - 4;
        }
        if (m_iconShape2 != NULL) {
            SLPFrame *frame = &m_iconShape2->m_frames[m_iconFrame2];
            int frameY = frame->hotspotY + top;
            ShapeDrawOptions options;
            m_iconShape2->shape_draw(context.GetDrawArea(), frame->hotspotX - frame->width + m_rect.x + left - 4,
                                     frameY + 6 + m_rect.y, m_iconFrame2, NULL, &options);
        }
    }
}

// 0x664510
DWORD TMessagePanel::next_message_time()
{
    if (m_lines != NULL)
        return m_lines->m_time;
    return 0;
}

// 0x664520
// A message shown for a while (m_isShown) without a sound goes when its time
// (m_messageDuration milliseconds from m_shownTime) is over, in the modes 1, 3 and 4;
// one with a sound goes when the sound stopped (asked once a second, and at
// once without a sound manager).
// 0.90: the executable jumps straight to the sound's part when the message
// has one, where this tests the sound a second time; the calls match.
int TMessagePanel::handle_update()
{
    if (m_visible && m_isShown != 0 && m_sound.pointer == NULL) {
        if ((m_messageKind == 1 || m_messageKind == 3 || m_messageKind == 4)
            && (int)(TimeSystem::GetMilliseconds() - m_shownTime) >= m_messageDuration)
            clear();
    }
    if (m_sound.pointer != NULL) {
        DWORD now = TimeSystem::GetMilliseconds();
        if (now - m_soundChecked >= 1000) {
            m_soundChecked = now;
            if (g_soundManager != NULL) {
                if (!m_sound.pointer->isPlaying())
                    m_sound = NULL;
                if (m_sound.pointer != NULL)
                    return 0;
            } else {
                m_sound = NULL;
            }
            show_next_of_group();
        }
    }
    return 0;
}

// 0x664600
void TMessagePanel::clear()
{
    if (m_isShown != 0) {
        m_isShown = 0;
        m_shownTime = 0;
        set_visible(0);
    }
    if (m_sound.pointer != NULL) {
        m_sound = NULL;
        show_next_of_group();
    }
}

// 0x664650
// Exact: kept when it is the same font, as the executable
// tests before it counts the new one.
void TMessagePanel::set_font(const ui::Font *font)
{
    if (m_font.pointer != font)
        m_font = font;
}

// 0x664690
void TMessagePanel::setLayout(int horizontalAlign, int verticalAlign, int wordWrap)
{
    m_horizontalAlignment = horizontalAlign;
    m_verticalAlignment = verticalAlign;
    m_wordWrap = wordWrap;
}

// 0x6646c0
// A line of the scores: a message as show_message's, in two colours (text
// and background) and with two icons (a shape and its frame each), shown
// again only when one of them changed.
void TMessagePanel::show_line(int kind, const char *text, ui::Color color, ui::Color background, const ui::Font *font,
                              TShape *shape1, int frame1, TShape *shape2, int frame2)
{
    if (m_isShown != 0 && m_messageKind == kind && strcmp(text, m_text) == 0
        && (font == NULL || font == m_font.pointer) && m_iconShape1 == shape1 && m_iconShape2 == shape2
        && m_iconFrame1 == frame1 && m_iconFrame2 == frame2 && color == m_color && background == m_backgroundColor)
        return;
    if (font != NULL)
        m_font = font;
    m_messageKind = kind;
    m_iconShape1 = shape1;
    m_iconShape2 = shape2;
    m_iconFrame1 = frame1;
    m_iconFrame2 = frame2;
    CopyText(m_text, text);
    m_isShown = 1;
    m_shownTime = TimeSystem::GetMilliseconds();
    m_color = color;
    m_backgroundColor = background;
    m_usesPaletteColors = 0;
    set_visible(1);
}

// 0x664840
// The scenario's sound is looked for as an .mp3, then as a .wav. A message
// that waits keeps its sound's name cut to 0x1f characters (CopyText<32>
// with the whole buffer as the count, 0x663a50) and sets the panel's font, not the line's: the
// line's stays 0 (TODO(decomp): kept as the executable does it).
void TMessagePanel::show_message(int kind, const char *text, unsigned char color1, unsigned char color2,
                                 const ui::Font *font, int duration, const char *soundName, int soundId)
{
    if (m_isShown != 0 && m_messageKind == kind && strcmp(text, m_text) == 0
        && (font == NULL || font == m_font.pointer))
        return;
    if (m_sound.pointer == NULL && (m_groupPanel1 == NULL || m_groupPanel1->m_sound.pointer == NULL)
        && (m_groupPanel2 == NULL || m_groupPanel2->m_sound.pointer == NULL)) {
        if (font != NULL)
            m_font = font;
        m_messageKind = kind;
        clearBytes(m_text, sizeof(m_text));
        CopyText(m_text, text, 0x1ff);
        m_isShown = 1;
        m_shownTime = TimeSystem::GetMilliseconds();
        if (duration > 0)
            m_messageDuration = duration;
        m_paletteColors.m_first = color1;
        m_paletteColors.m_second = color2;
        m_usesPaletteColors = 1;
        set_visible(1);
        if (soundId != -1)
            g_gameSoundEffectsManager->cueSound(soundId, 0, 0);
        if (soundName != NULL && g_soundManager != NULL) {
            String fileName(soundName);
            SetExtension(fileName, ".mp3");
            m_sound = g_soundManager->createStreamingSound(
                ResourceName(FilePath(StoragePoint::LOC_SCENARIO_SOUNDS, fileName)), 1, 0);
            if (m_sound.pointer == NULL) {
                SetExtension(fileName, ".wav");
                m_sound = g_soundManager->createStreamingSound(
                    ResourceName(FilePath(StoragePoint::LOC_SCENARIO_SOUNDS, fileName)), 1, 0);
            }
            if (m_sound.pointer != NULL) {
                m_sound.pointer->start();
                m_soundChecked = TimeSystem::GetMilliseconds();
            }
        }
        return;
    }
    Line *line = static_cast<Line *>(calloc(1, sizeof(Line)));
    if (line == NULL)
        return;
    line->m_time = TimeSystem::GetMilliseconds();
    line->m_kind = kind;
    CopyText(line->m_text, text, 0x1ff);
    CopyText(line->m_soundName, soundName, 0x20);
    line->m_soundId = soundId;
    line->m_duration = duration;
    m_font = font;
    line->m_color1 = color1;
    line->m_color2 = color2;
    line->m_next = NULL;
    if (m_lines != NULL) {
        Line *last = m_lines;
        while (last->m_next != NULL)
            last = last->m_next;
        last->m_next = line;
    } else {
        m_lines = line;
    }
}

// 0x664c90
void TMessagePanel::show_next_message()
{
    if (m_lines == NULL)
        return;
    clear();
    Line *line = m_lines;
    show_message(line->m_kind, line->m_text, line->m_color1, line->m_color2, line->m_font, line->m_duration,
                 line->m_soundName, line->m_soundId);
    line = m_lines;
    m_lines = line->m_next;
    free(line);
}

// 0x664d00
void TMessagePanel::show_next_of_group()
{
    DWORD earliest = 0;
    TMessagePanel *panel = NULL;
    if (m_lines != NULL) {
        DWORD time = next_message_time();
        if (time != 0) {
            earliest = time;
            panel = this;
        }
    }
    if (m_groupPanel1 != NULL) {
        DWORD time = m_groupPanel1->next_message_time();
        if (time != 0 && (earliest == 0 || time < earliest)) {
            panel = m_groupPanel1;
            earliest = time;
        }
    }
    TMessagePanel *other = m_groupPanel2;
    if (other != NULL) {
        DWORD time = other->next_message_time();
        if (time != 0 && (earliest == 0 || time < earliest))
            panel = other;
    }
    if (panel != NULL)
        panel->show_next_message();
}

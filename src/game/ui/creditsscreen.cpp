// creditsscreen.cpp: the credits screen (creditsscreen.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x6a7a40 to 0x6a8626, in front of the diplomacy dialog's: the
// screen's constructor (0x6a7a40), the text panel's constructor and
// destructor (0x6a7e10, 0x6a7ed0), both deleting destructors (0x6a7f20,
// 0x6a7fa0), then the slots and helpers in the order of the class's
// vtables.
//
// The compiler's destructors are claimed where they lie: the
// text panel's (0x6a7ed0, an empty one declared) and both deleting ones;
// the screen's is left implicit. CreditsScreen::close is folded with
// another file's `delete this` (0x5c79a0).

#include "game/ui/creditsscreen.h"

#include <vector>

#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/render/shape.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "game/game.h"
#include "keptoutofline.h"

// The AI's "true" fact (game/ai/taiscript.cpp), which the linker folded
// with whatever the screen waits on between two pictures: always 1.
int FUN_0043eb40();

// The address of a temporary: the executable passes temporaries' addresses
// (a copy of the screen's rectangle, default drawing options), which the
// compiler does not guard with a stack cookie as it does a local's.
template <class T>
static inline const T *addressOf(const T &value)
{
    return &value;
}

// A result let go without a look (its flag set in place).
static inline void ignoreResult(const Result &result)
{
    result.inspected = true;
}

// 0x6a7a40
// The text of "credits.txt" (the storage point 0xa), in the font 0x1f,
// 600 by 600 in the middle of the screen, a step of 2 pixels every 47
// milliseconds; the music when there is a sound manager.
CreditsScreen::CreditsScreen() : ScreenPanel("Credits Screen"), m_music()
{
    m_text = NULL;
    unk_0x280 = 1;
    m_frame = 0;
    m_stateTime = 0;
    m_changeTime = 0;
    m_state = 1;
    unk_0x298 = 1;
    m_done = 0;
    setup("xcredits", 0xc3a8, 0);
    set_design_size(ui::Position(0x556, 0x300));
    String text;
    ignoreResult(text.loadFile(FilePath((StoragePoint)0xa, String("credits.txt"))));
    const ui::Font *font = g_fontManager->GetFont(0x1f);
    m_text = new TScrollTextPanel(this, m_renderArea,
                                  ui::Rect(m_rect.width / 2 - 300, m_rect.height / 2 - 300, 600, 600), 0x2f, 2,
                                  font, text.cString());
    if (g_soundManager != NULL)
        m_music = g_soundManager->createStreamingSound(
            ResourceName(FilePath((StoragePoint)0x15, String("xcredits.mp3"))), 0, 0);
}

// 0x6a7e10
TScrollTextPanel::TScrollTextPanel(Panel *parent, TDrawArea *area, const ui::Rect &rect, int interval, int step,
                                   const ui::Font *font, const char *text)
    : TextPanel(parent, rect)
{
    m_interval = interval;
    m_scroll = 0;
    m_lastStep = 0;
    m_step = step;
    m_done = 0;
    m_lastLineShown = 0;
    set_font(font);
    set_alignment(0, 1, 0);
    set_word_wrap(true);
    setText(text);
}

// 0x6a7ed0, 0x6a7fa0 (deleting)
TScrollTextPanel::~TScrollTextPanel()
{
}

// 0x6a7f20 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable's deleting one releases the music and calls the screen's
// with no virtual table store of its own (lever ec).
KEPT_OUT_OF_LINE_CALLED(CreditsScreen::~CreditsScreen);

// 0x6a7fd0
int CreditsScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL && from == m_text && action == 1) {
        m_done = action;
        return action;
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6a8010
void CreditsScreen::draw()
{
    if (m_state == 4 &&
        (g_game->draw_system->m_screenMode == 2 || g_game->draw_system->m_drawType == 3)) {
        m_renderArea->ClearIndex(addressOf(ui::Rect(m_rect)), 0);
        return;
    }
    ScreenPanel::draw();
}

// 0x6a8080
void TScrollTextPanel::draw()
{
    ui::DrawContext context(m_renderArea);
    context.SetClip(get_rect());
    context.SetFont(ref_ptr<const ui::Font>(m_fonts.m_fonts[0]));
    int unused;
    for (short i = 0; i < (int)m_lines.size(); i++)
        drawLine(&context, i, i, &m_styles, &unused);
}

// 0x6a81b0
void CreditsScreen::draw_background(ui::DrawContext &context)
{
    if (m_renderArea->Lock("scr_cred::draw_background") == NULL)
        return;
    m_backgroundPicture.pointer->shape_draw(m_renderArea, m_rect.x, m_rect.y, m_frame, NULL,
                                            addressOf(ShapeDrawOptions()));
    m_renderArea->Unlock("scr_cred::draw_background");
}

// 0x6a8250
// The line's rectangle moved down by the panel's height less the scroll;
// twelve seconds after the last line came into view, the text is done.
void TScrollTextPanel::drawLine(ui::DrawContext *context, int unused, short line,
                                const std::array<ui::TextStyle, 3> *styles, int *unused2)
{
    ui::Rect rect = get_line_rect(line);
    rect.y += m_rect.height - m_scroll;
    if (m_lastLineShown != 0 && TimeSystem::GetMilliseconds() - m_lastLineTime > 12000)
        m_done = 1;
    if (rect.y + m_fonts.m_fonts[0].pointer->m_height > m_rect.height - 1 + m_rect.y || rect.y < m_rect.y)
        return;
    if (get_line_text(line, 0) == NULL)
        return;
    if (line == (int)m_lines.size() - 1 && m_lastLineShown == 0) {
        m_lastLineShown = 1;
        m_lastLineTime = TimeSystem::GetMilliseconds();
    }
    get_line(line)->draw(context, m_fonts, m_columns, false, m_background.pointer, 0, m_styles, rect);
}

// 0x6a8370
int CreditsScreen::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    close();
    return 1;
}

// 0x6a8380
// A picture is shown ten seconds (state 1); then, with the draw system's
// screen mode 2 or kind 3, the screen waits (state 2) and clears its area
// (state 4) before the next picture, else it changes at once (state 4):
// the next frame of the background (the first after the last), drawn, and
// with the mode 2 or kind 3 a wait again (state 5).
int CreditsScreen::handle_update()
{
    if (m_state == 1) {
        unsigned int now = TimeSystem::GetMilliseconds();
        if (m_stateTime == 0) {
            m_stateTime = now;
        } else if (now - m_stateTime >= 10000) {
            if (g_game->draw_system->m_screenMode == 2 || g_game->draw_system->m_drawType == 3) {
                m_state = 2;
                unk_0x294 = 0;
                unk_0x296 = 0;
            } else {
                m_state = 4;
            }
        }
    } else if (m_state == 2) {
        if (FUN_0043eb40()) {
            m_state = 4;
            m_changeTime = 0;
            handle_paint();
        }
    } else if (m_state == 4) {
        unsigned int now = TimeSystem::GetMilliseconds();
        if (m_changeTime == 0) {
            m_changeTime = now;
        } else {
            m_frame++;
            m_state = 5;
            if (m_frame >= m_backgroundPicture.pointer->m_frameCount)
                m_frame = 0;
            handle_paint();
            if (g_game->draw_system->m_screenMode != 2 && g_game->draw_system->m_drawType != 3) {
                m_state = 1;
                m_stateTime = TimeSystem::GetMilliseconds();
            }
        }
    } else if (m_state == 5) {
        if (FUN_0043eb40()) {
            m_state = 1;
            m_stateTime = TimeSystem::GetMilliseconds();
        }
    }
    if (m_music.pointer != NULL && !m_music.pointer->isPlaying())
        m_music.pointer->start();
    if (m_done == 0 && m_text->m_done == 0)
        return StyledPanel::handle_update();
    close();
    return 1;
}

// 0x6a8500
int TScrollTextPanel::handle_update()
{
    unsigned int last = m_lastStep;
    unsigned int now = TimeSystem::GetMilliseconds();
    if (last != 0) {
        if (now - m_lastStep < m_interval)
            return 0;
        m_scroll += m_step;
    }
    m_lastStep = now;
    if (m_done != 0 && m_parent != NULL)
        m_parent->action(this, 1, 0, 0);
    return Panel::handle_update();
}

// 0x6a8570
int CreditsScreen::key_down_action(int key, short count, int alt, int control, int shift)
{
    if (key != 0xd && key != 0x1b)
        return 0;
    close();
    return 1;
}

// 0x6a85a0
void TScrollTextPanel::setText(const char *text)
{
    TextPanel::set_text(text, std::vector<TextFontChange>());
    m_lastStep = 0;
    m_scroll = 0;
    m_done = 0;
}

void CreditsScreen::close()
{
    delete this;
}

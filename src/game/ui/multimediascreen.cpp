// multimediascreen.cpp: see multimediascreen.h.
//
// 0x6f28a0 is the item's destructor the compiler kept out of line for
// unwinding; 0x6f2aa0 its test of a text; 0x6f2b40 and 0x6f2b50 the members of
// the std::function of the lambda in playInnerShows. Screens have the 0.90 bar.

#include "game/ui/multimediascreen.h"

#include <ctype.h>
#include <windows.h>

#include <vector>

#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/stringlist.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/textdrawable.h"
#include "game/campaign/multimediashow.h"
#include "game/game.h"

// 0x6f2aa0
static bool hasText(const char *text)
{
    if (text == NULL)
        return false;
    return *text != 0;
}

// 0x6f2380
MultiMediaItem::MultiMediaItem() : m_sound()
{
    reset();
}

// 0x6f2400
// Below the bar: the frame's slots differ, and the executable stores 0 in
// the two bytes at 0xada165 (the default ShapeDrawOptions' second and third,
// set again where the compiler expands its constructor; as in
// createNumberedMultiMediaShow, 0x550ed0) after the fade's numbers, which
// is left out. Every call and store of the screen's own is in order.
// Quirk kept: the pictures are read with the name and the number of the script
// (+0x8), not those of the show's ".slp" (+0x20, which nothing reads).
MultiMediaScreen::MultiMediaScreen(const ref_ptr<MultiMediaShow> &show, const std::function<void()> &onDone)
    : ScreenPanel(static_cast<const char *>(NULL)), m_show(show), m_onDone(onDone), m_pointerHider(true)
{
    resetMembers();
    m_fadeTime = 500;
    unk_0x2bc = 2;
    setup(m_show.pointer->m_panel.m_fileName.cString(), 0, (int)m_show.pointer->m_panel.m_storagePoint);
    m_renderArea->LoadShadowTables(m_show.pointer->m_blend.m_fileName.cString(), (int)m_show.pointer->m_blend.m_storagePoint);
    if (show.pointer->m_palette.m_fileName.Length() != 0)
        load_palette(ResourceName(show.pointer->m_palette));
    FilePath background(show.pointer->m_background);
    set_background(background.getFileName().cString(), 0, (int)background.m_storagePoint);
    ui::Position designSize(0x320, 0x258);
    set_design_size(designSize);
    set_margins(true, 0xab, 0, 0xab, 0);
    readScript();
    ResourceName script(m_show.pointer->m_script);
    m_pictures = TShape::Load(script.m_filePath.m_fileName.cString(), script.m_resourceId, script.m_filePath.m_storagePoint);
    if (show.pointer->m_blend.m_fileName.Length() != 0)
        m_renderArea->LoadShadowTables(show.pointer->m_blend.m_fileName.cString(), (int)show.pointer->m_blend.m_storagePoint);
    if (m_fadeTime > 1) {
        m_backgroundArea = new TDrawArea("scr_mm-bb", true);
        m_backgroundArea->Init(g_game->draw_system, m_rect.width, m_rect.height, 1, 0);
        if (m_backgroundPicture.pointer != NULL && m_backgroundArea->Lock("scr_mm") != NULL) {
            ShapeDrawOptions options;
            m_backgroundPicture.pointer->shape_draw(m_backgroundArea, 0, 0, 0, NULL, &options);
            m_backgroundArea->Unlock("scr_mm");
        }
        m_fadeArea1 = new TDrawArea("scr_mm-pb", true);
        m_fadeArea1->Init(g_game->draw_system, m_rect.width, m_rect.height, 1, 0);
        m_backgroundArea->Copy(m_fadeArea1, 0, 0, NULL, true);
        m_fadeArea2 = new TDrawArea("scr_mm-pb", true);
        m_fadeArea2->Init(g_game->draw_system, m_rect.width, m_rect.height, 1, 0);
    }
    m_firstUpdate = true;
}

// 0x6f2900
MultiMediaScreen::~MultiMediaScreen()
{
    if (m_pictures != NULL) {
        delete m_pictures;
        m_pictures = NULL;
    }
    if (m_fadeArea2 != NULL) {
        delete m_fadeArea2;
        m_fadeArea2 = NULL;
    }
    if (m_fadeArea1 != NULL) {
        delete m_fadeArea1;
        m_fadeArea1 = NULL;
    }
    if (m_backgroundArea != NULL) {
        delete m_backgroundArea;
        m_backgroundArea = NULL;
    }
    clearItems();
}

// 0x6f2ac0
void MultiMediaItem::reset()
{
    m_id = 0;
    m_kind = 0;
    m_state = 0;
    m_x = 0;
    m_y = 0;
    m_width = 0;
    m_height = 0;
    m_start = 0;
    m_duration = 0;
    m_style = 0;
    m_text = "";
    m_color = ui::Color();
    m_percent = 0;
    m_time = 0;
}

// 0x6f2b60
// 0.927: the first node's allocation differs (the executable tests the new
// node for null and clears two of its words inside the test, as a
// constructor would; the later nodes' are plain); calls, stores and tests
// are the executable's in order.
void MultiMediaScreen::addItem(const MultiMediaItem &item)
{
    if (m_items == NULL) {
        m_items = new MultiMediaItemNode;
        m_items->m_item = NULL;
        m_items->m_next = NULL;
        m_items->m_previous = NULL;
        m_items->m_item = new MultiMediaItem();
        if (m_items->m_item == NULL)
            return;
        m_items->m_item->m_id = item.m_id;
        m_items->m_item->m_kind = item.m_kind;
        m_items->m_item->m_state = item.m_state;
        m_items->m_item->m_x = item.m_x;
        m_items->m_item->m_y = item.m_y;
        m_items->m_item->m_width = item.m_width;
        m_items->m_item->m_height = item.m_height;
        m_items->m_item->m_start = item.m_start;
        m_items->m_item->m_duration = item.m_duration;
        m_items->m_item->m_style = item.m_style;
        m_items->m_item->m_color = item.m_color;
        m_items->m_item->m_percent = 0;
        m_items->m_item->m_time = 0;
        int kind = m_items->m_item->m_kind;
        if (kind == MULTIMEDIA_TEXT || kind == MULTIMEDIA_SOUND || kind == MULTIMEDIA_SHOW) {
            m_items->m_item->m_text = item.m_text;
            if (item.m_text.Length() != 0) {
                char first = item.m_text.cString()[0];
                if (isdigit(first < 0 ? -1 : first)) {
                    int number = item.m_text.ToInt(-2);
                    if (number != -2) {
                        const char *text = get_text(number);
                        if (hasText(text))
                            m_items->m_item->m_text.Assign(text);
                    }
                }
            }
        } else if (kind == MULTIMEDIA_WINDOW) {
            m_mode = 0;
            m_length = item.m_duration;
        }
        return;
    }
    MultiMediaItemNode *last;
    MultiMediaItemNode *node = m_items;
    do {
        last = node;
        node = node->m_next;
    } while (node != NULL);
    node = new MultiMediaItemNode;
    node->m_previous = NULL;
    node->m_next = NULL;
    node->m_item = NULL;
    node->m_item = new MultiMediaItem();
    if (node->m_item != NULL) {
        node->m_item->m_id = item.m_id;
        node->m_item->m_kind = item.m_kind;
        node->m_item->m_state = item.m_state;
        node->m_item->m_x = item.m_x;
        node->m_item->m_y = item.m_y;
        node->m_item->m_width = item.m_width;
        node->m_item->m_height = item.m_height;
        node->m_item->m_start = item.m_start;
        node->m_item->m_duration = item.m_duration;
        node->m_item->m_style = item.m_style;
        node->m_item->m_color = item.m_color;
        node->m_item->m_percent = 0;
        node->m_item->m_time = 0;
        int kind = node->m_item->m_kind;
        if (kind == MULTIMEDIA_TEXT || kind == MULTIMEDIA_SOUND || kind == MULTIMEDIA_SHOW) {
            node->m_item->m_text = item.m_text;
            if (item.m_text.Length() != 0 && isdigit(static_cast<unsigned char>(item.m_text.cString()[0]))) {
                int number = item.m_text.ToInt(-2);
                if (number != -2) {
                    const char *text = get_text(number);
                    if (hasText(text))
                        node->m_item->m_text.Assign(text);
                }
            }
        } else {
            if (kind == MULTIMEDIA_WINDOW) {
                m_mode = 0;
                m_length = item.m_duration;
            }
            node->m_item->m_text = "";
        }
    }
    node->m_previous = last;
    last->m_next = node;
}

// 0x6f2f60
void MultiMediaScreen::finish()
{
    std::function<void()> onDone(m_onDone);
    delete this;
    onDone();
}

// 0x6f3020
// From the last line back to the first; a sound still playing fades out.
void MultiMediaScreen::clearItems()
{
    MultiMediaItemNode *head = m_items;
    if (head == NULL)
        return;
    MultiMediaItemNode *node = head;
    while (node->m_next != NULL)
        node = node->m_next;
    while (node != m_items) {
        MultiMediaItem *item = node->m_item;
        MultiMediaItemNode *previous = node->m_previous;
        if (item != NULL) {
            if (item->m_kind == MULTIMEDIA_SOUND && item->m_state == MULTIMEDIA_SHOWN && g_game != NULL &&
                g_soundManager != NULL && item->m_sound.pointer != NULL) {
                item->m_sound.pointer->fadeOut();
                node->m_item->m_sound = NULL;
                item = node->m_item;
            }
            delete item;
        }
        operator delete(node, sizeof(MultiMediaItemNode));
        node = previous;
    }
    if (m_items != NULL) {
        delete m_items->m_item;
        operator delete(m_items, sizeof(MultiMediaItemNode));
    }
}

// 0x6f3180
void MultiMediaScreen::draw()
{
    ScreenPanel::draw();
    drawItems();
}

// 0x6f3190
// Same 0.78: the executable expands the item's constructor (with a memset) and
// the comparisons with the kinds' names; the words read, their order, the
// tests and the stores are its own. Not run: no script exists in this copy of
// the game's data. Not fixed: the executable compares the kinds' names
// without regard to case (length, then _strnicoll 0x8e0802: EqualsNoCase),
// where this source's `==` is case-sensitive (callscan.py's
// pairs; out of scope, left: EqualsNoCase gives 0.842).
int MultiMediaScreen::parseScript(const StringList &lines)
{
    MultiMediaItem item;
    item.reset();
    StringList words;
    unsigned int index = 0;
    while (index < lines.m_Strings.size()) {
        String line = lines.get(index)->Trimmed();
        index++;
        if (line.Length() == 0)
            continue;
        words.ExtractWords(line, false, true);
        if (words.m_Strings.size() < 13)
            continue;
        int id = words.get(0)->ToInt(-1);
        if (id < 0)
            continue;
        item.reset();
        item.m_id = id;
        String kind(*words.get(1));
        if (kind == "TEXT")
            item.m_kind = MULTIMEDIA_TEXT;
        else if (kind == "PICT")
            item.m_kind = MULTIMEDIA_PICTURE;
        else if (kind == "SND")
            item.m_kind = MULTIMEDIA_SOUND;
        else if (kind == "WND")
            item.m_kind = MULTIMEDIA_WINDOW;
        else if (kind == "MULT")
            item.m_kind = MULTIMEDIA_SHOW;
        int x = words.get(2)->ToInt(-9999);
        item.m_x = x;
        int y = words.get(3)->ToInt(-9999);
        item.m_y = y;
        item.m_width = words.get(4)->ToInt(-9999);
        item.m_height = words.get(5)->ToInt(-9999);
        item.m_start = words.get(6)->ToInt(-9999);
        item.m_duration = words.get(7)->ToInt(-9999);
        item.m_style = words.get(8)->ToInt(-9999);
        item.m_text = *words.get(9);
        int red = words.get(10)->ToInt(-9999);
        int green = words.get(11)->ToInt(-9999);
        int blue = words.get(12)->ToInt(-9999);
        if (item.m_kind == MULTIMEDIA_NONE || x == -9999 || y == -9999 || item.m_width == -9999 ||
            item.m_height == -9999 || static_cast<int>(item.m_start) == -9999 ||
            static_cast<int>(item.m_duration) == -9999 || item.m_style == -9999 || red == -9999 || green == -9999 ||
            blue == -9999)
            continue;
        item.m_color = ui::Color(static_cast<unsigned char>(red), static_cast<unsigned char>(green),
                                 static_cast<unsigned char>(blue));
        item.m_state = MULTIMEDIA_WAITING;
        if (item.m_width - 1 + x > 0x320)
            item.m_width = 0x320 - x;
        if (item.m_height - 1 + y > 0x258)
            item.m_height = 0x258 - y;
        if (m_fadeTime > 1 && (item.m_kind == MULTIMEDIA_TEXT || item.m_kind == MULTIMEDIA_PICTURE))
            item.m_duration += -100 - m_fadeTime;
        ui::Position scaled = scale_position(ui::Position(x, y));
        item.m_x = scaled.x;
        item.m_y = scaled.y;
        item.m_width = static_cast<int>(get_x_scale() * static_cast<float>(item.m_width));
        item.m_height = static_cast<int>(get_y_scale() * static_cast<float>(item.m_height));
        if (item.m_color == g_uiColors[ColorPreset::Black])
            item.m_color = m_textColor;
        addItem(item);
    }
    return 0;
}

// 0x6f3800
int MultiMediaScreen::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    finish();
    return 1;
}

// 0x6f3810
int MultiMediaScreen::handle_paint()
{
    return ScreenPanel::handle_paint();
}

// 0x6f3820
int MultiMediaScreen::handle_update()
{
    if (m_firstUpdate) {
        if (!m_innerPlayed)
            playInnerShows();
        if (m_innerScreen != NULL) {
            m_innerPlayed = true;
            return 0;
        }
        m_firstUpdate = false;
        startClock();
        m_firstUpdate = false;
    }
    if (!advanceClock())
        return 0;
    updateItems();
    if (m_mode == 1 && m_sound.pointer != NULL && !m_sound.pointer->isPlaying()) {
        finish();
        return 0;
    }
    return ScreenPanel::handle_update();
}

// 0x6f38b0
void MultiMediaScreen::resetMembers()
{
    m_backgroundArea = NULL;
    m_fadeArea1 = NULL;
    m_fadeArea2 = NULL;
    m_innerScreen = NULL;
    m_innerPlayed = false;
    m_pictures = NULL;
    m_clockStart = 0;
    m_elapsed = 0;
    m_items = NULL;
    m_mode = 1;
    m_length = 5000;
    m_paused = false;
    unk_0x2a8[0] = -1;
    unk_0x2a8[1] = -1;
    unk_0x2a8[2] = -1;
    unk_0x2a8[3] = -1;
}

// 0x6f3950
int MultiMediaScreen::readScript()
{
    StringList lines;
    std::vector<unsigned char> text;
    if (!m_show.pointer->m_script.loadText(&text))
        return 0;
    lines.SetLines(reinterpret_cast<const char *>(text.data()));
    parseScript(lines);
    return 1;
}

// 0x6f3af0
int MultiMediaScreen::key_down_action(int key, short count, int alt, int control, int shift)
{
    if (key == VK_ESCAPE || key == VK_SPACE) {
        finish();
    } else if (alt == 0) {
        m_paused = !m_paused;
    }
    return 0;
}

// 0x6f3b30, 0x44a090 (lambda)
// Quirk kept: nothing clears m_innerScreen when the inner show ends, so a show
// with a MULT line never gets on with its own lines.
void MultiMediaScreen::playInnerShows()
{
    for (MultiMediaItemNode *node = m_items; node != NULL; node = node->m_next) {
        MultiMediaItem *item = node->m_item;
        if (item != NULL && item->m_kind == MULTIMEDIA_SHOW && item->m_text.Length() != 0) {
            if (m_innerScreen != NULL) {
                delete m_innerScreen;
                m_innerScreen = NULL;
            }
            m_innerScreen = new MultiMediaScreen(
                ref_ptr<MultiMediaShow>(createNamedMultiMediaShow(node->m_item->m_text).pointer), []() {});
            g_screenStack->push(m_innerScreen);
        }
    }
}

// 0x6f3d10
// Below the bar by its frame: the executable's draw context lies in a
// larger frame (0x160 bytes, the context at -0xe8) and is not cleared
// first, and it keeps a flag byte set to 1 that nothing reads; the calls,
// texts and stores are the executable's in order (two attempts).
void MultiMediaScreen::drawItems()
{
    if (m_items == NULL)
        return;
    for (MultiMediaItemNode *node = m_items; node != NULL; node = node->m_next) {
        MultiMediaItem *item = node->m_item;
        if (item == NULL || item->m_kind != MULTIMEDIA_PICTURE)
            continue;
        int state = item->m_state;
        if (state == MULTIMEDIA_SHOWN || state == MULTIMEDIA_APPEARING) {
            if (m_pictures != NULL && m_renderArea->Lock("scr_multim::pe") != NULL) {
                ShapeDrawOptions options;
                m_pictures->shape_draw(m_renderArea, item->m_x, item->m_y, item->m_style, NULL, &options);
                m_renderArea->Unlock("scr_multim::pe");
            }
            item->m_state = MULTIMEDIA_SHOWN;
        } else if (state == MULTIMEDIA_VANISHING) {
            item->m_state = MULTIMEDIA_DONE;
        }
    }
    for (MultiMediaItemNode *node = m_items; node != NULL; node = node->m_next) {
        MultiMediaItem *item = node->m_item;
        if (item == NULL || item->m_kind != MULTIMEDIA_TEXT)
            continue;
        int state = item->m_state;
        if (state == MULTIMEDIA_SHOWN || state == MULTIMEDIA_APPEARING) {
            if (m_renderArea->AcquireDC("scr_multim::pe") != NULL) {
                SetBkMode(m_renderArea->m_dc, TRANSPARENT);
                SetTextColor(m_renderArea->m_dc, item->m_color.ToColorRef());
                int font;
                switch (item->m_style) {
                case 1:
                    font = 0x10;
                    break;
                case 2:
                    font = 0x14;
                    break;
                case 3:
                    font = 0x15;
                    break;
                case 4:
                    font = 0x17;
                    break;
                default:
                    font = 0xf;
                    break;
                }
                HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, g_fontManager->GetFont(font)->m_font);
                ui::Rect rect(item->m_x, item->m_y, item->m_width, item->m_height);
                ui::DrawContext context(m_renderArea);
                ui::DrawStringInRect(&context, item->m_text.cString(), item->m_text.Length(), rect, DT_WORDBREAK);
                SelectObject(m_renderArea->m_dc, oldFont);
                m_renderArea->ReleaseDC("scr_multim::pe");
            }
            item->m_state = MULTIMEDIA_SHOWN;
        } else if (state == MULTIMEDIA_VANISHING) {
            item->m_state = MULTIMEDIA_DONE;
        }
    }
}

// 0x6f3f80
void MultiMediaScreen::startClock()
{
    m_clockStart = TimeSystem::GetMilliseconds();
}

// 0x6f3f90
// Below the bar: the executable lets go of a finished sound by an
// out-of-line assignment of null to the counted pointer (0x46dd50, the
// instance of an operator=(nullptr_t) that refcounted.h does not have:
// added, it would make every `= NULL` there ambiguous), and keeps the
// cached registers and the switch's order differently; the tests, the
// sound's calls and the stores are in order.
void MultiMediaScreen::updateItems()
{
    for (MultiMediaItemNode *node = m_items; node != NULL; node = node->m_next) {
        MultiMediaItem *item = node->m_item;
        if (item == NULL)
            continue;
        if (item->m_start <= m_elapsed && item->m_state == MULTIMEDIA_WAITING) {
            switch (item->m_kind) {
            case MULTIMEDIA_TEXT:
                item->m_state = MULTIMEDIA_APPEARING;
                node->m_item->m_percent = 0;
                break;
            case MULTIMEDIA_PICTURE:
                item->m_percent = 0;
                node->m_item->m_state = MULTIMEDIA_APPEARING;
                break;
            case MULTIMEDIA_SOUND:
                if (g_soundManager != NULL) {
                    ref_ptr<Sound> sound = g_soundManager->createStreamingSound(
                        ResourceName(FilePath(StoragePoint::LOC_CAMPAIGN_SOUND, item->m_text)), 2, 0);
                    if (sound.pointer != NULL) {
                        node->m_item->m_state = MULTIMEDIA_SHOWN;
                        node->m_item->m_sound = sound;
                        sound.pointer->setFade(0.0, 0.0);
                        sound.pointer->start();
                        node->m_item->m_time = TimeSystem::GetMilliseconds();
                    } else {
                        node->m_item->m_state = MULTIMEDIA_DONE;
                    }
                } else {
                    item->m_state = MULTIMEDIA_DONE;
                }
                break;
            default:
                item->m_state = MULTIMEDIA_SHOWN;
                break;
            }
        }
        item = node->m_item;
        if (item->m_kind == MULTIMEDIA_SOUND) {
            if (m_paused) {
                if (item->m_state == MULTIMEDIA_SHOWN && g_soundManager != NULL && item->m_sound.pointer != NULL &&
                    item->m_sound.pointer->isPlaying()) {
                    node->m_item->m_sound.pointer->fadeOut();
                    node->m_item->m_state = MULTIMEDIA_PAUSED;
                }
            } else if (item->m_state == MULTIMEDIA_PAUSED) {
                if (g_soundManager != NULL && item->m_sound.pointer != NULL) {
                    item->m_sound.pointer->start();
                    node->m_item->m_state = MULTIMEDIA_SHOWN;
                }
            } else if (item->m_state == MULTIMEDIA_SHOWN) {
                unsigned int now = TimeSystem::GetMilliseconds();
                if (now - node->m_item->m_time >= 1000) {
                    if (g_soundManager != NULL && node->m_item->m_sound.pointer != NULL &&
                        !node->m_item->m_sound.pointer->isPlaying()) {
                        node->m_item->m_state = MULTIMEDIA_DONE;
                        node->m_item->m_sound = NULL;
                    }
                    node->m_item->m_time = now;
                }
            }
        }
        item = node->m_item;
        unsigned int end = item->m_duration + item->m_start;
        if (end <= m_elapsed && (item->m_state == MULTIMEDIA_SHOWN || item->m_state == MULTIMEDIA_APPEARING)) {
            switch (item->m_kind) {
            case MULTIMEDIA_TEXT:
            case MULTIMEDIA_PICTURE:
                item->m_state = MULTIMEDIA_VANISHING;
                node->m_item->m_percent = 100;
                break;
            case MULTIMEDIA_SOUND:
                break;
            default:
                item->m_state = MULTIMEDIA_DONE;
                break;
            }
        }
        item = node->m_item;
        if (item->m_state == MULTIMEDIA_APPEARING && item->m_percent > 0) {
            int percent = static_cast<int>(m_elapsed - item->m_start) * 10 / m_fadeTime * 10 + 1;
            if (percent != item->m_percent)
                item->m_percent = percent;
            item = node->m_item;
        }
        if (item->m_state == MULTIMEDIA_VANISHING && item->m_percent < 100) {
            int past = static_cast<int>(m_elapsed - end);
            int percent = past < m_fadeTime ? 99 - past * 10 / m_fadeTime * 10 : 0;
            if (percent != item->m_percent)
                item->m_percent = percent;
        }
    }
}

// 0x6f4350
bool MultiMediaScreen::advanceClock()
{
    bool paused = m_paused;
    unsigned int now = TimeSystem::GetMilliseconds();
    unsigned int elapsed;
    if (paused) {
        elapsed = m_elapsed;
        m_clockStart = now - elapsed;
    } else {
        elapsed = now - m_clockStart;
        m_elapsed = elapsed;
    }
    if (m_mode == 0 && elapsed > m_length) {
        finish();
        return false;
    }
    return true;
}

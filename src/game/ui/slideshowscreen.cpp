// slideshowscreen.cpp: the screen of a campaign's slide show
// (slideshowscreen.h). In the unit but the compiler's: SlideShow's copy
// constructor and destructor kept out of line (0x700230, 0x700a70), the
// deleting destructor (0x700b60), the screen stack's count and the slides'
// vector's allocation (0x700c70, 0x700cb0, 0x700cc0) and the lambdas'
// std::function members (0x700d70 to 0x700e50). Screens have the 0.90 bar.

#include "game/ui/slideshowscreen.h"

#include <float.h>
#include <stdlib.h>

#include <array>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/fileserver.h"
#include "engine/localization/localizationmanager.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/soundmanager.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/drawablepanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/labelpanel.h"
#include "engine/ui/looks.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/uicolor.h"
#include "game/sound/gamesoundeffectsmanager.h"

// A localized string's text, as the screen expands it.
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *key;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        key = DAT_00ada368;
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        key = text.m_keyOrText.cString();
    }
    const char *found = g_localization->GetString(key);
    return found != NULL ? found : "";
}

// A rectangle that is not all zeros.
static inline bool isSet(const ui::Rect &rect)
{
    return rect.x != 0 || rect.y != 0 || rect.width != 0 || rect.height != 0;
}

// 0x700530, 0x700e10 (lambda), 0x700e00 (lambda), 0x700df0 (lambda)
// (Back's lambda is folded with another file's at 0x6a5390.)
// The background and the picture fill the screen until a slide places
// them; the text's label is multiline. Back closes the screen, Previous,
// Next and Skip go a slide back, on, and to the end; Skip shows only for
// more than one slide. Quirk kept: Skip's sound is set twice.
SlideShowScreen::SlideShowScreen(const SlideShow &show, const std::function<void()> &onDone,
                                 std::shared_ptr<void> keep)
    : ScreenPanel(static_cast<const char *>(NULL)),
      m_onDone(onDone),
      m_show(show),
      m_slide(0),
      m_keep(keep),
      m_ambientSound(),
      m_sound(),
      m_nextTime(0.0)
{
    m_background = new DrawablePanel(this, m_rect, ui::g_nullDrawable);
    m_detail = new DrawablePanel(this, m_rect, ui::g_nullDrawable);
    m_text = new LabelPanel(this, m_show.unk_0xc8);
    m_text->m_style.m_multiline = true;
    ref_ptr<SoundTrigger> sound = g_gameSoundEffectsManager->GetSound(0);
    m_backButton = createButton(m_show.m_backButtonRect, m_backText, [this]() { delete this; });
    m_backButton->set_visible(1);
    m_backButton->m_hotKey = VK_ESCAPE;
    m_backButton->m_hotKeyShift = 0;
    m_backButton->m_hotKeyControl = 0;
    m_backButton->m_hotKeyAlt = 0;
    m_backButton->set_sound(sound);
    m_previousButton =
        createButton(m_show.m_previousButtonRect, m_show.m_previousButtonTextKey, [this]() { previousSlide(); });
    m_previousButton->set_sound(sound);
    m_nextButton = createButton(m_show.m_nextButtonRect, m_show.m_nextButtonTextKey, [this]() { nextSlide(); });
    m_nextButton->set_sound(sound);
    m_skipButton = createButton(m_show.m_skipButtonRect, m_show.m_skipButtonTextKey, [this]() { close(); });
    m_skipButton->set_sound(g_gameSoundEffectsManager->GetSound(0));
    m_skipButton->set_visible(1 < m_show.m_slides.size());
    m_skipButton->set_sound(sound);
    if (m_show.m_slides.size() == 0)
        close();
    else
        showSlide();
}

// 0x700e60
void SlideShowScreen::close()
{
    std::function<void()> onDone = m_onDone;
    delete this;
    onDone();
}

// 0x700f20
// 0.856: the executable makes the six colours in temporaries and copies
// them into the array (movups), where this build makes them in place; the
// calls and their arguments are the same.
ButtonPanel *SlideShowScreen::createButton(const ui::Rect &rect, const LocalizedString &text,
                                           std::function<void()> onClick)
{
    std::array<ui::Color, 6> bevelColors = {{ui::Color(0xe2c3aa, false), ui::Color(0xc4aa92, false),
                                             ui::Color(0xac9073, false), ui::Color(0xac9073, false),
                                             ui::Color(0xa78766, false), ui::Color(0x886c4f, false)}};
    ButtonLook style;
    style.SetBorders(FUN_00470b00(1, bevelColors, 1, 2));
    style.SetBackground(new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
    ButtonPanel *button = new ButtonPanel(this, rect, style, ref_ptr<SoundTrigger>(), -1);
    button->SetTextInfo(localizedText(text), g_fontManager->GetFont(0), -1, -1);
    button->set_on_click(onClick);
    return button;
}

// 0x7011a0
int SlideShowScreen::handle_update()
{
    StyledPanel::handle_update();
    if (m_sound.pointer != NULL && !m_sound.pointer->isPlaying()) {
        double now = TimeSystem::getSeconds();
        m_nextTime = m_show.m_slides.at(m_slide).m_postSoundPauseInSeconds + now;
        m_sound = NULL;
    }
    if (TimeSystem::getSeconds() > m_nextTime)
        nextSlide();
    return 0;
}

// 0x7012b0
ref_ptr<ui::Drawable> SlideShowScreen::loadImage(const String &name)
{
    if (name.Length() == 0)
        return ref_ptr<ui::Drawable>();
    FilePath path;
    if (!static_cast<FileServer *>(m_keep.get())->resolve(name, &path))
        return ref_ptr<ui::Drawable>();
    ref_ptr<ui::Drawable> image;
    if (!ui::g_imageFactoryManager->CreateImage(path.Resolve().cString(), image))
        return ref_ptr<ui::Drawable>();
    return image;
}

// 0x701490
void SlideShowScreen::nextSlide()
{
    ++m_slide;
    if (m_slide < m_show.m_slides.size())
        showSlide();
    else
        close();
}

// 0x7014d0
void SlideShowScreen::on_focus(unsigned char focused)
{
    StyledPanel::on_focus(focused);
    int below = 1 < g_screenStack->m_screens.Count();
    m_backButton->set_visible(below);
    m_previousButton->set_visible(below);
}

// 0x701520
void SlideShowScreen::previousSlide()
{
    if (m_slide == 0) {
        delete this;
        return;
    }
    --m_slide;
    showSlide();
}

// 0x701540
// A slide without its own places takes the show's, and without those the
// screen's. The text's font is the slide's, else the font 37. The ambient
// sound starts unless it plays already; the slide's sound replaces the one
// before; both fade in and out over 0.2 seconds. Until the slide's sound
// ends, no time is set for the next slide.
// 0.818: the reference counting of the pictures' assignments differs (the
// executable counts the new picture up twice and down once around the
// assignment, this build's ref_ptr once), and the places' rectangles are
// copied differently; the calls are the executable's, in its order.
void SlideShowScreen::showSlide()
{
    const SlideShowSlide &slide = m_show.m_slides[m_slide];
    m_background->m_drawable = loadImage(m_show.m_globalBackgroundImageFileName);
    m_detail->m_drawable = loadImage(slide.m_detailImageFileName);
    ui::Rect detailRect;
    if (isSet(slide.m_detailImageRect))
        detailRect = slide.m_detailImageRect;
    else if (isSet(m_show.m_detailImageRect))
        detailRect = m_show.m_detailImageRect;
    else
        detailRect = m_rect;
    m_detail->set_positioning(PanelPosition(detailRect));
    ui::Rect textRect;
    if (isSet(slide.m_textRect))
        textRect = slide.m_textRect;
    else if (isSet(m_show.m_textRect))
        textRect = m_show.m_textRect;
    else
        textRect = m_rect;
    m_text->set_positioning(PanelPosition(textRect));
    m_text->m_style.m_textKey = slide.m_textKey;
    ui::Font *font = g_fontManager->findFont(slide.m_textFont);
    if (slide.m_textFont.Length() == 0 || font == NULL)
        m_text->m_style.m_font = g_fontManager->GetFont(0x25);
    else
        m_text->m_style.m_font = font;
    m_nextTime = DBL_MAX;
    String ambient = m_show.m_globalAmbientSound;
    if (ambient.Length() > 0) {
        FilePath path;
        if (m_ambientSound.pointer == NULL || !m_ambientSound.pointer->isPlaying()) {
            if (static_cast<FileServer *>(m_keep.get())->resolve(ambient, &path)) {
                m_ambientSound = g_soundManager->createStreamingSound(ResourceName(path), 2, 0);
                m_ambientSound.pointer->setFade(0.2, 0.2);
                m_ambientSound.pointer->start();
            }
        }
    }
    m_sound = NULL;
    if (slide.m_soundFileName.Length() > 0) {
        FilePath path;
        if (static_cast<FileServer *>(m_keep.get())->resolve(slide.m_soundFileName, &path)) {
            m_sound = g_soundManager->createStreamingSound(ResourceName(path), 2, 0);
            m_sound.pointer->setFade(0.2, 0.2);
            m_sound.pointer->start();
        }
    }
}

// slideshowscreen.h: the screen that plays a SlideShow step of a campaign's
// sequence (SlideShowScreen, by RTTI; 0x3f8 bytes): each slide's picture
// over the show's background, its text, its sound (the next slide comes its
// pause after the sound ends), the show's ambient sound, and the buttons
// Back, Previous, Next and Skip. The files are found through what the
// sequence keeps: the package's file server (NewDlcCampaignScenario's slot
// 2, engine/filesystem/fileserver.h).
//
// Original path: not known; game/ui/slideshowscreen.h is provisional, after
// the class. Its code lies from 0x700530 to about 0x701c50 (the status
// message screen's starts there). The names of the members and of the
// functions but the slots' are ours; they fit the order of the decorated
// names (close, createButton, handle_update, loadImage, nextSlide, on_focus,
// previousSlide, showSlide).

#pragma once

#include <stddef.h>

#include <functional>
#include <memory>

#include "engine/core/refcounted.h"
#include "engine/ui/drawable.h"
#include "engine/ui/screenpanel.h"
#include "game/campaign/slideshow.h"

class ButtonPanel;
class DrawablePanel;
class LabelPanel;
class Sound;

class SlideShowScreen : public ScreenPanel {
public:
    // The show of a step: the step is copied, the function called when the
    // show is over, `keep` the sequence's file server.
    SlideShowScreen(const SlideShow &show, const std::function<void()> &onDone, std::shared_ptr<void> keep); // 0x700530
    // The destructor is the compiler's (0x700b60 deleting).

    // Moves on to the next slide once the slide's sound has ended and its
    // pause is over.
    int handle_update() override;                                   // slot 17, 0x7011a0
    // Back and Previous are shown only when another screen lies below.
    void on_focus(unsigned char focused) override;                           // slot 48, 0x7014d0

    // The show is over: the screen goes, then the function is called.
    void close();                                                   // 0x700e60
    // A button of the show's look at a rectangle, with a text.
    ButtonPanel *createButton(const ui::Rect &rect, const LocalizedString &text, std::function<void()> onClick); // 0x700f20
    // A picture of the package (null for no name or none).
    ref_ptr<ui::Drawable> loadImage(const String &name);            // 0x7012b0
    // The next slide, or the end after the last.
    void nextSlide();                                               // 0x701490
    // The slide before; before the first the screen goes (the sequence is
    // left without its function being called).
    void previousSlide();                                           // 0x701520
    // The slide's pictures, places, text, font and sounds.
    void showSlide();                                               // 0x701540

    std::function<void()> m_onDone;         // +0x280
    SlideShow m_show;                       // +0x2a8
    unsigned int m_slide;                   // +0x3bc
    std::shared_ptr<void> m_keep;           // +0x3c0, a FileServer
    ButtonPanel *m_backButton;              // +0x3c8
    ButtonPanel *m_previousButton;          // +0x3cc
    ButtonPanel *m_nextButton;              // +0x3d0
    ButtonPanel *m_skipButton;              // +0x3d4
    LabelPanel *m_text;                     // +0x3d8
    DrawablePanel *m_background;            // +0x3dc
    DrawablePanel *m_detail;                // +0x3e0
    ref_ptr<Sound> m_ambientSound;          // +0x3e4
    ref_ptr<Sound> m_sound;                 // +0x3e8
    double m_nextTime;                      // +0x3f0, in seconds of the performance counter
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SlideShowScreen, m_onDone) == 0x280, "");
static_assert(offsetof(SlideShowScreen, m_show) == 0x2a8, "");
static_assert(offsetof(SlideShowScreen, m_slide) == 0x3bc, "");
static_assert(offsetof(SlideShowScreen, m_keep) == 0x3c0, "");
static_assert(offsetof(SlideShowScreen, m_text) == 0x3d8, "");
static_assert(offsetof(SlideShowScreen, m_ambientSound) == 0x3e4, "");
static_assert(offsetof(SlideShowScreen, m_nextTime) == 0x3f0, "");
static_assert(sizeof(SlideShowScreen) == 0x3f8, "");
#endif

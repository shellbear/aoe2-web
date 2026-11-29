// forgottenslideshowscreen.h: the screen of The Forgotten's slides
// (ForgottenSlideShowScreen, by RTTI; 0x2e8 bytes): a scenario's beginning
// or end told in pages of the string tables, each over a background, with a
// parchment picture and its text, and the buttons Next and Done.
//
// The pages of a show are the texts "<show>_1", "<show>_2"... and each one's
// looks the text "<show>_INFO_<n>": words "slp", "bg", "parchslpframe",
// "left", "top", "right" and "bottom", each followed by its value (the
// parchment's shape, the screen's background, the parchment's frame, and
// where the text lies on the screen, from 0 to 1).
//
// Original path: not known; game/ui/forgottenslideshowscreen.h is
// provisional, after the class. Its code lies from 0x6b1ef0 to 0x6b30e0.
// The names of the members, of the page and of the functions but the
// slots' are ours; the capitals of LoadSlide, NextSlide and Finish fit the
// order of the decorated names (in front of the slots' action and
// wnd_proc).

#pragma once

#include <stddef.h>

#include <functional>

#include <windows.h>

#include "engine/strings/strings.h"
#include "engine/ui/screenpanel.h"
#include "game/campaign/forgottenslideshow.h"

class ForgottenSlideShowScreen : public ScreenPanel {
public:
    // The looks of a page, read from its "_INFO_<n>" text. 0x2c bytes. A
    // class: /sdl zeroes the local before its constructor, which the
    // executable's memset(0x2c) shows.
    class Slide {
    public:
        // The page of a number (from 1) of a show's "_INFO" name.
        Slide(const String &infoName, int number);                  // 0x6b2780

        float m_left;               // +0x0, of the text, 0 to 1 of the screen's width
        float m_top;                // +0x4
        float m_right;              // +0x8, 1
        float m_bottom;             // +0xc, 1
        int m_parchmentFrame;       // +0x10, 0 to 1000
        String m_background;        // +0x14, the screen's background ("bg")
        String m_parchment;         // +0x20, the parchment's shape ("slp"), "parch"
    };

    // The show of a step: the step is copied, the function called when the
    // show is over.
    ForgottenSlideShowScreen(const ForgottenSlideShow &show, const std::function<void()> &onDone); // 0x6b1f10
    ~ForgottenSlideShowScreen() override;                           // 0x6b2b10; slot 0 (0x6b2c30 deleting)

    // Next shows the next page (the end after the last), Done ends the show.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6b3050
    // Escape ends the show, another key shows the next page.
    LRESULT wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) override;    // slot 18, 0x6b30a0

    // The show is over: the function is called.
    void Finish();                                                  // 0x6b2c60
    // A page shown: its background, its parchment, its text and the buttons.
    void LoadSlide(const Slide &slide);                             // 0x6b2c80
    // The next page, or the end after the last.
    void NextSlide();                                               // 0x6b2f90
    // Deletes a child through a pointer to it, which it clears (folded with
    // TribePopUpHelp::deleteChild, 0x6adfb0).
    void deleteChild(Panel **panel);

    Panel *m_nextButton;                    // +0x27c, a ButtonPanel
    Panel *m_doneButton;                    // +0x280, a ButtonPanel
    Panel *m_text;                          // +0x284, a TextPanel
    Panel *m_parchment;                     // +0x288, a PicturePanel
    int m_slideCount;                       // +0x28c
    int m_slide;                            // +0x290, from 1
    String m_name;                          // +0x294, the show's ("ALARIC1_INTRO")
    String m_infoName;                      // +0x2a0, its pages' looks ("ALARIC1_INTRO_INFO")
    ForgottenSlideShow m_show;              // +0x2ac
    std::function<void()> m_onDone;         // +0x2c0
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ForgottenSlideShowScreen::Slide, m_parchmentFrame) == 0x10, "");
static_assert(offsetof(ForgottenSlideShowScreen::Slide, m_background) == 0x14, "");
static_assert(offsetof(ForgottenSlideShowScreen::Slide, m_parchment) == 0x20, "");
static_assert(sizeof(ForgottenSlideShowScreen::Slide) == 0x2c, "");
static_assert(offsetof(ForgottenSlideShowScreen, m_nextButton) == 0x27c, "");
static_assert(offsetof(ForgottenSlideShowScreen, m_slideCount) == 0x28c, "");
static_assert(offsetof(ForgottenSlideShowScreen, m_name) == 0x294, "");
static_assert(offsetof(ForgottenSlideShowScreen, m_show) == 0x2ac, "");
static_assert(offsetof(ForgottenSlideShowScreen, m_onDone) == 0x2c0, "");
static_assert(sizeof(ForgottenSlideShowScreen) == 0x2e8, "");
#endif

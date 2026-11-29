// slideshow.h: a step of a campaign's sequence that shows slides with text
// and sound, and its slides.
//
// Original path: not known; game/campaign/slideshow.h is provisional. The
// class names are from RTTI (SlideShow, derived from SequenceItem, and
// ReflectClass<SlideShowSlide>); the member names are the ones the
// reflection registers (game/campaign/slideshow.cpp). Only what the
// registration and the constructors use is declared: the rest is not
// reconstructed yet.

#pragma once

#include <vector>

#include "engine/reflect/pending.h"
#include "engine/ui/labelstyle.h"
#include "game/campaign/sequenceitem.h"

// One slide.
class SlideShowSlide {
public:
    // 0x5608e0 (0x561650 calls it): no images, no text, no sound, a pause
    // of 1.5 seconds after the sound.
    SlideShowSlide();

    void setBackgroundImageFileName(const String &value) { m_backgroundImageFileName = value; }
    String &getBackgroundImageFileName() { return m_backgroundImageFileName; }
    const String &getBackgroundImageFileName() const { return m_backgroundImageFileName; }
    void setDetailImageFileName(const String &value) { m_detailImageFileName = value; }
    String &getDetailImageFileName() { return m_detailImageFileName; }
    const String &getDetailImageFileName() const { return m_detailImageFileName; }
    void setDetailImageRect(const ui::Rect &value) { m_detailImageRect = value; }
    ui::Rect &getDetailImageRect() { return m_detailImageRect; }
    const ui::Rect &getDetailImageRect() const { return m_detailImageRect; }
    void setTextKey(const LocalizedString &value) { m_textKey = value; }
    LocalizedString &getTextKey() { return m_textKey; }
    const LocalizedString &getTextKey() const { return m_textKey; }
    void setTextRect(const ui::Rect &value) { m_textRect = value; }
    ui::Rect &getTextRect() { return m_textRect; }
    const ui::Rect &getTextRect() const { return m_textRect; }
    void setSoundFileName(const String &value) { m_soundFileName = value; }
    String &getSoundFileName() { return m_soundFileName; }
    const String &getSoundFileName() const { return m_soundFileName; }
    void setPostSoundPauseInSeconds(const double &value) { m_postSoundPauseInSeconds = value; }
    double &getPostSoundPauseInSeconds() { return m_postSoundPauseInSeconds; }
    const double &getPostSoundPauseInSeconds() const { return m_postSoundPauseInSeconds; }
    void setTextFont(const String &value) { m_textFont = value; }
    String &getTextFont() { return m_textFont; }
    const String &getTextFont() const { return m_textFont; }

    String m_backgroundImageFileName; // +0x0, "BackgroundImageFileName"
    String m_detailImageFileName;     // +0xc, "DetailImageFileName"
    ui::Rect m_detailImageRect;       // +0x18, "DetailImageRect"
    LocalizedString m_textKey;        // +0x28, "TextKey"
    ui::Rect m_textRect;              // +0x3c, "TextRect"
    String m_soundFileName;           // +0x4c, "SoundFileName"
    double m_postSoundPauseInSeconds; // +0x58, "PostSoundPauseInSeconds"
    String m_textFont;                // +0x60, "TextFont"
    // (the class's size, 0x70, rounds 0x6c up to the double's alignment)
};

class SlideShow : public SequenceItem {
public:
    // 0x560610 (0x5615c0 calls it): no slides, the text's rectangle, the
    // four buttons in a row at the bottom with their texts, and the style of
    // the texts (font 37, black on cream).
    SlideShow();

    void play(std::function<void()> onDone, std::shared_ptr<void> keep) override; // 0x563780

    void setSlides(const std::vector<SlideShowSlide> &value) { m_slides = value; }
    std::vector<SlideShowSlide> &getSlides() { return m_slides; }
    const std::vector<SlideShowSlide> &getSlides() const { return m_slides; }
    void setGlobalAmbientSound(const String &value) { m_globalAmbientSound = value; }
    String &getGlobalAmbientSound() { return m_globalAmbientSound; }
    const String &getGlobalAmbientSound() const { return m_globalAmbientSound; }
    void setGlobalBackgroundImageFileName(const String &value) { m_globalBackgroundImageFileName = value; }
    String &getGlobalBackgroundImageFileName() { return m_globalBackgroundImageFileName; }
    const String &getGlobalBackgroundImageFileName() const { return m_globalBackgroundImageFileName; }
    void setDetailImageRect(const ui::Rect &value) { m_detailImageRect = value; }
    ui::Rect &getDetailImageRect() { return m_detailImageRect; }
    const ui::Rect &getDetailImageRect() const { return m_detailImageRect; }
    void setTextRect(const ui::Rect &value) { m_textRect = value; }
    ui::Rect &getTextRect() { return m_textRect; }
    const ui::Rect &getTextRect() const { return m_textRect; }
    void setBackButtonRect(const ui::Rect &value) { m_backButtonRect = value; }
    ui::Rect &getBackButtonRect() { return m_backButtonRect; }
    const ui::Rect &getBackButtonRect() const { return m_backButtonRect; }
    void setSkipButtonRect(const ui::Rect &value) { m_skipButtonRect = value; }
    ui::Rect &getSkipButtonRect() { return m_skipButtonRect; }
    const ui::Rect &getSkipButtonRect() const { return m_skipButtonRect; }
    void setSkipButtonTextKey(const LocalizedString &value) { m_skipButtonTextKey = value; }
    LocalizedString &getSkipButtonTextKey() { return m_skipButtonTextKey; }
    const LocalizedString &getSkipButtonTextKey() const { return m_skipButtonTextKey; }
    void setPreviousButtonRect(const ui::Rect &value) { m_previousButtonRect = value; }
    ui::Rect &getPreviousButtonRect() { return m_previousButtonRect; }
    const ui::Rect &getPreviousButtonRect() const { return m_previousButtonRect; }
    void setPreviousButtonTextKey(const LocalizedString &value) { m_previousButtonTextKey = value; }
    LocalizedString &getPreviousButtonTextKey() { return m_previousButtonTextKey; }
    const LocalizedString &getPreviousButtonTextKey() const { return m_previousButtonTextKey; }
    void setNextButtonRect(const ui::Rect &value) { m_nextButtonRect = value; }
    ui::Rect &getNextButtonRect() { return m_nextButtonRect; }
    const ui::Rect &getNextButtonRect() const { return m_nextButtonRect; }
    void setNextButtonTextKey(const LocalizedString &value) { m_nextButtonTextKey = value; }
    LocalizedString &getNextButtonTextKey() { return m_nextButtonTextKey; }
    const LocalizedString &getNextButtonTextKey() const { return m_nextButtonTextKey; }

    std::vector<SlideShowSlide> m_slides;    // +0x8, "Slides"
    String m_globalAmbientSound;             // +0x14, "GlobalAmbientSound"
    String m_globalBackgroundImageFileName;  // +0x20, "GlobalBackgroundImageFileName"
    ui::Rect m_detailImageRect;              // +0x2c, "DetailImageRect"
    ui::Rect m_textRect;                     // +0x3c, "TextRect"
    ui::Rect m_backButtonRect;               // +0x4c, "BackButtonRect"
    ui::Rect m_skipButtonRect;               // +0x5c, "SkipButtonRect"
    LocalizedString m_skipButtonTextKey;     // +0x6c, "SkipButtonTextKey"
    ui::Rect m_previousButtonRect;           // +0x80, "PreviousButtonRect"
    LocalizedString m_previousButtonTextKey; // +0x90, "PreviousButtonTextKey"
    ui::Rect m_nextButtonRect;               // +0xa4, "NextButtonRect"
    LocalizedString m_nextButtonTextKey;     // +0xb4, "NextButtonTextKey"
    LabelStyle unk_0xc8;                     // +0xc8, the texts' style, not registered
};

// Register the classes with the reflection (0x562720, 0x562f70).
void registerSlideShow();
void registerSlideShowSlide();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SlideShowSlide, m_backgroundImageFileName) == 0x0, "");
static_assert(offsetof(SlideShowSlide, m_detailImageFileName) == 0xc, "");
static_assert(offsetof(SlideShowSlide, m_detailImageRect) == 0x18, "");
static_assert(offsetof(SlideShowSlide, m_textKey) == 0x28, "");
static_assert(offsetof(SlideShowSlide, m_textRect) == 0x3c, "");
static_assert(offsetof(SlideShowSlide, m_soundFileName) == 0x4c, "");
static_assert(offsetof(SlideShowSlide, m_postSoundPauseInSeconds) == 0x58, "");
static_assert(offsetof(SlideShowSlide, m_textFont) == 0x60, "");
static_assert(sizeof(SlideShowSlide) == 0x70, "");
static_assert(offsetof(SlideShow, m_slides) == 0x8, "");
static_assert(offsetof(SlideShow, m_globalAmbientSound) == 0x14, "");
static_assert(offsetof(SlideShow, m_globalBackgroundImageFileName) == 0x20, "");
static_assert(offsetof(SlideShow, m_detailImageRect) == 0x2c, "");
static_assert(offsetof(SlideShow, m_textRect) == 0x3c, "");
static_assert(offsetof(SlideShow, m_backButtonRect) == 0x4c, "");
static_assert(offsetof(SlideShow, m_skipButtonRect) == 0x5c, "");
static_assert(offsetof(SlideShow, m_skipButtonTextKey) == 0x6c, "");
static_assert(offsetof(SlideShow, m_previousButtonRect) == 0x80, "");
static_assert(offsetof(SlideShow, m_previousButtonTextKey) == 0x90, "");
static_assert(offsetof(SlideShow, m_nextButtonRect) == 0xa4, "");
static_assert(offsetof(SlideShow, m_nextButtonTextKey) == 0xb4, "");
static_assert(sizeof(SlideShow) == 0x114, "");
#endif

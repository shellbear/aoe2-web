// slideshow.cpp: SlideShow and SlideShowSlide (slideshow.h). Partly
// reconstructed: the registrations with the reflection, which
// Engine::createTypes calls seventeenth and eighteenth, and the instances of
// the reflection's templates they make, and play (0x563780).
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it holds from 0x55f4a0 the instances, the class's own functions and the
// registrations, to about 0x563a90 where the instances of
// engine/serialize/serializers/stdserializer.h begin. Its data are the texts
// of the buttons (0xaad4f4 to 0xaad530; static initialisers at 0x418410,
// 0x418470 and 0x4184d0, in the order of their names). The copy of
// Serializer<double>::read kept out of line lies here too (0x562200;
// engine/serialize/serializers/basicserializer.h, inline: the same bytes as
// the executable's). The members' read, write, describe and
// describeValue (0x561720 to 0x561e00, 0x562030 to 0x562180, 0x563890 to
// 0x5639e0), the vector's describe (0x561910), readers and writers, the
// serializers' copies kept out of line and the setters are named at the end.

#include "game/campaign/slideshow.h"

#include "engine/reflect/pending.h"
#include "engine/reflect/reflect.h"
#include "engine/serialize/streamserializer.h"
#include "engine/ui/alignment.h"
#include "engine/ui/buttonrow.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/labelstyle.h"
#include "engine/ui/textstyle.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/uicolor.h"
#include "game/ui/slideshowscreen.h"
#include "keptoutofline.h"

// Defined here.

// 0x418410 (static initialiser 271)
// The texts of the buttons (0xaad4f4, 0xaad508, 0xaad51c).
static const LocalizedString s_nextText("IDS_SLIDE_SHOW_BUTTON_NEXT");
// 0x4184d0 (static initialiser 272)
static const LocalizedString s_skipText(4010);
// 0x418470 (static initialiser 273)
static const LocalizedString s_previousText("IDS_SLIDE_SHOW_BUTTON_PREVIOUS");

// 0x55f4a0
template
void ReflectClass<SlideShowSlide>::addMember<double>(String name, void (SlideShowSlide::*set)(const double &),
    double &(SlideShowSlide::*get)(), const double &(SlideShowSlide::*getConst)() const);

// 0x55f5f0
template
void ReflectClass<SlideShow>::addMember<std::vector<SlideShowSlide> >(String name,
    void (SlideShow::*set)(const std::vector<SlideShowSlide> &), std::vector<SlideShowSlide> &(SlideShow::*get)(),
    const std::vector<SlideShowSlide> &(SlideShow::*getConst)() const);

// 0x55f740
template
void ReflectClass<SlideShow>::addMember<LocalizedString>(String name, void (SlideShow::*set)(const LocalizedString &),
    LocalizedString &(SlideShow::*get)(), const LocalizedString &(SlideShow::*getConst)() const);

// 0x55f890
template
void ReflectClass<SlideShowSlide>::addMember<LocalizedString>(String name,
    void (SlideShowSlide::*set)(const LocalizedString &), LocalizedString &(SlideShowSlide::*get)(),
    const LocalizedString &(SlideShowSlide::*getConst)() const);

// 0x55f9e0
template
void ReflectClass<SlideShow>::addMember<ui::Rect>(String name, void (SlideShow::*set)(const ui::Rect &),
    ui::Rect &(SlideShow::*get)(), const ui::Rect &(SlideShow::*getConst)() const);

// 0x55fb30
template
void ReflectClass<SlideShowSlide>::addMember<ui::Rect>(String name, void (SlideShowSlide::*set)(const ui::Rect &),
    ui::Rect &(SlideShowSlide::*get)(), const ui::Rect &(SlideShowSlide::*getConst)() const);

// 0x55fc80
template
void ReflectClass<SlideShow>::addMember<String>(String name, void (SlideShow::*set)(const String &),
    String &(SlideShow::*get)(), const String &(SlideShow::*getConst)() const);

// 0x55fdd0
template
void ReflectClass<SlideShowSlide>::addMember<String>(String name, void (SlideShowSlide::*set)(const String &),
    String &(SlideShowSlide::*get)(), const String &(SlideShowSlide::*getConst)() const);

// 0x55ff20
template
void ReflectRegistry::addClass<SlideShow>(String name, const char *parentName);

// 0x560610
SlideShow::SlideShow()
    : m_detailImageRect(0, 0, 0, 0), m_textRect(356, 211, 672, 348), m_backButtonRect(ui::ButtonRowRect(0, 4, 677)),
      m_skipButtonRect(ui::ButtonRowRect(3, 4, 677)), m_skipButtonTextKey(s_skipText),
      m_previousButtonRect(ui::ButtonRowRect(1, 4, 677)), m_previousButtonTextKey(s_previousText),
      m_nextButtonRect(ui::ButtonRowRect(2, 4, 677)), m_nextButtonTextKey(s_nextText),
      unk_0xc8(LocalizedString(), ui::Rect(0, 0, 0, 0),
               ui::TextStyle(g_uiColors[ColorPreset::Black], g_uiColors[ColorPreset::Cream], ui::TextStyle::Normal),
               ref_ptr<const ui::Font>(g_fontManager->GetFont(37)), ui::Alignment::Horizontal::Left,
               ui::Alignment::Vertical::Top, false)
{
}

// 0x5608e0
// The same code as the executable's (compare.py reads on into the next
// function, 0x5609f0, as there is no padding between them).
SlideShowSlide::SlideShowSlide()
    : m_detailImageRect(0, 0, 0, 0), m_textRect(0, 0, 0, 0), m_postSoundPauseInSeconds(1.5)
{
}

// 0x5615c0
template
void *ReflectClass<SlideShow>::create();

// 0x561650
template
void *ReflectClass<SlideShowSlide>::create();

// 0x561ff0
template
const std::type_info &ClassMember<SlideShow, std::vector<SlideShowSlide> >::getTypeInfo() const;

// 0x562000
template
const std::type_info &ClassMember<SlideShowSlide, double>::getTypeInfo() const;

// 0x562010
template
const std::type_info &ReflectClass<SlideShow>::getTypeInfo() const;

// 0x562020
template
const std::type_info &ReflectClass<SlideShowSlide>::getTypeInfo() const;

// 0x562720
void registerSlideShow()
{
    g_reflectRegistry->addClass<SlideShow>("SlideShow", "SequenceItem");
    reflectMember("SlideShow", "Slides", &SlideShow::setSlides, &SlideShow::getSlides, &SlideShow::getSlides);
    reflectMember("SlideShow", "GlobalBackgroundImageFileName", &SlideShow::setGlobalBackgroundImageFileName,
                  &SlideShow::getGlobalBackgroundImageFileName, &SlideShow::getGlobalBackgroundImageFileName);
    reflectMember("SlideShow", "GlobalAmbientSound", &SlideShow::setGlobalAmbientSound,
                  &SlideShow::getGlobalAmbientSound, &SlideShow::getGlobalAmbientSound);
    reflectMember("SlideShow", "TextRect", &SlideShow::setTextRect, &SlideShow::getTextRect, &SlideShow::getTextRect);
    reflectMember("SlideShow", "BackButtonRect", &SlideShow::setBackButtonRect, &SlideShow::getBackButtonRect,
                  &SlideShow::getBackButtonRect);
    reflectMember("SlideShow", "SkipButtonRect", &SlideShow::setSkipButtonRect, &SlideShow::getSkipButtonRect,
                  &SlideShow::getSkipButtonRect);
    reflectMember("SlideShow", "SkipButtonTextKey", &SlideShow::setSkipButtonTextKey, &SlideShow::getSkipButtonTextKey,
                  &SlideShow::getSkipButtonTextKey);
    reflectMember("SlideShow", "NextButtonRect", &SlideShow::setNextButtonRect, &SlideShow::getNextButtonRect,
                  &SlideShow::getNextButtonRect);
    reflectMember("SlideShow", "NextButtonTextKey", &SlideShow::setNextButtonTextKey, &SlideShow::getNextButtonTextKey,
                  &SlideShow::getNextButtonTextKey);
    reflectMember("SlideShow", "DetailImageRect", &SlideShow::setDetailImageRect, &SlideShow::getDetailImageRect,
                  &SlideShow::getDetailImageRect);
    reflectMember("SlideShow", "PreviousButtonRect", &SlideShow::setPreviousButtonRect,
                  &SlideShow::getPreviousButtonRect, &SlideShow::getPreviousButtonRect);
    reflectMember("SlideShow", "PreviousButtonTextKey", &SlideShow::setPreviousButtonTextKey,
                  &SlideShow::getPreviousButtonTextKey, &SlideShow::getPreviousButtonTextKey);
}

// 0x562f70
void registerSlideShowSlide()
{
    g_reflectRegistry->add(new ReflectClass<SlideShowSlide>("SlideShowSlide"));
    reflectMember("SlideShowSlide", "BackgroundImageFileName", &SlideShowSlide::setBackgroundImageFileName,
                  &SlideShowSlide::getBackgroundImageFileName, &SlideShowSlide::getBackgroundImageFileName);
    reflectMember("SlideShowSlide", "DetailImageFileName", &SlideShowSlide::setDetailImageFileName,
                  &SlideShowSlide::getDetailImageFileName, &SlideShowSlide::getDetailImageFileName);
    reflectMember("SlideShowSlide", "DetailImageRect", &SlideShowSlide::setDetailImageRect,
                  &SlideShowSlide::getDetailImageRect, &SlideShowSlide::getDetailImageRect);
    reflectMember("SlideShowSlide", "TextKey", &SlideShowSlide::setTextKey, &SlideShowSlide::getTextKey,
                  &SlideShowSlide::getTextKey);
    reflectMember("SlideShowSlide", "SoundFileName", &SlideShowSlide::setSoundFileName,
                  &SlideShowSlide::getSoundFileName, &SlideShowSlide::getSoundFileName);
    reflectMember("SlideShowSlide", "TextRect", &SlideShowSlide::setTextRect, &SlideShowSlide::getTextRect,
                  &SlideShowSlide::getTextRect);
    reflectMember("SlideShowSlide", "PostSoundPauseInSeconds", &SlideShowSlide::setPostSoundPauseInSeconds,
                  &SlideShowSlide::getPostSoundPauseInSeconds, &SlideShowSlide::getPostSoundPauseInSeconds);
    reflectMember("SlideShowSlide", "TextFont", &SlideShowSlide::setTextFont, &SlideShowSlide::getTextFont,
                  &SlideShowSlide::getTextFont);
}

// 0x563780
void SlideShow::play(std::function<void()> onDone, std::shared_ptr<void> keep)
{
    g_screenStack->push(new SlideShowScreen(*this, onDone, keep));
}

// The instances of the reflection's templates whose slots were written
// later (ClassMember's writes to JSON and texts, the other slots of the
// same members), in address order.

// 0x561720
template
String ClassMember<SlideShow, std::vector<SlideShowSlide> >::describe(void *pObject) const;

// 0x5617e0 (slots 6, for SlideShow's too)
template
String ClassMember<SlideShowSlide, ui::Rect>::describe(void *pObject) const;

// 0x561840 (slots 6 and 7)
template
String ClassMember<SlideShowSlide, double>::describe(void *pObject) const;

// 0x561cf0
template
String ClassMember<SlideShow, std::vector<SlideShowSlide> >::describeValue(void *pObject) const;

// 0x561e00 (for SlideShow's too)
template
String ClassMember<SlideShowSlide, ui::Rect>::describeValue(void *pObject) const;

// 0x562030
template
Result ClassMember<SlideShow, std::vector<SlideShowSlide> >::read(const OmJson &json, void *pObject) const;

// 0x5620a0
template
Result ClassMember<SlideShow, std::vector<SlideShowSlide> >::read(Stream *pS, void *pObject) const;

// 0x562110
template
Result ClassMember<SlideShowSlide, double>::read(const OmJson &json, void *pObject) const;

// 0x562180
template
Result ClassMember<SlideShowSlide, double>::read(Stream *pS, void *pObject) const;

// 0x563890
template
Result ClassMember<SlideShow, std::vector<SlideShowSlide> >::write(OmJson &json, void *pObject) const;

// 0x563900
template
Result ClassMember<SlideShow, std::vector<SlideShowSlide> >::write(Stream *pS, void *pObject) const;

// 0x563970
template
Result ClassMember<SlideShowSlide, double>::write(OmJson &json, void *pObject) const;

// 0x5639e0
template
Result ClassMember<SlideShowSlide, double>::write(Stream *pS, void *pObject) const;

// 0x561910
template
String Serializer<std::vector<SlideShowSlide> >::describe(const std::vector<SlideShowSlide> &values);

// The vector's stream writer and its readers and writers to and from
// JSON, and the slide's reader and writer through the registry.

// 0x561040
template
Result StreamSerializer<std::vector<SlideShowSlide> >::Write(Stream *stream, std::vector<SlideShowSlide> *values);

// 0x562380
template
Result Serializer<std::vector<SlideShowSlide> >::read(const OmJson &json, std::vector<SlideShowSlide> &values);

// 0x5626c0
template
Result Serializer<SlideShowSlide>::read(const OmJson &json, SlideShowSlide &value);

// 0x563c40
template
Result Serializer<std::vector<SlideShowSlide> >::write(OmJson &json, const std::vector<SlideShowSlide> &values);

// 0x563fc0
template
Result Serializer<SlideShowSlide>::write(OmJson &json, const SlideShowSlide &value);

// 0x561780 (also describeValue's slot)
// 0.761: the executable calls the copy below (which expands
// LocalizedString::GetText); this build expands the copy and calls GetText.
template
String ClassMember<SlideShowSlide, LocalizedString>::describe(void *pObject) const;

// Copies of the serializers' inline members kept out of line here (this
// file's members call them).

// 0x561b50
// 0.733: the executable expands LocalizedString::GetText here, which this
// build calls (see engine/localization/localizedstringserializer.h's
// TODO(decomp)).
KEPT_OUT_OF_LINE(Serializer<LocalizedString>::describe);

// 0x561c10
KEPT_OUT_OF_LINE(Serializer<ui::Rect>::describe);

// 0x561e60
KEPT_OUT_OF_LINE(Serializer<ui::Rect>::describeValue);

// 0x562200
KEPT_OUT_OF_LINE(Serializer<double>::read);

// 0x563a90
// 0.719: the executable makes the place (a named OmJsonLocation, copied into
// the value's constructor) before the allocation, where the header's
// writer makes it inside the new-expression; the same calls. Not changed in
// the shared header (every file's reflection includes it) for a writer
// nothing in a game runs.
KEPT_OUT_OF_LINE(Serializer<double>::write);

// The setters the registrations take the addresses of (the getters are
// folded with other classes' getters of a member at the same offset; so
// are the String setters of +0x0, +0xc and +0x14), in the order of their
// decorated names.

// 0x561fe0
// The slide's text's getters (both; the linker folded them with the other
// getters of a member at +0x28, BMotion::getSide among them).
KEPT_OUT_OF_LINE_CALLED(SlideShowSlide::getTextKey);

// 0x563580
KEPT_OUT_OF_LINE(SlideShow::setBackButtonRect);

// 0x5635a0
KEPT_OUT_OF_LINE(SlideShow::setDetailImageRect);

// 0x5635c0
KEPT_OUT_OF_LINE(SlideShowSlide::setDetailImageRect);

// 0x5635e0
KEPT_OUT_OF_LINE(SlideShow::setGlobalBackgroundImageFileName);

// 0x5635f0
KEPT_OUT_OF_LINE(SlideShow::setNextButtonRect);

// 0x563610
KEPT_OUT_OF_LINE(SlideShow::setNextButtonTextKey);

// 0x563640
KEPT_OUT_OF_LINE(SlideShowSlide::setPostSoundPauseInSeconds);

// 0x563660
KEPT_OUT_OF_LINE(SlideShow::setPreviousButtonRect);

// 0x563680
KEPT_OUT_OF_LINE(SlideShow::setPreviousButtonTextKey);

// 0x5636b0
KEPT_OUT_OF_LINE(SlideShow::setSkipButtonRect);

// 0x5636d0
KEPT_OUT_OF_LINE(SlideShow::setSkipButtonTextKey);

// 0x5636f0
KEPT_OUT_OF_LINE(SlideShow::setSlides);

// 0x563720
KEPT_OUT_OF_LINE(SlideShowSlide::setSoundFileName);

// 0x563730
KEPT_OUT_OF_LINE(SlideShowSlide::setTextFont);

// 0x563740
KEPT_OUT_OF_LINE(SlideShowSlide::setTextKey);

// 0x563760 (SlideShow's too: the same code)
KEPT_OUT_OF_LINE(SlideShowSlide::setTextRect);

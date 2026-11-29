// iconscreenpanel.cpp: IconScreenPanel (by RTTI), the panel of the screens
// made of a grid of icons, and the data of their layouts
// (iconscreenpanel.h). Partly reconstructed: only the registrations of
// IconScreen and IconScreenButton with the reflection, which
// Engine::createTypes calls third and fourth, and the instances of the
// reflection's templates they make.
//
// Original path: not known (provisional, after the panel). The unit's bounds
// are not settled; it holds the instances from 0x6cf810 and the panel's
// functions to about 0x6d5fc0. The instances of ReflectClass<T>::addMember
// lie in the order of their decorated names, which starts with the member's
// type and only then names the class: IconScreen's and IconScreenButton's
// instances are interleaved by type (int, ref_ptr, LabelStyle,
// LocalizedString, ui::Position, ui::Rect, String, ui::TextStyle, the
// alignments), which shows that addMember is a member template of
// ReflectClass<T> and not a function of both types. Written besides:
// IconScreenButton's constructor and the members' readers from JSON that lie
// here, and IconScreenPanel's constructor, draw and on_focus (its
// destructor, 0x6d3910, and the lambdas' std::function members are the
// compiler's), and a position's read from and write to a stream (at
// 0x6d39d0, 0x6d3bc0), the members' texts, reads from a stream and writes, and the
// label style's readers, writers and texts by the registry. The rest is the
// compiler's and the library's: std::vector<IconScreenButton>'s
// copy constructor (0x6d0e90) and the copy of the panel's chosen-scenario
// lambda (0x6d0dc0). IconScreen's copy constructor (0x6d0fa0) is the
// compiler's too, defaulted out of line here.

#include "game/ui/iconscreenpanel.h"

#include <stdlib.h>

#include <array>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/json/json.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/reflect.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/buttondrawablecontrolpanel.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/buttonrow.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/labelpanel.h"
#include "engine/ui/looks.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/settings/difficulty.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "keptoutofline.h"
#include "libraryinstances.h"

// The executable calls the difficulties' vector's destructor out of line
// (0x44db50) in the panel's constructor.
LIBRARY_INSTANCE(std::vector<ref_ptr<const Difficulty>>::~vector())

// A failed call fails the caller with its result; one that succeeded counts
// as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x422e60 (static initialiser 435)
// The back button's text (0xaae1c0): the text 9306. Made in the image; the
// initialiser only registers its destructor.
static LocalizedString s_backButtonText(9306);

// 0x6cf810
template
void ReflectClass<IconScreen>::addMember<int>(String name, void (IconScreen::*set)(const int &),
    int &(IconScreen::*get)(), const int &(IconScreen::*getConst)() const);

// 0x6cf960
template
void ReflectClass<IconScreen>::addMember<ref_ptr<const ui::Font> >(String name,
    void (IconScreen::*set)(const ref_ptr<const ui::Font> &), ref_ptr<const ui::Font> &(IconScreen::*get)(),
    const ref_ptr<const ui::Font> &(IconScreen::*getConst)() const);

// 0x6cfab0
template
void ReflectClass<IconScreen>::addMember<LabelStyle>(String name, void (IconScreen::*set)(const LabelStyle &),
    LabelStyle &(IconScreen::*get)(), const LabelStyle &(IconScreen::*getConst)() const);

// 0x6cfc00
template
void ReflectClass<IconScreen>::addMember<LocalizedString>(String name, void (IconScreen::*set)(const LocalizedString &),
    LocalizedString &(IconScreen::*get)(), const LocalizedString &(IconScreen::*getConst)() const);

// 0x6cfd50
template
void ReflectClass<IconScreenButton>::addMember<LocalizedString>(String name,
    void (IconScreenButton::*set)(const LocalizedString &), LocalizedString &(IconScreenButton::*get)(),
    const LocalizedString &(IconScreenButton::*getConst)() const);

// 0x6cfea0
template
void ReflectClass<IconScreen>::addMember<ui::Position>(String name, void (IconScreen::*set)(const ui::Position &),
    ui::Position &(IconScreen::*get)(), const ui::Position &(IconScreen::*getConst)() const);

// 0x6cfff0
template
void ReflectClass<IconScreen>::addMember<ui::Rect>(String name, void (IconScreen::*set)(const ui::Rect &),
    ui::Rect &(IconScreen::*get)(), const ui::Rect &(IconScreen::*getConst)() const);

// 0x6d0140
template
void ReflectClass<IconScreenButton>::addMember<ui::Rect>(String name, void (IconScreenButton::*set)(const ui::Rect &),
    ui::Rect &(IconScreenButton::*get)(), const ui::Rect &(IconScreenButton::*getConst)() const);

// 0x6d0290
template
void ReflectClass<IconScreen>::addMember<String>(String name, void (IconScreen::*set)(const String &),
    String &(IconScreen::*get)(), const String &(IconScreen::*getConst)() const);

// 0x6d03e0
template
void ReflectClass<IconScreenButton>::addMember<String>(String name, void (IconScreenButton::*set)(const String &),
    String &(IconScreenButton::*get)(), const String &(IconScreenButton::*getConst)() const);

// 0x6d0530
template
void ReflectClass<IconScreen>::addMember<ui::TextStyle>(String name, void (IconScreen::*set)(const ui::TextStyle &),
    ui::TextStyle &(IconScreen::*get)(), const ui::TextStyle &(IconScreen::*getConst)() const);

// 0x6d0680
template
void ReflectClass<IconScreenButton>::addMember<ui::Alignment::Horizontal>(String name,
    void (IconScreenButton::*set)(const ui::Alignment::Horizontal &),
    ui::Alignment::Horizontal &(IconScreenButton::*get)(),
    const ui::Alignment::Horizontal &(IconScreenButton::*getConst)() const);

// 0x6d07d0
template
void ReflectClass<IconScreenButton>::addMember<ui::Alignment::Vertical>(String name,
    void (IconScreenButton::*set)(const ui::Alignment::Vertical &), ui::Alignment::Vertical &(IconScreenButton::*get)(),
    const ui::Alignment::Vertical &(IconScreenButton::*getConst)() const);

// The registry's readers, writers and texts of the title's label style
// (engine/reflect/reflect.h's member templates; Serializer<LabelStyle> and
// StreamSerializer<LabelStyle> expand into the members' slots and call them).

// 0x6d0920
template
String ReflectRegistry::describe<LabelStyle>(const LabelStyle &value);

// 0x6d09f0
template
String ReflectRegistry::dump<LabelStyle>(const LabelStyle &value);

// 0x6d0ac0
template
Result ReflectRegistry::read<LabelStyle>(const OmJson &json, LabelStyle &value);

// 0x6d0ba0
template
Result ReflectRegistry::read<LabelStyle>(Stream *pS, LabelStyle &value);

// 0x6d0c40
template
Result ReflectRegistry::write<LabelStyle>(OmJson &json, const LabelStyle &value);

// 0x6d0d20
template
Result ReflectRegistry::write<LabelStyle>(Stream *pS, const LabelStyle &value);

// 0x6d0fa0
IconScreen::IconScreen(const IconScreen &other) = default;

// 0x6d11f0
// The layout a campaign's or a DLC package's menu starts with: the title's
// label, the styles of the icons' texts, their font, the back button at the
// bottom of a row of one, the rollover text's panel, and the difficulty
// drop-down's place (the frame 191 pixels from the left margin it is given
// and 200 from the right).
IconScreen::IconScreen()
    : m_titleLabel(LocalizedString(),
                   ui::Rect(g_topButtonRect.x + g_topButtonRect.width, 0,
                            (683 - g_topButtonRect.x - g_topButtonRect.width) * 2, 50),
                   ui::TextStyle(), g_fontManager->GetFont(1), ui::Alignment::Horizontal::Center,
                   ui::Alignment::Vertical::Center, false),
      m_iconTextStyle(g_uiColors[ColorPreset::Cream], g_uiColors[ColorPreset::Black],
                      ui::TextStyle::DropShadow),
      m_iconHighlightedTextStyle(g_uiColors[ColorPreset::Black], g_uiColors[ColorPreset::White],
                                 ui::TextStyle::Outlined),
      m_iconSelectedTextStyle(g_uiColors[ColorPreset::Yellow], g_uiColors[ColorPreset::Black],
                              ui::TextStyle::DropShadow),
      m_iconFont(g_fontManager->GetFont(0)),
      m_backgroundImageFileName(),
      m_backButtonTextKey(s_backButtonText),
      m_backButtonRect(ui::ButtonRowRect(0, 1, 0x2a5)),
      m_rolloverTextPanelRect(ui::Rect(0xbf, 0x23a, 0x212, 0xa8)),
      m_rolloverTextPanelFont(g_fontManager->GetFont(11)),
      m_rolloverTextPanelTextStyle(g_uiColors[ColorPreset::White], g_uiColors[ColorPreset::Black],
                                   ui::TextStyle::DropShadow),
      m_difficultyDropDownPosition(ui::Position(0x398, 0x64)),
      m_difficultyDropDownWidth(0x96)
{
}

// 0x6d14f0
IconScreenButton::IconScreenButton()
    : m_buttonRect(0, 0, 0, 0),
      m_textRect(0, 0, 200, 50),
      unk_0x2c(0, 0, 0, 0),
      m_labelHorizontalAlignment(ui::Alignment::Horizontal::Center),
      m_labelVerticalAlignment(ui::Alignment::Vertical::Center)
{
}

// A localized string's text, as the panel expands it.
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

// 0x6d1670, 0x6d3e80 (lambda), 0x6d3e50 (lambda)
// (Back's lambda is folded with another file's at 0x6a5390.)
// The screen's skin is "default.sin"; its background is the layout's
// picture in the folder, else the fallback of the custom campaigns. Each
// icon is two buttons linked together: its pictures (an icon's border
// pictures that do not load take the fallback's), and over it its label in
// the icon text style, the selected style and the icon text style again
// (quirk kept: the highlighted style is not used). The rollover text panel
// takes the icon text style too.
// 0.785 (a screen): the frame's slots differ throughout (the executable's
// frame is 0x6fc bytes of temporaries); the bevel's six colours are made in
// temporaries and copied there, a result's failure is tested as set where
// this build tests it as clear, and the copies of the layout and the
// buttons for the lambda are made by its out-of-line copy constructors
// (0x6d0fa0, 0x6d0e90). Checked in the browser: the African Kingdoms'
// group and Tariq's campaign screens show their icons, labels, rollover
// texts and difficulty, and a press of an icon opens its campaign or
// starts its scenario. 0.784 with the difficulties' vector destroyed by the
// out-of-line instance (LIBRARY_INSTANCE above).
// TODO(decomp): the executable makes copies of the up, down and over
// pictures for the first button's constructor (its temporaries, not
// for the picture or the label's drawables): here the copies are
// written as temporaries.
IconScreenPanel::IconScreenPanel(const IconScreen &screen, const std::vector<IconScreenButton> &buttons,
                                 const FilePath &folder, const std::function<void(unsigned int)> &onPick,
                                 const ref_ptr<DataExchange<ref_ptr<const Difficulty> > > &difficulty)
    : ScreenPanel(static_cast<const char *>(NULL)), m_background(), m_difficulty(difficulty), m_difficultyDropDown()
{
    setup(FilePath((StoragePoint)18, String("default.sin")));
    Result result = ui::g_imageFactoryManager->CreateImage(
        folder.append(screen.m_backgroundImageFileName).Resolve().cString(), m_background);
    if (!result) {
        if (ui::g_imageFactoryManager->CreateImage(
                FilePath((StoragePoint)17,
                         String("custom-campaign-fallback\\textures\\backgrounds\\fallback_campaign_render.jpg"))
                    .Resolve()
                    .cString(),
                m_background)) {
        }
    }
    static_cast<ui::ImageDrawable *>(m_background.pointer)->SetPlacement(ui::ImagePlacement{0, 1, 1});
    std::array<ui::Color, 6> bevelColors = {{ui::Color(0xe2c3aa, false), ui::Color(0xc4aa92, false),
                                             ui::Color(0xac9073, false), ui::Color(0xac9073, false),
                                             ui::Color(0xa78766, false), ui::Color(0x886c4f, false)}};
    ButtonLook style;
    style.SetBorders(FUN_00470b00(1, bevelColors, 1, 2));
    style.SetBackground(new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
    ButtonPanel *back = new ButtonPanel(this, screen.m_backButtonRect, style, ref_ptr<SoundTrigger>(), -1);
    back->SetTextInfo(localizedText(m_backText), g_fontManager->GetFont(0), -1, -1);
    back->set_sound(g_gameSoundEffectsManager->GetSound(0));
    back->set_on_click([this]() { delete this; });
    back->m_hotKey = VK_ESCAPE;
    back->m_hotKeyShift = 0;
    back->m_hotKeyControl = 0;
    back->m_hotKeyAlt = 0;
    new LabelPanel(this, screen.m_titleLabel);
    TextPanel *rollover = new TextPanel(this, screen.m_rolloverTextPanelRect);
    rollover->set_font(screen.m_rolloverTextPanelFont.pointer);
    rollover->m_styles = std::array<ui::TextStyle, 3>{{screen.m_iconTextStyle, ui::TextStyle(), ui::TextStyle()}};
    rollover->m_look.SetBackground(new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
    rollover->m_look.SetBorder(new ui::BevelledBorder(ui::BevelledBorder::In2, bevelColors));
    rollover->m_look.SetBackground(new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
    rollover->set_word_wrap(true);
    const ui::Rect &rolloverRect = screen.m_rolloverTextPanelRect;
    if (rolloverRect.x != 0 || rolloverRect.y != 0 || rolloverRect.width != 0 || rolloverRect.height != 0)
        set_help_text(rollover, true);
    unsigned int count = buttons.size();
    for (unsigned int i = 0; i < count; i++) {
        const IconScreenButton &button = buttons[i];
        ref_ptr<ui::Drawable> image;
        ref_ptr<ui::Drawable> up;
        ref_ptr<ui::Drawable> down;
        ref_ptr<ui::Drawable> over;
        String path;
        if (button.m_imageFileName.Length() > 0) {
            path = folder.append(button.m_imageFileName).Resolve();
            image = ui::g_imageFactoryManager->GetImage(path.cString());
        }
        path = folder.append(button.m_mouseUpBorderImageFileName).Resolve();
        Result upResult = ui::g_imageFactoryManager->CreateImage(path.cString(), up);
        if (!upResult)
            up = ui::g_imageFactoryManager->GetImage(
                FilePath((StoragePoint)17, String("custom-campaign-fallback\\textures\\icons\\fallback_up.png"))
                    .Resolve()
                    .cString());
        path = folder.append(button.m_mouseDownBorderImageFileName).Resolve();
        Result downResult = ui::g_imageFactoryManager->CreateImage(path.cString(), down);
        if (!downResult)
            down = ui::g_imageFactoryManager->GetImage(
                FilePath((StoragePoint)17, String("custom-campaign-fallback\\textures\\icons\\fallback_down.png"))
                    .Resolve()
                    .cString());
        path = folder.append(button.m_mouseOverBorderImageFileName).Resolve();
        Result overResult = ui::g_imageFactoryManager->CreateImage(path.cString(), over);
        if (!overResult)
            over = ui::g_imageFactoryManager->GetImage(
                FilePath((StoragePoint)17, String("custom-campaign-fallback\\textures\\icons\\fallback_hover.png"))
                    .Resolve()
                    .cString());
        // The function the buttons call: the icon's index handed on. It keeps
        // copies of the screen, the folder, the layout and the buttons,
        // which it does not use.
        auto pick = [i, this, folder, onPick, screen, buttons]() { onPick(i); };
        ref_ptr<SoundTrigger> sound = g_gameSoundEffectsManager->GetSound(0);
        ButtonDrawableControlPanel *iconButton =
            new ButtonDrawableControlPanel(this, button.m_buttonRect, 0, pick, image, ref_ptr<ui::Drawable>(up),
                                           ref_ptr<ui::Drawable>(down), ref_ptr<ui::Drawable>(over), sound);
        unsigned int flags = ui::ToTextFormatFlags(button.m_labelHorizontalAlignment, button.m_labelVerticalAlignment) | 0x110;
        ref_ptr<ui::Drawable> label =
            new ui::TextDrawable(screen.m_iconTextStyle, screen.m_iconFont, String(localizedText(button.m_textKey)), flags);
        ref_ptr<ui::Drawable> selectedLabel = new ui::TextDrawable(
            screen.m_iconSelectedTextStyle, screen.m_iconFont, String(localizedText(button.m_textKey)), flags);
        ref_ptr<ui::Drawable> overLabel =
            new ui::TextDrawable(screen.m_iconTextStyle, screen.m_iconFont, String(localizedText(button.m_textKey)), flags);
        ButtonDrawableControlPanel *labelButton = new ButtonDrawableControlPanel(
            this, button.m_textRect, 0, pick, ref_ptr<ui::Drawable>(), label, selectedLabel, overLabel, sound);
        iconButton->add_linked_control(labelButton);
        labelButton->add_linked_control(iconButton);
        String rolloverText(localizedText(button.m_rolloverKey));
        iconButton->m_rolloverHelp = PanelHelp(rolloverText, 35);
    }
    int width = screen.m_difficultyDropDownWidth;
    if (width > 0) {
        ui::Position position = screen.m_difficultyDropDownPosition;
        create_label(LocalizedString(0x2bcf), ui::Position(position.x, position.y - 0x18), width);
        m_difficultyDropDown = create_drop_down(position, width);
        m_difficultyDropDown.get()->m_onSelect = [this](int value) { m_difficulty.pointer->set(g_difficulties[value]); };
        std::vector<ref_ptr<const Difficulty> > difficulties;
        difficulties.push_back(g_difficulties[3]);
        difficulties.push_back(g_difficulties[2]);
        difficulties.push_back(g_difficulties[1]);
        for (const ref_ptr<const Difficulty> &level : difficulties)
            m_difficultyDropDown.get()->AddLine(localizedText(level.pointer->m_name), level.pointer->m_id);
        m_difficultyDropDown.get()->SetChoiceByValue(m_difficulty.pointer->get().pointer->m_id);
    }
}

// 0x6d3910 (deleting)
// The compiler's destructor: the drop-down's handle leaves its list, the two
// ref_ptrs are released, then Panel's (the members as the
// executable's, no panel deleted).
KEPT_OUT_OF_LINE_CALLED(IconScreenPanel::~IconScreenPanel);

// 0x6d39d0
// Both read before the position takes them.
Result StreamSerializer<ui::Position>::Read(Stream *stream, ui::Position *value)
{
    int x = 0;
    int y = 0;
    RESULT_CHECK(SRead("", 0, "& x", stream, &x));
    RESULT_CHECK(SRead("", 0, "& y", stream, &y));
    value->x = x;
    value->y = y;
    return Result();
}

// 0x6d3bc0
// Each from a copy. 0.79: frame slots only (the executable's frame is 8
// bytes smaller); the calls, tests and stores in order. Two attempts.
// One copy for both coordinates (0.793); a
// copy in a block per coordinate 0.786; the executable keeps the copy
// below the Result's temporaries, this build right under the cookie.
// A __forceinline helper taking the coordinate by value (0.910)
// or by const reference from `+value->x` (0.972) makes a call with four
// arguments where the executable's 0x4323d0 takes six (the file and line
// pushed): rejected. Two named locals 0.786, a block each 0.786.
Result StreamSerializer<ui::Position>::Write(Stream *stream, ui::Position *value)
{
    int coordinate = value->x;
    RESULT_CHECK(SWrite("", 0, "pos.GetX()", stream, &coordinate));
    coordinate = value->y;
    RESULT_CHECK(SWrite("", 0, "pos.GetY()", stream, &coordinate));
    return Result();
}

// 0x6d3f00
template
void *ReflectClass<IconScreen>::create();

// 0x6d3f90
template
void *ReflectClass<IconScreenButton>::create();

// 0x6d4020
void IconScreenPanel::draw()
{
    Panel::draw();
    ui::DrawContext context(m_renderArea);
    m_background.pointer->Draw(&context, ui::Rect(m_rect));
}

// 0x6d40e0
template
String ClassMember<IconScreen, LabelStyle>::describe(void *pObject) const;

// 0x6d4160
template
String ClassMember<IconScreen, ui::Position>::describe(void *pObject) const;

// 0x6d4240
template
String ClassMember<IconScreen, LabelStyle>::describeValue(void *pObject) const;

// 0x6d42c0
template
String ClassMember<IconScreen, ui::Position>::describeValue(void *pObject) const;

// 0x6d4430
template
const std::type_info &ClassMember<IconScreen, ui::Position>::getTypeInfo() const;

// 0x6d4440
template
const std::type_info &ReflectClass<IconScreen>::getTypeInfo() const;

// 0x6d4450
void IconScreenPanel::on_focus(unsigned char focused)
{
    if (m_difficultyDropDown.m_object != NULL)
        m_difficultyDropDown.get()->SetChoiceByValue(m_difficulty.pointer->get().pointer->m_id);
}

// 0x6d44e0
template
Result ClassMember<IconScreen, LabelStyle>::read(const OmJson &json, void *pObject) const;

// 0x6d4570
template
Result ClassMember<IconScreen, LabelStyle>::read(Stream *pS, void *pObject) const;

// 0x6d4600
template
Result ClassMember<IconScreen, ui::Position>::read(const OmJson &json, void *pObject) const;

// 0x6d4670
template
Result ClassMember<IconScreen, ui::Position>::read(Stream *pS, void *pObject) const;

// 0x6d46e0: Serializer<ui::Position>::read (engine/ui/uiserializer.h), kept
// out of line here.

// 0x6d48d0
void registerIconScreen()
{
    g_reflectRegistry->add(new ReflectClass<IconScreen>("IconScreen"));
    reflectMember("IconScreen", "TitleLabel", &IconScreen::setTitleLabel, &IconScreen::getTitleLabel,
                  &IconScreen::getTitleLabel);
    reflectMember("IconScreen", "BackgroundImageFileName", &IconScreen::setBackgroundImageFileName,
                  &IconScreen::getBackgroundImageFileName, &IconScreen::getBackgroundImageFileName);
    reflectMember("IconScreen", "IconTextStyle", &IconScreen::setIconTextStyle, &IconScreen::getIconTextStyle,
                  &IconScreen::getIconTextStyle);
    reflectMember("IconScreen", "IconHighlightedTextStyle", &IconScreen::setIconHighlightedTextStyle,
                  &IconScreen::getIconHighlightedTextStyle, &IconScreen::getIconHighlightedTextStyle);
    reflectMember("IconScreen", "IconSelectedTextStyle", &IconScreen::setIconSelectedTextStyle,
                  &IconScreen::getIconSelectedTextStyle, &IconScreen::getIconSelectedTextStyle);
    reflectMember("IconScreen", "IconFont", &IconScreen::setIconFont, &IconScreen::getIconFont,
                  &IconScreen::getIconFont);
    reflectMember("IconScreen", "BackButtonTextKey", &IconScreen::setBackButtonTextKey,
                  &IconScreen::getBackButtonTextKey, &IconScreen::getBackButtonTextKey);
    reflectMember("IconScreen", "RolloverTextPanelRect", &IconScreen::setRolloverTextPanelRect,
                  &IconScreen::getRolloverTextPanelRect, &IconScreen::getRolloverTextPanelRect);
    reflectMember("IconScreen", "RolloverTextPanelFont", &IconScreen::setRolloverTextPanelFont,
                  &IconScreen::getRolloverTextPanelFont, &IconScreen::getRolloverTextPanelFont);
    reflectMember("IconScreen", "RolloverTextPanelTextStyle", &IconScreen::setRolloverTextPanelTextStyle,
                  &IconScreen::getRolloverTextPanelTextStyle, &IconScreen::getRolloverTextPanelTextStyle);
    reflectMember("IconScreen", "BackButtonRect", &IconScreen::setBackButtonRect, &IconScreen::getBackButtonRect,
                  &IconScreen::getBackButtonRect);
    reflectMember("IconScreen", "DifficultyDropDownPosition", &IconScreen::setDifficultyDropDownPosition,
                  &IconScreen::getDifficultyDropDownPosition, &IconScreen::getDifficultyDropDownPosition);
    reflectMember("IconScreen", "DifficultyDropDownWidth", &IconScreen::setDifficultyDropDownWidth,
                  &IconScreen::getDifficultyDropDownWidth, &IconScreen::getDifficultyDropDownWidth);
}

// 0x6d5270
void registerIconScreenButton()
{
    g_reflectRegistry->add(new ReflectClass<IconScreenButton>("IconScreenButton"));
    reflectMember("IconScreenButton", "Name", &IconScreenButton::setName, &IconScreenButton::getName,
                  &IconScreenButton::getName);
    reflectMember("IconScreenButton", "ButtonRect", &IconScreenButton::setButtonRect,
                  &IconScreenButton::getButtonRect, &IconScreenButton::getButtonRect);
    reflectMember("IconScreenButton", "TextRect", &IconScreenButton::setTextRect, &IconScreenButton::getTextRect,
                  &IconScreenButton::getTextRect);
    reflectMember("IconScreenButton", "ImageFileName", &IconScreenButton::setImageFileName,
                  &IconScreenButton::getImageFileName, &IconScreenButton::getImageFileName);
    reflectMember("IconScreenButton", "MouseUpBorderImageFileName", &IconScreenButton::setMouseUpBorderImageFileName,
                  &IconScreenButton::getMouseUpBorderImageFileName, &IconScreenButton::getMouseUpBorderImageFileName);
    reflectMember("IconScreenButton", "MouseDownBorderImageFileName",
                  &IconScreenButton::setMouseDownBorderImageFileName,
                  &IconScreenButton::getMouseDownBorderImageFileName,
                  &IconScreenButton::getMouseDownBorderImageFileName);
    reflectMember("IconScreenButton", "MouseOverBorderImageFileName",
                  &IconScreenButton::setMouseOverBorderImageFileName,
                  &IconScreenButton::getMouseOverBorderImageFileName,
                  &IconScreenButton::getMouseOverBorderImageFileName);
    reflectMember("IconScreenButton", "TextKey", &IconScreenButton::setTextKey, &IconScreenButton::getTextKey,
                  &IconScreenButton::getTextKey);
    reflectMember("IconScreenButton", "RolloverKey", &IconScreenButton::setRolloverKey,
                  &IconScreenButton::getRolloverKey, &IconScreenButton::getRolloverKey);
    reflectMember("IconScreenButton", "LabelHorizontalAlignment", &IconScreenButton::setLabelHorizontalAlignment,
                  &IconScreenButton::getLabelHorizontalAlignment, &IconScreenButton::getLabelHorizontalAlignment);
    reflectMember("IconScreenButton", "LabelVerticalAlignment", &IconScreenButton::setLabelVerticalAlignment,
                  &IconScreenButton::getLabelVerticalAlignment, &IconScreenButton::getLabelVerticalAlignment);
}

// 0x6d5da0
template
Result ClassMember<IconScreen, LabelStyle>::write(OmJson &json, void *pObject) const;

// 0x6d5e30
template
Result ClassMember<IconScreen, LabelStyle>::write(Stream *pS, void *pObject) const;

// 0x6d5ec0
template
Result ClassMember<IconScreen, ui::Position>::write(OmJson &json, void *pObject) const;

// 0x6d5f50
template
Result ClassMember<IconScreen, ui::Position>::write(Stream *pS, void *pObject) const;

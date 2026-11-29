// iconscreenpanel.h: the data of the screens made of a grid of icons (the
// campaign and the main menus): the layout of the screen (IconScreen) and of
// each of its buttons (IconScreenButton), as their data files give them.
//
// Original path: not known; game/ui/iconscreenpanel.h is provisional, after
// the panel (IconScreenPanel, by RTTI) whose file registers the two classes.
// The class names are from RTTI (ReflectClass<IconScreen>,
// ReflectClass<IconScreenButton>); the member names are the ones the
// reflection registers (game/ui/iconscreenpanel.cpp). Only what the
// registration uses is declared: the rest is not reconstructed yet.

#pragma once

#include <stddef.h>

#include <functional>
#include <vector>

#include "engine/core/dataexchange.h"
#include "engine/core/handleobject.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/alignment.h"
#include "engine/ui/font.h"
#include "engine/ui/labelstyle.h"
#include "engine/ui/textstyle.h"

// One button of an icon screen.
class IconScreenButton {
public:
    // An empty button: no texts, a text frame of 200 by 50, centred labels
    // (0x6d14f0). The copy constructor and the destructor are the
    // compiler's, kept out of line at 0x553f30 and 0x554be0 (the first file
    // that copied one).
    IconScreenButton();

    void setName(const String &value) { m_name = value; }
    String &getName() { return m_name; }
    const String &getName() const { return m_name; }
    void setButtonRect(const ui::Rect &value) { m_buttonRect = value; }
    ui::Rect &getButtonRect() { return m_buttonRect; }
    const ui::Rect &getButtonRect() const { return m_buttonRect; }
    void setTextRect(const ui::Rect &value) { m_textRect = value; }
    ui::Rect &getTextRect() { return m_textRect; }
    const ui::Rect &getTextRect() const { return m_textRect; }
    void setImageFileName(const String &value) { m_imageFileName = value; }
    String &getImageFileName() { return m_imageFileName; }
    const String &getImageFileName() const { return m_imageFileName; }
    void setMouseUpBorderImageFileName(const String &value) { m_mouseUpBorderImageFileName = value; }
    String &getMouseUpBorderImageFileName() { return m_mouseUpBorderImageFileName; }
    const String &getMouseUpBorderImageFileName() const { return m_mouseUpBorderImageFileName; }
    void setMouseDownBorderImageFileName(const String &value) { m_mouseDownBorderImageFileName = value; }
    String &getMouseDownBorderImageFileName() { return m_mouseDownBorderImageFileName; }
    const String &getMouseDownBorderImageFileName() const { return m_mouseDownBorderImageFileName; }
    void setMouseOverBorderImageFileName(const String &value) { m_mouseOverBorderImageFileName = value; }
    String &getMouseOverBorderImageFileName() { return m_mouseOverBorderImageFileName; }
    const String &getMouseOverBorderImageFileName() const { return m_mouseOverBorderImageFileName; }
    void setTextKey(const LocalizedString &value) { m_textKey = value; }
    LocalizedString &getTextKey() { return m_textKey; }
    const LocalizedString &getTextKey() const { return m_textKey; }
    void setRolloverKey(const LocalizedString &value) { m_rolloverKey = value; }
    LocalizedString &getRolloverKey() { return m_rolloverKey; }
    const LocalizedString &getRolloverKey() const { return m_rolloverKey; }
    void setLabelHorizontalAlignment(const ui::Alignment::Horizontal &value) { m_labelHorizontalAlignment = value; }
    ui::Alignment::Horizontal &getLabelHorizontalAlignment() { return m_labelHorizontalAlignment; }
    const ui::Alignment::Horizontal &getLabelHorizontalAlignment() const { return m_labelHorizontalAlignment; }
    void setLabelVerticalAlignment(const ui::Alignment::Vertical &value) { m_labelVerticalAlignment = value; }
    ui::Alignment::Vertical &getLabelVerticalAlignment() { return m_labelVerticalAlignment; }
    const ui::Alignment::Vertical &getLabelVerticalAlignment() const { return m_labelVerticalAlignment; }

    String m_name;                                        // +0x0, "Name"
    ui::Rect m_buttonRect;                                // +0xc, "ButtonRect"
    ui::Rect m_textRect;                                  // +0x1c, "TextRect"
    ui::Rect unk_0x2c;                                    // +0x2c, not registered
    String m_imageFileName;                               // +0x3c, "ImageFileName"
    String m_mouseUpBorderImageFileName;                  // +0x48, "MouseUpBorderImageFileName"
    String m_mouseDownBorderImageFileName;                // +0x54, "MouseDownBorderImageFileName"
    String m_mouseOverBorderImageFileName;                // +0x60, "MouseOverBorderImageFileName"
    LocalizedString m_textKey;                            // +0x6c, "TextKey"
    LocalizedString m_rolloverKey;                        // +0x80, "RolloverKey"
    ui::Alignment::Horizontal m_labelHorizontalAlignment; // +0x94, "LabelHorizontalAlignment"
    ui::Alignment::Vertical m_labelVerticalAlignment;     // +0x98, "LabelVerticalAlignment"
};

// The layout of an icon screen.
class IconScreen {
public:
    // The layout a screen starts with: a 50-high title across the screen,
    // the styles of the icons' texts in cream, black on white and yellow,
    // fonts 0 and 11, a back button at the bottom of a row of one and the
    // rollover text's panel (0x6d11f0; 0x6d3f00 calls it).
    IconScreen();
    // The compiler's copy, member by member, kept out of line: the panel's
    // constructor calls it for the lambda's copy of the layout (0x6d0fa0,
    // defaulted in iconscreenpanel.cpp).
    IconScreen(const IconScreen &other);

    void setTitleLabel(const LabelStyle &value) { m_titleLabel = value; }
    LabelStyle &getTitleLabel() { return m_titleLabel; }
    const LabelStyle &getTitleLabel() const { return m_titleLabel; }
    void setIconTextStyle(const ui::TextStyle &value) { m_iconTextStyle = value; }
    ui::TextStyle &getIconTextStyle() { return m_iconTextStyle; }
    const ui::TextStyle &getIconTextStyle() const { return m_iconTextStyle; }
    void setIconHighlightedTextStyle(const ui::TextStyle &value) { m_iconHighlightedTextStyle = value; }
    ui::TextStyle &getIconHighlightedTextStyle() { return m_iconHighlightedTextStyle; }
    const ui::TextStyle &getIconHighlightedTextStyle() const { return m_iconHighlightedTextStyle; }
    void setIconSelectedTextStyle(const ui::TextStyle &value) { m_iconSelectedTextStyle = value; }
    ui::TextStyle &getIconSelectedTextStyle() { return m_iconSelectedTextStyle; }
    const ui::TextStyle &getIconSelectedTextStyle() const { return m_iconSelectedTextStyle; }
    void setIconFont(const ref_ptr<const ui::Font> &value) { m_iconFont = value; }
    ref_ptr<const ui::Font> &getIconFont() { return m_iconFont; }
    const ref_ptr<const ui::Font> &getIconFont() const { return m_iconFont; }
    void setBackgroundImageFileName(const String &value) { m_backgroundImageFileName = value; }
    String &getBackgroundImageFileName() { return m_backgroundImageFileName; }
    const String &getBackgroundImageFileName() const { return m_backgroundImageFileName; }
    void setBackButtonTextKey(const LocalizedString &value) { m_backButtonTextKey = value; }
    LocalizedString &getBackButtonTextKey() { return m_backButtonTextKey; }
    const LocalizedString &getBackButtonTextKey() const { return m_backButtonTextKey; }
    void setBackButtonRect(const ui::Rect &value) { m_backButtonRect = value; }
    ui::Rect &getBackButtonRect() { return m_backButtonRect; }
    const ui::Rect &getBackButtonRect() const { return m_backButtonRect; }
    void setRolloverTextPanelRect(const ui::Rect &value) { m_rolloverTextPanelRect = value; }
    ui::Rect &getRolloverTextPanelRect() { return m_rolloverTextPanelRect; }
    const ui::Rect &getRolloverTextPanelRect() const { return m_rolloverTextPanelRect; }
    void setRolloverTextPanelFont(const ref_ptr<const ui::Font> &value) { m_rolloverTextPanelFont = value; }
    ref_ptr<const ui::Font> &getRolloverTextPanelFont() { return m_rolloverTextPanelFont; }
    const ref_ptr<const ui::Font> &getRolloverTextPanelFont() const { return m_rolloverTextPanelFont; }
    void setRolloverTextPanelTextStyle(const ui::TextStyle &value) { m_rolloverTextPanelTextStyle = value; }
    ui::TextStyle &getRolloverTextPanelTextStyle() { return m_rolloverTextPanelTextStyle; }
    const ui::TextStyle &getRolloverTextPanelTextStyle() const { return m_rolloverTextPanelTextStyle; }
    void setDifficultyDropDownPosition(const ui::Position &value) { m_difficultyDropDownPosition = value; }
    ui::Position &getDifficultyDropDownPosition() { return m_difficultyDropDownPosition; }
    const ui::Position &getDifficultyDropDownPosition() const { return m_difficultyDropDownPosition; }
    void setDifficultyDropDownWidth(const int &value) { m_difficultyDropDownWidth = value; }
    int &getDifficultyDropDownWidth() { return m_difficultyDropDownWidth; }
    const int &getDifficultyDropDownWidth() const { return m_difficultyDropDownWidth; }

    LabelStyle m_titleLabel;                         // +0x0, "TitleLabel"
    ui::TextStyle m_iconTextStyle;                   // +0x4c, "IconTextStyle"
    ui::TextStyle m_iconHighlightedTextStyle;        // +0x64, "IconHighlightedTextStyle"
    ui::TextStyle m_iconSelectedTextStyle;           // +0x7c, "IconSelectedTextStyle"
    ref_ptr<const ui::Font> m_iconFont;              // +0x94, "IconFont"
    String m_backgroundImageFileName;                // +0x98, "BackgroundImageFileName"
    LocalizedString m_backButtonTextKey;             // +0xa4, "BackButtonTextKey"
    ui::Rect m_backButtonRect;                       // +0xb8, "BackButtonRect"
    ui::Rect m_rolloverTextPanelRect;                // +0xc8, "RolloverTextPanelRect"
    ref_ptr<const ui::Font> m_rolloverTextPanelFont; // +0xd8, "RolloverTextPanelFont"
    ui::TextStyle m_rolloverTextPanelTextStyle;      // +0xdc, "RolloverTextPanelTextStyle"
    ui::Position m_difficultyDropDownPosition;       // +0xf4, "DifficultyDropDownPosition"
    int m_difficultyDropDownWidth;                   // +0xfc, "DifficultyDropDownWidth"
};

class Difficulty;
class DropDownPanel;

// A screen of a grid of icons (IconScreenPanel, by RTTI; 0x290 bytes): its
// layout's background, title, back button and rollover text, a button of
// each icon (its picture and borders from a folder, its label over it),
// and, when the layout gives it a width, a drop-down of the difficulties
// the player picks for a campaign. A press of an icon calls the function
// given with its index. The expansions' campaign groups and campaigns
// (game/campaign/newdlccampaign.cpp) and the custom campaigns make one.
class IconScreenPanel : public ScreenPanel {
public:
    IconScreenPanel(const IconScreen &screen, const std::vector<IconScreenButton> &buttons, const FilePath &folder,
                    const std::function<void(unsigned int)> &onPick,
                    const ref_ptr<DataExchange<ref_ptr<const Difficulty> > > &difficulty); // 0x6d1670
    // The destructor is the compiler's (0x6d3910 deleting).

    // The background over the whole screen, then the children.
    void draw() override;                                           // slot 15, 0x6d4020
    // The drop-down shows the difficulty again.
    void on_focus(unsigned char focused) override;                           // slot 48, 0x6d4450

    ref_ptr<ui::Drawable> m_background;                             // +0x27c
    ref_ptr<DataExchange<ref_ptr<const Difficulty> > > m_difficulty; // +0x280
    Handle<DropDownPanel> m_difficultyDropDown;                     // +0x284
};

// Register the classes with the reflection (0x6d48d0, 0x6d5270).
void registerIconScreen();
void registerIconScreenButton();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(IconScreenButton, m_name) == 0x0, "");
static_assert(offsetof(IconScreenButton, m_buttonRect) == 0xc, "");
static_assert(offsetof(IconScreenButton, m_textRect) == 0x1c, "");
static_assert(offsetof(IconScreenButton, unk_0x2c) == 0x2c, "");
static_assert(offsetof(IconScreenButton, m_imageFileName) == 0x3c, "");
static_assert(offsetof(IconScreenButton, m_mouseUpBorderImageFileName) == 0x48, "");
static_assert(offsetof(IconScreenButton, m_mouseDownBorderImageFileName) == 0x54, "");
static_assert(offsetof(IconScreenButton, m_mouseOverBorderImageFileName) == 0x60, "");
static_assert(offsetof(IconScreenButton, m_textKey) == 0x6c, "");
static_assert(offsetof(IconScreenButton, m_rolloverKey) == 0x80, "");
static_assert(offsetof(IconScreenButton, m_labelHorizontalAlignment) == 0x94, "");
static_assert(offsetof(IconScreenButton, m_labelVerticalAlignment) == 0x98, "");
static_assert(sizeof(IconScreenButton) == 0x9c, "");
static_assert(offsetof(IconScreen, m_titleLabel) == 0x0, "");
static_assert(offsetof(IconScreen, m_iconTextStyle) == 0x4c, "");
static_assert(offsetof(IconScreen, m_iconHighlightedTextStyle) == 0x64, "");
static_assert(offsetof(IconScreen, m_iconSelectedTextStyle) == 0x7c, "");
static_assert(offsetof(IconScreen, m_iconFont) == 0x94, "");
static_assert(offsetof(IconScreen, m_backgroundImageFileName) == 0x98, "");
static_assert(offsetof(IconScreen, m_backButtonTextKey) == 0xa4, "");
static_assert(offsetof(IconScreen, m_backButtonRect) == 0xb8, "");
static_assert(offsetof(IconScreen, m_rolloverTextPanelRect) == 0xc8, "");
static_assert(offsetof(IconScreen, m_rolloverTextPanelFont) == 0xd8, "");
static_assert(offsetof(IconScreen, m_rolloverTextPanelTextStyle) == 0xdc, "");
static_assert(offsetof(IconScreen, m_difficultyDropDownPosition) == 0xf4, "");
static_assert(offsetof(IconScreen, m_difficultyDropDownWidth) == 0xfc, "");
static_assert(sizeof(IconScreen) == 0x100, "");
static_assert(offsetof(IconScreenPanel, m_background) == 0x27c, "");
static_assert(offsetof(IconScreenPanel, m_difficultyDropDown) == 0x284, "");
static_assert(sizeof(IconScreenPanel) == 0x290, "");
#endif

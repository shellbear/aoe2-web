// textstyle.cpp: a text's style (textstyle.h): the drawing of a text in it,
// and the registration of ui::TextStyle with the reflection, which
// Engine::createTypes calls sixth. Partly reconstructed.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it holds, in the order of their decorated names, the instances of
// DrawStyled for the three drawings (0x4a0970, 0x4a0b20, 0x4a0c80: "??$D"
// sorts in front of the reflection's "??$a"), those of the reflection's
// templates for the class's members (0x4a0de0 to 0x4a1480), the three
// lambdas (0x4a1520, 0x4a1560, 0x4a15b0), DrawString and DrawStringInRect
// (0x4a15f0 to 0x4a16f0), the reflection's functions and the registration
// (0x4a1bc0), to 0x4a2390; the text and shape drawables (ui::TextDrawable,
// ui::ShapeImageDrawable, ui::SolidColorDrawable) lie in front. The
// members' read, write, describe and describeValue and
// ReflectClass<ui::TextStyle>::create are named at the end (the colour
// member's read from a stream is 0x47fa50, shared, written in
// engine/ui/labelpanel.cpp).

#include "engine/ui/textstyle.h"

#include <string>

#include "engine/localization/common/utf8conversion.h"
#include "engine/reflect/pending.h"
#include "engine/reflect/reflect.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/textdrawable.h"
#include "game/game.h"
#include "keptoutofline.h"

// Defined here.

// 0x4a0970, 0x4a0b20, 0x4a0c80 (the instances for the drawings of DrawString's
// wide text, of DrawStringInRect, and of DrawString's UTF-8 text)
// Normal: the text. InverseDropShadow: the text one down, the background
// colour one right. DropShadow: the background colour one down, the text
// one right. Outlined: the background colour at four corners (when the
// outline is on), the text one right.
template <class Draw>
void ui::TextStyle::DrawStyled(DrawContext *context, const Draw &draw)
{
    switch (m_style) {
    case Normal:
        context->SetTextColor(m_forgroundColor);
        draw(Position(0, 0));
        break;
    case InverseDropShadow:
        context->SetTextColor(m_forgroundColor);
        draw(Position(0, 1));
        context->SetTextColor(m_backgroundColor);
        draw(Position(1, 0));
        break;
    case DropShadow:
        context->SetTextColor(m_backgroundColor);
        draw(Position(0, 1));
        context->SetTextColor(m_forgroundColor);
        draw(Position(1, 0));
        break;
    case Outlined:
        if (unk_0x14) {
            context->SetTextColor(m_backgroundColor);
            draw(Position(0, -1));
            draw(Position(0, 1));
            draw(Position(2, -1));
            draw(Position(2, 1));
        }
        context->SetTextColor(m_forgroundColor);
        draw(Position(1, 0));
        break;
    }
}

// 0x4a0de0
template
void ReflectClass<ui::TextStyle>::addMember<ui::Color>(String name, void (ui::TextStyle::*set)(const ui::Color &),
    ui::Color &(ui::TextStyle::*get)(), const ui::Color &(ui::TextStyle::*getConst)() const);

// 0x4a0f30
template
void ReflectClass<ui::TextStyle>::addMember<ui::TextStyle::Style>(String name,
    void (ui::TextStyle::*set)(const ui::TextStyle::Style &), ui::TextStyle::Style &(ui::TextStyle::*get)(),
    const ui::TextStyle::Style &(ui::TextStyle::*getConst)() const);

// 0x4a1080
template
String ReflectRegistry::describe<ui::TextStyle::Style>(const ui::TextStyle::Style &value);

// 0x4a1150
template
String ReflectRegistry::dump<ui::TextStyle::Style>(const ui::TextStyle::Style &value);

// 0x4a1220
template
Result ReflectRegistry::read<ui::TextStyle::Style>(const OmJson &json, ui::TextStyle::Style &value);

// 0x4a1300
template
Result ReflectRegistry::read<ui::TextStyle::Style>(Stream *pS, ui::TextStyle::Style &value);

// 0x4a13a0
template
Result ReflectRegistry::write<ui::TextStyle::Style>(OmJson &json, const ui::TextStyle::Style &value);

// 0x4a1480
template
Result ReflectRegistry::write<ui::TextStyle::Style>(Stream *pS, const ui::TextStyle::Style &value);

// 0x4a15f0, 0x4a15b0 (lambda)
void ui::TextStyle::DrawString(ui::DrawContext *context, const char *text, unsigned int length, const Position &position)
{
    std::wstring wide;
    Utf8ToWide(text, length, &wide);
    DrawStyled(context, [context, &wide, position](const Position &offset) {
        ui::DrawString(context, wide.c_str(), wide.size(), position + offset);
    });
}

// 0x4a16b0, 0x4a1520 (lambda)
void ui::TextStyle::DrawString(ui::DrawContext *context, const wchar_t *text, unsigned int length,
                             const Position &position)
{
    DrawStyled(context, [context, text, length, position](const Position &offset) {
        ui::DrawString(context, text, length, position + offset);
    });
}

// 0x4a16f0, 0x4a1560 (lambda)
void ui::TextStyle::DrawStringInRect(ui::DrawContext *context, const char *text, unsigned int length, const Rect &rect,
                                   unsigned int flags)
{
    std::wstring wide;
    Utf8ToWide(text, length, &wide);
    if (m_style == Outlined) {
        int mode = g_game->prog_mode.pointer->m_mode;
        if (mode == 1 || mode == 3)
            unk_0x14 = false;
    }
    DrawStyled(context, [context, &wide, rect, flags](const Position &offset) {
        ui::DrawStringInRect(context, wide.c_str(), wide.size(),
                             Rect(rect.getPosition() + offset, rect.getSize()), flags);
    });
    if (!unk_0x14) {
        unk_0x14 = true;
        context->Outline(rect, m_forgroundColor, m_backgroundColor);
    }
}

// 0x4a1bc0
void registerTextStyle()
{
    g_reflectRegistry->add(new ReflectClass<ui::TextStyle>("TextStyle"));
    reflectMember("TextStyle", "ForgroundColor", &ui::TextStyle::setForgroundColor,
                  &ui::TextStyle::getForgroundColor, &ui::TextStyle::getForgroundColor);
    reflectMember("TextStyle", "BackgroundColor", &ui::TextStyle::setBackgroundColor,
                  &ui::TextStyle::getBackgroundColor, &ui::TextStyle::getBackgroundColor);
    reflectMember("TextStyle", "Style", &ui::TextStyle::setStyle, &ui::TextStyle::getStyle, &ui::TextStyle::getStyle);
    g_reflectRegistry->add(new ReflectEnum<ui::TextStyle::Style>("ui::TextStyle::Style"));
    reflectValue("ui::TextStyle::Style", "Normal", ui::TextStyle::Normal);
    reflectValue("ui::TextStyle::Style", "InverseDropShadow", ui::TextStyle::InverseDropShadow);
    reflectValue("ui::TextStyle::Style", "DropShadow", ui::TextStyle::DropShadow);
    reflectValue("ui::TextStyle::Style", "Outlined", ui::TextStyle::Outlined);
}

// The instances of the reflection's templates whose slots were written
// later (ClassMember's writes to JSON and texts, the other slots of the
// same members), in address order.

// 0x4a1800
template
void *ReflectClass<ui::TextStyle>::create();

// 0x4a18a0 (also describeValue's slot: the colour's two texts are one)
template
String ClassMember<ui::TextStyle, ui::Color>::describe(void *pObject) const;

// 0x4a1900
template
String ClassMember<ui::TextStyle, ui::TextStyle::Style>::describe(void *pObject) const;

// 0x4a1980
template
String ClassMember<ui::TextStyle, ui::TextStyle::Style>::describeValue(void *pObject) const;

// 0x4a1a30
template
Result ClassMember<ui::TextStyle, ui::Color>::read(const OmJson &json, void *pObject) const;

// 0x4a1aa0
template
Result ClassMember<ui::TextStyle, ui::TextStyle::Style>::read(const OmJson &json, void *pObject) const;

// 0x4a1b30
template
Result ClassMember<ui::TextStyle, ui::TextStyle::Style>::read(Stream *pS, void *pObject) const;

// The setters the registration takes the addresses of, kept out of line
// (each folded with the other classes' of the same member).

// 0x4a2240
KEPT_OUT_OF_LINE(ui::TextStyle::setBackgroundColor);

// 0x4a2260
KEPT_OUT_OF_LINE(ui::TextStyle::setForgroundColor);

// 0x4a2280
KEPT_OUT_OF_LINE(ui::TextStyle::setStyle);

// 0x4a2290
template
Result ClassMember<ui::TextStyle, ui::Color>::write(OmJson &json, void *pObject) const;

// 0x4a2300
template
Result ClassMember<ui::TextStyle, ui::TextStyle::Style>::write(OmJson &json, void *pObject) const;

// 0x4a2390
template
Result ClassMember<ui::TextStyle, ui::TextStyle::Style>::write(Stream *pS, void *pObject) const;

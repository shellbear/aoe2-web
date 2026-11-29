// labelpanel.cpp: LabelPanel (by RTTI, labelpanel.h) and the style of its
// label. Partly reconstructed: the label's construction and drawing, the
// registration of LabelStyle (labelstyle.h) with the reflection, which
// Engine::createTypes calls fifth, and the instances of the reflection's
// templates it makes.
//
// Original path: not known (provisional, after the class whose functions
// fill the unit). The unit's bounds are not settled: it follows
// DropDownPanel's file and runs to 0x4811c0, where the instances of
// engine/serialize/serializers/stdserializer.h begin. The members'
// reads from a stream, writes and texts are named at the end of the file
// (every later class with members of these types shares them), the texts
// of a font and of a LocalizedString member among them (0x47f0d0,
// "Unimplemented dump", and 0x47f170, which expands
// LocalizedString::GetText). LabelPanel's deleting destructor
// (0x47e860) is claimed.
// The destructors of LabelStyle and LocalizedString kept out of line
// (0x47e7a0, 0x47e810) and the serializers' inline functions (0x480080,
// 0x480330, 0x4811c0) are claimed with KEPT_OUT_OF_LINE.

#include "engine/ui/labelstyle.h"

#include <stdlib.h>
#include <string.h>

#include <utility>

#include "Decomp/Placeholders.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/reflect.h"
#include "engine/ui/alignment.h"
#include "engine/ui/controlpanel.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/labelpanel.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/textstyle.h"
#include "keptoutofline.h"

// Defined here.

// 0x47cc50 (the first function of the unit)
template
Result ReadJsonMember<int>(const OmJson &json, const char *name, int &value, bool optional);

// 0x47cdc0
template
void ReflectClass<LabelStyle>::addMember<ref_ptr<const ui::Font> >(String name,
    void (LabelStyle::*set)(const ref_ptr<const ui::Font> &), ref_ptr<const ui::Font> &(LabelStyle::*get)(),
    const ref_ptr<const ui::Font> &(LabelStyle::*getConst)() const);

// 0x47cf10
template
void ReflectClass<LabelStyle>::addMember<LocalizedString>(String name, void (LabelStyle::*set)(const LocalizedString &),
    LocalizedString &(LabelStyle::*get)(), const LocalizedString &(LabelStyle::*getConst)() const);

// 0x47d060
template
void ReflectClass<LabelStyle>::addMember<ui::Rect>(String name, void (LabelStyle::*set)(const ui::Rect &),
    ui::Rect &(LabelStyle::*get)(), const ui::Rect &(LabelStyle::*getConst)() const);

// 0x47d1b0
template
void ReflectClass<LabelStyle>::addMember<ui::TextStyle>(String name, void (LabelStyle::*set)(const ui::TextStyle &),
    ui::TextStyle &(LabelStyle::*get)(), const ui::TextStyle &(LabelStyle::*getConst)() const);

// 0x47d300
template
void ReflectClass<LabelStyle>::addMember<ui::Alignment::Horizontal>(String name,
    void (LabelStyle::*set)(const ui::Alignment::Horizontal &), ui::Alignment::Horizontal &(LabelStyle::*get)(),
    const ui::Alignment::Horizontal &(LabelStyle::*getConst)() const);

// 0x47d450
template
void ReflectClass<LabelStyle>::addMember<ui::Alignment::Vertical>(String name,
    void (LabelStyle::*set)(const ui::Alignment::Vertical &), ui::Alignment::Vertical &(LabelStyle::*get)(),
    const ui::Alignment::Vertical &(LabelStyle::*getConst)() const);

// 0x47d5a0
template
void ReflectClass<LabelStyle>::addMember<bool>(String name, void (LabelStyle::*set)(const bool &),
    bool &(LabelStyle::*get)(), const bool &(LabelStyle::*getConst)() const);

// 0x47d6f0
template
String ReflectRegistry::describe<ui::TextStyle>(const ui::TextStyle &value);

// 0x47d7c0
template
String ReflectRegistry::describe<ui::Alignment::Horizontal>(const ui::Alignment::Horizontal &value);

// 0x47d890
template
String ReflectRegistry::describe<ui::Alignment::Vertical>(const ui::Alignment::Vertical &value);

// 0x47d960
template
String ReflectRegistry::dump<ui::TextStyle>(const ui::TextStyle &value);

// 0x47da30
template
String ReflectRegistry::dump<ui::Alignment::Horizontal>(const ui::Alignment::Horizontal &value);

// 0x47db00
template
String ReflectRegistry::dump<ui::Alignment::Vertical>(const ui::Alignment::Vertical &value);

// 0x47dbd0
template
Result ReflectRegistry::read<ui::TextStyle>(const OmJson &json, ui::TextStyle &value);

// 0x47dcd0
template
Result ReflectRegistry::read<ui::TextStyle>(Stream *pS, ui::TextStyle &value);

// 0x47dd70
template
Result ReflectRegistry::read<ui::Alignment::Horizontal>(const OmJson &json, ui::Alignment::Horizontal &value);

// 0x47de70
template
Result ReflectRegistry::read<ui::Alignment::Horizontal>(Stream *pS, ui::Alignment::Horizontal &value);

// 0x47df10
template
Result ReflectRegistry::read<ui::Alignment::Vertical>(const OmJson &json, ui::Alignment::Vertical &value);

// 0x47e010
template
Result ReflectRegistry::read<ui::Alignment::Vertical>(Stream *pS, ui::Alignment::Vertical &value);

// 0x47e0b0
template
Result ReflectRegistry::write<ui::TextStyle>(OmJson &json, const ui::TextStyle &value);

// 0x47e1b0
template
Result ReflectRegistry::write<ui::TextStyle>(Stream *pS, const ui::TextStyle &value);

// 0x47e250
template
Result ReflectRegistry::write<ui::Alignment::Horizontal>(OmJson &json, const ui::Alignment::Horizontal &value);

// 0x47e350
template
Result ReflectRegistry::write<ui::Alignment::Horizontal>(Stream *pS, const ui::Alignment::Horizontal &value);

// 0x47e3f0
template
Result ReflectRegistry::write<ui::Alignment::Vertical>(OmJson &json, const ui::Alignment::Vertical &value);

// 0x47e4f0
template
Result ReflectRegistry::write<ui::Alignment::Vertical>(Stream *pS, const ui::Alignment::Vertical &value);

// 0x47e590
// ref_ptr<T>'s copy constructor (engine/core/refcounted.h), the instance
// kept out of line here (one body for every T).
template
ref_ptr<const ui::Font>::ref_ptr(const ref_ptr<const ui::Font> &other);

// 0x47e5b0
LabelPanel::LabelPanel(Panel *parent, const LabelStyle &style) : ControlPanel(parent, style.m_rect), m_style(style)
{
}

// 0x47e6b0
// Every member, the text and the font taken over.
LabelStyle::LabelStyle(LocalizedString textKey, ui::Rect rect, ui::TextStyle textStyle, ref_ptr<const ui::Font> font,
                       ui::Alignment::Horizontal horizontalAlignment, ui::Alignment::Vertical verticalAlignment,
                       bool multiline)
    : m_textKey(std::move(textKey)), m_rect(rect), m_textStyle(textStyle), m_font(std::move(font)),
      m_horizontalAlignment(horizontalAlignment), m_verticalAlignment(verticalAlignment), m_multiline(multiline)
{
}

// A failed call fails the caller with its result; one that succeeded counts
// as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x47e7a0
// LabelStyle's destructor (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(LabelStyle::~LabelStyle);

// 0x47e810
// LocalizedString's destructor, likewise.
KEPT_OUT_OF_LINE_CALLED(LocalizedString::~LocalizedString);

// 0x47e860 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(LabelPanel::~LabelPanel);

// 0x47e900
// 0.985 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// All four read before the rectangle takes them. 0.980: frame slots only.
Result StreamSerializer<ui::Rect>::Read(Stream *stream, ui::Rect *value)
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    RESULT_CHECK(SRead("", 0, "& x", stream, &x));
    RESULT_CHECK(SRead("", 0, "& y", stream, &y));
    RESULT_CHECK(SRead("", 0, "& width", stream, &width));
    RESULT_CHECK(SRead("", 0, "& height", stream, &height));
    *value = ui::Rect(x, y, width, height);
    return Result("", 0);
}

// 0x47ebb0
// 0.909 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// Each from a copy. 0.903: the calls and stores in order; the executable
// keeps one Result for the four writes where this build has two (its frame
// is 16 bytes smaller). Scoped copies dropped it to 0.745.
Result StreamSerializer<ui::Rect>::Write(Stream *stream, ui::Rect *value)
{
    int x = value->x;
    RESULT_CHECK(SWrite("", 0, "rect.GetX()", stream, &x));
    int y = value->y;
    RESULT_CHECK(SWrite("", 0, "rect.GetY()", stream, &y));
    int width = value->width;
    RESULT_CHECK(SWrite("", 0, "rect.GetWidth()", stream, &width));
    int height = value->height;
    RESULT_CHECK(SWrite("", 0, "rect.GetHeight()", stream, &height));
    return Result("", 0);
}

// 0x47ef90
// The text is the style's own, or the string tables' text of its key or of
// its number ("" for none).
void LabelPanel::draw()
{
    ui::DrawContext context(m_renderArea);
    context.SetFont(m_style.m_font);
    const char *text;
    if (!m_style.m_textKey.m_isLocalized)
        text = m_style.m_textKey.m_keyOrText.cString();
    else {
        const char *key;
        if (m_style.m_textKey.m_id == -2) {
            if (m_style.m_textKey.m_keyOrText.Length() == 0) {
                text = "";
                goto draw;
            }
            key = m_style.m_textKey.m_keyOrText.cString();
        }
        else {
            _itoa_s(m_style.m_textKey.m_id, DAT_00ada368, 100, 10);
            key = DAT_00ada368;
        }
        const char *localized = g_localization->GetString(key);
        text = localized != NULL ? localized : "";
    }
draw:
    m_style.m_textStyle.DrawStringInRect(&context, text, strlen(text), get_rect(), getDrawFlags());
}

// 0x47f8e0
unsigned int LabelPanel::getDrawFlags()
{
    return ui::ToTextFormatFlags(m_style.m_horizontalAlignment, m_style.m_verticalAlignment) |
           (!m_style.m_multiline ? DT_SINGLELINE : DT_WORDBREAK);
}

// 0x47f930
// LabelStyle::getRect (inline in labelstyle.h, `lea eax, [ecx + 0x14]`),
// kept out of line for the reflection's member pointers: registerLabelStyle
// passes it as both getters (const and not, the same bytes), and the linker
// folded the other getters of a member at +0x14 into it (13 sites push it).
KEPT_OUT_OF_LINE_CALLED(LabelStyle::getRect);

// 0x47f980 (also ReflectClass<ui::TextStyle>'s)
template
const std::type_info &ClassMember<LabelStyle, ui::TextStyle>::getTypeInfo() const;

// 0x47f9c0
template
const std::type_info &ReflectClass<LabelStyle>::getTypeInfo() const;

// 0x47fae0 (also every class's LocalizedString member)
template
Result ClassMember<LabelStyle, LocalizedString>::read(const OmJson &json, void *pObject) const;

// 0x47fb50 (also every class's ui::Rect member)
template
Result ClassMember<LabelStyle, ui::Rect>::read(const OmJson &json, void *pObject) const;

// 0x47fc30
template
Result ClassMember<LabelStyle, ui::TextStyle>::read(const OmJson &json, void *pObject) const;

// 0x47fd50 (also IconScreenButton's)
template
Result ClassMember<LabelStyle, ui::Alignment::Horizontal>::read(const OmJson &json, void *pObject) const;

// 0x47fe70 (also IconScreenButton's)
template
Result ClassMember<LabelStyle, ui::Alignment::Vertical>::read(const OmJson &json, void *pObject) const;

// 0x47ff90
template
Result ClassMember<LabelStyle, bool>::read(const OmJson &json, void *pObject) const;

// 0x480080 is Serializer<ui::Rect>::read (engine/ui/uiserializer.h) and
// 0.820 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// 0x480330 Serializer<bool>::read (basicserializer.h), kept out of line here.

// 0x480080
// Serializer<ui::Rect>::read (inline in uiserializer.h): the copy kept out of
// line here. Same 0.79: the executable expands the failed checks' Result
// destructors (the counted release) after each read, where this build calls
// them; the checks as `do { } while (0)` (lever bd) expand every one
// (0.71).
KEPT_OUT_OF_LINE(Serializer<ui::Rect>::read);

// 0x480330
// Serializer<bool>::read (inline in basicserializer.h), likewise.
KEPT_OUT_OF_LINE(Serializer<bool>::read);

// 0x4804b0
void registerLabelStyle()
{
    g_reflectRegistry->add(new ReflectClass<LabelStyle>("LabelStyle"));
    reflectMember("LabelStyle", "TextKey", &LabelStyle::setTextKey, &LabelStyle::getTextKey, &LabelStyle::getTextKey);
    reflectMember("LabelStyle", "Rect", &LabelStyle::setRect, &LabelStyle::getRect, &LabelStyle::getRect);
    reflectMember("LabelStyle", "TextStyle", &LabelStyle::setTextStyle, &LabelStyle::getTextStyle,
                  &LabelStyle::getTextStyle);
    reflectMember("LabelStyle", "Font", &LabelStyle::setFont, &LabelStyle::getFont, &LabelStyle::getFont);
    reflectMember("LabelStyle", "HorizontalAlignment", &LabelStyle::setHorizontalAlignment,
                  &LabelStyle::getHorizontalAlignment, &LabelStyle::getHorizontalAlignment);
    reflectMember("LabelStyle", "VerticalAlignment", &LabelStyle::setVerticalAlignment,
                  &LabelStyle::getVerticalAlignment, &LabelStyle::getVerticalAlignment);
    reflectMember("LabelStyle", "Multiline", &LabelStyle::setMultiline, &LabelStyle::getMultiline,
                  &LabelStyle::getMultiline);
}

// The instances of the reflection's templates whose slots were written
// later (ClassMember's writes to JSON and texts, the other slots of the
// same members), in address order.

// 0x47ee40
template
void *ReflectClass<LabelStyle>::create();



// 0x47f0d0 (also describeValue's slot: the members' two texts of a font
// folded)
template
String ClassMember<LabelStyle, ref_ptr<const ui::Font> >::describe(void *pObject) const;

// 0x47f170 (also describeValue's slot)
// 0.766: the executable expands LocalizedString::GetText here, which this
// build calls (see engine/localization/localizedstringserializer.h's
// TODO(decomp)); the rest the same.
template
String ClassMember<LabelStyle, LocalizedString>::describe(void *pObject) const;

// 0x47f250
template
String ClassMember<LabelStyle, ui::Rect>::describe(void *pObject) const;

// 0x47f350
template
String ClassMember<LabelStyle, ui::TextStyle>::describe(void *pObject) const;

// 0x47f3d0
template
String ClassMember<LabelStyle, ui::Alignment::Horizontal>::describe(void *pObject) const;

// 0x47f450
template
String ClassMember<LabelStyle, ui::Alignment::Vertical>::describe(void *pObject) const;

// 0x47f4d0
template
String ClassMember<LabelStyle, bool>::describe(void *pObject) const;

// 0x47f5a0
template
String ClassMember<LabelStyle, ui::Rect>::describeValue(void *pObject) const;

// 0x47f6a0
template
String ClassMember<LabelStyle, ui::TextStyle>::describeValue(void *pObject) const;

// 0x47f720
template
String ClassMember<LabelStyle, ui::Alignment::Horizontal>::describeValue(void *pObject) const;

// 0x47f7a0
template
String ClassMember<LabelStyle, ui::Alignment::Vertical>::describeValue(void *pObject) const;

// 0x47f820
template
String ClassMember<LabelStyle, bool>::describeValue(void *pObject) const;

// 0x47f9e0
template
Result ClassMember<LabelStyle, ref_ptr<const ui::Font> >::read(const OmJson &json, void *pObject) const;

// 0x47fa50
template
Result ClassMember<LabelStyle, LocalizedString>::read(Stream *pS, void *pObject) const;

// 0x47fbc0
template
Result ClassMember<LabelStyle, ui::Rect>::read(Stream *pS, void *pObject) const;

// 0x47fcc0
template
Result ClassMember<LabelStyle, ui::TextStyle>::read(Stream *pS, void *pObject) const;

// 0x47fde0
template
Result ClassMember<LabelStyle, ui::Alignment::Horizontal>::read(Stream *pS, void *pObject) const;

// 0x47ff00
template
Result ClassMember<LabelStyle, ui::Alignment::Vertical>::read(Stream *pS, void *pObject) const;

// 0x480000
template
Result ClassMember<LabelStyle, bool>::read(Stream *pS, void *pObject) const;

// 0x480a20
// LabelStyle::setFont (inline in labelstyle.h), kept out of line for the
// reflection's member pointer.
KEPT_OUT_OF_LINE(LabelStyle::setFont);

// 0x480a50
// LabelStyle::setHorizontalAlignment (inline in labelstyle.h), kept out of line for the
// reflection's member pointer.
KEPT_OUT_OF_LINE(LabelStyle::setHorizontalAlignment);

// 0x480a60
// LabelStyle::setMultiline (inline in labelstyle.h), kept out of line for the
// reflection's member pointer.
KEPT_OUT_OF_LINE(LabelStyle::setMultiline);

// 0x480a70
// LabelStyle::setRect (inline in labelstyle.h), kept out of line for the
// reflection's member pointer.
KEPT_OUT_OF_LINE(LabelStyle::setRect);

// 0x480a90
// LabelStyle::setTextKey (inline in labelstyle.h), kept out of line for the
// reflection's member pointer.
KEPT_OUT_OF_LINE(LabelStyle::setTextKey);

// 0x480ab0
// LabelStyle::setTextStyle (inline in labelstyle.h), kept out of line for the
// reflection's member pointer.
KEPT_OUT_OF_LINE(LabelStyle::setTextStyle);

// 0x480ad0
// LabelStyle::setVerticalAlignment (inline in labelstyle.h), kept out of line for the
// reflection's member pointer.
KEPT_OUT_OF_LINE(LabelStyle::setVerticalAlignment);

// 0x480ae0
template
Result ClassMember<LabelStyle, ref_ptr<const ui::Font> >::write(OmJson &json, void *pObject) const;

// 0x480b50
template
Result ClassMember<LabelStyle, LocalizedString>::write(Stream *pS, void *pObject) const;

// 0x480be0
template
Result ClassMember<LabelStyle, LocalizedString>::write(OmJson &json, void *pObject) const;

// 0x480c50
template
Result ClassMember<LabelStyle, ui::Rect>::write(OmJson &json, void *pObject) const;

// 0x480ce0
template
Result ClassMember<LabelStyle, ui::Rect>::write(Stream *pS, void *pObject) const;

// 0x480d50
template
Result ClassMember<LabelStyle, ui::TextStyle>::write(OmJson &json, void *pObject) const;

// 0x480de0
template
Result ClassMember<LabelStyle, ui::TextStyle>::write(Stream *pS, void *pObject) const;

// 0x480e70
template
Result ClassMember<LabelStyle, ui::Alignment::Horizontal>::write(OmJson &json, void *pObject) const;

// 0x480f00
template
Result ClassMember<LabelStyle, ui::Alignment::Horizontal>::write(Stream *pS, void *pObject) const;

// 0x480f90
template
Result ClassMember<LabelStyle, ui::Alignment::Vertical>::write(OmJson &json, void *pObject) const;

// 0x481020
template
Result ClassMember<LabelStyle, ui::Alignment::Vertical>::write(Stream *pS, void *pObject) const;

// 0x4810b0
template
Result ClassMember<LabelStyle, bool>::write(OmJson &json, void *pObject) const;

// 0x481120
template
Result ClassMember<LabelStyle, bool>::write(Stream *pS, void *pObject) const;

// 0x4811c0 is Serializer<bool>::write (engine/serialize/serializers/
// basicserializer.h), kept out of line behind the unit.

// 0x4811c0
// Serializer<bool>::write (inline in basicserializer.h): the copy kept out
// of line behind the unit. Same 0.66, as Serializer<String>::write
// (engine/filesystem/filepath.cpp): the executable makes the place before
// the `new` and expands OmJsonBoolean's constructor.
KEPT_OUT_OF_LINE(Serializer<bool>::write);

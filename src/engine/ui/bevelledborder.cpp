// bevelledborder.cpp: ui::BevelledBorder (bevelledborder.h). Partly
// reconstructed: the registration with the reflection, which
// Engine::createTypes calls eighth, the instances of the reflection's
// templates it makes, the constructor of a type and colours (the main menu
// makes one), and the drawing of the bevel and its insets (0x4990b0 to
// 0x4994d0).
//
// Original path: not known (provisional). The unit runs from about 0x498880
// to 0x49ad00, where the instances of
// engine/serialize/serializers/stdserializer.h begin. The members'
// read, write, describe and describeValue (0x499990 to 0x499c60, 0x499d30
// to 0x499ea0, 0x49a880 to 0x49a9f0; those for std::array<ui::Color, 6>
// serve SinFile as well) and the write to JSON of
// ReflectEnum<ui::BevelledBorder::Type> (0x49aa80) are named at the end.
// The registry's describe, dump, reads and writes of the border's type
// (0x498b20 to 0x498f20) are named in front of the constructor. Not
// reconstructed yet: the class's other functions (0x499540 to 0x4996e0)
// and 0x499f30. Those are std::array<ui::Color, 6>'s read and
// write of a stream (0x499560, 0x4996e0) and its read from JSON (0x499f30),
// claimed below.

#include "engine/ui/bevelledborder.h"

#include "engine/reflect/reflect.h"
#include "engine/serialize/streamserializer.h"
#include "engine/ui/drawcontext.h"
#include "keptoutofline.h"

// 0x498880
template
void ReflectClass<ui::BevelledBorder>::addMember<std::array<ui::Color, 6> >(String name,
    void (ui::BevelledBorder::*set)(const std::array<ui::Color, 6> &),
    std::array<ui::Color, 6> &(ui::BevelledBorder::*get)(),
    const std::array<ui::Color, 6> &(ui::BevelledBorder::*getConst)() const);

// 0x4989d0
template
void ReflectClass<ui::BevelledBorder>::addMember<ui::BevelledBorder::Type>(String name,
    void (ui::BevelledBorder::*set)(const ui::BevelledBorder::Type &),
    ui::BevelledBorder::Type &(ui::BevelledBorder::*get)(),
    const ui::BevelledBorder::Type &(ui::BevelledBorder::*getConst)() const);

// 0x498b20
template
String ReflectRegistry::describe<ui::BevelledBorder::Type>(const ui::BevelledBorder::Type &value);

// 0x498bf0
template
String ReflectRegistry::dump<ui::BevelledBorder::Type>(const ui::BevelledBorder::Type &value);

// 0x498cc0
template
Result ReflectRegistry::read<ui::BevelledBorder::Type>(const OmJson &json, ui::BevelledBorder::Type &value);

// 0x498da0
template
Result ReflectRegistry::read<ui::BevelledBorder::Type>(Stream *pS, ui::BevelledBorder::Type &value);

// 0x498e40
template
Result ReflectRegistry::write<ui::BevelledBorder::Type>(OmJson &json, const ui::BevelledBorder::Type &value);

// 0x498f20
template
Result ReflectRegistry::write<ui::BevelledBorder::Type>(Stream *pS, const ui::BevelledBorder::Type &value);

// 0x498fc0
ui::BevelledBorder::BevelledBorder(Type type, const std::array<Color, 6> &colorArray)
    : m_colorArray(colorArray), m_type(type)
{
}

// 0x499050 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ui::BevelledBorder::~BevelledBorder);

// 0x4990b0
void ui::BevelledBorder::Draw(DrawContext *context, const Rect &area)
{
    switch (m_type) {
    case In1:
        DrawBevel1(context, area, true);
        return;
    case In2:
        DrawBevel2(context, area, true);
        return;
    case In3:
        DrawBevel3(context, area, true);
        return;
    case Out1:
        DrawBevel1(context, area, false);
        return;
    case Out2:
        DrawBevel2(context, area, false);
        return;
    case Out3:
        DrawBevel3(context, area, false);
        return;
    }
}

// 0x499140
void ui::BevelledBorder::DrawBevel1(DrawContext *context, const Rect &area, bool in)
{
    Color first = m_colorArray[in ? 5 : 0];
    Color second = m_colorArray[in ? 0 : 5];
    DrawEdges(context, area, first, second);
}

// 0x4991c0
void ui::BevelledBorder::DrawBevel2(DrawContext *context, const Rect &area, bool in)
{
    Color first = m_colorArray[in ? 5 : 0];
    Color innerFirst = m_colorArray[in ? 4 : 1];
    Color innerSecond = m_colorArray[in ? 1 : 4];
    Color second = m_colorArray[in ? 0 : 5];
    DrawEdges(context, area, first, second);
    Rect inner(area.x + 1, area.y + 1, area.width - 2, area.height - 2);
    DrawEdges(context, inner, innerFirst, innerSecond);
}

// 0x4992b0
void ui::BevelledBorder::DrawBevel3(DrawContext *context, const Rect &area, bool in)
{
    Color first = m_colorArray[in ? 5 : 0];
    Color middleFirst = m_colorArray[in ? 4 : 1];
    Color innerFirst = m_colorArray[2 + in];
    Color innerSecond = m_colorArray[2 + (in ^ 1)];
    Color middleSecond = m_colorArray[in ? 1 : 4];
    Color second = m_colorArray[in ? 0 : 5];
    DrawEdges(context, area, first, second);
    Rect inner(area.x + 1, area.y + 1, area.width - 2, area.height - 2);
    DrawEdges(context, inner, middleFirst, middleSecond);
    inner = Rect(area.x + 2, area.y + 2, area.width - 4, area.height - 4);
    DrawEdges(context, inner, innerFirst, innerSecond);
}

// 0x499400
void ui::BevelledBorder::DrawEdges(DrawContext *context, const Rect &rect, const Color &first, const Color &second)
{
    context->DrawLine(Position(rect.x, rect.y), Position(rect.x + rect.width, rect.y), first, 1);
    context->DrawLine(Position(rect.x + rect.width - 1, rect.y), Position(rect.x + rect.width - 1, rect.y + rect.height),
                      second, 1);
    context->DrawLine(Position(rect.x, rect.y + rect.height - 1), Position(rect.x + rect.width, rect.y + rect.height - 1),
                      second, 1);
    context->DrawLine(Position(rect.x, rect.y), Position(rect.x, rect.y + rect.height), second, 1);
}

// 0x4994d0
// The insets are a Rect read as the widths of the sides (border.h): the
// left (+0x0), the top (+0x8), the right (+0x4) and the bottom (+0xc), set
// in that order.
ui::Rect ui::BevelledBorder::GetInsets()
{
    Rect insets;
    int width;
    switch (m_type) {
    case In1:
    case Out1:
        width = 1;
        break;
    case In2:
    case Out2:
        width = 2;
        break;
    case In3:
    case Out3:
        width = 3;
        break;
    default:
        width = 0;
        break;
    }
    insets.x = width;
    insets.width = width;
    insets.y = width;
    insets.height = width;
    return insets;
}

// 0x499560
// 0.906 (and the write's the same): the executable walks the elements with
// the array's parameter slot itself, this build with a pointer of its own
// (stdserializer.h's loop; frame and registers only).
template
Result StreamSerializer<std::array<ui::Color, 6> >::Read(Stream *stream, std::array<ui::Color, 6> *values);

// 0x4996e0
template
Result StreamSerializer<std::array<ui::Color, 6> >::Write(Stream *stream, std::array<ui::Color, 6> *values);

// 0x499860
// 0.900: the constructor's stores in order; the executable reads each colour
// back from the one before where this build reuses the first's registers
// (two forms tried: five assignments and a loop).
template
void *ReflectClass<ui::BevelledBorder>::create();

// 0x499d10 (also ReflectEnum<ui::BevelledBorder::Type>'s)
template
const std::type_info &ClassMember<ui::BevelledBorder, ui::BevelledBorder::Type>::getTypeInfo() const;

// 0x499d20
template
const std::type_info &ReflectClass<ui::BevelledBorder>::getTypeInfo() const;

// 0x499f30
template
Result Serializer<std::array<ui::Color, 6> >::read(const OmJson &json, std::array<ui::Color, 6> &values);

// 0x49a130
void registerBevelledBorder()
{
    g_reflectRegistry->add(new ReflectEnum<ui::BevelledBorder::Type>("BevelledBorder::Type"));
    reflectValue("BevelledBorder::Type", "In1", ui::BevelledBorder::In1);
    reflectValue("BevelledBorder::Type", "In2", ui::BevelledBorder::In2);
    reflectValue("BevelledBorder::Type", "In3", ui::BevelledBorder::In3);
    reflectValue("BevelledBorder::Type", "Out1", ui::BevelledBorder::Out1);
    reflectValue("BevelledBorder::Type", "Out2", ui::BevelledBorder::Out2);
    reflectValue("BevelledBorder::Type", "Out3", ui::BevelledBorder::Out3);
    g_reflectRegistry->add(new ReflectClass<ui::BevelledBorder>("BevelledBorder"));
    reflectMember("BevelledBorder", "ColorArray", &ui::BevelledBorder::setColorArray,
                  &ui::BevelledBorder::getColorArray, &ui::BevelledBorder::getColorArray);
    reflectMember("BevelledBorder", "Type", &ui::BevelledBorder::setType, &ui::BevelledBorder::getType,
                  &ui::BevelledBorder::getType);
}

// The instances of the reflection's templates whose slots were written
// later (ClassMember's writes to JSON and texts, the other slots of the
// same members), in address order.


// 0x499990
template
String ClassMember<ui::BevelledBorder, std::array<ui::Color, 6> >::describe(void *pObject) const;

// 0x499b10
template
String ClassMember<ui::BevelledBorder, ui::BevelledBorder::Type>::describe(void *pObject) const;

// 0x499b90
template
String ClassMember<ui::BevelledBorder, std::array<ui::Color, 6> >::describeValue(void *pObject) const;

// 0x499c60
template
String ClassMember<ui::BevelledBorder, ui::BevelledBorder::Type>::describeValue(void *pObject) const;

// 0x499d30
template
Result ClassMember<ui::BevelledBorder, std::array<ui::Color, 6> >::read(const OmJson &json, void *pObject) const;

// 0x499da0
template
Result ClassMember<ui::BevelledBorder, std::array<ui::Color, 6> >::read(Stream *pS, void *pObject) const;

// 0x499e10
template
Result ClassMember<ui::BevelledBorder, ui::BevelledBorder::Type>::read(const OmJson &json, void *pObject) const;

// 0x499ea0
template
Result ClassMember<ui::BevelledBorder, ui::BevelledBorder::Type>::read(Stream *pS, void *pObject) const;

// 0x49a840
// ui::BevelledBorder::setColorArray (inline in bevelledborder.h), kept out of
// line for the reflection's member pointer.
KEPT_OUT_OF_LINE(ui::BevelledBorder::setColorArray);

// 0x49a870
// ui::BevelledBorder::setType, likewise.
KEPT_OUT_OF_LINE(ui::BevelledBorder::setType);

// 0x49a880
template
Result ClassMember<ui::BevelledBorder, std::array<ui::Color, 6> >::write(OmJson &json, void *pObject) const;

// 0x49a8f0
template
Result ClassMember<ui::BevelledBorder, std::array<ui::Color, 6> >::write(Stream *pS, void *pObject) const;

// 0x49a960
template
Result ClassMember<ui::BevelledBorder, ui::BevelledBorder::Type>::write(OmJson &json, void *pObject) const;

// 0x49a9f0
template
Result ClassMember<ui::BevelledBorder, ui::BevelledBorder::Type>::write(Stream *pS, void *pObject) const;

// 0x49aa80 (same 0.79: the inlining of the JSON value's constructors differs, as in StoragePoint's; see reflect.h)
template
Result ReflectEnum<ui::BevelledBorder::Type>::write(OmJson &json, void *pObject) const;

// 0x49ad00 (engine/serialize/serializers/stdserializer.h's instance, the
// first of that header's after the unit)
// 0.934: the calls and stores in order; the element's OmJson and the
// counted pointer handed to addElement sit in each other's frame slots.
// compare.py lists the element writer's call (0x49df90, which the
// executable makes at 0x49aee6) as the source's only.
template
Result Serializer<std::array<ui::Color, 6> >::write(OmJson &json, const std::array<ui::Color, 6> &values);

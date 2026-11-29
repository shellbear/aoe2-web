// alignment.cpp: the registration of ui::Alignment's enumerations
// (alignment.h) with the reflection, which Engine::createTypes calls ninth,
// and the placing of pictures by them. Partly reconstructed.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it holds, from 0x497c00 to about 0x4985a0, the out-of-line copy of
// ReflectEnumBase's constructor (0x497c00: this file makes two enumerations,
// so the compiler called the inline constructor instead of expanding it, and
// every later file that does the same calls this copy), the registration and
// the write to JSON of ReflectEnum<ui::Alignment::Horizontal> (0x498390,
// shared with Vertical's, which checks its value with reflect.h's path;
// named at the end). In front of it lies engine/ui/system.cpp (ui::System,
// to 0x497c00); 0x497ce0 is not identified. Written also: the placing of a
// picture (0x498550) and of a size (0x498620) in an area by the alignments,
// which pictures drawn in panels use (ImageFileDrawable::Draw); they lie in
// front of 0x4986d0 and 0x4987b0 (the enumerations' read and write of a
// stream, "Not implemented binary read/write"). TODO(decomp): their names
// (ours) do not settle whether they sort here or open a file of their own.

#include "engine/ui/alignment.h"

#include "engine/reflect/reflect.h"
#include "keptoutofline.h"

// 0x497c00
// ReflectEnumBase's constructor (inline in engine/reflect/reflect.h): the
// copy this file calls.
KEPT_OUT_OF_LINE_CALLED(ReflectEnumBase::ReflectEnumBase);

// 0x497ce0
// OmJson::makeString (inline in engine/json/json.h), kept out of line here.
// Same 0.84: the executable expands OmJsonString's constructor in it, where
// this build calls its copy (0x43d930), as in Serializer<String>::write.
KEPT_OUT_OF_LINE(OmJson::makeString);

// 0x497e40
void registerAlignment()
{
    g_reflectRegistry->add(new ReflectEnum<ui::Alignment::Horizontal>("ui::Alignment::Horizontal"));
    reflectValue("ui::Alignment::Horizontal", "Left", ui::Alignment::Horizontal::Left);
    reflectValue("ui::Alignment::Horizontal", "Center", ui::Alignment::Horizontal::Center);
    reflectValue("ui::Alignment::Horizontal", "Right", ui::Alignment::Horizontal::Right);
    g_reflectRegistry->add(new ReflectEnum<ui::Alignment::Vertical>("ui::Alignment::Vertical"));
    reflectValue("ui::Alignment::Vertical", "Top", ui::Alignment::Vertical::Top);
    reflectValue("ui::Alignment::Vertical", "Center", ui::Alignment::Vertical::Center);
    reflectValue("ui::Alignment::Vertical", "Bottom", ui::Alignment::Vertical::Bottom);
}

// 0x498550
ui::Rect ui::Alignment::fitImage(const Position &imageSize, const Rect &area, int scaling, Horizontal horizontal,
                                 Vertical vertical)
{
    Position size(0, 0);
    if (scaling == 1) {
        float ratio = (float)imageSize.x / (float)imageSize.y;
        if (ratio > (float)area.width / (float)area.height) {
            size.x = area.width;
            size.y = (int)((float)area.width / ratio);
        }
        else {
            size.y = area.height;
            size.x = (int)((float)size.y * ratio);
        }
    }
    else if (scaling != 2) {
        if (scaling == 3) {
            size.x = area.width;
            size.y = area.height;
        }
        else if (scaling == 0) {
            size.x = imageSize.x;
            size.y = imageSize.y;
        }
    }
    return place(size, area, horizontal, vertical);
}

// 0x498620
ui::Rect ui::Alignment::place(const Position &size, const Rect &area, Horizontal horizontal, Vertical vertical)
{
    Rect rect(0, 0, 0, 0);
    rect.width = size.x;
    rect.height = size.y;
    if (horizontal == Horizontal::Center)
        rect.x = area.x + (area.width - rect.width) / 2;
    else if (horizontal == Horizontal::Left)
        rect.x = area.x;
    else if (horizontal == Horizontal::Right)
        rect.x = area.x + (area.width - size.x);
    if (vertical == Vertical::Center)
        rect.y = area.y + (area.height - rect.height) / 2;
    else if (vertical == Vertical::Top)
        rect.y = area.y;
    else if (vertical == Vertical::Bottom)
        rect.y = area.y + (area.height - size.y);
    return rect;
}

// 0x498390 (also Vertical's; same 0.67: this copy of the executable keeps the location and the assignment of the new value out of line, where this build expands them; see reflect.h)
template
Result ReflectEnum<ui::Alignment::Horizontal>::write(OmJson &json, void *pObject) const;

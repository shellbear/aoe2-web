// uicolorserializer.cpp: the reader of a ui::Color from JSON
// (Serializer<ui::Color>, engine/ui/uiserializer.h): an object of "red",
// "green" and "blue", or a string naming one of a few of the interface's
// colours. Partly reconstructed: the reader and its table of names, the
// writer and the description.
//
// Original path: engine/ui/uicolorserializer.cpp, the path the writer's
// calls pass (0x49df90). The file runs from 0x49d7d0 to 0x49e310: in front
// of it ends engine/ui/uicolor.cpp, after it begins the drawing context's
// file (engine/ui/drawcontext.cpp, 0x49e310). Its static initialiser is 160
// (0x414b40, the table of names at 0xada9e8, which it destroys at exit
// through 0x9a37c0). In it but not written here:
//   0x49d7d0 to   the table's std::vector instances: its construction from
//   0x49dae0      a list, the copy and destruction of its entries, its
//                 destructor
// Written since: 0x49d9e0 (OmJson::setIntegerMember's instance, the
// writer's helper), 0x49dba0 (the description) and 0x49df90 (the writer),
// and the stream's SRead and SWrite of a colour (uiserializer.h; the
// executable's are folded elsewhere, 0x4986d0 and 0x4987b0).

#include "engine/ui/uiserializer.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "engine/json/json.h"
#include "engine/result.h"
#include "engine/serialize/serializers/basicserializer.h"
#include "engine/serialize/streamserializer.h"
#include "engine/strings/strings.h"
#include "engine/ui/uicolor.h"

// 0x414b40 (static initialiser 160)
// The names a colour may be given by in JSON (0xada9e8). "Create" (sic) is
// Cream's. Each entry refers to the colour ColorPreset::Get returns by
// value: a temporary of the initialiser, gone once the table is made, so the
// reader copies a colour from where the initialiser's frame was (the
// executable's too: it copies the colours to its own stack and keeps their
// addresses). None of the game's JSON names a colour; all give "red",
// "green" and "blue".
// TODO(decomp): whether the original held references (as here) or a type
// that converts the same way is not known.
static std::vector<std::pair<String, const ui::Color &> > sColorNames = {
    {"Black", ColorPreset::Get(ColorPreset::Black)},
    {"White", ColorPreset::Get(ColorPreset::White)},
    {"Yellow", ColorPreset::Get(ColorPreset::Yellow)},
    {"Create", ColorPreset::Get(ColorPreset::Cream)},
    {"YellowCalm", ColorPreset::Get(ColorPreset::YellowCalm)},
};

// 0x49d9e0
template
void OmJson::setIntegerMember(const String &name, const long long &value, const OmJsonLocation &location);

// 0x49dba0
// Its red, green and blue, of the colour as Direct3D takes it (a palette
// index's entry for an index).
String Serializer<ui::Color>::describe(const ui::Color &value)
{
    return String("R:0x%x G:0x%x B:0x%x", static_cast<unsigned char>(value.ToD3DColor() >> 16),
                  static_cast<unsigned char>(value.ToD3DColor() >> 8), static_cast<unsigned char>(value.ToD3DColor()));
}

// 0x49dc90
// A string must be one of the names; an object must have all three members,
// each 0 to 255 (only the low byte is kept). The colour read is opaque. The
// checks of the members are written success first: the executable has the
// failures' returns out of the way, which RESULT_CHECK's form (the failure
// first) does not give here.
Result Serializer<ui::Color>::read(const OmJson &json, ui::Color &value)
{
    if (json->getType() == OmJsonBase::TYPE_STRING) {
        String name = json->getString();
        auto entry = std::find_if(sColorNames.begin(), sColorNames.end(),
                                  [name](const std::pair<String, const ui::Color &> &entry) {
                                      return entry.first == name;
                                  });
        if (entry == sColorNames.end())
            return Result("", 0, "Color value is string, but doesn't map to a predefined color name");
        value = entry->second;
        return Result("", 0);
    }
    int red = 0;
    int green = 0;
    int blue = 0;
    {
        Result checked = ReadJsonMember(json, "red", red, false);
        if (!checked.failure)
            checked.inspected = true;
        else
            return checked;
    }
    {
        Result checked = ReadJsonMember(json, "green", green, false);
        if (!checked.failure)
            checked.inspected = true;
        else
            return checked;
    }
    {
        Result checked = ReadJsonMember(json, "blue", blue, false);
        if (!checked.failure)
            checked.inspected = true;
        else
            return checked;
    }
    value = ui::Color(static_cast<unsigned char>(red), static_cast<unsigned char>(green),
                      static_cast<unsigned char>(blue));
    return Result("", 0);
}

// 0x49df90
// An object of "red", "green" and "blue", each 0 to 255 (the alpha is not
// written).
Result Serializer<ui::Color>::write(OmJson &json, const ui::Color &value)
{
    json.makeObject(OmJsonLocation(__FILE__, 57));
    json.setIntegerMember("red", static_cast<long long>(static_cast<unsigned char>(value.ToD3DColor() >> 16)),
                          OmJsonLocation(__FILE__, 58));
    json.setIntegerMember("green", static_cast<long long>(static_cast<unsigned char>(value.ToD3DColor() >> 8)),
                          OmJsonLocation(__FILE__, 59));
    json.setIntegerMember("blue", static_cast<long long>(static_cast<unsigned char>(value.ToD3DColor())),
                          OmJsonLocation(__FILE__, 60));
    return Result();
}

// 0x4986d0 (the linker's one copy, folded with the enumerations')
// A colour's read and write of a stream, by its serializer, which fails.
// The executable's copies lie in front of engine/ui/bevelledborder.cpp's
// span, not this file's; the linker folded them with the enumerations'.
template <>
Result SRead<ui::Color>(const char *file, int line, const char *expression, Stream *stream, ui::Color *value)
{
    Result result = PassOnReference(StreamSerializer<ui::Color>::Read(stream, value));
    return result;
}

// 0x4987b0 (folded the same way)
template <>
Result SWrite<ui::Color>(const char *file, int line, const char *expression, Stream *stream, const ui::Color *value)
{
    return PassOnReference(StreamSerializer<ui::Color>::Write(stream, const_cast<ui::Color *>(value)));
}

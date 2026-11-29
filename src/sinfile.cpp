// sinfile.cpp: SinFile (sinfile.h), the description of an interface skin
// read from its file.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it follows PlayerMapInfoGame's functions and holds the instances of the
// reflection's templates from 0x762f40, the class's own functions (0x7639b0
// to 0x7649d0, and 0x7653e0), the registration (0x764af0) and the
// out-of-line copies of the setters the reflection holds, to about 0x7658f0.
// The compiler emits a file's functions in the order of their decorated
// names, and the names of the class's functions (ours) are chosen to sort
// where they lie: load to parse between ClassMember's describeValue
// (0x7638e0) and read (0x7649d0); resolvePaletteName, a static member,
// between registerSinFile and the first setter (setBackgroundResourceName,
// 0x765600).
//
// Written: the whole class (0x7639b0 to 0x763f60, 0x7653e0) and the
// registration. The members of ClassMember<SinFile,
// ResourceName> (describe, describeValue, read, write: 0x763860, 0x7638e0,
// 0x7649d0, 0x764a60, 0x7657e0, 0x765870) are named at the end. The registry's
// instances for ResourceName (0x763330 to 0x763730) and the setters' copies
// (0x765600 to 0x7657c0) are claimed here too.
//
// Known differences (tools/compare.py):
//   - load (same 0.97): the executable has two more exception states, with
//     nothing to destroy, while the candidate path is alive, and two more
//     bits in its flags of conditional objects; what in the source makes
//     them is not known. The calls, the stores and the order are the same;
//   - parse (same 0.895): the compiler places the 37 numbers and 11 buffers
//     sscanf fills (and its spill of the storage point) in other slots of
//     the frame than the executable has; neither the order of their
//     declarations nor their names change where it puts them. The code is
//     otherwise the same, but for the branches of each palette lookup,
//     which the executable lays out the other way round.

// sscanf, as the original calls it (the secure C runtime would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "sinfile.h"

#include <stdio.h>
#include <string.h>

#include <array>

#include <windows.h>

#include "paletteresource.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/reflect/reflect.h"
#include "engine/render/palette.h"
#include "engine/resource/resourcemanager.h"
#include "engine/resource/resourcename.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// A palette's entry with its alpha as it is where an alpha of 0 is opaque:
// the entry itself when the palette keeps its colours so, its alpha turned
// round (255 minus it) otherwise. parse expands it for each bevel, reading
// the palette's flag each time. Palette::getColour(index, 1) gives the same
// colour but its copy turns the alpha round with a `not`, so this is not
// that one inlined. TODO(decomp): most likely an inline function of the
// palettes' header (engine/render/palette.h); its name is not known.
static inline unsigned int paletteColour(const Palette *palette, unsigned char index)
{
    unsigned int colour = palette->m_colours.entries[index];
    if (palette->m_invertAlpha == 1)
        return colour;
    int alpha = 0xff - (int)(colour >> 24);
    return alpha << 24 | colour & 0xffffff;
}

// 0x762f40
template
void ReflectClass<SinFile>::addMember<std::array<ui::Color, 6> >(String name,
    void (SinFile::*set)(const std::array<ui::Color, 6> &), std::array<ui::Color, 6> &(SinFile::*get)(),
    const std::array<ui::Color, 6> &(SinFile::*getConst)() const);

// 0x763090
template
void ReflectClass<SinFile>::addMember<ui::Color>(String name, void (SinFile::*set)(const ui::Color &),
    ui::Color &(SinFile::*get)(), const ui::Color &(SinFile::*getConst)() const);

// 0x7631e0
template
void ReflectClass<SinFile>::addMember<ResourceName>(String name, void (SinFile::*set)(const ResourceName &),
    ResourceName &(SinFile::*get)(), const ResourceName &(SinFile::*getConst)() const);

// 0x763330
// The registry's instances for ResourceName, which ClassMember<SinFile,
// ResourceName>'s slots below call (engine/reflect/reflect.h).
template
String ReflectRegistry::describe<ResourceName>(const ResourceName &value);

// 0x763400
template
String ReflectRegistry::dump<ResourceName>(const ResourceName &value);

// 0x7634d0
template
Result ReflectRegistry::read<ResourceName>(const OmJson &json, ResourceName &value);

// 0x7635b0
template
Result ReflectRegistry::read<ResourceName>(Stream *pS, ResourceName &value);

// 0x763650
template
Result ReflectRegistry::write<ResourceName>(OmJson &json, const ResourceName &value);

// 0x763730
template
Result ReflectRegistry::write<ResourceName>(Stream *pS, const ResourceName &value);

// 0x7637d0
template
void *ReflectClass<SinFile>::create();

// 0x7639a0
template
const std::type_info &ReflectClass<SinFile>::getTypeInfo() const;

// 0x7639b0
// The file of the name is looked for first; the resource's file is asked for
// only when there is none, and a failure to find it is not checked: the path
// stays empty.
Result SinFile::load(int storagePoint, const String &fileName, int resourceId)
{
    // TODO(decomp): the executable makes a ResourceHandle here (its unwinding
    // destroys one at the start of the frame) that nothing uses.
    ResourceHandle resourceHandle;
    FilePath path;
    if (fileName.Length() > 0) {
        FilePath candidate;
        candidate.m_fileName = fileName;
        candidate.setExtension(".sin");
        candidate.m_storagePoint = storagePoint == 0 ? StoragePoint::SLP : static_cast<StoragePoint>(storagePoint);
        if (g_fileSystem->FileExists(candidate))
            path = static_cast<FilePath &&>(candidate);
    }
    if (path.m_fileName.Length() == 0 && resourceId != 0)
        static_cast<void>(static_cast<bool>(gResourceManager.GetPath('bina', resourceId, &path)));
    if (path.m_fileName.Length() == 0)
        return Result(0, "", 0, "sin file not found. storagePoint: %d, fileName: %s, resourceId: %d", storagePoint,
                      fileName.cString(), resourceId);
    return loadFile(path);
}

// 0x763ba0
Result SinFile::loadFile(const FilePath &path)
{
    String text;
    RESULT_CHECK(text.loadFile(path));
    RESULT_CHECK(parse(text, path.m_storagePoint));
    return Result();
}

// 0x763d80
FilePath SinFile::makeFilePath(const String &fileName, StoragePoint storagePoint, StoragePoint defaultPoint)
{
    if (fileName.EqualsNoCase("none"))
        return FilePath();
    return FilePath(storagePoint == StoragePoint::NONE ? defaultPoint : storagePoint, fileName);
}

// 0x763ea0
ResourceName SinFile::makeResourceName(int resourceId, const String &fileName, StoragePoint storagePoint,
                                       StoragePoint defaultPoint)
{
    return ResourceName(resourceId == -1 ? 0 : resourceId, makeFilePath(fileName, storagePoint, defaultPoint), 'bina');
}

// 0x763f60
// The entries in their order, as main.sin has them; each entry's name (and
// the shade's unit, "percent") is read into one buffer and dropped. Only a
// text that ends before the first entry (EOF) is a failure: the numbers of
// entries sscanf could not read are whatever the stack held.
Result SinFile::parse(const String &text, StoragePoint storagePoint)
{
    char name[256];
    memset(name, 0, sizeof(name));
    char background1File[MAX_PATH], background1OtherFile[MAX_PATH];
    int background1Id, background1OtherId;
    char background2File[MAX_PATH], background2OtherFile[MAX_PATH];
    int background2Id, background2OtherId;
    char background3File[MAX_PATH], background3OtherFile[MAX_PATH];
    int background3Id, background3OtherId;
    char paletteFile[MAX_PATH];
    int paletteId;
    char cursorFile[MAX_PATH];
    int cursorId;
    int shadeAmount;
    char buttonFile[MAX_PATH];
    int buttonId;
    char popupFile[MAX_PATH];
    int popupId;
    int backgroundPosition;
    int backgroundColor;
    int bevel1, bevel2, bevel3, bevel4, bevel5, bevel6;
    int textRed1, textGreen1, textBlue1;
    int textRed2, textGreen2, textBlue2;
    int focusRed1, focusGreen1, focusBlue1;
    int focusRed2, focusGreen2, focusBlue2;
    int stateRed1, stateGreen1, stateBlue1;
    int stateRed2, stateGreen2, stateBlue2;
    bool parsed = sscanf(text.cString(),
                         "%s %s %s %d %d   %s %s %s %d %d   %s %s %s %d %d   %s %s %d   %s %s %d   %s %s %d   "
                         "%s %s %d   %s %s %d   %s %d   %s %d    %s %d %d %d %d %d %d   %s %d %d %d   "
                         "%s %d %d %d   %s %d %d %d   %s %d %d %d  %s %d %d %d  %s %d %d %d",
                         name, background1File, background1OtherFile, &background1Id, &background1OtherId,
                         name, background2File, background2OtherFile, &background2Id, &background2OtherId,
                         name, background3File, background3OtherFile, &background3Id, &background3OtherId,
                         name, paletteFile, &paletteId,
                         name, cursorFile, &cursorId,
                         name, name, &shadeAmount,
                         name, buttonFile, &buttonId,
                         name, popupFile, &popupId,
                         name, &backgroundPosition,
                         name, &backgroundColor,
                         name, &bevel1, &bevel2, &bevel3, &bevel4, &bevel5, &bevel6,
                         name, &textRed1, &textGreen1, &textBlue1,
                         name, &textRed2, &textGreen2, &textBlue2,
                         name, &focusRed1, &focusGreen1, &focusBlue1,
                         name, &focusRed2, &focusGreen2, &focusBlue2,
                         name, &stateRed1, &stateGreen1, &stateBlue1,
                         name, &stateRed2, &stateGreen2, &stateBlue2) != EOF;
    if (!parsed)
        return Result("", 0, "Failed to parse sin file using sscanf");

    setBackgroundResourceName(makeResourceName(background1Id, String(background1File), storagePoint, StoragePoint::DRS));
    setPaletteResourceName(resolvePaletteName(paletteId, String(paletteFile), storagePoint));
    setCursorResourceName(makeResourceName(cursorId, String(cursorFile), storagePoint, StoragePoint::DRS));
    setButtonPicsResourceName(makeResourceName(buttonId, String(buttonFile), storagePoint, StoragePoint::DRS));
    setPopupInfoResourceName(makeResourceName(popupId, String(popupFile), storagePoint, StoragePoint::DRS));

    const ResourceName &paletteName = m_paletteResourceName;
    if (paletteName.m_resourceId == 0 && paletteName.m_filePath.m_fileName.Length() == 0) {
        std::array<ui::Color, 6> bevelColors = {{ui::Color(bevel1, true), ui::Color(bevel2, true),
                                                 ui::Color(bevel3, true), ui::Color(bevel4, true),
                                                 ui::Color(bevel5, true), ui::Color(bevel6, true)}};
        setBevelColors(bevelColors);
    }
    else {
        ref_ptr<PaletteResource> palette = PaletteResource::Load(paletteName);
        if (palette.pointer == NULL)
            return Result(0, "", 0, "Failed to load palette");
        Palette *colours = palette.pointer->m_palette.pointer;
        std::array<ui::Color, 6> bevelColors = {{ui::Color(paletteColour(colours, bevel1), false),
                                                 ui::Color(paletteColour(colours, bevel2), false),
                                                 ui::Color(paletteColour(colours, bevel3), false),
                                                 ui::Color(paletteColour(colours, bevel4), false),
                                                 ui::Color(paletteColour(colours, bevel5), false),
                                                 ui::Color(paletteColour(colours, bevel6), false)}};
        setBevelColors(bevelColors);
    }

    setTextForgroundColor(ui::Color(Palette::rgb(textRed1, textGreen1, textBlue1), false));
    setTextBackgroundColor(ui::Color(Palette::rgb(textRed2, textGreen2, textBlue2), false));
    setTextFocusForgroundColor(ui::Color(Palette::rgb(focusRed1, focusGreen1, focusBlue1), false));
    setTextFocusBackgroundColor(ui::Color(Palette::rgb(focusRed2, focusGreen2, focusBlue2), false));
    setTextStateForgroundColor(ui::Color(Palette::rgb(stateRed1, stateGreen1, stateBlue1), false));
    setTextStateBackgroundColor(ui::Color(Palette::rgb(stateRed2, stateGreen2, stateBlue2), false));
    return Result();
}

// 0x764af0
void registerSinFile()
{
    g_reflectRegistry->add(new ReflectClass<SinFile>("SinFile"));
    reflectMember("SinFile", "BackgroundResourceName", &SinFile::setBackgroundResourceName,
                  &SinFile::getBackgroundResourceName, &SinFile::getBackgroundResourceName);
    reflectMember("SinFile", "PaletteResourceName", &SinFile::setPaletteResourceName, &SinFile::getPaletteResourceName,
                  &SinFile::getPaletteResourceName);
    reflectMember("SinFile", "CursorResourceName", &SinFile::setCursorResourceName, &SinFile::getCursorResourceName,
                  &SinFile::getCursorResourceName);
    reflectMember("SinFile", "ButtonPicsResourceName", &SinFile::setButtonPicsResourceName,
                  &SinFile::getButtonPicsResourceName, &SinFile::getButtonPicsResourceName);
    reflectMember("SinFile", "PopupInfoResourceName", &SinFile::setPopupInfoResourceName,
                  &SinFile::getPopupInfoResourceName, &SinFile::getPopupInfoResourceName);
    reflectMember("SinFile", "BevelColors", &SinFile::setBevelColors, &SinFile::getBevelColors,
                  &SinFile::getBevelColors);
    reflectMember("SinFile", "TextForgroundColor", &SinFile::setTextForgroundColor, &SinFile::getTextForgroundColor,
                  &SinFile::getTextForgroundColor);
    reflectMember("SinFile", "TextBackgroundColor", &SinFile::setTextBackgroundColor, &SinFile::getTextBackgroundColor,
                  &SinFile::getTextBackgroundColor);
    reflectMember("SinFile", "TextFocusForgroundColor", &SinFile::setTextFocusForgroundColor,
                  &SinFile::getTextFocusForgroundColor, &SinFile::getTextFocusForgroundColor);
    reflectMember("SinFile", "TextFocusBackgroundColor", &SinFile::setTextFocusBackgroundColor,
                  &SinFile::getTextFocusBackgroundColor, &SinFile::getTextFocusBackgroundColor);
    reflectMember("SinFile", "TextStateForgroundColor", &SinFile::setTextStateForgroundColor,
                  &SinFile::getTextStateForgroundColor, &SinFile::getTextStateForgroundColor);
    reflectMember("SinFile", "TextStateBackgroundColor", &SinFile::setTextStateBackgroundColor,
                  &SinFile::getTextStateBackgroundColor, &SinFile::getTextStateBackgroundColor);
}

// 0x7653e0
ResourceName SinFile::resolvePaletteName(int resourceId, String fileName, StoragePoint storagePoint)
{
    unsigned int id = resourceId != -1 ? resourceId : 0;
    StoragePoint point = storagePoint != StoragePoint::NONE ? storagePoint : StoragePoint::DRS;
    if (id != 0 || (fileName.Length() > 0 && _stricmp(fileName.cString(), "none") != 0)) {
        if (fileName.Length() > 0) {
            if (GetExtension(fileName) != ".pal")
                fileName += ".pal";
        }
        if (point != StoragePoint::NONE)
            fileName = GetFileName(fileName);
        return ResourceName(id, FilePath(point, fileName), 'bina');
    }
    return ResourceName();
}

// The setters (sinfile.h), in the order of their decorated names: the
// copies the executable keeps for the reflection.

// 0x765600
inline void SinFile::setBackgroundResourceName(const ResourceName &value)
{
    m_backgroundResourceName = value;
}

// 0x765630
inline void SinFile::setBevelColors(const std::array<ui::Color, 6> &value)
{
    m_bevelColors = value;
}

// 0x765660
inline void SinFile::setButtonPicsResourceName(const ResourceName &value)
{
    m_buttonPicsResourceName = value;
}

// 0x765690
inline void SinFile::setCursorResourceName(const ResourceName &value)
{
    m_cursorResourceName = value;
}

// 0x7656c0
inline void SinFile::setPaletteResourceName(const ResourceName &value)
{
    m_paletteResourceName = value;
}

// 0x7656f0
inline void SinFile::setPopupInfoResourceName(const ResourceName &value)
{
    m_popupInfoResourceName = value;
}

// 0x765720
inline void SinFile::setTextBackgroundColor(const ui::Color &value)
{
    m_textBackgroundColor = value;
}

// 0x765740
inline void SinFile::setTextFocusBackgroundColor(const ui::Color &value)
{
    m_textFocusBackgroundColor = value;
}

// 0x765760
inline void SinFile::setTextFocusForgroundColor(const ui::Color &value)
{
    m_textFocusForgroundColor = value;
}

// 0x765780
inline void SinFile::setTextForgroundColor(const ui::Color &value)
{
    m_textForgroundColor = value;
}

// 0x7657a0
inline void SinFile::setTextStateBackgroundColor(const ui::Color &value)
{
    m_textStateBackgroundColor = value;
}

// 0x7657c0
inline void SinFile::setTextStateForgroundColor(const ui::Color &value)
{
    m_textStateForgroundColor = value;
}

// The instances of the reflection's templates whose slots were written
// later (ClassMember's writes to JSON and texts, the other slots of the
// same members), in address order.

// 0x763860
template
String ClassMember<SinFile, ResourceName>::describe(void *pObject) const;

// 0x7638e0
template
String ClassMember<SinFile, ResourceName>::describeValue(void *pObject) const;

// 0x7649d0
template
Result ClassMember<SinFile, ResourceName>::read(const OmJson &json, void *pObject) const;

// 0x764a60
template
Result ClassMember<SinFile, ResourceName>::read(Stream *pS, void *pObject) const;

// 0x7657e0
template
Result ClassMember<SinFile, ResourceName>::write(OmJson &json, void *pObject) const;

// 0x765870
template
Result ClassMember<SinFile, ResourceName>::write(Stream *pS, void *pObject) const;

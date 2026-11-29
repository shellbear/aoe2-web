// sinfile.h: the description of an interface skin (a .sin file): the
// resources of its background, palette, cursor, buttons and pop-ups, and the
// colours of its bevels and texts.
//
// Original path: not known; sinfile.h, among the files directly under the
// source tree where its registration lies, is provisional. The class name is
// from RTTI (ReflectClass<SinFile>); the member names (with the original's
// "Forground") are the ones the reflection registers (sinfile.cpp). The names
// of the functions are ours, chosen to fall in the order the compiler put
// them in. All of the class is written (sinfile.cpp, 0x7639b0 to 0x763f60
// and 0x7653e0); its setters, inline, are defined there too
// (0x765600 to 0x7657c0): the reflection holds their addresses, so the
// executable keeps a copy of each out of line.
//
// A skin file is text: a line per entry, its name then its values, read in
// a fixed order (parse has the format; game/resources/_common/slp/main.sin
// is one). Of its entries only the first background, the palette, the
// cursors, the buttons, the pop-ups' skin, the bevels' six colours and the
// six colours of the texts are kept; the other backgrounds, the shade, the
// background's position and colour are read and dropped.

#pragma once

#include <array>

#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/reflect/pending.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class SinFile {
public:
    // Every resource name and colour empty. Defined in
    // engine/ui/styledpanel.cpp (0x48ca10), whose span holds the
    // executable's one copy: its callers (StyledPanel::set_info_file,
    // ReflectClass<SinFile>::create 0x7637d0) all call it.
    SinFile();

    // Reads the skin: the file of a name (".sin" added) in a storage point
    // (SLP for 0) when it is there, or else the file of the resource of the
    // number ('bina'). Fails when there is neither.
    Result load(int storagePoint, const String &fileName, int resourceId);     // 0x7639b0
    // Reads the text of a skin file and parses it; its storage point is
    // where the skin's own files are looked for.
    Result loadFile(const FilePath &path);                                      // 0x763ba0
    // The path of a file a skin names, in a storage point (`defaultPoint` for
    // NONE); an empty path for the name "none" (in any case).
    FilePath makeFilePath(const String &fileName, StoragePoint storagePoint,
                          StoragePoint defaultPoint);                           // 0x763d80
    // A resource a skin names: its number (0 for -1) and its file
    // (makeFilePath), of the kind 'bina'.
    ResourceName makeResourceName(int resourceId, const String &fileName, StoragePoint storagePoint,
                                  StoragePoint defaultPoint);                   // 0x763ea0
    // Reads the entries of a skin's text (one sscanf) into the members. The
    // bevels' colours are entries of the palette, or the numbers themselves
    // as palette indices when the skin has no palette; the texts' colours
    // are red, green and blue.
    Result parse(const String &text, StoragePoint storagePoint);               // 0x763f60
    // The resource of a skin's palette: its number (0 for -1) and its file,
    // in the storage point (DRS for NONE), without its folder and with
    // ".pal" appended unless that is its extension; nothing when there is no
    // number and the name is empty or "none" (in any case).
    static ResourceName resolvePaletteName(int resourceId, String fileName, StoragePoint storagePoint); // 0x7653e0

    inline void setBackgroundResourceName(const ResourceName &value);
    ResourceName &getBackgroundResourceName() { return m_backgroundResourceName; }
    const ResourceName &getBackgroundResourceName() const { return m_backgroundResourceName; }
    inline void setPaletteResourceName(const ResourceName &value);
    ResourceName &getPaletteResourceName() { return m_paletteResourceName; }
    const ResourceName &getPaletteResourceName() const { return m_paletteResourceName; }
    inline void setCursorResourceName(const ResourceName &value);
    ResourceName &getCursorResourceName() { return m_cursorResourceName; }
    const ResourceName &getCursorResourceName() const { return m_cursorResourceName; }
    inline void setButtonPicsResourceName(const ResourceName &value);
    ResourceName &getButtonPicsResourceName() { return m_buttonPicsResourceName; }
    const ResourceName &getButtonPicsResourceName() const { return m_buttonPicsResourceName; }
    inline void setPopupInfoResourceName(const ResourceName &value);
    ResourceName &getPopupInfoResourceName() { return m_popupInfoResourceName; }
    const ResourceName &getPopupInfoResourceName() const { return m_popupInfoResourceName; }
    inline void setBevelColors(const std::array<ui::Color, 6> &value);
    std::array<ui::Color, 6> &getBevelColors() { return m_bevelColors; }
    const std::array<ui::Color, 6> &getBevelColors() const { return m_bevelColors; }
    inline void setTextForgroundColor(const ui::Color &value);
    ui::Color &getTextForgroundColor() { return m_textForgroundColor; }
    const ui::Color &getTextForgroundColor() const { return m_textForgroundColor; }
    inline void setTextBackgroundColor(const ui::Color &value);
    ui::Color &getTextBackgroundColor() { return m_textBackgroundColor; }
    const ui::Color &getTextBackgroundColor() const { return m_textBackgroundColor; }
    inline void setTextFocusForgroundColor(const ui::Color &value);
    ui::Color &getTextFocusForgroundColor() { return m_textFocusForgroundColor; }
    const ui::Color &getTextFocusForgroundColor() const { return m_textFocusForgroundColor; }
    inline void setTextFocusBackgroundColor(const ui::Color &value);
    ui::Color &getTextFocusBackgroundColor() { return m_textFocusBackgroundColor; }
    const ui::Color &getTextFocusBackgroundColor() const { return m_textFocusBackgroundColor; }
    inline void setTextStateForgroundColor(const ui::Color &value);
    ui::Color &getTextStateForgroundColor() { return m_textStateForgroundColor; }
    const ui::Color &getTextStateForgroundColor() const { return m_textStateForgroundColor; }
    inline void setTextStateBackgroundColor(const ui::Color &value);
    ui::Color &getTextStateBackgroundColor() { return m_textStateBackgroundColor; }
    const ui::Color &getTextStateBackgroundColor() const { return m_textStateBackgroundColor; }

    ResourceName m_backgroundResourceName;  // +0x0, "BackgroundResourceName"
    ResourceName m_paletteResourceName;     // +0x18, "PaletteResourceName"
    ResourceName m_cursorResourceName;      // +0x30, "CursorResourceName"
    ResourceName m_buttonPicsResourceName;  // +0x48, "ButtonPicsResourceName"
    ResourceName m_popupInfoResourceName;   // +0x60, "PopupInfoResourceName"
    std::array<ui::Color, 6> m_bevelColors; // +0x78, "BevelColors"
    ui::Color m_textForgroundColor;         // +0xa8, "TextForgroundColor"
    ui::Color m_textBackgroundColor;        // +0xb0, "TextBackgroundColor"
    ui::Color m_textFocusForgroundColor;    // +0xb8, "TextFocusForgroundColor"
    ui::Color m_textFocusBackgroundColor;   // +0xc0, "TextFocusBackgroundColor"
    ui::Color m_textStateForgroundColor;    // +0xc8, "TextStateForgroundColor"
    ui::Color m_textStateBackgroundColor;   // +0xd0, "TextStateBackgroundColor"
};

// Registers the class with the reflection (0x764af0).
void registerSinFile();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SinFile, m_backgroundResourceName) == 0x0, "");
static_assert(offsetof(SinFile, m_paletteResourceName) == 0x18, "");
static_assert(offsetof(SinFile, m_cursorResourceName) == 0x30, "");
static_assert(offsetof(SinFile, m_buttonPicsResourceName) == 0x48, "");
static_assert(offsetof(SinFile, m_popupInfoResourceName) == 0x60, "");
static_assert(offsetof(SinFile, m_bevelColors) == 0x78, "");
static_assert(offsetof(SinFile, m_textForgroundColor) == 0xa8, "");
static_assert(offsetof(SinFile, m_textBackgroundColor) == 0xb0, "");
static_assert(offsetof(SinFile, m_textFocusForgroundColor) == 0xb8, "");
static_assert(offsetof(SinFile, m_textFocusBackgroundColor) == 0xc0, "");
static_assert(offsetof(SinFile, m_textStateForgroundColor) == 0xc8, "");
static_assert(offsetof(SinFile, m_textStateBackgroundColor) == 0xd0, "");
static_assert(sizeof(SinFile) == 0xd8, "");
#endif

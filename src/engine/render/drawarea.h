// drawarea.h: an area to draw into (TDrawArea): a surface of the draw system
// (engine/render/drawsystem.h) with its size, its clipping rectangle, the
// table of its lines and the drawing of lines, rectangles and pixels in it.
// Its file makes the instances of the templates of engine/core/clamp.h for
// int (0x44e820 to 0x44e860, in front of the area's code).
//
// Original path: not known; engine/render/drawarea.cpp is provisional (the
// draw system's file is engine/render/drawsystem.cpp). The class name is from
// RTTI's absence and the old engine (TDrawArea, the RGE engine's area); the
// names of members and methods are ours, chosen to sort where the executable
// has them (drawarea.cpp says how). Partly reconstructed: drawarea.cpp says
// which functions are written.

#pragma once

#include <stddef.h>

#include <memory>

#include <windows.h>

#include "engine/core/clamp.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawsystem.h"
#include "engine/strings/strings.h"
#include "spanlist.h"

// The drawer of frames through spans (engine/render/shape.h).
class SpanDrawer;

// The option NO_COLOR_FILL (0xaace00, 1 until the game reads its command
// line): set, the areas clear through their surface; clear, they write the
// pixels themselves.
extern int g_noColorFill;
// Set once an area has been copied into another (0xad20a4).
extern int g_areaCopied;

// An area to draw into (TDrawArea; 0xa4 bytes, a class /sdl zeroes before its
// constructor). Init gives it a draw system, a size and a type, which makes
// its surface; Lock gives its bits, and the table of its lines, to draw into.
class TDrawArea {
public:
    TDrawArea(const char *name, bool unk);                                  // 0x44e880
    ~TDrawArea();                                                           // 0x44ea40

    // The device context of its surface, counted.
    HDC AcquireDC(const char *caller);                                      // 0x44eb40
    // Fills a rectangle (x, y, width, height) or all of it with a colour.
    // Fills a rectangle (x, y, width, height) or all of it with a colour,
    // through the surface; only a 32-bit area.
    void Clear(const ui::Rect *rect, const ui::Color &color);               // 0x44eb90
    void Clear(const RECT *rect, const ui::Color &color);                   // 0x44ebf0
    // Fills a rectangle (x, y, width, height) or all of it with a palette
    // colour: through the surface when the option NO_COLOR_FILL is set
    // (g_noColorFill), by hand (PtrClear) otherwise.
    void ClearIndex(const ui::Rect *rect, unsigned char index);             // 0x44ec30
    void ClearIndex(const RECT *rect, unsigned char index, bool invertAlpha); // 0x44ec90
    // Copies a rectangle of this area (all of it for null) into another at
    // a place, clipped to both.
    void Copy(TDrawArea *destination, int x, int y, const RECT *rect, bool transparent);   // 0x44ed30
    // Copies a rectangle of another area into one of this.
    bool Copy(TDrawArea *source, const RECT *sourceRect, const RECT *destination);         // 0x44ef50
    bool CopyFrom(TDrawArea *source, const RECT *sourceRect, int x, int y, bool transparent); // 0x44efb0
    void DeleteShadowTables();                                              // 0x44f060
    // Lines of a colour, clipped, `length` pixels from (x, y); the palette
    // colour's versions make a colour of it.
    void DrawHorzLine(int x, int y, int length, const ui::Color &color);    // 0x44f100
    void DrawHorzLine(int x, int y, int length, int index);                 // 0x44f590
    void DrawLine(int x1, int y1, int x2, int y2, unsigned char index);     // 0x44f5c0
    void DrawLine(int x1, int y1, int x2, int y2, const ui::Color &color);  // 0x44f770
    void DrawLineSpans(int x1, int y1, int x2, int y2, unsigned char index, SpanDrawer *spans);  // 0x44f7d0
    void DrawRect(int left, int top, int right, int bottom, const ui::Color &color, int thickness);  // 0x44f930
    void DrawRect(int left, int top, int right, int bottom, unsigned char index);  // 0x44f9f0
    void DrawVertLine(int x, int y, int length, const ui::Color &color);    // 0x44fa20
    void DrawVertLine(int x, int y, int length, int index);                 // 0x44fbe0
    void FillRect(int left, int top, int right, int bottom, const ui::Color &color);  // 0x44fc10
    void FillRect(int left, int top, int right, int bottom, int index);     // 0x450140
    // The table of the lines' addresses, and the table offset by the float
    // offsets.
    void GenerateLineTable();                                               // 0x450170
    void GenerateOffsetLineTable();                                         // 0x450260
    // The address of a pixel, or null when the area is not locked.
    unsigned char *GetPtr(int x, int y);                                    // 0x450330
    HINSTANCE GetWindowInstance();                                          // 0x450380
    // Gives the area a draw system, a size and a type, which makes its
    // surface; `bitsPerPixel` 0 takes the type's.
    void Init(TDrawSystem *drawSystem, int width, int height, int type, int bitsPerPixel);  // 0x450390
    bool IsDCAcquired();                                                    // 0x4503f0
    bool IsLocked();                                                        // 0x450400
    // Reads the tables of shadows of a file of the resources.
    bool LoadShadowTables(const char *name, int storagePoint);              // 0x450410
    // Locks the surface: its bits, pitch and line table. Null on failure.
    unsigned char *Lock(const char *caller);                                // 0x450820
    // Draws an outline of a colour around what is drawn; the first colour
    // is not used.
    void Outline(int left, int top, int right, int bottom, const ui::Color &unused, const ui::Color &color);  // 0x4508f0
    // Fills a rectangle (all of it for null) with a palette colour by
    // writing the pixels.
    void PtrClear(const ui::Rect *rect, unsigned char index, bool invertAlpha);       // 0x450b40
    void PtrClear(const RECT *rect, unsigned char index, bool invertAlpha);           // 0x450ba0
    void PtrSpanCopy(TDrawArea *destination, int x, int y, const ui::Rect *rect, Span **spans);  // 0x450cf0
    void ReleaseDC(const char *caller);                                     // 0x450e50
    void SetClipRect(const ui::Rect *rect);                                 // 0x450e80
    void SetClipRect(int left, int top, int right, int bottom);             // 0x450ed0
    void SetClipRect(const RECT *rect);                                     // 0x451040
    // The draw system the areas belong to (s_drawSystem).
    static void SetDrawSystem(TDrawSystem *drawSystem);                     // 0x451080
    void SetFloatOffsets(int x, int y);                                     // 0x451090
    // Takes the pitch from the surface.
    void SetInfo();                                                         // 0x4510e0
    void SetPixel(int x, int y, unsigned char alpha, unsigned char red, unsigned char green, unsigned char blue);  // 0x451150
    void SetPixel(int x, int y, unsigned char index);                       // 0x4511e0
    // Makes the surface for a new size.
    void SetSize(int width, int height);                                    // 0x4512a0
    // Whether copies of the area leave a palette colour out.
    void SetTrans(bool transparent, unsigned char index);                   // 0x4514b0
    void Unlock(const char *caller);                                        // 0x451530

    TDrawSystem *m_drawSystem;                  // +0x0
    int m_type;                                 // +0x4, Surface::Type
    HWND m_window;                              // +0x8
    std::unique_ptr<Surface> m_surface;         // +0xc
    int m_clipLeft;                             // +0x10
    int m_clipTop;                              // +0x14
    int m_clipRight;                            // +0x18
    int m_clipBottom;                           // +0x1c
    HDC m_dc;                                   // +0x20
    unsigned char *m_bits;                      // +0x24, while locked
    BITMAPINFO *m_bitmapInfo;                   // +0x28, a header and 256 colours
    int m_width;                                // +0x2c
    int m_height;                               // +0x30
    int m_bitsPerPixel;                         // +0x34
    int m_pitch;                                // +0x38
    int m_orientation;                          // +0x3c, 1: the first line is the top one
    String m_name;                              // +0x40
    unsigned char *m_tableBits;                 // +0x4c, the bits the line table was made for
    unsigned char **m_lines;                    // +0x50
    unsigned char **m_currentLines;             // +0x54, m_lines or m_offsetLines
    unsigned char **m_offsetLines;              // +0x58
    int m_linesSize;                            // +0x5c
    int m_offsetLinesSize;                      // +0x60
    bool m_linesStale;                          // +0x64
    bool m_offsetLinesStale;                    // +0x65
    int unk_0x68;                               // +0x68
    SpanList *m_spans;                          // +0x6c
    SpanList *m_currentSpans;                   // +0x70
    int m_floatOffsetX;                         // +0x74
    int m_floatOffsetY;                         // +0x78
    bool m_forceSystemMemory;                              // +0x7c, the constructor's second argument
    bool m_videoMemory;                         // +0x7d
    bool m_transparent;                         // +0x7e
    bool m_primary;                             // +0x7f, type 2
    bool m_composition;                         // +0x80, type 3
    bool unk_0x81;                              // +0x81
    bool m_floatOffsets;                        // +0x82, type 4
    SurfaceColor m_colorKey;                    // +0x84
    unsigned char ***m_shadowTables;            // +0x8c, 20 tables of 256 x 256
    String m_shadowTableName;                   // +0x90
    int m_shadowTableId;                        // +0x9c
    unsigned int m_dcCount;                     // +0xa0

    // Set by SetDrawSystem; nothing reads it (0xad20a0).
    static TDrawSystem *s_drawSystem;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TDrawArea, m_surface) == 0xc, "");
static_assert(offsetof(TDrawArea, m_dc) == 0x20, "");
static_assert(offsetof(TDrawArea, m_name) == 0x40, "");
static_assert(offsetof(TDrawArea, m_spans) == 0x6c, "");
static_assert(offsetof(TDrawArea, m_forceSystemMemory) == 0x7c, "");
static_assert(offsetof(TDrawArea, m_colorKey) == 0x84, "");
static_assert(offsetof(TDrawArea, m_shadowTableName) == 0x90, "");
static_assert(sizeof(TDrawArea) == 0xa4, "");
#endif

// shape.h: the game's shapes (TShape): the frames of an SLP file of the game's
// data, read whole into memory, and their drawing into a draw area
// (engine/render/drawarea.h), with the options a drawing takes.
//
// Original path: not known; engine/render/shape.cpp is provisional (the
// strings "Failed to load shape: %s", ".slp", "%d.slp" and "Dynamically
// GeneratedSLP" are its texts; the next file is engine/render/sprite.cpp).
// The class name is from RTTI. The names of the methods that draw and measure
// in lower case are the old engine's (shape_draw, shape_minmax, shape_check,
// shape_mirror: RGE's TShape); the others are ours, chosen to sort where the
// executable has them (shape.cpp says how). Partly reconstructed: shape.cpp
// says which functions are written.
//
// An SLP file: a header of 32 bytes (the version, the number of frames, a
// comment), then a header of 32 bytes for each frame (SLPFrame), then for each
// frame the table of its rows' outlines (the transparent pixels left and right
// of each row, two 16-bit numbers, the left one negative for an empty row),
// the table of the offsets of the rows' commands, and the commands. A frame
// whose properties have their low 3 bits set (7) holds 32-bit colours
// (0xAARRGGBB); the others hold palette indices.

#pragma once

#include <stddef.h>

#include <functional>
#include <memory>

#include <windows.h>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/resource/resourcemanager.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"

// The header of a frame of an SLP file (32 bytes).
struct SLPFrame {
    unsigned int commandTable;      // +0x0, the offset of the rows' command offsets
    unsigned int outlineTable;      // +0x4, the offset of the rows' outlines
    unsigned int paletteOffset;     // +0x8
    unsigned int properties;        // +0xc, 7 in the low bits: 32-bit colours
    int width;                      // +0x10
    int height;                     // +0x14
    int hotspotX;                   // +0x18
    int hotspotY;                   // +0x1c
};

// The header of an SLP file (32 bytes).
struct SLPHeader {
    char version[4];                // +0x0, "2.0N"
    int frameCount;                 // +0x4
    char comment[24];               // +0x8
};

// The outline of a row of a frame: the transparent pixels left and right of
// it; the left one is negative for a row with nothing drawn.
struct SLPOutline {
    short left;                     // +0x0
    short right;                    // +0x2
};

// What a drawing of a shape takes besides its place (0x2c bytes, class name not
// known): the player's colours, the outline, and the masks that hatch it.
// The constructor is inline; 0x45b9a0 is the copy the compiler kept out of
// line, at the start of engine/render/sprite.cpp's functions.
struct ShapeDrawOptions {
    ShapeDrawOptions()
        : m_playerColor(0), m_outline(false), unk_0x2(0), m_outlineColor(0), m_shadowColor(0), unk_0x28(0)
    {
        m_hatch[0] = 0xff00ff;
        m_hatch[1] = 0xff00ff00;
        m_hatch[2] = 0xff00ff;
        m_hatch[3] = 0xff00ff00;
        m_hatchFill[0] = 0;
        m_hatchFill[1] = 0;
        m_hatchFill[2] = 0;
        m_hatchFill[3] = 0;
    }

    unsigned char m_playerColor;    // +0x0, ored into the palette index of the player's colours
    bool m_outline;                 // +0x1, draw the parts hidden behind others in the outline colour
    unsigned char unk_0x2;          // +0x2
    unsigned char m_outlineColor;   // +0x3, a palette index
    unsigned char m_shadowColor;    // +0x4, a palette index
    unsigned int m_hatch[4];        // +0x8, the masks of the four rows of a hatching, by the row's low bits
    unsigned int m_hatchFill[4];       // +0x18
    // +0x28: 0x40, 0x80 or 0xc0 in the high bits and a frame's low bits
    // (0x87e9b0 sets it).
    unsigned char unk_0x28;
};

// A shape made in memory rather than read (the frame its makers describe,
// class name not known): a frame's size and hot spot, and its tables.
struct ShapeData {
    int width;                      // +0x0
    int height;                     // +0x4
    int hotspotX;                   // +0x8
    int hotspotY;                   // +0xc
    int dataSize;                   // +0x10, the size of the commands
    const unsigned int *outlines;   // +0x14, a row each
    const unsigned int *commands;   // +0x18, the offset of each row's commands
};

// The spans a frame covers, row by row (20 bytes; GenerateSpans makes them
// the first time a frame needs them).
struct ShapeSpans {
    int width;                      // +0x0
    int height;                     // +0x4
    int count;                      // +0x8, the number of spans
    int **rows;                     // +0xc, height + 1 pointers into `spans`, a row's first and the end
    int *spans;                     // +0x10, two numbers each: the first and the last pixel
};

// A shape (TShape, by RTTI; 0x50 bytes, a class /sdl zeroes before its
// constructor). Read from a file of its name, or else from the resources by
// its number. Shapes made to be shared are kept in a tree by their resource's
// name (LoadShared finds them there).
class TShape : public RefCounted {
public:
    // Reads the shape: "<name>.slp" in the storage point (the resources' are
    // also looked for in StoragePoint::SLP), or else "<resourceId>.slp" of
    // the resources; without a name, the resource of that number. A shared
    // shape goes into the tree of shapes.
    TShape(bool shared, const char *name, unsigned int resourceId, StoragePoint storagePoint);  // 0x456b20
    // A shape of one frame made in memory: its header and tables, for the
    // caller to write the commands behind.
    TShape(const ShapeData &data);                                  // 0x456ed0
    ~TShape() override;                                             // 0x4571c0; slot 1 (0x457350)

    // The span builder of GenerateSpans: a run of `count` pixels at *x, drawn
    // or not; a gap of `count` pixels closes the open span.
    void AddSpanRun(bool drawn, int *x, int count);          // 0x457390
    void AddSpanSkip(int *x, int count);                     // 0x4573f0
    // Blends `count` premultiplied colours over the line.
    static void BlendLine(unsigned int *line, const unsigned int *colors, int count);  // 0x457440
    // A resource of `size` bytes in memory.
    static std::shared_ptr<RawMemoryResource> CreateResource(unsigned int size);  // 0x4574d0
    // The spans of a frame's pixels (8-bit frames).
    bool GenerateSpans(int frame);                                  // 0x457740
    // The pixels a command of a 32-bit frame covers, and the bytes that
    // follow it.
    static void GetCommandSize(const unsigned char *command, unsigned int *pixels, unsigned int *bytes);  // 0x457bb0
    // The spans of a frame, made the first time; null for no such frame.
    ShapeSpans *GetDrawSpans(int frame);                            // 0x457e40
    // The same for an 8-bit frame.
    static void GetRunSize(const unsigned char *command, unsigned int *pixels, unsigned int *bytes);  // 0x457f70
    // The size of a frame; 0 by 0 when the shape is not loaded.
    POINT GetSize(int frame);                                       // 0x4581a0
    // Hatches a line: each pixel keeps the bits of the row's mask, rotated by
    // its column.
    static void Hatch(unsigned int *line, int y, int left, int right, const ShapeDrawOptions *options);  // 0x4581e0
    // A shape of its own (not shared), or null when it could not be read.
    static TShape *Load(const char *name, unsigned int resourceId, StoragePoint storagePoint);  // 0x458420
    // The shared shape of a name: from the tree, or read and put there.
    static ref_ptr<TShape> LoadShared(const char *name, unsigned int resourceId, StoragePoint storagePoint);  // 0x4584c0
    // The shape comes back through a reference passed by value: each caller
    // makes a 4-byte object holding the shape's address in the argument's
    // place, std::reference_wrapper's shape.
    static Result LoadShared(std::reference_wrapper<ref_ptr<TShape> > shape, const ResourceName &name);  // 0x4586b0
    // Shrinks the span builder's buffer to what it holds.
    void PackSpans();                                        // 0x4588e0
    bool ReleaseSpans(int frame);                                   // 0x458960

    // The drawing of one row into a 32-bit area: a whole row, and the parts
    // of it in the area's spans; of a 32-bit frame and of an 8-bit one
    // through the palette.
    static bool draw32_line(const unsigned char *commands, unsigned int *line, int width,
                            const ShapeDrawOptions *options);       // 0x458bc0
    static void draw32_line_clipped(const unsigned char *commands, unsigned int *line, int width, int x,
                                    Span *spans);      // 0x4590b0
    static bool draw8_line(const unsigned char *commands, unsigned int *line, int width, const Palette *palette,
                           const ShapeDrawOptions *options);        // 0x4596a0
    static void draw8_line_clipped(const unsigned char *commands, unsigned int *line, int width, int x,
                                   Span *spans, const Palette *palette,
                                   const ShapeDrawOptions *options); // 0x459970
    // Decodes a run of a row into the line buffer (s_line).
    static void expand32_run(const unsigned char *command, unsigned int pixels, bool *blend);  // 0x459bb0
    static void expand8_run(const unsigned char *command, int pixels, const Palette *palette,
                            const ShapeDrawOptions *options);       // 0x459d30
    // The size of a frame with its hot spot inside it.
    bool get_extent(int frame, int *width, int *height);            // 0x459ec0
    // Draws a frame into a 32-bit area, its hot spot at (x, y).
    bool render32(TDrawArea *area, int x, int y, int frame, const Palette *palette,
                  const ShapeDrawOptions *options);                 // 0x459f50
    // Adds a span to the span builder's buffer.
    void save_span(int left, int right);                     // 0x45a1e0
    // Moves the frames of the shapes 5302 and 5303 into place.
    void set_special(unsigned int resourceId);                      // 0x45a290
    // The size of a frame.
    bool shape_bounds(int frame, int *width, int *height);          // 0x45a490
    // Whether the pixel (x, y) of a frame is drawn: measured from the hot
    // spot, or from the frame's corner, mirrored or not.
    bool shape_check(int x, int y, int frame, bool mirrored, bool includeOutline, bool fromHotspot);  // 0x45a4e0
    // Draws a frame into an area, its hot spot at (x, y). False when nothing
    // could be drawn.
    bool shape_draw(TDrawArea *area, int x, int y, int frame, unsigned char *colorTable,
                    const ShapeDrawOptions *options);               // 0x45a560
    // The bounds of a frame around its hot spot.
    bool shape_minmax(int *left, int *top, int *right, int *bottom, int frame);  // 0x45a7d0
    // Draws a frame mirrored.
    bool shape_mirror(TDrawArea *area, int x, int y, int frame, unsigned char *colorTable,
                      const ShapeDrawOptions *options);             // 0x45a860

    // The span builder of GenerateSpans (0xad20c8 to 0xad20dc): the span
    // being made, and the buffer of the spans made so far, a pair of numbers
    // each. Static members: the executable reads them anew at each use, as
    // data the code it calls may change.
    static bool s_spanOpen;         // 0xad20c8
    // Whether shapes named by a file are read from it (0xad20c9; the game
    // sets it before it makes the draw system): the panels drop the file's
    // name otherwise and read their shape by its number.
    static bool s_loadFiles;        // 0xad20c9
    static int s_spanStart;         // 0xad20cc
    static int s_spanLength;        // 0xad20d0
    static int *s_spans;            // 0xad20d4
    static int s_spanCount;         // 0xad20d8
    static int s_spanCapacity;      // 0xad20dc

    SLPHeader *m_data;              // +0x8, the file's bytes
    SLPFrame *m_frames;             // +0xc
    ResourceHandle m_resource;      // +0x10
    bool m_loaded;                  // +0x18
    int m_frameCount;               // +0x1c
    ShapeSpans **m_spans;           // +0x20, a frame each, made when needed
    ResourceName m_name;            // +0x24
    bool m_shared;                  // +0x3c, in the tree of shapes
    IntrusiveTreeLink m_link;       // +0x40, in the tree of shapes
};

// The order of the tree of shapes: by their resource's name
// (compareResourceNames; the trees call its copy kept out of line, 0x44dc50,
// at one comparison of each search and inline it at the others).
struct ShapeOrder {
    int operator()(const TShape &shape, const TShape &other) const
    {
        return compareResourceNames(shape.m_name, other.m_name);
    }
    int operator()(const TShape &shape, const ResourceName &name) const
    {
        return compareResourceNames(shape.m_name, name);
    }
    // The same, expanded: the order of the tree's loops (intrusivetree.h).
    struct InLoop {
        __forceinline int operator()(const TShape &shape, const TShape &other) const
        {
            return compareResourceNamesExpanded(shape.m_name, other.m_name);
        }
        __forceinline int operator()(const TShape &shape, const ResourceName &name) const
        {
            return compareResourceNamesExpanded(shape.m_name, name);
        }
    };
};

// Whether a pixel of a frame drawn from (0, 0) is drawn (0 outside the frame,
// 1 transparent, 2 a shadow or the outline, 3 drawn, 4 a skipped pixel); of a
// 32-bit frame and of any frame.
int shape_check_pixel32(const SLPHeader *data, const SLPFrame *frame, int x, int y, bool unk5, bool unk6);  // 0x45aa20
int shape_check_pixel(const SLPHeader *data, const SLPFrame *frame, int x, int y, bool unk5, bool unk6);    // 0x45ad50

// The drawing state other parts of the game set for every shape drawn
// (0xad20e0 to 0xad20f4).
extern int g_shapeDrawFlags;        // 0xad20e0: 1 and 2 to the sprite drawer, 4 and 8 change the masks
extern int g_shapeDrawUnk1;         // 0xad20e4, the row of the records (DrawRecordList::addFrame)
extern int g_shapeDrawUnk2;         // 0xad20e8, the layer
extern int g_shapeDrawUnk3;         // 0xad20ec, the object's number
extern int g_shapeDrawRenderer;     // 0xad20f0: set, the frames go to the renderer below
// The records the frames go to while g_shapeDrawRenderer is set: the
// view's (+0x390) while it draws (DrawRecordList, view.h; its addFrame,
// 0x874690).
class DrawRecordList;
extern DrawRecordList *g_shapeRenderer; // 0xad20f4

// The drawer of 8-bit frames into an area's lines through its spans (class
// names not known; another file's, around 0x45ca00 to 0x461040): a part of
// 0x3c bytes, which the draw sets up (0x461040: the lines, the spans of the
// rows, their bounds), and the drawer of 0x68 bytes, that part and the
// options (0x456a90: the constructor, inline in its header, kept out of line
// in shape.cpp), which draws a frame (0x460c30).
class SpanList;
struct Span;
class SpanDrawer {
public:
    // 0x461000 (folded with PathingSystem::setAiMapType): the area's lines.
    void setLines(unsigned char **lines);
    // 0x461010: the spans of the lines and their bounds.
    void setSpans(Span **lineFirst, Span **lineLast, int left, int top, int right, int bottom);
    // 0x461040: both.
    void setLinesAndSpans(unsigned char **lines, Span **lineFirst, Span **lineLast, int left, int top,
                      int right, int bottom);
    // 0x460fd0: the spans of a frame drawn at (x, y), which mask it.
    void setMaskSpans(ShapeSpans *spans, int x, int y);
    // 0x460b40: the pixels from x1 to x2 of a line
    // filled with a palette colour where the spans allow.
    void fillLine(int x1, int x2, int y, unsigned char index);
    void *m_lines;                  // +0x0, the lines
    void *m_lineFirstSpans;                  // +0x4, the lines' first spans
    void *m_lineLastSpans;                  // +0x8, their last
    unsigned char *m_colorTable;         // +0xc, the table of colours
    // +0x10, +0x14: the hatching's masks of the row drawn (the options'
    // m_hatch and unk_0x18 by the row's low bits), and +0x18 the player's
    // colour under the first or'ed with the second's low byte.
    unsigned int m_rowHatchMask;          // +0x10
    unsigned int m_rowHatchFill;          // +0x14
    unsigned char unk_0x18;         // +0x18
    // +0x1c: the bounds (top, bottom, left, right: +0x1c to +0x28); the
    // masking frame's spans (+0x2c), its place (+0x30, +0x34) and last line
    // (+0x38).
    int unk_0x1c[8];
};
class ShapeDrawer : public SpanDrawer {
public:
    // The global's (0xada128): its options only, assigned from default ones
    // (the static initialiser 137 builds them on the stack and copies them).
    ShapeDrawer() { m_options = ShapeDrawOptions(); }
    ShapeDrawer(const ShapeDrawOptions &options);   // 0x456a90
    // The rows of a frame at (x, y) drawn into the lines inside the bounds
    // and the spans of each line, each row (its outline's pixels left
    // aside) into the one span its pixels reach first; flipped (drawn from
    // right to left, walking a line's spans from its last), and, by what a
    // row drawer is chosen: the mask (every pixel the options' +0x28), the
    // hatching (the options' masks set for each row) or the colours.
    void drawFlippedMask(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                         unsigned int outlineTable);                        // 0x45d330
    void drawFlippedHatched(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                            unsigned int outlineTable);                     // 0x45d470
    void drawFlipped(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                     unsigned int outlineTable);                            // 0x45d5c0
    void drawMask(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                  unsigned int outlineTable);                               // 0x45d700
    void drawHatched(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                     unsigned int outlineTable);                            // 0x45d840
    void drawPlain(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                   unsigned int outlineTable);                              // 0x45d9b0
    // What a row drawer writes: the mask's colour (options' +0x28) for every
    // pixel, the frame's colours hatched by the row's masks, or its colours.
    enum RowKind { RowMask, RowHatched, RowPlain };
    // A row's commands (an SLP frame's) drawn into a line from one pixel to
    // another, Step 1 left to right or -1 right to left (flipped), Clipped
    // through the line's spans from `span` on (the walk stops where they
    // end), or else wholly inside `span`. The 12 instances: shapedrawer.cpp.
    template <int Step, bool Clipped, int Kind>
    void drawRow(unsigned char *commands, unsigned char *line, int from, int to, Span *span);
    // The pixel writers the rows call, each advancing *x by Step a pixel and,
    // Clipped, *span along the spans (stopping, *span null, when they end);
    // Hatched, a pixel goes through the row's masks (+0x10, +0x14) by x's
    // low bits. Shaded: a shadow's pixels or'ed with 0x20.
    template <int Step, bool Clipped>
    static void shadePixels(unsigned char *line, int *x, int count, Span **span);
    // The frame's pixels from *pixels on, as they are. Variant only makes
    // another instance of the same code (shapedrawer.cpp's drawRow).
    template <int Step, bool Clipped, bool Hatched, int Variant = 0>
    void copyPixels(unsigned char **pixels, unsigned char *line, int *x, int count, Span **span);
    // The frame's pixels or'ed with the player's colour (options' +0x0).
    template <int Step, bool Clipped, bool Hatched>
    void copyPlayerPixels(unsigned char **pixels, unsigned char *line, int *x, int count, Span **span);
    // One colour. Variant as copyPixels'.
    template <int Step, bool Clipped, bool Hatched, int Variant = 0>
    void fillPixels(unsigned char color, unsigned char *line, int *x, int count, Span **span);
    // A row's outline commands only (0x4e to 0x7e: the outline colour, the
    // options' +0x3 for 0x4e and 0x5e and +0x4 for 0x6e and 0x7e, or the
    // mask's colour), the rest passed over; Step and Clipped as drawRow's.
    template <int Step, bool Clipped, bool Mask>
    void drawOutlineRow(unsigned char *commands, unsigned char *line, int from, int to, Span *span);
    // 0x460c30: a frame drawn: flipped by the flag 2, the mask by 0x100,
    // hatched by 1.
    void drawFrame(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                   unsigned int outlineTable, int flags);
    // 0x460cb0: the outline of a frame (the same flags) drawn where the
    // masking frame (0x460fd0) covers it, within the bounds: each row
    // through the masking frame's spans of that line, each as a span of its
    // own.
    void drawCoveredOutline(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                            unsigned int outlineTable, unsigned int flags);
    ShapeDrawOptions m_options;     // +0x3c
};
// The drawer most drawings use (0xada128; defined in shape.cpp, the file
// whose data it lies among). Its options (0xada164, its +0x3c, which the
// static initialiser 137 makes) are the ones most drawings pass, the
// default ones, whose masks the draw system resets: g_shapeDrawOptions is
// that member's name.
extern ShapeDrawer g_shapeDrawer;
#define g_shapeDrawOptions (g_shapeDrawer.m_options)

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(SLPFrame) == 0x20, "");
static_assert(sizeof(SLPHeader) == 0x20, "");
static_assert(offsetof(ShapeDrawOptions, m_hatch) == 0x8, "");
static_assert(offsetof(ShapeDrawOptions, unk_0x28) == 0x28, "");
static_assert(sizeof(ShapeDrawOptions) == 0x2c, "");
static_assert(sizeof(ShapeData) == 0x1c, "");
static_assert(sizeof(ShapeSpans) == 0x14, "");
static_assert(offsetof(TShape, m_resource) == 0x10, "");
static_assert(offsetof(TShape, m_spans) == 0x20, "");
static_assert(offsetof(TShape, m_name) == 0x24, "");
static_assert(offsetof(TShape, m_shared) == 0x3c, "");
static_assert(offsetof(TShape, m_link) == 0x40, "");
static_assert(sizeof(TShape) == 0x50, "");
#endif

// dibpicture.cpp: a picture read from a bitmap file (dibpicture.h).
//
// Original path: not known (provisional). The file lies from 0x82b400 (the
// serializer's instances for its types) to about 0x82c530; the functions
// here are in address order.

#include "dibpicture.h"

#include <stdlib.h>

#include <windows.h>

#include "dib.h"
#include "engine/render/palette.h"
#include "engine/resource/resourcemanager.h"
#include "engine/strings/strings.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"
#include "engine/ui/drawcontext.h"
#include "game/game.h"
#include "paletteresource.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// The serializer's instances for the picture's size (a size type) and its
// bitmap's header and colours (0x428 bytes as they are), which this build
// has no class for: each handed on as the caller's result, a size's width
// and height read before either is kept, and written each from a copy.
static Result readSizeValues(Stream *stream, int *size);
static Result writeSizeValues(Stream *stream, const int *size);

// 0x82b400
static Result readSize(const char *file, int line, const char *expression, Stream *stream, int *size)
{
    return PassOnReference(readSizeValues(stream, size));
}

// 0x82b4c0
static Result writeBitmapInfo(const char *file, int line, const char *expression, Stream *stream, const void *info)
{
    return PassOn(stream->Write(info, 0x428));
}

// 0x82b590
static Result writeSize(const char *file, int line, const char *expression, Stream *stream, const int *size)
{
    return PassOnReference(writeSizeValues(stream, size));
}

// 0x82b640
DibPicture::DibPicture(const char *file, StoragePoint point, int resourceId, int colourTable, void *palette,
                         int unk)
    : DibPicture()
{
    load(file, point, resourceId, colourTable, palette, unk);
}

// 0x82b6b0
DibPicture::DibPicture()
    : m_version(3), m_bitmapInfo(NULL), m_bits(NULL), m_colourTable(NULL), m_width(0), m_height(0), m_orientation(1)
{
}

// 0x82b730
DibPicture::~DibPicture()
{
    release();
}

// 0x82b790
// 0.914 with the bit count read once into a 16-bit
// local and compared constant first (lever ds: `mov ecx, 8; cmp cx, ax`).
// 0.908 with the format's test as three
// selects, the last comparison first, as the executable evaluates it
// (sete, cmovae, cmove); `a && b && c`, in an if or a bool, branched.
// Before: 0.86: the calls, their arguments and the stores match in order; the
// executable evaluates the test of the format without branches (the three
// comparisons, the last first, combined with cmov), where this build
// branches on each. 0.82 since read (0x82c1b0) was written: its palette's
// assignment makes this build call ref_ptr's move out of line here too,
// and copy the colours through copyBytes's call; the executable expands
// both here and calls the move (0x64a100) only in read. Measured:
// a copy through a local in read gives 0.862 here but read 0.764 (from 0.919),
// so read keeps its move.
// The pixels copied are the width times the height, not the rows' padded
// bytes, as the executable has it; the copy has room for the padded rows.
void DibPicture::load(const char *file, StoragePoint point, int resourceId, int colourTable, void *palette, int unk)
{
    release();
    BITMAPINFOHEADER *dib = NULL;
    if (resourceId != -1) {
        String path;
        if (gResourceManager.GetPath('bina', resourceId, &path))
            dib = OpenDib(path.cString(), point);
    }
    if (dib == NULL) {
        dib = OpenDib(file, point);
        if (dib == NULL)
            return;
    }
    unsigned int colours = dib->biClrUsed;
    unsigned short bitCount = dib->biBitCount;
    if (colours == 0 && bitCount <= 8)
        colours = 1 << bitCount;
    bool eightBits = 8 == bitCount;
    bool header = dib->biSize >= 0x28 ? eightBits : false;
    bool supported = colours == 256 ? header : false;
    if (supported) {
        m_width = dib->biWidth;
        m_height = dib->biHeight;
        if (palette != NULL)
            DibMapToPalette(dib, static_cast<HPALETTE>(palette), colourTable, unk);
        if (colourTable != 0) {
            m_colourTable = malloc(0x18);
            int bits = dib->biCompression == BI_BITFIELDS ? dib->biSize + 0xc : dib->biSize + dib->biClrUsed * 4;
            CreateDibRowTable(dib, static_cast<DibRowTable *>(m_colourTable), (unsigned char *)dib + bits);
        }
        m_palette = DibPalette(dib);
        int bits = dib->biCompression == BI_BITFIELDS ? dib->biSize + 0xc : dib->biSize + dib->biClrUsed * 4;
        m_bitmapInfo = malloc(getRowBytes() * m_height + 0x428);
        copyBytes((char *)m_bitmapInfo, (const char *)dib, 0x28);
        ((BITMAPINFOHEADER *)m_bitmapInfo)->biSize = 0x28;
        copyBytes((char *)m_bitmapInfo + 0x28, (const char *)dib + dib->biSize, colours * 4);
        int height = m_height;
        unsigned char *pixels = (unsigned char *)m_bitmapInfo + 0x428;
        for (int i = 0; i < m_width * height; i++)
            pixels[i] = ((const unsigned char *)dib + bits)[i];
        m_bits = (unsigned char *)m_bitmapInfo + 0x428;
        if (m_height < 0) {
            m_orientation = 1;
            m_height = -m_height;
        } else {
            m_orientation = -1;
        }
    }
    FreeDib(dib);
}

// 0x82ba70
static Result readSizeValues(Stream *stream, int *size)
{
    int width = 0;
    int height = 0;
    RESULT_CHECK(SRead("", 0, "& width", stream, &width));
    RESULT_CHECK(SRead("", 0, "& height", stream, &height));
    size[0] = width;
    size[1] = height;
    return Result("", 0);
}

// 0x82bc60
static Result writeSizeValues(Stream *stream, const int *size)
{
    int width = size[0];
    RESULT_CHECK(SWrite("", 0, "size.GetWidth()", stream, &width));
    int height = size[1];
    RESULT_CHECK(SWrite("", 0, "size.GetHeight()", stream, &height));
    return Result("", 0);
}

// A colour of the palette for a pixel, with an alpha of 0 opaque (the
// entry as it is when the palette keeps it so).
static inline Palette::Colour pixelColour(const Palette *palette, unsigned char index)
{
    if (palette->m_invertAlpha == 1)
        return Palette::Colour(palette->m_colours.entries[index]);
    unsigned int entry = palette->m_colours.entries[index];
    unsigned int alpha = 0xff;
    alpha -= entry >> 24;
    return Palette::Colour(alpha << 24 | entry & 0xffffff);
}

// 0x82be40
// The picture drawn pixel by pixel with its palette's colours (else the
// one given, else the game's), its corner at (x, y): its columns from the
// right with `mirrored`, its rows from the top with `topDown` (else from
// the bottom). With the table of colours each row (of its entries, 16
// bytes each) is drawn unless skipped, between its first and its end
// column, all its pixels when it is opaque, else those not 0.
// TODO(decomp): with the table the rows drawn are as many as the picture's
// width, not its height; kept.
// 0.896 with the colour table's offset declared at the body's
// level, after the colour (declup.py, out then first).
// 0.884 with safebuffers (lever ax: this build set up a
// stack cookie the executable lacks; 0.856) and the inverted alpha taken
// from 0xff by a subtraction of its own (pixelColour; the compiler made a
// `not` of `0xff - a`). Two attempts made: the palette's choice and references, the tests,
// the loops and the calls with their arguments follow the executable's;
// it keeps the counters, the steps and the colour in the arguments' slots
// (zeroing the colour before the inverted alpha, which it subtracts
// from 0xff where this build negates), registers and frame only.
__declspec(safebuffers) void DibPicture::draw(ui::DrawContext *context, int x, int y, Palette *palette, int mirrored, int topDown)
{
    ref_ptr<Palette> colours = m_palette;
    if (colours.pointer == NULL) {
        if (palette == NULL)
            palette = g_game->palette_resource.pointer->m_palette.pointer;
        colours = palette;
    }
    int width = m_width;
    int height = m_height;
    Palette::Colour colour(0);
    int offset = 0;
    if (m_colourTable != NULL) {
        int stepX = mirrored == 0 ? 1 : -1;
        int stepY = topDown != 0 ? 1 : -1;
        if (topDown == 0)
            y = y - 1 + height;
        int left = x;
        if (mirrored != 0)
            left = x - 1 + width;
        DibRow *row = static_cast<DibRowTable *>(m_colourTable)->m_rows;
        for (int j = 0; j < width; j++) {
            if (row->m_skip == 0) {
                int pixelX = left;
                if (row->m_opaque != 0) {
                    for (int i = row->m_start; i < row->m_end; i++) {
                        colour = pixelColour(colours.pointer, m_bits[offset + i]);
                        context->SetPixel(pixelX, y, colour);
                        pixelX += stepX;
                    }
                } else {
                    for (int i = row->m_start; i < row->m_end; i++) {
                        unsigned char index = m_bits[offset + i];
                        if (index != 0) {
                            colour = pixelColour(colours.pointer, index);
                            context->SetPixel(pixelX, y, colour);
                        }
                        pixelX += stepX;
                    }
                }
            }
            y += stepY;
            offset += width;
            row++;
        }
    } else {
        int stepX = mirrored == 0 ? 1 : -1;
        int stepY = topDown != 0 ? 1 : -1;
        if (topDown == 0)
            y = y - 1 + height;
        int left = x;
        if (mirrored != 0)
            left = x - 1 + width;
        int offset = 0;
        for (int j = 0; j < height; j++) {
            int pixelX = left;
            for (int i = 0; i < width; i++) {
                colour = pixelColour(colours.pointer, m_bits[offset + i]);
                context->SetPixel(pixelX, y, colour);
                pixelX += stepX;
            }
            offset += width;
            y += stepY;
        }
    }
}

// 0x82c160
void DibPicture::release()
{
    if (m_bitmapInfo != NULL) {
        free(m_bitmapInfo);
        m_bitmapInfo = NULL;
    }
    if (m_colourTable != NULL) {
        free(m_colourTable);
        m_colourTable = NULL;
    }
}

// 0x82c1a0
int DibPicture::getRowBytes()
{
    return (m_width + 3) & ~3;
}

// 0x82c1b0
// 0.966 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// The load of write (0x82c530): the version, the size and the rows'
// direction, then, when it has a size, the header, colours and pixels in
// one block (zeroed first); from version 3 on its palette is made from
// the colours read. The table of colours is made again when asked for.
// 0.92: the reads, tests, calls and stores follow the executable's; this
// build gives the block's read its own failure path where the executable
// shares one, and other frame slots.
Result DibPicture::read(Stream *stream, int colourTable)
{
    RESULT_CHECK(SRead("", 0, "& mVersion", stream, &m_version));
    RESULT_CHECK(readSize("", 0, "& mSize", stream, &m_width));
    RESULT_CHECK(SRead("", 0, "& mOrientation", stream, &m_orientation));
    if (m_width > 0 && m_height > 0) {
        unsigned int size = getRowBytes() * m_height + 0x428;
        m_bitmapInfo = calloc(size, 1);
        RESULT_CHECK(ReadArray("", 0, "(char*) mpBitmapInfo256", stream, static_cast<char *>(m_bitmapInfo), size));
        m_bits = static_cast<unsigned char *>(m_bitmapInfo) + 0x428;
        if (static_cast<unsigned int>(m_version) >= 3)
            m_palette = Palette::Create(1, reinterpret_cast<const RGBQUAD *>(static_cast<char *>(m_bitmapInfo) + 0x28));
    } else {
        m_bitmapInfo = NULL;
        m_bits = NULL;
    }
    m_colourTable = NULL;
    if (colourTable != 0 && m_bitmapInfo != NULL) {
        m_colourTable = malloc(0x18);
        BITMAPINFOHEADER *dib = static_cast<BITMAPINFOHEADER *>(m_bitmapInfo);
        int bits = dib->biCompression == BI_BITFIELDS ? dib->biSize + 0xc : dib->biSize + dib->biClrUsed * 4;
        CreateDibRowTable(dib, static_cast<DibRowTable *>(m_colourTable), (unsigned char *)dib + bits);
    }
    return Result("", 0);
}

// 0x82c530
// The picture into a saved game: its version, its size and its rows'
// direction, then, when it has a size, its header and colours and its
// pixels.
Result DibPicture::write(Stream *stream)
{
    RESULT_CHECK(SWrite("", 0, "mVersion", stream, &m_version));
    RESULT_CHECK(writeSize("", 0, "mSize", stream, &m_width));
    RESULT_CHECK(SWrite("", 0, "mOrientation", stream, &m_orientation));
    if (m_width > 0 && m_height > 0) {
        RESULT_CHECK(writeBitmapInfo("", 0, "*mpBitmapInfo256", stream, m_bitmapInfo));
        RESULT_CHECK(WriteArray("", 0, "mpBits", stream, reinterpret_cast<const char *>(m_bits),
                                getRowBytes() * m_height));
    }
    return Result("", 0);
}

// dibpicture.h: a picture read from a bitmap file of 256 colours
// (DibPicture: its class is not identified), kept as a copy of its
// header, colours and pixels with its palette; the diamond map takes its
// shape from one, a picture panel can show one.
//
// Original path: not known; dibpicture.cpp is provisional, after what it
// holds. Its code lies from 0x82b590 to about 0x82c530, behind the old
// engine's files of the draw system (0x82b180, TOSServices's) and in front
// of the effects' (0x82cd70, CEVR's vtable). The names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"

class Palette;
class Stream;

namespace ui {
class DrawContext;
}

// A row of a picture's table of colours (16 bytes; 0x819a30 makes them).
struct DibRow {
    int m_skip;                         // +0x0, nothing of it drawn
    int m_opaque;                       // +0x4, every pixel drawn, else those not 0
    int m_start;                        // +0x8, its first column drawn
    int m_end;                          // +0xc, the column after its last
};

// A picture's table of colours (0x18 bytes).
struct DibRowTable {
    int unk_0x0[5];                     // +0x0
    DibRow *m_rows;            // +0x14
};

class DibPicture {
public:
    // Nothing read: +0x0 is 3, +0x1c 1.
    DibPicture();                                                              // 0x82b6b0
    // A picture of a bitmap file of a storage point, or of the binary
    // resource ('bina') of a number (-1 for none, the file then); RGE_Diamond_
    // Map passes the storage point 14 (DRS) and three zeros. With `palette`
    // the pixels are mapped to its colours; with `colourTable` a table of
    // the colours is made.
    DibPicture(const char *file, StoragePoint point, int resourceId, int colourTable, void *palette, int unk); // 0x82b640
    ~DibPicture();                                                             // 0x82b730
    // Reads the picture (a bitmap of 256 colours and 8 bits a pixel only;
    // nothing for any other).
    void load(const char *file, StoragePoint point, int resourceId, int colourTable, void *palette, int unk); // 0x82b790
    // 0x82be40: the picture drawn in a context at a place, with its
    // palette (else `palette`, else the game's), mirrored across and from
    // the top as asked.
    void draw(ui::DrawContext *context, int x, int y, Palette *palette, int mirrored, int topDown);
    // 0x82c1b0: the picture read back from a saved game (the scenario's
    // load); with `colourTable` its table of colours is made again.
    Result read(Stream *stream, int colourTable);
    // 0x82c530: the picture into a saved game.
    Result write(Stream *stream);
    // Frees the copy and the table.
    void release();                                                             // 0x82c160
    // 0x82c1a0: the bytes of a row of its pixels (the width rounded up to
    // four).
    int getRowBytes();

    int m_version;                                    // +0x0, 3
    ref_ptr<Palette> m_palette;                     // +0x4, its colours
    void *m_bitmapInfo;                                  // +0x8, the copy: header, colours, pixels; NULL when nothing was read
    unsigned char *m_bits;                         // +0xc, the pixels
    void *m_colourTable;                            // +0x10, 0x18 bytes
    int m_width;                                    // +0x14
    int m_height;                                   // +0x18
    // +0x1c: 1 when the rows run from the top (a bitmap of a negative
    // height), -1 when from the bottom.
    short m_orientation;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DibPicture, m_colourTable) == 0x10, "");
static_assert(offsetof(DibPicture, m_orientation) == 0x1c, "");
static_assert(sizeof(DibPicture) == 0x20, "");
static_assert(sizeof(DibRow) == 0x10, "");
static_assert(offsetof(DibRowTable, m_rows) == 0x14, "");
#endif

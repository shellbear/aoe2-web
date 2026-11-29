// dib.h: the old engine's helpers for device-independent bitmaps and their
// palettes (GDI). Partly reconstructed: dib.cpp says what is written.
//
// Original path and names: not known; dib.cpp and every name here are ours
// (dib.cpp says why).

#pragma once

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/filesystem/storagepoint.h"

class Palette;
class TFile;

// Reads a palette file (JASC-PAL: the line "JASC-PAL", a version, the number
// of colours, then a red, a green and a blue for each) into a palette of GDI:
// the file of a name in a storage point when the number is -1, else (or when
// that file could not be read) the binary resource ('bina') of the number.
// Null when there is no file, when it holds fewer colours than it says, or
// when memory runs out. A palette of 256 colours gets black in entry 0 and
// white in entry 255, unless `systemPalette` is set: then the 20 colours of
// the system go in, and when the game draws in a window (screen mode 1)
// the palette becomes the system's.
HPALETTE LoadPaletteFile(const char *fileName, StoragePoint storagePoint, int resourceId, int systemPalette); // 0x81a7f0

// A bitmap here is a BITMAPINFOHEADER in global memory (GlobalAlloc), its
// colours behind it and, once read whole, its pixels behind them.

// A palette of GDI of a bitmap's colours (Microsoft's CreateDibPalette): of
// the colours it has, else the screen's halftone palette. Null without a
// bitmap.
HPALETTE CreateDibPalette(const BITMAPINFOHEADER *dib);                        // 0x819bc0
// Frees a bitmap's global memory.
void FreeDib(const BITMAPINFOHEADER *dib);                                     // 0x819c90
// The engine's palette of a bitmap's colours (made with inverted alpha from
// CreateDibPalette's, which is deleted), none without one.
ref_ptr<Palette> DibPalette(const BITMAPINFOHEADER *dib);                      // 0x819cc0
// Reads a bitmap file of a storage point whole, header, colours and pixels;
// a file that does not open is looked for among the executable's bitmap
// resources by name. Null when neither has it.
BITMAPINFOHEADER *OpenDib(const char *fileName, StoragePoint storagePoint);    // 0x81a220
// Reads a bitmap's headers and colours from a file at its position (with
// or without a BITMAPFILEHEADER; an old BITMAPCOREHEADER's colours are made
// RGBQUADs), leaving the file at its pixels. Null when a read fails.
BITMAPINFOHEADER *ReadDibBitmapInfo(TFile *file);                              // 0x81a3f0

// Fits a palette to the system's: its entries made the system palette's
// (or the 20 colours the system reserves, when either palette can not be
// read), the colours between kept as reserved (PC_RESERVED) copies of its
// own.
void FitPaletteToSystem(HPALETTE palette);                                     // 0x8198c0
// The table of a bitmap's rows (8 bits a pixel, its pixels at `bits`): for
// each row, from the top, whether nothing of it is drawn (no pixel not 0),
// whether every pixel from its first drawn to its last is, and those two
// columns. The table keeps whether any pixel is 0 (transparent), which is
// returned; without one the rows are freed again (and 1 when the rows can
// not be allocated).
struct DibRowTable;
int CreateDibRowTable(const BITMAPINFOHEADER *dib, DibRowTable *table, const unsigned char *bits); // 0x819a30
// A bitmap's bytes a row (its width rounded up to 4), its height and the
// direction of its rows: 1 top down (a negative height), -1 bottom up.
void GetDibRowLayout(const BITMAPINFOHEADER *dib, int *rowBytes, int *height, int *direction); // 0x81a7b0

// Maps a bitmap's pixels to the colours of a palette and takes the
// palette's colours (Microsoft's sample DibMapToPalette); with `transparent`
// set, only the colour of the transparent pixel (the top-left one, or the
// index 0 with `firstIndex` set) maps to the palette's 0.
void DibMapToPalette(BITMAPINFOHEADER *dib, HPALETTE palette, int transparent, int firstIndex); // 0x819d80

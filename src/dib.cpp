// dib.cpp: the old engine's helpers for device-independent bitmaps and their
// palettes (dib.h): reading them, their palettes, mapping them to a palette,
// and the reading of a palette file, which the palettes of the game's data
// are made from (paletteresource.cpp).
//
// Original path and names: not known; dib.cpp and the names are ours. The
// unit lies among the files directly under Source, behind the debugging
// log's functions (TDebuggingLog, to 0x8198a0), from about 0x8198c0 to
// 0x81ac70. Its functions follow the helpers of Microsoft's sample DIB.C: it
// makes a palette of a bitmap's colours (0x819bc0), frees a bitmap's memory
// (0x819c90), maps a bitmap to a palette (0x819d80) through tables of
// colours by format (0x81aba0, 0x81abe0, 0x81ac10, the sample's xlat
// functions), reads a bitmap from the executable's resources (0x81a220) and
// gives the size of one (0x81a7b0); and it fits a palette to the system's
// (0x8198c0). The palette file's reader lies between the last two
// lower-case-free names and the xlat functions; its name is ours, chosen to
// sort there among names of that kind.
//
// Its data: the 20 colours Windows reserves (0xab1db0), which 0x8198c0 reads
// as well.
//
// Every function of the unit is written.
//
// LoadPaletteFile (tools/compare.py: same 0.92) has the executable's calls
// and stores; the executable destroys its second temporary Result through
// Result's destructor out of line (0x42bab0), where this compiler expands the
// release of its failure (the inlining decision engine/localization/
// stringserver.cpp notes), and it repeats the frees at the end of each path.

// strtok, as the original calls it (the secure C runtime would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "dib.h"
#include "dibpicture.h"

#include <stdlib.h>
#include <string.h>

#include <vector>

#include <windows.h>

#include "engine/core/errors.h"
#include "engine/filesystem.h"
#include "engine/render/palette.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/render/drawsystem.h"
#include "engine/resource/resourcemanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/uicolor.h"
#include "game/game.h"

// Defined here.

// A colour the system reserves in a palette, by its index (8 bytes).
struct SystemColour {
    int index;              // +0x0, -1 ends the table
    unsigned char red;      // +0x4
    unsigned char green;    // +0x5
    unsigned char blue;     // +0x6
};

// The 20 colours Windows reserves (0xab1db0): the first 10 and the last 10
// of a palette of 256.
static SystemColour s_systemColours[] = {
    {0, 0x00, 0x00, 0x00},   {1, 0x80, 0x00, 0x00},   {2, 0x00, 0x80, 0x00},   {3, 0x80, 0x80, 0x00},
    {4, 0x00, 0x00, 0x80},   {5, 0x80, 0x00, 0x80},   {6, 0x00, 0x80, 0x80},   {7, 0xc0, 0xc0, 0xc0},
    {8, 0xc0, 0xdc, 0xc0},   {9, 0xa6, 0xca, 0xf0},   {246, 0xff, 0xfb, 0xf0}, {247, 0xa0, 0xa0, 0xa4},
    {248, 0x80, 0x80, 0x80}, {249, 0xff, 0x00, 0x00}, {250, 0x00, 0xff, 0x00}, {251, 0xff, 0xff, 0x00},
    {252, 0x00, 0x00, 0xff}, {253, 0xff, 0x00, 0xff}, {254, 0x00, 0xff, 0xff}, {255, 0xff, 0xff, 0xff},
    {-1, 0x00, 0x00, 0x00},
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(SystemColour) == 0x8, "");
#endif

// The tables of DibMapToPalette: a bitmap's pixels of 4 and 8 bits, and
// those of 8 bits compressed by runs, each turned into the index of a table.
static void xlatClut4(unsigned char *bits, unsigned int size, const unsigned char *xlat);   // 0x81aba0
static void xlatClut8(unsigned char *bits, unsigned int size, const unsigned char *xlat);   // 0x81abe0
static void xlatRle8(unsigned char *bits, unsigned int size, const unsigned char *xlat);    // 0x81ac10

// The number of colours of a bitmap: as it says, else all of its bits' up
// to 8 bits a pixel. A macro, as in Microsoft's sample DIB.H: every use
// expands it.
#define DibNumColors(dib) \
    ((dib)->biClrUsed == 0 && (dib)->biBitCount <= 8 ? (unsigned int)(1 << (dib)->biBitCount) : (dib)->biClrUsed)
// Its bits, behind the colours (behind three masks for BI_BITFIELDS). A
// macro as well, of the sample's kind.
#define DibPtr(dib)                                                                                  \
    ((dib)->biCompression == BI_BITFIELDS ? reinterpret_cast<unsigned char *>(dib) + (dib)->biSize + 0xc \
                                          : reinterpret_cast<unsigned char *>(dib) + (dib)->biSize + (dib)->biClrUsed * 4)

// 0x8198c0
void FitPaletteToSystem(HPALETTE palette)
{
    PALETTEENTRY system[256];
    PALETTEENTRY own[256];
    HWND window = GetActiveWindow();
    HDC dc = GetDC(window != NULL ? window : NULL);
    UINT systemCount = GetSystemPaletteEntries(dc, 0, 256, system);
    UINT ownCount = GetPaletteEntries(palette, 0, 256, own);
    for (int i = 10; i < 246; i++) {
        system[i].peRed = own[i].peRed;
        system[i].peGreen = own[i].peGreen;
        system[i].peBlue = own[i].peBlue;
        system[i].peFlags = PC_RESERVED;
    }
    if (systemCount == 0 || ownCount == 0) {
        for (int i = 0; s_systemColours[i].index >= 0; i++) {
            system[s_systemColours[i].index].peRed = s_systemColours[i].red;
            system[s_systemColours[i].index].peGreen = s_systemColours[i].green;
            system[s_systemColours[i].index].peBlue = s_systemColours[i].blue;
            system[s_systemColours[i].index].peFlags = 0;
        }
    }
    ReleaseDC(window, dc);
    ResizePalette(palette, 256);
    SetPaletteEntries(palette, 0, 256, system);
}

// 0x819a30
int CreateDibRowTable(const BITMAPINFOHEADER *dib, DibRowTable *table, const unsigned char *bits)
{
    int rowBytes, height, direction;
    GetDibRowLayout(dib, &rowBytes, &height, &direction);
    int width = dib->biWidth;
    table->m_rows = (DibRow *)malloc(height * sizeof(DibRow));
    if (table->m_rows == NULL)
        return 1;
    int transparent = 0;
    for (int row = 0; row < height; row++) {
        const unsigned char *pixels = bits + (direction == 1 ? row * rowBytes : (height - 1 - row) * rowBytes);
        int skip = 1;
        int start = width;
        for (int x = 0; x < width; x++) {
            if (pixels[x] != 0) {
                if (skip)
                    start = x;
                skip = 0;
            } else if (!transparent) {
                transparent = 1;
            }
        }
        int end = start;
        if (!skip) {
            for (int x = start + 1; x < width; x++) {
                if (pixels[x] != 0)
                    end = x;
            }
        }
        int opaque = 1;
        if (!skip) {
            for (int x = start; x <= end; x++) {
                if (pixels[x] == 0) {
                    opaque = 0;
                    break;
                }
            }
        }
        table->m_rows[row].m_skip = skip;
        table->m_rows[row].m_opaque = opaque;
        table->m_rows[row].m_start = start;
        table->m_rows[row].m_end = end;
    }
    table->unk_0x0[0] = transparent;
    if (!transparent)
        free(table->m_rows);
    return transparent;
}

// 0x819bc0
HPALETTE CreateDibPalette(const BITMAPINFOHEADER *dib)
{
    if (dib == NULL)
        return NULL;
    int colours = DibNumColors(dib);
    if (colours == 3 && dib->biCompression == BI_BITFIELDS)
        colours = 0;
    if (colours > 0) {
        const RGBQUAD *quads = (const RGBQUAD *)((const char *)dib + dib->biSize);
        LOGPALETTE *logPalette = (LOGPALETTE *)LocalAlloc(LPTR, sizeof(LOGPALETTE) + colours * sizeof(PALETTEENTRY));
        if (logPalette == NULL)
            return NULL;
        logPalette->palNumEntries = (WORD)colours;
        logPalette->palVersion = 0x300;
        for (int i = 0; i < colours; i++) {
            logPalette->palPalEntry[i].peRed = quads[i].rgbRed;
            logPalette->palPalEntry[i].peGreen = quads[i].rgbGreen;
            logPalette->palPalEntry[i].peBlue = quads[i].rgbBlue;
            logPalette->palPalEntry[i].peFlags = 0;
        }
        HPALETTE palette = CreatePalette(logPalette);
        LocalFree(logPalette);
        return palette;
    }
    HDC dc = GetDC(NULL);
    HPALETTE palette = CreateHalftonePalette(dc);
    ReleaseDC(NULL, dc);
    return palette;
}

// 0x819c90
void FreeDib(const BITMAPINFOHEADER *dib)
{
    GlobalUnlock(GlobalHandle(dib));
    GlobalFree(GlobalHandle(dib));
}

// 0x819cc0
ref_ptr<Palette> DibPalette(const BITMAPINFOHEADER *dib)
{
    HPALETTE gdiPalette = CreateDibPalette(dib);
    if (gdiPalette == NULL)
        return ref_ptr<Palette>();
    ref_ptr<Palette> palette = Palette::Create(1, gdiPalette);
    DeleteObject(gdiPalette);
    return palette;
}

// 0x819d80
// Microsoft's sample DibMapToPalette, with the game's transparency: with
// `transparent` set, the bitmap's colour of its top-left pixel (of the
// index 0 when `firstIndex` is set) maps to the palette's 0 and no other
// colour does (one near the first colour of the bitmap that maps elsewhere
// stands in for those that would). As the sample, it reallocates the
// bitmap's memory where it is, without taking the new address, and keeps
// the place of its colours.
// 0.87, layout only: the calls, their arguments, the tests and the stores
// are the executable's in order; its frame is 8 bytes larger (it keeps a
// copy of the bitmap's pointer and the two colours apart), and it holds
// GlobalHandle and GetPaletteEntries in registers where this build calls
// them through the import each time.
void DibMapToPalette(BITMAPINFOHEADER *dib, HPALETTE palette, int transparent, int firstIndex)
{
    int paletteColours = 0;
    unsigned char stand = 0;
    unsigned char transparentIndex = 0;
    unsigned char xlat[256];
    if (palette == NULL || dib == NULL)
        return;
    RGBQUAD *colours = reinterpret_cast<RGBQUAD *>(reinterpret_cast<unsigned char *>(dib) + dib->biSize);
    GetObjectW(palette, sizeof(int), &paletteColours);
    int dibColours = DibNumColors(dib);
    unsigned int sizeImage = dib->biSizeImage;
    if (sizeImage == 0)
        sizeImage = ((unsigned int)(dib->biBitCount * dib->biWidth) + 31 & ~31u) / 8 * dib->biHeight;
    unsigned char *bits = DibPtr(dib);
    if (transparent != 0) {
        if (firstIndex != 0)
            transparentIndex = 0;
        else
            transparentIndex = bits[((dib->biWidth + 3) & ~3) * (dib->biHeight - 1)];
        int red = colours[0].rgbRed;
        int green = colours[0].rgbGreen;
        int blue = colours[0].rgbBlue;
        int step = 1;
        int turned = 0;
        stand = 0;
        do {
            red += step;
            green += step;
            blue += step;
            if (red > 255 || green > 255 || blue > 255 || red < 0 || green < 0 || blue < 0) {
                if (turned)
                    break;
                step = -1;
                turned = 1;
                red = colours[0].rgbRed;
                green = colours[0].rgbGreen;
                blue = colours[0].rgbBlue;
            }
            stand = (unsigned char)GetNearestPaletteIndex(
                palette, ui::Color((unsigned char)red, (unsigned char)green, (unsigned char)blue).ToColorRef());
        } while (stand == 0);
    }
    for (int i = 0; i < dibColours; i++) {
        if (transparent != 0) {
            if (i == transparentIndex) {
                xlat[i] = 0;
            } else {
                xlat[i] = (unsigned char)GetNearestPaletteIndex(
                    palette, ui::Color(colours[i].rgbRed, colours[i].rgbGreen, colours[i].rgbBlue).ToColorRef());
                if (xlat[i] == 0)
                    xlat[i] = stand;
            }
        } else {
            xlat[i] = (unsigned char)GetNearestPaletteIndex(
                palette, ui::Color(colours[i].rgbRed, colours[i].rgbGreen, colours[i].rgbBlue).ToColorRef());
        }
    }
    dib->biClrUsed = paletteColours;
    if (paletteColours > dibColours) {
        GlobalUnlock(GlobalHandle(dib));
        GlobalLock(GlobalReAlloc(GlobalHandle(dib), dib->biSize + paletteColours * sizeof(RGBQUAD) + sizeImage, 0));
        memmove(DibPtr(dib), bits, sizeImage);
        bits = DibPtr(dib);
    } else if (paletteColours < dibColours) {
        memmove(DibPtr(dib), bits, sizeImage);
        GlobalUnlock(GlobalHandle(dib));
        GlobalLock(GlobalReAlloc(GlobalHandle(dib), dib->biSize + paletteColours * sizeof(RGBQUAD) + sizeImage, 0));
        bits = DibPtr(dib);
    }
    switch (dib->biCompression) {
    case BI_RGB:
        if (dib->biBitCount == 8)
            xlatClut8(bits, sizeImage, xlat);
        else
            xlatClut4(bits, sizeImage, xlat);
        break;
    case BI_RLE8:
        xlatRle8(bits, sizeImage, xlat);
        break;
    }
    for (int i = 0; i < paletteColours; i++) {
        PALETTEENTRY entry;
        GetPaletteEntries(palette, i, 1, &entry);
        colours[i].rgbRed = entry.peRed;
        colours[i].rgbGreen = entry.peGreen;
        colours[i].rgbBlue = entry.peBlue;
        colours[i].rgbReserved = 0;
    }
}

// 0x81a220
// The pixels' read is not checked: a short file leaves the rest as the
// reallocation left it.
BITMAPINFOHEADER *OpenDib(const char *fileName, StoragePoint storagePoint)
{
    if (fileName == NULL || *fileName == 0)
        return NULL;
    ref_ptr<TFile> file;
    if (!g_fileSystem->CreateFile(&file, fileName, storagePoint, 0x1004)) {
        HRSRC resource = FindResourceA(GetModuleHandleW(NULL), fileName, RT_BITMAP);
        if (resource == NULL)
            return NULL;
        return (BITMAPINFOHEADER *)LockResource(LoadResource(GetModuleHandleW(NULL), resource));
    }
    BITMAPINFOHEADER *dib = ReadDibBitmapInfo(file.pointer);
    if (dib == NULL)
        return NULL;
    DWORD imageSize = dib->biSizeImage;
    SIZE_T size = dib->biSize + DibNumColors(dib) * sizeof(RGBQUAD) + imageSize;
    GlobalUnlock(GlobalHandle(dib));
    BITMAPINFOHEADER *whole = (BITMAPINFOHEADER *)GlobalLock(GlobalReAlloc(GlobalHandle(dib), size, 0));
    if (whole == NULL) {
        GlobalUnlock(GlobalHandle(dib));
        GlobalFree(GlobalHandle(dib));
        return NULL;
    }
    static_cast<void>(static_cast<bool>(
        file.pointer->Read<char>((char *)whole + whole->biSize + DibNumColors(whole) * sizeof(RGBQUAD), imageSize)));
    return whole;
}

// copyBytes (engine/strings/strings.h) expanded, as the executable expands it in
// ReadDibBitmapInfo where this build would call it (lever c).
static __forceinline void copyBytesExpanded(char *destination, const char *source, unsigned int count)
{
    for (unsigned int i = 0; i != count; ++i)
        destination[i] = source[i];
}

// A read of the file, its Result returned as the executable's flagged
// temporary (lever p).
static __forceinline Result readFile(TFile *file, void *data, unsigned int size)
{
    return file->Read(data, size);
}

// 0x81a3f0
// 0.79 (readFile, lever p, on the two header
// reads): the calls, their arguments and the tests are the executable's;
// the executable destroys the reads' temporary Results out of line
// (0x42bab0), where this build expands the first one's (the inlining
// budget, not a lever). 0.809 with the header's copy expanded
// (copyBytesExpanded) as the executable expands it.
// A read that fails once the memory is had returns null and leaves the
// memory had, as the executable does.
BITMAPINFOHEADER *ReadDibBitmapInfo(TFile *file)
{
    if (file == NULL)
        return NULL;
    unsigned long long start = file->m_position;
    if (!file->SeekToStart())
        return NULL;
    BITMAPFILEHEADER fileHeader;
    if (!readFile(file, (void *)&fileHeader, sizeof(fileHeader)))
        return NULL;
    if (fileHeader.bfType != 0x4d42) {
        fileHeader.bfOffBits = 0;
        file->Seek(start);
    }
    DWORD headerSize = 0;
    if (!readFile(file, (void *)&headerSize, sizeof(headerSize)))
        return NULL;
    std::vector<char> header(headerSize);
    BITMAPINFOHEADER *info = (BITMAPINFOHEADER *)header.data();
    info->biSize = headerSize;
    BITMAPINFOHEADER *dib = NULL;
    if (file->Read((void *)((char *)info + sizeof(DWORD)), headerSize - sizeof(DWORD))) {
        unsigned int colours = DibNumColors(info);
        if (info->biSizeImage == 0)
            info->biSizeImage = (((DWORD)info->biBitCount * info->biWidth + 31) / 8 & ~3u) * info->biHeight;
        if (info->biClrUsed == 0)
            info->biClrUsed = DibNumColors(info);
        if (info->biClrImportant == 0)
            info->biClrImportant = info->biClrUsed;
        BITMAPINFOHEADER *memory = (BITMAPINFOHEADER *)GlobalLock(GlobalAlloc(GMEM_MOVEABLE, colours * sizeof(RGBQUAD) + 0x428));
        if (memory != NULL) {
            copyBytesExpanded((char *)memory, (const char *)info, headerSize);
            RGBQUAD *quads = (RGBQUAD *)((char *)memory + memory->biSize);
            bool read = true;
            if (colours != 0) {
                if (headerSize == 12) { // a BITMAPCOREHEADER
                    if (file->Read<char>((char *)quads, colours * sizeof(RGBTRIPLE))) {
                        RGBQUAD quad;
                        quad.rgbReserved = 0;
                        for (int i = colours - 1; i >= 0; i--) {
                            const RGBTRIPLE &triple = ((RGBTRIPLE *)quads)[i];
                            quad.rgbRed = triple.rgbtRed;
                            quad.rgbBlue = triple.rgbtBlue;
                            quad.rgbGreen = triple.rgbtGreen;
                            quads[i] = quad;
                        }
                    } else {
                        read = false;
                    }
                } else if (!file->Read<char>((char *)quads, colours * sizeof(RGBQUAD))) {
                    read = false;
                }
            }
            if (read && (fileHeader.bfOffBits == 0 || file->Seek(start + fileHeader.bfOffBits)))
                dib = memory;
        }
    }
    return dib;
}

// 0x81a7b0
void GetDibRowLayout(const BITMAPINFOHEADER *dib, int *rowBytes, int *height, int *direction)
{
    *rowBytes = (dib->biWidth + 3) & ~3;
    *height = dib->biHeight;
    if (*height < 0) {
        *height = -*height;
        *direction = 1;
    } else {
        *direction = -1;
    }
}

// 0x81a7f0
HPALETTE LoadPaletteFile(const char *fileName, StoragePoint storagePoint, int resourceId, int systemPalette)
{
    ResourceHandle resourceHandle;
    HPALETTE palette = NULL;
    if (fileName != NULL && *fileName != 0 && resourceId == -1)
        static_cast<void>(static_cast<bool>(gResourceManager.LoadFile(&resourceHandle, String(fileName), storagePoint)));
    if ((resourceHandle.m_resource.get() == NULL || resourceHandle.m_resource->GetData() == NULL) && resourceId != 0)
        static_cast<void>(static_cast<bool>(gResourceManager.LoadResource(&resourceHandle, 'bina', resourceId)));
    if (resourceHandle.m_resource.get() != NULL && resourceHandle.m_resource->GetData() != NULL) {
        // A copy of the file to cut into words.
        char *text = new char[resourceHandle.m_resource->GetDataSize()];
        copyBytes(text, (const char *)resourceHandle.m_resource->GetData(), resourceHandle.m_resource->GetDataSize());
        char separators[] = " \n";
        char *word;
        if (strtok(text, separators) != NULL && strtok(NULL, separators) != NULL
            && (word = strtok(NULL, separators)) != NULL) {
            int count = atoi(word);
            LOGPALETTE *logPalette = (LOGPALETTE *)malloc(count * sizeof(PALETTEENTRY) + sizeof(LOGPALETTE));
            if (logPalette != NULL) {
                logPalette->palNumEntries = (WORD)count;
                logPalette->palVersion = 0x300;
                BOOL complete = FALSE;
                for (int i = 0; i < count; i++) {
                    if ((word = strtok(NULL, separators)) == NULL)
                        break;
                    logPalette->palPalEntry[i].peRed = (BYTE)atoi(word);
                    if ((word = strtok(NULL, separators)) == NULL)
                        break;
                    logPalette->palPalEntry[i].peGreen = (BYTE)atoi(word);
                    if ((word = strtok(NULL, separators)) == NULL)
                        break;
                    logPalette->palPalEntry[i].peBlue = (BYTE)atoi(word);
                    logPalette->palPalEntry[i].peFlags = 0;
                    if (i == count - 1)
                        complete = TRUE;
                }
                if (complete) {
                    if (count == 256) {
                        if (systemPalette) {
                            for (int i = 0; s_systemColours[i].index >= 0; i++) {
                                PALETTEENTRY &entry = logPalette->palPalEntry[s_systemColours[i].index];
                                entry.peRed = s_systemColours[i].red;
                                entry.peGreen = s_systemColours[i].green;
                                entry.peBlue = s_systemColours[i].blue;
                                entry.peFlags = 0;
                            }
                        } else {
                            logPalette->palPalEntry[0].peRed = 0;
                            logPalette->palPalEntry[0].peGreen = 0;
                            logPalette->palPalEntry[0].peBlue = 0;
                            logPalette->palPalEntry[0].peFlags = 0;
                            logPalette->palPalEntry[255].peRed = 0xff;
                            logPalette->palPalEntry[255].peGreen = 0xff;
                            logPalette->palPalEntry[255].peBlue = 0xff;
                        }
                    }
                    palette = CreatePalette(logPalette);
                    if (systemPalette && g_game->draw_system->m_screenMode == 1)
                        FitPaletteToSystem(palette);
                }
                free(logPalette);
            }
        }
        delete[] text;
    }
    return palette;
}

// 0x81aba0
static void xlatClut4(unsigned char *bits, unsigned int size, const unsigned char *xlat)
{
    for (unsigned int i = 0; i < size; i++, bits++)
        *bits = (unsigned char)(xlat[*bits >> 4] << 4 | xlat[*bits & 0x0f]);
}

// 0x81abe0
static void xlatClut8(unsigned char *bits, unsigned int size, const unsigned char *xlat)
{
    for (unsigned int i = 0; i < size; i++, bits++)
        *bits = xlat[*bits];
}

// 0x81ac10
// The size is not read: the runs end the walk (an escape of 1).
static void xlatRle8(unsigned char *bits, unsigned int size, const unsigned char *xlat)
{
    unsigned char *run = bits;
    for (;;) {
        unsigned char count = *run++;
        unsigned char value = *run;
        if (count == 0) {
            run++;
            switch (value) {
            case 1:
                return;
            case 0:
                break;
            case 2:
                run++;
                run++;
                break;
            default:
                count = value;
                for (value = 0; value < count; value++, run++)
                    *run = xlat[*run];
                if (count & 1)
                    run++;
                break;
            }
        } else {
            *run++ = xlat[value];
        }
    }
}

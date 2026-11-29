// mapsize.cpp: see mapsize.h.

#include "mapsize.h"

// 0x7d4280
// 0.976 (the large-map flag is an int, as the
// executable's 32-bit test reads it): the executable returns the -1 left in
// its result register where this build copies it once more at the end;
// layout only (two attempts: an early return, a default case).
int getMapSizeTiles(int size, int mapType)
{
    int large = mapType == 10 || mapType == 19 || mapType == 21 || mapType == 23 || mapType == 16;
    int tiles = -1;
    if (size == 6 && mapType == 27)
        tiles = 450;
    if (large) {
        if (size == 5)
            return 255;
        if (size == 6)
            return 480;
    }
    if (tiles == -1) {
        switch (size) {
        case 0:
            return 120;
        case 1:
            return 144;
        case 2:
            return 168;
        case 3:
            return 200;
        case 4:
            return 220;
        case 5:
            return 240;
        case 6:
            return 480;
        }
    }
    return tiles;
}

// 0x7d4340
int getMapSizeText(int size)
{
    if (size == 6)
        return 0x2209;
    return size + 0x21fc;
}

// 0x7d4540
LocalizedString getMapSizeName(int size)
{
    return LocalizedString(size + 0x2973);
}

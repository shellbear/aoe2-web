// mapsize.h: the sizes of the maps: a size's width in tiles, and its name
// ("Tiny (2 player)" to "Giant"): the text of the number 0x2973 and the size.
//
// Original path and name: not known; mapsize.cpp is provisional. The
// functions lie behind main.cpp's code (0x7d4280, 0x7d4540), among the small files
// directly under the source tree that run to scrollspeedscale.cpp
// (0x7d4920); the bounds of its unit are not settled.

#pragma once

#include "engine/reflect/pending.h"

// The width (and height) in tiles of a map of a size (0 tiny to 6) and type:
// 120, 144, 168, 200, 220, 240 and 480; 255 and 480 for the two largest of
// the types 10, 16, 19, 21 and 23, and 450 for the largest of type 27. -1
// for another size.
int getMapSizeTiles(int size, int mapType);     // 0x7d4280

// The name of a map size, as a text of a number (returned in memory).
// 0x7d4340: the number of a map size's text for the random map scripts
// (the size's own name to define: 8700 on, 8713 for the giant size 6).
int getMapSizeText(int size);
LocalizedString getMapSizeName(int size);       // 0x7d4540

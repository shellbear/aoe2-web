// colortable.h: a player's colour table (RGE_Color_Table, by RTTI): the
// colours the data file gives each of the players' colours, and for the
// table number 10 the shadows' table of the palette.
//
// Original path: not known; colortable.cpp is provisional. The class name
// is from RTTI; the members are named after the data file's fields as the
// Definitive Edition's tools know them (PlayerColorBase, UnitOutlineColor,
// ...). The data file holds nine ints for each, read in the order of the
// constructor below: the id, the seven colours, then the statistics' text's
// colour (+0xc).

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/result.h"

class Stream;

// 0x3c bytes. The deleting destructor (0x56b080) is the compiler's.
class RGE_Color_Table : public RefCounted {
public:
    // 0x56ab80: reads the table from the data file; the first failure goes
    // to `result` and ends the reading.
    RGE_Color_Table(Result *result, Stream *stream);
    ~RGE_Color_Table() override;    // 0x56b010

    int m_id;                       // +0x8
    int m_statisticsText;           // +0xc, the last of the nine read
    unsigned char *m_shadows;       // +0x10, 256 bytes for the table 10 (shadow.col), else NULL
    int m_playerColorBase;          // +0x14
    int m_unitOutlineColor;         // +0x18
    int m_unitSelectionColor1;      // +0x1c
    int m_unitSelectionColor2;      // +0x20
    int m_minimapColor;             // +0x24
    int m_minimapColor2;            // +0x28
    int m_minimapColor3;            // +0x2c
    int unk_0x30;                   // +0x30
    int unk_0x34;                   // +0x34
    int unk_0x38;                   // +0x38
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Color_Table, m_shadows) == 0x10, "");
static_assert(offsetof(RGE_Color_Table, m_minimapColor3) == 0x2c, "");
static_assert(sizeof(RGE_Color_Table) == 0x3c, "");
#endif

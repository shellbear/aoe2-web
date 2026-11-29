// alignment.h: how a text or a panel is placed in its frame.
//
// Original path: not known; engine/ui/alignment.h is provisional. The names
// of the types are from RTTI (ReflectEnum<ui::Alignment::Horizontal>, ...);
// whether Alignment is a namespace or a class is not known. The names of the
// values are the texts the reflection registers for them
// (engine/ui/alignment.cpp).

#pragma once

#include "engine/reflect/pending.h"

namespace ui {
namespace Alignment {

enum class Horizontal {
    Left = 0,
    Center = 1,
    Right = 2,
};

enum class Vertical {
    Top = 0,
    Center = 1,
    Bottom = 2,
};

// The rectangle of a picture of a size drawn in an area: at its own size
// (scaling 0), as large as fits with its proportions kept (1), the area's
// size (3), or none (2 and others); placed by the alignments.
Rect fitImage(const Position &imageSize, const Rect &area, int scaling, Horizontal horizontal,
              Vertical vertical);                                                       // 0x498550
// The rectangle of a size placed in an area by the alignments (an alignment
// of another value leaves that coordinate 0).
Rect place(const Position &size, const Rect &area, Horizontal horizontal, Vertical vertical);   // 0x498620

} // namespace Alignment
} // namespace ui

// Registers the two enumerations with the reflection (0x497e40).
void registerAlignment();

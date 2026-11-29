// rect.cpp: the functions of ui::Rect that are not inline (its class is
// declared in engine/reflect/pending.h until its header is written).
//
// Original path: not known; engine/ui/rect.cpp is provisional. The unit runs
// from 0x49fd90 to 0x49fec0, among the drawables' files of engine/ui, which
// lie in the order of their names: ProgressBarDrawable's file ends in front
// of it (0x49fcf0), RectBorder's starts behind it (its constructor,
// 0x49fec0). The names of the two functions are ours, in that order.

#include "engine/reflect/pending.h"

#include "engine/render/drawarea.h"

// 0x49fd90
// Each side is kept between the first and the last pixel of the bounds.
// (tools/compare.py: same 0.81; the executable copies each side and bound
// into a slot of its own for the Clamp it passes them to, in another order
// of slots than this compiler: the same calls and results.)
ui::Rect ui::Rect::clip(const Rect &bounds) const
{
    ui::Position low(bounds.x, bounds.y);
    ui::Position high(bounds.x + bounds.width - 1, bounds.y + bounds.height - 1);
    ui::Position topLeft(x, y);
    ui::Position bottomRight(x + width, y + height);
    Rect result;
    result.x = Clamp(topLeft.x, low.x, high.x);
    result.y = Clamp(topLeft.y, low.y, high.y);
    result.width = Clamp(bottomRight.x, low.x, high.x) - result.x;
    result.height = Clamp(bottomRight.y, low.y, high.y) - result.y;
    return result;
}

// 0x49fe60
ui::Position ui::Rect::constrain(const Position &point) const
{
    Position result = point;
    if (result.x < x)
        result.x = x;
    else if (result.x > x + width - 1)
        result.x = x + width - 1;
    if (result.y < y)
        result.y = y;
    else if (result.y > y + height - 1)
        result.y = y + height - 1;
    return result;
}

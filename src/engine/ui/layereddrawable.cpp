// layereddrawable.cpp: drawables drawn one over the other
// (layereddrawable.h).
//
// Original path: not known; engine/ui/layereddrawable.cpp is provisional.
// Among the drawables' files of engine/ui, it runs from 0x49f300 to
// 0x49f6d0: the image factories' manager (engine/ui/imagefactory.cpp) lies
// in front, AbsolutePositionDrawable's file behind (its constructor,
// 0x49f6d0, then its deleting destructor and Draw). Its functions lie in the
// order of their decorated names: the instance of std::vector's
// _Emplace_reallocate that AddDrawable needs (0x49f300, `??$`), the
// constructor, the deleting destructor (0x49f540, the compiler's),
// AddDrawable and Draw.
//
// In the unit but not written here, as the compiler writes them: 0x49f300
// and 0x49f540.

#include "engine/ui/layereddrawable.h"

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/ui/drawcontext.h"
#include "keptoutofline.h"

// 0x49f4b0
ui::LayeredDrawable::LayeredDrawable(std::vector<ref_ptr<Drawable> > drawables) : m_drawables(drawables)
{
}

// 0x49f540 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ui::LayeredDrawable::~LayeredDrawable);

// 0x49f5b0
void ui::LayeredDrawable::AddDrawable(Drawable *drawable)
{
    m_drawables.push_back(drawable);
}

// 0x49f640
// Each drawable is held while it draws.
void ui::LayeredDrawable::Draw(DrawContext *context, const Rect &area)
{
    for (ref_ptr<Drawable> drawable : m_drawables)
        drawable.pointer->Draw(context, area);
}

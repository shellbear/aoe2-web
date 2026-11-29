// picturepanel.h: a panel that shows a picture (PicturePanel, by RTTI): a
// shape of a file or of a resource, optionally animated through its frames,
// over a background (a shape or a colour).
//
// Original path: the draw locks its area under the name
// "PicturePanel.h::draw", so the class is PicturePanel.h's; the file here
// follows the tree's lower case. Its functions lie from 0x486040 to 0x486840
// (EditPanel's start there), behind the panels' positions (0x4855e0). The
// names of the members and of the functions but the slots' are ours.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/reflect/pending.h"
#include "engine/ui/panel.h"
#include "dibpicture.h"

class ResourceName;
class TDrawArea;
class TShape;

namespace ui {
class DrawContext;
}

// Not reconstructed yet.

// The picture a picture panel can show besides a shape: DibPicture
// (dibpicture.h).

// The third kind of picture (+0x274): a sprite (RGE_Sprite, engine/render/
// sprite.h), drawn at its first facet.
class RGE_Sprite;

class PicturePanel : public Panel {
public:
    // A picture panel in its parent at a rectangle, showing the shape of a
    // name (".slp" is put on it) or of a resource in the storage point SLP;
    // with `fitToPicture`, the panel takes the picture's size. The draw area
    // is not used.
    PicturePanel(TDrawArea *renderArea, Panel *parent, const ui::Rect &rect, const char *name, int resourceId,
                 int fitToPicture);                                             // 0x486040
    // A picture panel in its parent at a rectangle, showing a resource.
    PicturePanel(Panel *parent, const ui::Rect &rect, const ResourceName &name); // 0x485fd0
    // Lets the picture go. Slot 0 (0x4862e0 deleting).
    ~PicturePanel();                                                            // 0x486280

    void draw() override;                                                       // slot 15, 0x486310
    // Moves an animation on a frame when its time has come.
    int handle_update() override;                                               // slot 17, 0x486570

    // Lets the picture go: deletes it when the panel owns it.
    void releasePicture();                                                      // 0x486500
    // Loads the shape of the name or of the resource; 0 when there is none.
    int loadPicture();                                                         // 0x4865d0
    // Shows the frames from `first` to `last`, one every `frameTime`
    // milliseconds.
    void setAnimation(int first, int last, unsigned int frameTime);             // 0x4866f0
    // A shape drawn behind the picture (its frame 0, at the area's corner).
    void setBackground(TShape *background);                                     // 0x486740
    // The kind of background (0 a shape, 1 a colour) and its colour.
    void setBackgroundKind(char kind, unsigned char color);                     // 0x486750
    // Shows a frame of the shape; a panel that fits its picture takes the
    // frame's size.
    void setFrame(int frame);                                                   // 0x486770
    // Shows a shape the panel does not own.
    void setShape(TShape *shape, int resourceId);                               // 0x486800

    char m_name[0x104];                             // +0x130
    int m_resourceId;                               // +0x234, -1 for none
    int m_fitToPicture;                             // +0x238
    int m_ownsPicture;                              // +0x23c
    int m_pictureKind;                              // +0x240, 0 m_picture, 1 m_shape, 2 m_sprite
    DibPicture *m_picture;                         // +0x244
    TShape *m_shape;                                // +0x248
    int m_frame;                                    // +0x24c
    int m_animating;                                // +0x250
    int m_firstFrame;                               // +0x254
    int m_lastFrame;                                // +0x258
    unsigned int m_frameTime;                       // +0x25c, in milliseconds
    DWORD m_lastFrameTime;                          // +0x260
    int m_offsetX;                                  // +0x264
    int m_offsetY;                                  // +0x268
    TShape *m_background;                           // +0x26c
    char m_backgroundKind;                          // +0x270
    unsigned char m_backgroundColor;                // +0x271
    RGE_Sprite *m_sprite;                          // +0x274
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PicturePanel, m_name) == 0x130, "");
static_assert(offsetof(PicturePanel, m_resourceId) == 0x234, "");
static_assert(offsetof(PicturePanel, m_shape) == 0x248, "");
static_assert(offsetof(PicturePanel, m_background) == 0x26c, "");
static_assert(offsetof(PicturePanel, m_sprite) == 0x274, "");
static_assert(sizeof(PicturePanel) == 0x278, "");
#endif

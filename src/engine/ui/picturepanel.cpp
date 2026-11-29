// picturepanel.cpp: see picturepanel.h.
//
// Written here: the constructor and the destructor, the draw and the update
// (slots 15 and 17), the loading and the release of the picture, and the
// setters from 0x4866f0 to 0x486800. The deleting destructor (0x4862e0) is
// the compiler's. Not written: 0x485f20 to 0x485fd0 in front, which are not
// identified. 0x485fb0 is CopyText<260> (ucs2utf8.h), the copy of the name,
// written below.

#include "engine/ui/picturepanel.h"

#include <string.h>

#include <windows.h>

#include "engine/core/timesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/render/sprite.h"
#include "engine/resource/resourcename.h"
#include "engine/strings/strings.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "ucs2utf8.h"

// 0x485fb0
template
void CopyText<260>(char (&buffer)[260], const char *text);

// 0x485fd0
PicturePanel::PicturePanel(Panel *parent, const ui::Rect &rect, const ResourceName &name)
    : PicturePanel(parent->get_render_area(), parent, rect, name.m_filePath.m_fileName.cString(), name.m_resourceId, 0)
{
}

// 0x486040
// The name is copied by CopyText<260> (0x485fb0), which cuts a long one.
// 0.89: the temporary position's frame slots (8 bytes apart), layout only.
PicturePanel::PicturePanel(TDrawArea *renderArea, Panel *parent, const ui::Rect &rect, const char *name,
                           int resourceId, int fitToPicture)
    : Panel(parent, PanelPosition(rect)), m_resourceId(-1), m_ownsPicture(0), m_pictureKind(0), m_picture(NULL),
      m_shape(NULL), m_frame(0), m_animating(0), m_firstFrame(0), m_lastFrame(0), m_frameTime(0),
      m_lastFrameTime(0), m_offsetX(0), m_offsetY(0), m_background(NULL), m_backgroundKind(0),
      m_backgroundColor(0), m_sprite(NULL)
{
    m_handleMouseInput = 0;
    m_name[0] = '\0';
    if (name == NULL) {
        m_name[0] = '\0';
    } else {
        CopyText(m_name, name);
        m_name[strlen(name)] = '\0';
    }
    m_resourceId = resourceId;
    m_fitToPicture = fitToPicture;
    if (loadPicture() && m_fitToPicture) {
        ui::Position size;
        if (m_pictureKind == 0) {
            size = ui::Position(m_picture->m_width, m_picture->m_height);
        } else {
            POINT frameSize = m_shape->GetSize(0);
            size = ui::Position(frameSize.x, frameSize.y);
        }
        set_size(size);
    }
}

// 0x486280, 0x4862e0 (deleting)
PicturePanel::~PicturePanel()
{
    releasePicture();
}

// 0x486310
void PicturePanel::draw()
{
    if (m_renderArea->Lock("PicturePanel.h::draw") == NULL)
        return;
    if (m_backgroundKind == 0) {
        if (m_background != NULL) {
            ShapeDrawOptions options;
            m_background->shape_draw(m_renderArea, 0, 0, 0, NULL, &options);
        }
    } else if (m_backgroundKind == 1) {
        m_renderArea->FillRect(m_rect.x, m_rect.y, m_rect.width - 1 + m_rect.x, m_rect.height - 1 + m_rect.y,
                               m_backgroundColor);
    }
    if (m_pictureKind == 0) {
        if (m_picture != NULL) {
            ui::DrawContext context(m_renderArea);
            m_picture->draw(&context, m_offsetX + m_rect.x, m_offsetY + m_rect.y, NULL, 0, 0);
        }
    } else if (m_pictureKind == 1) {
        if (m_shape != NULL) {
            m_shape->GetSize(m_frame);
            ShapeDrawOptions options;
            m_shape->shape_draw(m_renderArea, m_offsetX + m_rect.x, m_offsetY + m_rect.y, m_frame, NULL, &options);
        }
    } else if (m_pictureKind == 2 && m_sprite != NULL) {
        int x = m_rect.x + m_offsetX;
        int y = m_offsetY + m_rect.y;
        m_sprite->draw(0, m_frame, x, y, x, y, NULL, m_renderArea, 0, -1);
    }
    m_renderArea->Unlock("PicturePanel.h::draw");
}

// 0x486500
void PicturePanel::releasePicture()
{
    if (DibPicture *picture = m_picture) {
        if (m_ownsPicture)
            delete picture;
        m_picture = NULL;
    }
    if (m_shape != NULL) {
        if (m_ownsPicture)
            delete m_shape;
        m_shape = NULL;
    }
    m_ownsPicture = 0;
}

// 0x486570
// The clock is TimeSystem::GetMilliseconds (0x4706d0). Exact
// with the time stored once after the two arms; written in each arm with
// its own return, this build's optimizer hoists the store above the test.
int PicturePanel::handle_update()
{
    if (m_animating) {
        DWORD now = TimeSystem::GetMilliseconds();
        if (now - m_lastFrameTime >= m_frameTime) {
            if (m_frame == m_lastFrame)
                m_frame = 0;
            else
                m_frame++;
            m_lastFrameTime = now;
        }
    }
    return Panel::handle_update();
}

// 0x4865d0
int PicturePanel::loadPicture()
{
    releasePicture();
    String name(m_name);
    if (name.Length() != 0)
        SetExtension(name, ".slp");
    if (((name.Length() != 0) & TShape::s_loadFiles) == 0)
        name.Clear(false);
    if (name.Length() == 0 && m_resourceId == -1)
        return 0;
    m_shape = TShape::Load(name.cString(), m_resourceId, StoragePoint::SLP);
    if (m_shape == NULL)
        return 0;
    m_pictureKind = 1;
    m_ownsPicture = 1;
    return 1;
}

// 0x4866f0
// The clock is TimeSystem::GetMilliseconds (0x4706d0).
void PicturePanel::setAnimation(int first, int last, unsigned int frameTime)
{
    m_lastFrame = last;
    m_animating = 1;
    m_firstFrame = first;
    m_frameTime = frameTime;
    m_frame = first;
    m_lastFrameTime = TimeSystem::GetMilliseconds();
}

// 0x486740
void PicturePanel::setBackground(TShape *background)
{
    m_background = background;
}

// 0x486750
void PicturePanel::setBackgroundKind(char kind, unsigned char color)
{
    m_backgroundKind = kind;
    m_backgroundColor = color;
}

// 0x486770
void PicturePanel::setFrame(int frame)
{
    m_frame = frame;
    if (m_fitToPicture && m_pictureKind == 1 && m_shape != NULL) {
        int width;
        int height;
        m_shape->shape_bounds(frame, &width, &height);
        set_fixed_position(ui::Rect(m_rect.x, m_rect.y, width, height));
    }
}

// 0x486800
void PicturePanel::setShape(TShape *shape, int resourceId)
{
    releasePicture();
    m_shape = shape;
    m_pictureKind = 1;
    m_resourceId = resourceId;
    m_ownsPicture = 0;
}

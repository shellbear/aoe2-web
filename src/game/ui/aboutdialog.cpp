// aboutdialog.cpp: the about dialog (aboutdialog.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x69cfb0 to about 0x69dae0, behind world.cpp: the constructor
// (0x69cfb0), the deleting destructor (0x69d930), the members of its two
// lambdas' std::functions (0x69d9e0 to 0x69da40) and the credits button's
// lambda (0x69da50).
//
// Not written here, as the compiler writes them: 0x69d9e0 to 0x69da40. The
// OK button's lambda is folded with the in-game menu's cancel's (0x662fa0).

#include "game/ui/aboutdialog.h"

#include <string.h>

#include <functional>

#include "engine/core/strformat.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/picturepanel.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/dlc/gameversionmanager.h"
#include "game/ui/creditsscreen.h"
#include "keptoutofline.h"

// The years of the two copyrights (0xaad400 "1997-2016" and 0xaad404
// "1995-2013", Decomp/Data.cpp).
extern const char *g_microsoftCopyrightYears;
extern const char *g_ensembleCopyrightYears;

// The formatting into a buffer the executable expands, with a size of 0x1000
// whatever the buffer's (as game/ui/gamescreen.cpp's).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// 0x69cfb0, 0x69da50 (lambda)
// The texts in white on the interface's black: the title, the version, a
// first text with its copyright under a small circle picture, a second
// with its copyright and a third; the two makers' logos as buttons that do
// nothing; the credits button (focused) and OK (Escape), each closing the
// dialog, the credits then shown.
AboutDialog::AboutDialog(Panel *parent)
    : DialogPanel("About Dialog", parent, ui::Position(0x244, 0x20a)), m_firstLogoShape(), m_secondLogoShape(),
      m_pause(1, 0)
{
    char text[0x1000];
    m_title = NULL;
    m_version = NULL;
    m_firstText = NULL;
    m_firstCopyright = NULL;
    m_secondText = NULL;
    m_secondCopyright = NULL;
    m_thirdText = NULL;
    m_creditsButton = NULL;
    m_okButton = NULL;
    m_circle = NULL;
    m_firstLogo = NULL;
    m_secondLogo = NULL;
    unk_0x264 = NULL;
    unk_0x268 = NULL;
    setup(static_cast<StyledPanel *>(parent)->get_popup_info_name(),
          static_cast<StyledPanel *>(parent)->get_popup_info_id());
    int notMainMenu = strcmp(parent->m_name.cString(), "Main Menu");
    create_text(this, &m_title, 0x2419, 0x9e, 0x1a, 0x117, 0x32, 4, false, false, false);
    String version(g_gameVersionManager->getVersionText());
    create_text(this, &m_version, version.cString(), 0x9e, 0x4c, 0x117, 0x14, 0xb, false, false, false);
    if (notMainMenu == 0) {
        m_firstLogoShape = TShape::Load("mslogo1.slp", 0xcfd0, (StoragePoint)0x12);
        m_secondLogoShape = TShape::Load("eslogo1.slp", 0xcfd2, (StoragePoint)0x12);
    } else {
        m_firstLogoShape = TShape::Load("mslogo2.slp", 0xcfd1, (StoragePoint)0x12);
        m_secondLogoShape = TShape::Load("eslogo2.slp", 0xcfd3, (StoragePoint)0x12);
    }
    m_firstLogo = create_button(this, "", NULL, 0xf, 0xe, 0x7f, 0x5c, 0, 0, 0);
    m_firstLogo->set_picture(m_firstLogoShape.pointer, 0, 1);
    m_firstLogo->m_handleMouseInput = 0;
    m_firstLogo->m_drawType = 1;
    m_secondLogo = create_button(this, "", NULL, 0x1b6, 0xe, 0x7f, 0x5c, 0, 0, 0);
    m_secondLogo->set_picture(m_secondLogoShape.pointer, 0, 1);
    m_secondLogo->m_handleMouseInput = 0;
    m_secondLogo->m_drawType = 1;
    create_text(this, &m_firstText, 0x241b, 0x14, 0x73, 0x21c, 0x14, 0xa, false, false, false);
    ui::Rect textRect = static_cast<TextPanel *>(m_firstText)->get_text_rect();
    m_circle = new PicturePanel(m_renderArea, this, ui::Rect(textRect.x - m_rect.x + 0x1e, 0x77, 0xc, 0xc),
                                notMainMenu == 0 ? "circlepx" : "circlep", notMainMenu == 0 ? 0xcfda : 0xc4e0, 0);
    m_circle->setBackgroundKind(2, 0);
    formatText(text, get_text(0x241c), g_microsoftCopyrightYears);
    create_text(this, &m_firstCopyright, text, m_circle->m_rect.width - m_rect.x + m_circle->m_rect.x, 0x73, 0x21c,
                0x14, 0xa, false, false, false);
    create_text(this, &m_secondText, 0x241d, 0x14, 0x87, 0x21c, 0x28, 0xa, false, false, false);
    formatText(text, get_text(0x2423), g_ensembleCopyrightYears);
    create_text(this, &m_secondCopyright, text, 0x14, 0xb9, 0x21c, 0x64, 0xa, false, false, true);
    get_string(0x241f, text, 0x1000);
    create_text(this, &m_thirdText, text, 0x14, 0x11d, 0x21c, 0xdc, 0xa, false, false, true);
    static_cast<TextPanel *>(m_title)->set_colors(ui::Color(0xffffff, false), ColorPreset::Get(ColorPreset::Black));
    static_cast<TextPanel *>(m_version)->set_colors(ui::Color(0xffffff, false), ColorPreset::Get(ColorPreset::Black));
    static_cast<TextPanel *>(m_firstText)->set_colors(ui::Color(0xffffff, false), ColorPreset::Get(ColorPreset::Black));
    if (m_firstCopyright != NULL)
        static_cast<TextPanel *>(m_firstCopyright)
            ->set_colors(ui::Color(0xffffff, false), ColorPreset::Get(ColorPreset::Black));
    static_cast<TextPanel *>(m_secondText)->set_colors(ui::Color(0xffffff, false), ColorPreset::Get(ColorPreset::Black));
    static_cast<TextPanel *>(m_secondCopyright)
        ->set_colors(ui::Color(0xffffff, false), ColorPreset::Get(ColorPreset::Black));
    static_cast<TextPanel *>(m_thirdText)->set_colors(ui::Color(0xffffff, false), ColorPreset::Get(ColorPreset::Black));
    m_creditsButton = create_button(this, 0x2420, 0, 0x5a, 0x1e0, 0xaa, 0x1e, 0, 0, 0, std::function<void()>());
    m_creditsButton->set_on_click([this] {
        delete this;
        g_screenStack->push(new CreditsScreen());
    });
    m_okButton = create_button(this, 0x2421, 0, 0x140, 0x1e0, 0xaa, 0x1e, 0, 0, 0, std::function<void()>());
    m_okButton->m_hotKey = 0x1b;
    m_okButton->m_hotKeyShift = 0;
    m_okButton->m_hotKeyControl = 0;
    m_okButton->m_hotKeyAlt = 0;
    m_okButton->set_on_click([this] { delete this; });
    Panel *order[] = {m_creditsButton, m_okButton};
    set_tab_order(order, 2);
    set_focus_child(m_creditsButton);
}

// 0x69d930 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(AboutDialog::~AboutDialog);

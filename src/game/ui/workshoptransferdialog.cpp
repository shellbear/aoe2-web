// workshoptransferdialog.cpp: the dialog that shows the transfers of Steam
// Workshop mods (WorkshopTransferDialog, by RTTI). Partly reconstructed: only
// its command-line options: the category "WorkshopTransferDialog", which has
// no options in this build, and the function that adds it, which
// Engine::create calls fifth.
//
// Original path: not known; game/ui/workshoptransferdialog.cpp is
// provisional, after the class. The file starts at 0x720630, after
// Time_Line_Panel's code, with two instances of the log's template
// (0x720630 and 0x720740, which format and write to a channel); then come the
// dialog's constructor (0x720900, which stores its virtual table), destructor
// (0x720aa0), deleting destructor (0x720ca0), its lambdas' std::function
// members (0x720cd0 to 0x720d10) and its methods. Where it ends is not
// settled: the code to 0x727810 uses the workshop's texts (MMUPLOAD_...,
// MODMGR_...) and 0x723470 this file's "_extractedfiles"; game/baseworld.cpp
// begins at 0x729280. Its static initialisers are 461 (the category,
// 0x423f70) and 462 (0x424030, "_extractedfiles" at 0xaae3dc, used by
// 0x721a30 and 0x723470), whose name must sort after s_commandLineOptions;
// 458 to 460 in front belong to other files (their texts are used from
// 0x6ff289 and 0x7044f0). Its data here is 0xaf427c to 0xaf42b8.
//
// The adder (0x7227c0) lies right after the override of Panel's slot 17
// (0x7227b0, which goes on to StyledPanel's) and before 0x7227e0 and the
// override of slot 46 (0x722e80). In Panel's own file slot 17 sorts after
// slot 15, draw, and thirteen more of its methods (game/ui/gamescreen.cpp),
// so a name starting "add" cannot sort there. The name here is ours, the one
// game/baseworld.cpp's order allows.
//
// Written besides: the four instances of the log's templates at the start.
// Not reconstructed: everything else in the file.

#include "game/ui/workshoptransferdialog.h"

#include "engine/core/commandline.h"
#include "engine/core/log.h"
#include "engine/strings/strings.h"

// 0x423f70 (static initialiser 461)
// The dialog's category (0xaf427c). It has no options in this build.
static CommandLineCategory s_commandLineOptions("WorkshopTransferDialog");   // 0xaf427c

// 0x424030 (static initialiser 462)
// The folder a mod's files are extracted to (0xaae3dc), read by 0x721a30 and
// 0x723470.
static String s_extractedFilesFolder("_extractedfiles");

// engine/core/log.h's log templates, for the two lists of arguments the
// dialog's log calls pass (a number and a text), at the start of the file.

// 0x720630
template
void Loggg::Channel::log<int, const char *>(const wchar_t *file, int line, bool newLine, const char *format,
                                            const int &, const char *const &);

// 0x720710
template
void Loggg::log<int, const char *>(const wchar_t *file, int line, const char *channel, bool newLine,
                                   const char *format, const int &, const char *const &);

// 0x720740
template
void Loggg::Channel::log<unsigned int, const char *>(const wchar_t *file, int line, bool newLine,
                                                     const char *format, const unsigned int &,
                                                     const char *const &);

// 0x720820
template
void Loggg::log<unsigned int, const char *>(const wchar_t *file, int line, const char *channel, bool newLine,
                                            const char *format, const unsigned int &, const char *const &);

// 0x720ef0
// The name of a state of the dialog's transfer (the dialog's log at 0x725970
// writes it), in a String of its own that each call overwrites. Same 0.972:
// only the thread-safe static's test reads the thread's block at another
// offset (fs:[0x2c] then +0x4 in the executable): the link's TLS layout.
const String &workshopTransferStateName(int state)
{
    static String name;
    switch (state) {
    case 1:
        name = "WTM_STARTUP";
        break;
    case 2:
        name = "WTM_PUBLISH_QUERY_DONE";
        break;
    case 4:
        name = "WTM_SUBSCRIBING_TO_PUBLISHED";
        break;
    case 5:
        name = "WTM_LIVE_SUBSCRIBE";
        break;
    case 6:
        name = "WTM_PUBLISHING";
        break;
    case 7:
        name = "WTM_PUBLISHING_COMPLETE";
        break;
    case 8:
        name = "WTM_UPGRADING_MOD";
        break;
    case 9:
        name = "WTM_UPGRADING_EXTRACT_ZIP";
        break;
    case 10:
        name = "WTM_UPGRADING_REMAP_FILES";
        break;
    case 11:
        name = "WTM_ERROR_UPGRADE_FAILED";
        break;
    case 12:
        name = "WTM_ERROR_ENCOUNTERED";
        break;
    case 13:
        name = "WTM_FINISHED";
        break;
    default:
        name = "WTM_UNKNOWN";
        break;
    }
    return name;
}

// 0x7227c0
void installWorkshopTransferDialogOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

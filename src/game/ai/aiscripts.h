// aiscripts.h: the scripts a computer player can play (the table at
// 0xadaa10): the game's own, and the script files a data set has.
//
// Original path: not known; game/ai/aiscripts.h is provisional, after what
// the file does. The class name AiScript is ours (the class has no virtual
// function, so no RTTI); so are its members' and the functions' names.

#pragma once

#include <vector>

#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"

class GameDataSet;

// A script a computer player can play: the name of its file (without the
// extension), the name the player is shown, and where it comes from. 0x24
// bytes. The constructor is inline: 0x4a3a10 is the copy the static
// initialiser of the table calls, kept out of line; the list of a data set's
// scripts (0x4a3ef0) expands it. The destructor is the compiler's (0x4a3b70,
// kept out of line for the table's temporaries).
class AiScript {
public:
    // The kinds of script.
    enum Kind {
        NEW_AI = 0,         // the game's new AI ("Promisory")
        ORIGINAL_AI = 1,    // the original game's AI ("RandomGame")
        DATA_SET_FILE = 2,  // a script file of the data set
    };

    AiScript(String fileName, LocalizedString name, int kind)
        : m_fileName(static_cast<String &&>(fileName)), m_name(static_cast<LocalizedString &&>(name)), m_kind(kind)
    {
    }

    String m_fileName;          // +0x0
    LocalizedString m_name;     // +0xc
    int m_kind;                 // +0x20, a Kind
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AiScript) == 0x24, "");
static_assert(offsetof(AiScript, m_name) == 0xc, "");
static_assert(offsetof(AiScript, m_kind) == 0x20, "");
#endif

// The game's own scripts (0xadaa10): the new AI, then the original's.
extern std::vector<AiScript> g_aiScripts;

// 0x4a3ef0: the scripts a computer player can play with a data set: the
// game's own, then one for each script file (.ai) of the data set.
std::vector<AiScript> getAiScripts(const GameDataSet *dataSet);
// 0x4a43e0: the path on disk of an AI file (kind AI_PERSONALITY) by its
// name, for a game's content: looked for in the AI's storage point, then in
// the temporary files' (findDataSetFile); the path is given with the storage
// point NONE. A failure ("Failed to resolve ai file name: %s") when there is
// none, and the file is left as it is.
// The content and the file are pointers each in a class of its own, passed
// by value: both callers (the lambdas 0x519580 and 0x689070) build them in
// place on the stack.
struct DlcOptionsArgument {
    DlcOptionsArgument(const class DlcOptions *dlcOptions) : pointer(dlcOptions) {}
    const class DlcOptions *pointer;
};
struct FilePathArgument {
    FilePathArgument(FilePath *file) : pointer(file) {}
    FilePath *pointer;
};
Result resolveAiFile(DlcOptionsArgument dlcOptions, const String &name, FilePathArgument file);
// 0x4a42d0: the file of the first of the game's own scripts (the new AI).
const String &getDefaultAiScript();
// 0x4a42e0: the name a script's file is shown under: that of the game's own
// script of the file, or the file's name itself.
LocalizedString getAiScriptName(const String &fileName);

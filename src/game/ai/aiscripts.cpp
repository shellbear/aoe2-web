// aiscripts.cpp: the scripts a computer player can play (aiscripts.h).
//
// Original path: not known (provisional). The file runs from 0x4a3570
// to 0x4a45d0: behind engine/core/rect.cpp's and in front of RGE_Action's
// (0x4a45d0). It starts with the instances of std::vector<AiScript>'s
// templates (0x4a3570 to 0x4a3eb0: the initializer-list constructor 0x4a37e0,
// the construction of an element 0x4a3960 and the reallocation 0x4a35f0
// push_back makes, the copies and the destruction of ranges), which come
// from the template; then its own functions. Its static initialisers are 164
// to 166 (0x415120, 0x4150c0, 0x414f20): the two names, then the table,
// which 0x9a3830 destroys at exit.
//
// Written here: the data, AiScript's constructor, the list of a data set's
// scripts, the default script, a script's name and the file of an AI file by
// its name (0x4a43e0).

#include "game/ai/aiscripts.h"

#include <algorithm>
#include <vector>

#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/pathutils.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "game/dlc/datasetfiles.h"
#include "game/dlc/gamedataset.h"
#include "game/settings/gameoptions.h"
#include "keptoutofline.h"

// Defined here.

// 0x415120 (static initialiser 164)
LocalizedString g_originalAiName("ORIG_AI_TAG");
// 0x4150c0 (static initialiser 165)
LocalizedString g_newAiName("NEW_AI_TAG");

// 0x414f20 (static initialiser 166)
// It calls AiScript's constructor, 0x4a3a10.
std::vector<AiScript> g_aiScripts = {
    AiScript("Promisory", g_newAiName, AiScript::NEW_AI),
    AiScript("RandomGame", g_originalAiName, AiScript::ORIGINAL_AI),
};

// AiScript's members the compiler kept out of line in front of the file's
// own functions: the copy constructor (the vector's construction of an
// element), the constructor (the table's static initialiser) and the
// destructor (the table's temporaries).

// 0x4a3960
KEPT_OUT_OF_LINE_CALLED(AiScript::AiScript);

// 0x4a3a10
KEPT_OUT_OF_LINE_CALLED(AiScript::AiScript);

// 0x4a3b70
KEPT_OUT_OF_LINE_CALLED(AiScript::~AiScript);

// 0x4a3ef0
std::vector<AiScript> getAiScripts(const GameDataSet *dataSet)
{
    std::vector<AiScript> scripts;
    for (const AiScript &script : g_aiScripts)
        scripts.push_back(script);

    std::vector<TFileInfo> files;
    findDataSetFiles(DataSetFileExtensions::AI_SCRIPT, StoragePoint::AI, dataSet, &files, static_cast<FindFlags>(0x41));
    for (unsigned int i = 0; i < files.size(); i++) {
        String fileName = GetBaseName(files[i].name);
        LocalizedString name(fileName);
        AiScript script(fileName, name, AiScript::DATA_SET_FILE);
        scripts.push_back(script);
    }
    return scripts;
}

// 0x4a42d0
const String &getDefaultAiScript()
{
    return g_aiScripts[0].m_fileName;
}

// 0x4a42e0
LocalizedString getAiScriptName(const String &fileName)
{
    std::vector<AiScript>::const_iterator script =
        std::find_if(g_aiScripts.begin(), g_aiScripts.end(),
                     [&](const AiScript &candidate) { return candidate.m_fileName == fileName; });
    if (script != g_aiScripts.end())
        return script->m_name;
    return LocalizedString(fileName);
}

// 0x4a43e0
// The executable passes the name itself (its 12 bytes) through the
// formatter's `...`, whose %s reads the first word, the text's pointer; the
// text is passed here instead, the same for the formatter (a String cannot
// go through `...` in the browser build). The only difference is the copy
// of two words more on the stack (0.965; the content and the file are
// passed in classes of their own, as both callers build them).
Result resolveAiFile(DlcOptionsArgument dlcOptions, const String &name, FilePathArgument file)
{
    const GameDataSet *dataSet = dlcOptions.pointer->m_dataSet.pointer;
    String path = findDataSetFile(name, DataSetFileExtensions::AI_PERSONALITY, StoragePoint::AI, dataSet);
    if (path.Length() == 0) {
        path = findDataSetFile(name, DataSetFileExtensions::AI_PERSONALITY, StoragePoint::TEMP_FILES, dataSet);
        if (path.Length() == 0)
            return Result(0, "", 0, "Failed to resolve ai file name: %s", name.cString());
    }
    *file.pointer = FilePath(StoragePoint::NONE, path);
    return Result();
}

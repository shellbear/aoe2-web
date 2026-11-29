// rgesound.cpp: see rgesound.h. The file follows the random map's script
// controller's (game/randommap/randommapscriptcontroller.cpp) and runs at
// least to the playing of a sound (0x604790, after 0x604750); besides the
// functions written here it holds the
// instances of std::vector<RGE_Sound_Info>'s templates and the compiler's
// functions of the two classes (0x603b40, 0x6042d0).
// After it, up to game/settings/campaignprogress.cpp (0x604b50), lies the
// ages' table's file (game/settings/agetable.cpp, 0x604a10 to 0x604b40).

#include "rgesound.h"

#include "Decomp/Placeholders.h"
#include "keptoutofline.h"
#include "engine/core/randommanager.h"
#include "engine/filesystem/filepath.h"
#include "engine/resource/resourcename.h"
#include "engine/serialize/serializestream.h"
#include "engine/serialize/streamserializer.h"
#include "engine/sound/soundmanager.h"
#include "engine/sound/staticsound.h"
#include "engine/sound/staticsoundtrigger.h"
#include "game/baseworld.h"
#include "engine/strings/strings.h"

// 0x6037d0
// SWriteWithTypeConversion<short, int> (engine/serialize/streamserializer.h;
// the exchange's writer is this template), the first instance in
// the file's span: the map's count of terrains (0x8345d0, through the
// exchange) and the master's name length (0x898dc0) call it. 0.727 (0.762
// with a named result in a copy; the shared template's form
// keeps 0x543f50 and 0x6160b0 exact): the same read of the
// value's low word and the same call; the executable keeps the short in a
// frame slot under a stack cookie and copies the result's pointer, where
// this build reuses the value's argument slot (the template is shared by
// the exchange's other instances in serializestream.h; left).
template
Result SWriteWithTypeConversion<short, int>(const char *file, int line, const char *expression, Stream *stream,
                                            const int *value);

// 0x603b40
// RGE_Sound_Info's implicit default constructor (the reading's), the copy
// the compiler kept out of line. 0.963: the name's first byte cleared last
// is missing (rgesound.h).
KEPT_OUT_OF_LINE_CALLED(RGE_Sound_Info::RGE_Sound_Info);

// 0x603ba0
// 0.785 since RGE_Sound_Info's numbers have
// initialisers (rgesound.h), which raise its constructor, 0x603b40, from
// 0.840 to 0.963; the reading's expansion of it moves a little.
// 0.69: the reads, tests and their order follow the executable's; it is
// longer by about 150 instructions: it destroys each read's temporary result
// with the shared pointer's release expanded and the lines' destructor called
// (0x431a30), and calls the item's implicit constructor out of line
// (0x603b40), where this build destroys and constructs them otherwise.
// The Result question, as measured: the release expanded with
// 0x431a30 (std::vector<std::string>::_Tidy) is Result's implicit
// destructor inlined, 0x42bab0 the same destructor called out of line
// (it calls the vector's destructor, 0x42b8b0). No source form picks one:
// the compiler's inlining budget does, call site by call site (five checks
// in a row here inline the first and call the rest), and this build's
// budget falls one or two sites off the executable's in some functions
// (RGE_Map::scenario_load, BaseWorld::saveUnitGroups). What the source
// decides is the copy: Result's copy constructor is inline and there is no
// move constructor (engine/result.h).
// The first failure stops the reading and stays in `result`. Each file's
// reading makes its item first; a failure drops that item.
RGE_Sound::RGE_Sound(Result *result, Stream *stream, bool preload)
{
    *result = SRead("", 0, "&id", stream, &m_id);
    if (result->failure)
        return;
    short playAtUpdateCount = 0;
    *result = SRead("", 0, "&play_at_update_count", stream, &playAtUpdateCount);
    if (result->failure)
        return;
    short soundNum = 0;
    *result = SRead("", 0, "&sound_num", stream, &soundNum);
    if (result->failure)
        return;
    int cacheTime = 0;
    *result = PassOn(stream->Read(&cacheTime, 4));
    if (result->failure)
        return;
    for (int i = 0; i < soundNum; i++) {
        RGE_Sound_Info soundInfo = RGE_Sound_Info();
        *result = stream->Read(soundInfo.m_fileName, 13);
        if (result->failure)
            break;
        *result = PassOn(stream->Read(&soundInfo.m_resource, 4));
        if (result->failure)
            break;
        *result = SRead("", 0, "&(soundInfo.percent)", stream, &soundInfo.m_percent);
        if (result->failure)
            break;
        *result = SRead("", 0, "&(soundInfo.player_id)", stream, &soundInfo.m_playerId);
        if (result->failure)
            break;
        *result = SRead("", 0, "&(soundInfo.culture)", stream, &soundInfo.m_culture);
        if (result->failure)
            break;
        if (preload)
            soundInfo.load();
        m_infos.push_back(static_cast<RGE_Sound_Info &&>(soundInfo));
    }
}

// 0x6042d0
// RGE_Sound_Info's implicit destructor and RGE_Sound's (0x604320), the
// copies the compiler kept out of line.
KEPT_OUT_OF_LINE_CALLED(RGE_Sound_Info::~RGE_Sound_Info);

// 0x604320, 0x604380 (deleting)
// Written out of line, empty: the implicit one makes this
// build's deleting destructor expand it (0.612), where the executable's
// calls it.
RGE_Sound::~RGE_Sound()
{
}

// 0x604590
void RGE_Sound_Info::load()
{
    String name;
    name.Assign(m_fileName, 13);
    m_sound = g_soundManager->getStaticSound(ResourceName(m_resource, FilePath(StoragePoint::NONE, name), 'wav '), 1);
}

// See rgesound.h (at 0x44a090, folded).
void RGE_Sound::stop()
{
}

// 0x604750
RGE_Sound_Info *RGE_Sound::pickInfo()
{
    int draw = g_randomManager->getRandom(3, 0, 100);
    for (std::vector<RGE_Sound_Info>::iterator it = m_infos.begin(); it != m_infos.end(); ++it) {
        draw -= it->m_percent;
        if (draw <= 0)
            return &*it;
    }
    return NULL;
}

// 0x604790
// 0.962 with the candidates' test as `size() <= 0` (lever de).
// The play mode's test `!= 2` first
// (ifflip).
// 0.947, registers and frame slots: the tests, the random draws and the
// calls are the executable's in order; it tests the new game's counter as
// unsigned (ja, as for an unsigned DAT_00af2740) and keeps the pan's factor
// in the frame across the volume's call.
void RGE_Sound::play(int playMode, int pan, int volume, short playerId, short culture)
{
    if (DAT_00af2740 != 0)
        return;
    std::vector<RGE_Sound_Info *> candidates;
    if (m_infos.size() == 0)
        return;
    for (int i = (int)m_infos.size() - 1; i >= 0; i--) {
        RGE_Sound_Info *info = &m_infos[i];
        if ((info->m_playerId == -1 || info->m_playerId == playerId) &&
            (info->m_culture == -1 || info->m_culture == culture)) {
            info->load();
            candidates.push_back(info);
        }
    }
    if (candidates.size() <= 0)
        return;
    unsigned int total = 0;
    for (std::vector<RGE_Sound_Info *>::iterator it = candidates.begin(); it != candidates.end(); ++it)
        total += (*it)->m_percent;
    if (total <= 0 || (unsigned int)g_randomManager->getRandom(3, 0, 100) > total)
        return;
    unsigned int pick = g_randomManager->getRandom(3, 0, total);
    unsigned int running = 0;
    for (std::vector<RGE_Sound_Info *>::iterator it = candidates.begin(); it != candidates.end(); ++it) {
        RGE_Sound_Info *info = *it;
        running += info->m_percent;
        if (info->m_sound.pointer->isLoaded() && pick <= running) {
            if (playMode != 2) {
                info->m_sound.pointer->cutPlayers();
            } else {
                if (info->m_sound.pointer->getPlayingCount() != 0)
                    return;
            }
            float panning = (float)pan / -10000.0f;
            info->m_sound.pointer->play(0, soundLevelToFactor(volume), panning);
            return;
        }
    }
}

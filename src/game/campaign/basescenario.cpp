// basescenario.cpp: a scenario as the game reads it (basescenario.h).
//
// Original path: not known (provisional). The unit's code lies behind the
// campaign sequence items' (AftermathSequenceItem's slot 2, 0x543ad0) and
// holds BaseScenario's destructor (0x544820) and slots 2 and 3 (at 0x545460
// and 0x5471f0). Written here: the constructor, the destructor and the
// reset (0x543fe0 to 0x544910), a player's posture (0x544850), the conquest
// flag (0x5448c0), the count of the players that play and the test of one
// (0x545000, 0x545440), the file of a player's AI rules (0x545050), slot 2
// (the load, 0x545460, with the texts' reads at 0x546d90 and 0x546f30),
// slot 3 (the save, 0x5471f0) and the texts' writes (0x548d30, 0x548e90).
// the getters of a place's AI rules' name and its player's name (0x545380,
// 0x545400). The compiler's out-of-line copies: ScenarioText's constructor
// (0x544300) and the arrays' element constructors and destructors.

#include "game/campaign/basescenario.h"

#include "engine/ui/picturepanel.h"
#include "engine/filesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "game/dlc/datasetfiles.h"
#include "game/settings/gameoptions.h"
#include "dibpicture.h"
#include "engine/filesystem/filepath.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/styledpanel.h"

#include <stdlib.h>
#include <string.h>
#include "keptoutofline.h"

extern char DAT_00ada368[100];

// A call that must succeed: its failure is the function's. The result is
// const: the executable copies it out (0x430920) rather than moving it.
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// An array read through its reader, each element in turn (mAiRulesType's
// instance, bool[16]'s, lies at 0x543d20; game/campaign/tribescenario.cpp
// has the same template).
template <class T, unsigned int N>
Result SRead(const char *file, int line, const char *expression, Stream *stream, T (*values)[N])
{
    Result result = PassOn(StreamSerializer<T[N]>::Read(stream, values));
    return result;
}

// The number of a text of the string tables, and its text in the player's
// language ("" for none) unless the number is -2 (inline: the load expands
// it for the players' names).
inline void ScenarioText::setStringId(int textId)
{
    m_textId = textId;
    if (textId != -2) {
        _itoa_s(textId, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        m_text = text != NULL ? text : "";
    }
}

// The version of the scenario's part a saved game holds (0x9c06f4).
static const float CURRENT_VERSION = 1.26f;

// 0x543bb0
// The instances of the reads' and writes' templates (engine/serialize/
// streamserializer.h) for the scenario's numbers: an int read as an int
// (the players' names' and civilizations', "& playerNameStringId").
template
Result ReadWithTypeConversion<int, int>(const char *file, int line, const char *expression, Stream *stream,
                                        int *value);

// 0x543d20
// The AI rules' types (bool[16] in the original, "& mAiRulesType").
template
Result SRead<unsigned char, 16>(const char *file, int line, const char *expression, Stream *stream,
                                unsigned char (*values)[16]);

// 0x543de0
// The version ("CURRENT_VERSION"). 0.752 (compare.py scores this
// instance itself, not SWrite<unsigned char,
// 16>): the executable writes the float from its place (as
// serializestream.h's exchange does) and keeps a flag word for its result,
// this template writes from a copy; the same bytes. A
// specialization returning through a lambda (lever cn) also drops the
// write to 0.865. An explicit specialization writing it in place
// gives 0.961 here but drops the write (0x5471f0) 0.952 -> 0.865: the
// executable's calls of the plain values' writers then no longer match.
template
Result SWrite<float>(const char *file, int line, const char *expression, Stream *stream, const float *value);

// 0x543ea0
template
Result SWrite<unsigned char, 16>(const char *file, int line, const char *expression, Stream *stream,
                                 unsigned char (*values)[16]);

// 0x543f50
// ("PlCivilization[ i ]").
template
Result SWriteWithTypeConversion<int, int>(const char *file, int line, const char *expression, Stream *stream,
                                          const int *value);

// 0x543fe0
BaseScenario::BaseScenario(const ref_ptr<const DlcOptions> &dlcOptions)
    : m_dlcOptions(dlcOptions)
{
    reset();
    m_victoryConquest = true;
}

// The compiler's out-of-line copies the constructor and its unwinding call:
// a text's constructor (for the arrays' construction) and the arrays'
// destructors.

// 0x544300
KEPT_OUT_OF_LINE_CALLED(ScenarioText::ScenarioText);

// 0x544360
KEPT_OUT_OF_LINE_CALLED(std::array<std::vector<char>, 16>::~array);

// 0x5443b0
KEPT_OUT_OF_LINE_CALLED(std::array<ScenarioText, 16>::~array);

// 0x544400
KEPT_OUT_OF_LINE_CALLED(std::array<String, 16>::~array);

// 0x544470, 0x544820 (deleting)
BaseScenario::~BaseScenario()
{
}

// 0x544850
int BaseScenario::getPlayerPosture(ScenarioPlayerIndexNoGaia index)
{
    switch (m_playerPostures[index.m_value]) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    default:
        return 0;
    }
}

// 0x5448c0
bool BaseScenario::getVictoryConquest()
{
    return m_victoryConquest;
}

// 0x544910
void BaseScenario::reset()
{
    m_description.m_textId = -2;
    m_description.m_text.Clear(false);
    m_hints.m_textId = -2;
    m_hints.m_text.Clear(false);
    m_winMessage.m_textId = -2;
    m_winMessage.m_text.Clear(false);
    m_lossMessage.m_textId = -2;
    m_lossMessage.m_text.Clear(false);
    m_historicalNotes.m_textId = -2;
    m_historicalNotes.m_text.Clear(false);
    m_scoutMessage.m_textId = -2;
    m_scoutMessage.m_text.Clear(false);
    // TODO(decomp): the loss movie's name is not emptied, as in the
    // executable.
    m_scenarioName.Clear(false);
    m_movie.Clear(false);
    m_winMovie.Clear(false);
    m_missionBitmap.Clear(false);
    {
        ScenarioText empty;
        for (int i = 0; i < 16; i++)
            m_playerCivilizations[i] = 0;
        for (int i = 0; i < 16; i++)
            m_playerPostures[i] = 0;
        for (int i = 0; i < 16; i++)
            m_playerTypes[i] = 0;
        for (int i = 0; i < 16; i++)
            m_playerStates[i] = 0;
        for (int i = 0; i < 16; i++)
            m_playerNames[i] = empty;
    }
    for (int i = 0; i < 16; i++)
        m_aiRulesTypes[i] = 1;
    for (int i = 0; i < 16; i++) {
        m_buildListFileNames[i].Clear(false);
        m_cityPlanFileNames[i].Clear(false);
        m_aiRulesFileNames[i].Clear(false);
        m_buildListFileData[i].clear();
        m_cityPlanFileData[i].clear();
        m_aiRulesFileData[i].clear();
    }
}

// 0x544b40
// The arrays' reader and writer, kept out of line for 0x543d20 and 0x543ea0.
template
Result StreamSerializer<unsigned char[16]>::Read(Stream *stream, unsigned char (*values)[16]);

// 0x544cd0
void BaseScenario::setVictoryConquest(bool value)
{
    m_victoryConquest = value;
}

// 0x544ce0
// Score 0.86: the executable loads the name's address into a register
// before pushing it; the same call.
void BaseScenario::setAiRulesFileName(ScenarioPlayerIndexNoGaia index, const String &name)
{
    m_aiRulesFileNames[index.m_value] = name;
}

// 0x544d00
void BaseScenario::setAiRulesType(ScenarioPlayerIndexNoGaia index, unsigned char type)
{
    m_aiRulesTypes[index.m_value] = type;
}

// 0x544d20
void BaseScenario::setPlayerState(ScenarioPlayerIndexNoGaia index, int state)
{
    m_playerStates[index.m_value] = state;
}

// 0x544d40
void BaseScenario::setPlayerCivilization(ScenarioPlayerIndexNoGaia index, int civilization)
{
    m_playerCivilizations[index.m_value] = civilization;
}

// 0x544d60
void BaseScenario::setPlayerType(ScenarioPlayerIndexNoGaia index, int type)
{
    m_playerTypes[index.m_value] = type;
}

// 0x544d80
template
Result StreamSerializer<unsigned char[16]>::Write(Stream *stream, unsigned char (*values)[16]);

// 0x544f10
// 0.959 (0.741 otherwise) with the sum bound to a const
// reference (lever bl: no zeroing of the new text before operator+ fills
// it) and safebuffers (lever ax: no stack cookie, as in the executable);
// the executable steps its unwind state once more between the two.
__declspec(safebuffers) void BaseScenario::setDescription(const char *text)
{
    const String &description = m_description.m_text + text;
    m_description.m_textId = -2;
    m_description.m_text = description;
}

// 0x5448d0
unsigned char BaseScenario::getAiRulesType(ScenarioPlayerIndexNoGaia index)
{
    return m_aiRulesTypes[index.m_value];
}

// 0x5448f0
int BaseScenario::getPlayerCivilization(ScenarioPlayerIndexNoGaia index)
{
    return m_playerCivilizations[index.m_value];
}

// 0x544fa0
unsigned int BaseScenario::getHumanPlayerCount()
{
    unsigned int count = 0;
    for (ScenarioPlayerIndexNoGaia i(0); i.m_value < 8; i.m_value++) {
        if (isPlayerActive(i) && getPlayerType(i) == 1)
            count++;
    }
    return count;
}

// 0x545000
ScenarioPlayerIndexNoGaia BaseScenario::getActivePlayerCount() const
{
    ScenarioPlayerIndexNoGaia count(0);
    for (unsigned int i = 0; i < 8; i++) {
        if (isPlayerActive(ScenarioPlayerIndexNoGaia(i)))
            count.m_value++;
    }
    return count;
}

// 0x545050
Result BaseScenario::getOrExtractPlayerAiRulesFileName(ScenarioPlayerIndexNoGaia index, String *file)
{
    file->Clear(false);
    String fileName(m_aiRulesFileNames[index.m_value]);
    if (fileName.Length() == 0)
        return Result();
    String baseName = GetBaseName(fileName);
    if (m_aiRulesFileData[index.m_value].size() != 0) {
        String path("%s%s.per", g_fileSystem->GetStoragePointPath(StoragePoint::TEMP_FILES), baseName.cString());
        {
            const Result checked = g_fileSystem->SaveMemoryToFile(
                m_aiRulesFileData[index.m_value].data(),
                m_aiRulesFileData[index.m_value].end() - m_aiRulesFileData[index.m_value].begin(), path.cString(),
                StoragePoint::NONE, false);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        *file = baseName;
        return Result(__FILE__, __LINE__);
    }
    String found = findDataSetFile(baseName, 1, StoragePoint::AI, m_dlcOptions.pointer->m_dataSet.pointer);
    if (found.Length() == 0)
        return Result(0, "", 0, "Scenario doesn't contain embedded ai data, and loose file cannot be found: '%s'",
                      baseName.cString());
    *file = baseName;
    return Result(__FILE__, __LINE__);
}

// 0x545380
String BaseScenario::getAiRulesFileName(unsigned int index)
{
    return m_aiRulesFileNames[index];
}

// 0x545400
const ScenarioText *BaseScenario::getPlaceName(ScenarioPlayerIndexNoGaia index)
{
    return &m_playerNames[index.m_value];
}

// 0x545420
int BaseScenario::getPlayerType(ScenarioPlayerIndexNoGaia index)
{
    return m_playerTypes[index.m_value];
}

// 0x545440
bool BaseScenario::isPlayerActive(ScenarioPlayerIndexNoGaia index) const
{
    return m_playerStates[index.m_value] != 0;
}

// 0x545460, 0x5446c0 (lambda)
// The scenario read back from a saved game, what write wrote (and the
// older versions' layouts, by the version it reads first): every entry
// reset, the version, the players' names (from 1.14) and their numbers
// (from 1.16; -1 for none), each player's state, type, civilization and
// posture (from 1.14; the players who play must come first, at most 8 of
// them), conquest (from 1.07, else on), the old timeline's counts (a
// timeline fails it), the name, the texts' numbers and texts, three texts
// of the oldest files dropped, the movies, the mission's bitmap (from
// 1.09) and picture (from 1.10), the AI files' names, then for each player
// the files' sizes and (from 1.15) contents, the rules' types (from 1.20)
// and the end's marker (from 1.03).
Result BaseScenario::load(Stream *stream)
{
    reset();
    RESULT_CHECK(SRead("", 0, "& Version", stream, &m_version));
    if (m_version > 1.13f) {
        for (unsigned int i = 0; i < 16; i++) {
            String playerName;
            RESULT_CHECK(playerName.readFixedBufferSize(256, stream, true));
            m_playerNames[i].setText(playerName);
        }
    }
    if (m_version >= 1.16f) {
        for (unsigned int i = 0; i < 16; i++) {
            int playerNameStringId;
            RESULT_CHECK((ReadWithTypeConversion<int>("", 0, "& playerNameStringId", stream, &playerNameStringId)));
            if (playerNameStringId == -1)
                playerNameStringId = -2;
            m_playerNames[i].setStringId(playerNameStringId);
        }
    }
    if (m_version > 1.13) {
        for (unsigned int i = 0; i < 16; i++) {
            RESULT_CHECK(SRead("", 0, "& mPlayerActiveArray[ i ]", stream, &m_playerStates[i]));
            // Checked after each player read, over all of them.
            bool previousActive = true;
            unsigned int numActivePlayers = 0;
            for (unsigned int j = 0; j < 16; j++) {
                int active = m_playerStates[j];
                if (active == 0)
                    previousActive = false;
                else if (!previousActive)
                    return Result(0, "", 0, "Active Scenario player's aren't contiguous starting from zero!");
                if (active != 0)
                    numActivePlayers++;
            }
            if (numActivePlayers > 8)
                return Result(0, "", 0, "This scenario contains more than 8 active players!");
            RESULT_CHECK(SRead("", 0, "& PlType[ i ]", stream, &m_playerTypes[i]));
            RESULT_CHECK((ReadWithTypeConversion<int>("", 0, "& PlCivilization[ i ]", stream, &m_playerCivilizations[i])));
            RESULT_CHECK(SRead("", 0, "& PlayerPosture[ i ]", stream, &m_playerPostures[i]));
        }
    }
    if (m_version >= 1.07)
        RESULT_CHECK(SRead("", 0, "& victory_conquest", stream, &m_victoryConquest))
    else
        m_victoryConquest = true;
    short list_num = 0;
    short avail_id = 0;
    float old_time = 0.0f;
    RESULT_CHECK(SRead("", 0, "& list_num", stream, &list_num));
    RESULT_CHECK(SRead("", 0, "& avail_id", stream, &avail_id));
    RESULT_CHECK(SRead("", 0, "& old_time", stream, &old_time));
    if (list_num > 0)
        return Result("", 0, "This scenario has unexpected timeline data");
    RESULT_CHECK(m_scenarioName.ReadShortLengthNoNullTerminator(stream));
    if (m_version >= 1.16f) {
        RESULT_CHECK(m_description.readStringId(stream));
        RESULT_CHECK(m_hints.readStringId(stream));
        RESULT_CHECK(m_winMessage.readStringId(stream));
        RESULT_CHECK(m_lossMessage.readStringId(stream));
        RESULT_CHECK(m_historicalNotes.readStringId(stream));
    }
    if (m_version >= 1.22f)
        RESULT_CHECK(m_scoutMessage.readStringId(stream));
    RESULT_CHECK(m_description.readNonLocalizedString(stream));
    if (m_version >= 1.11) {
        RESULT_CHECK(m_hints.readNonLocalizedString(stream));
        RESULT_CHECK(m_winMessage.readNonLocalizedString(stream));
        RESULT_CHECK(m_lossMessage.readNonLocalizedString(stream));
        RESULT_CHECK(m_historicalNotes.readNonLocalizedString(stream));
    }
    if (m_version >= 1.22f)
        RESULT_CHECK(m_scoutMessage.readNonLocalizedString(stream));
    if (m_version < 1.03f) {
        // Three texts the oldest files have, read and dropped.
        String text;
        RESULT_CHECK(text.ReadShortLengthNoNullTerminator(stream));
        RESULT_CHECK(text.ReadShortLengthNoNullTerminator(stream));
        RESULT_CHECK(text.ReadShortLengthNoNullTerminator(stream));
    }
    RESULT_CHECK(m_movie.ReadShortLengthNoNullTerminator(stream));
    RESULT_CHECK(m_winMovie.ReadShortLengthNoNullTerminator(stream));
    RESULT_CHECK(m_lossMovie.ReadShortLengthNoNullTerminator(stream));
    if (m_version >= 1.09)
        RESULT_CHECK(m_missionBitmap.ReadShortLengthNoNullTerminator(stream));
    if (m_version >= 1.1) {
        m_missionPicture.reset(new DibPicture());
        RESULT_CHECK(m_missionPicture->read(stream, false));
    }
    for (unsigned int i = 0; i < 16; i++)
        RESULT_CHECK(m_buildListFileNames[i].ReadShortLengthNoNullTerminator(stream));
    for (unsigned int i = 0; i < 16; i++)
        RESULT_CHECK(m_cityPlanFileNames[i].ReadShortLengthNoNullTerminator(stream));
    if (m_version >= 1.08) {
        for (unsigned int i = 0; i < 16; i++)
            RESULT_CHECK(m_aiRulesFileNames[i].ReadShortLengthNoNullTerminator(stream));
    }
    for (unsigned int i = 0; i < 16; i++) {
        int buildListFileSize = 0;
        int cityPlanFileSize = 0;
        int aiRulesFileSize = 0;
        RESULT_CHECK(SRead("", 0, "& buildListFileSize", stream, &buildListFileSize));
        RESULT_CHECK(SRead("", 0, "& cityPlanFileSize", stream, &cityPlanFileSize));
        if (m_version >= 1.08)
            RESULT_CHECK(SRead("", 0, "& aiRulesFileSize", stream, &aiRulesFileSize));
        m_buildListFileData[i].clear();
        m_cityPlanFileData[i].clear();
        m_aiRulesFileData[i].clear();
        if (m_version >= 1.15f) {
            auto readVectorData = [](Stream *pS, int numBytes, std::vector<char> *pData) -> Result {
                pData->resize(numBytes);
                if (numBytes <= 0)
                    return Result();
                RESULT_CHECK(ReadArray("", 0, "& (*pData)[ 0 ]", pS, &(*pData)[0], numBytes));
                return Result();
            };
            RESULT_CHECK(readVectorData(stream, buildListFileSize, &m_buildListFileData[i]));
            RESULT_CHECK(readVectorData(stream, cityPlanFileSize, &m_cityPlanFileData[i]));
            RESULT_CHECK(readVectorData(stream, aiRulesFileSize, &m_aiRulesFileData[i]));
        }
    }
    if (m_version >= 1.20f)
        RESULT_CHECK(SRead("", 0, "& mAiRulesType", stream, &m_aiRulesTypes))
    else
        memset(m_aiRulesTypes, 0, sizeof(m_aiRulesTypes));
    if (m_version > 1.02f) {
        int val = 0;
        RESULT_CHECK(SRead("", 0, "& val", stream, &val));
    }
    return Result();
}

// 0x546d90
// A text of its own read back (as writeNonLocalizedString writes it), kept
// only when it has a length and the text has no number.
Result ScenarioText::readNonLocalizedString(Stream *stream)
{
    String text;
    RESULT_CHECK(text.ReadShortLengthNoNullTerminator(stream));
    if (text.Length() != 0 && m_textId == -2)
        m_text = text;
    return Result();
}

// 0x546f30
// Its number read back (as writeStringId writes it; -1 becomes -2), and the
// text of the number from the string tables.
Result ScenarioText::readStringId(Stream *stream)
{
    RESULT_CHECK(SRead("", 0, "& mStringId", stream, &m_textId));
    if (m_textId == -1)
        m_textId = -2;
    else if (m_textId != -2)
        m_text = StyledPanel::GetString(m_textId);
    return Result();
}

// 0x547170
// The name the scenario gives a place's player, taken from the value.
void BaseScenario::setPlaceName(ScenarioPlayerIndexNoGaia index, ScenarioText name)
{
    m_playerNames[index.m_value] = static_cast<ScenarioText &&>(name);
}

// 0x5471f0
// The scenario into a saved game (slot 3; the world passes itself): the
// version, the players' names (each in 256 bytes) and their numbers, each
// player's state, type, civilization and posture, conquest, two shorts and
// a float of 0, the name, the texts' numbers and texts, the movies, the
// mission's bitmap and its picture (made from the bitmap when it has one),
// the AI files' names, then for each player the files' contents (read from
// disk when the scenario names them: the build list and city plan in the
// AI's storage point, the rules found among the data set's AI files; a
// player that plays with neither found rules nor embedded ones fails it),
// their sizes and bytes, the rules' types and -99 at the end.
Result BaseScenario::write(World *world, Stream *outfile)
{
    RESULT_CHECK(SWrite("", 0, "CURRENT_VERSION", outfile, &CURRENT_VERSION));
    for (int i = 0; i < 16; i++)
        RESULT_CHECK(m_playerNames[i].m_text.writeFixedBufferSize(256, outfile));
    for (int i = 0; i < 16; i++) {
        int id = m_playerNames[i].m_textId;
        RESULT_CHECK(SWrite("", 0, "mPlayerNames[ i ].getStringId()", outfile, &id));
    }
    for (int i = 0; i < 16; i++) {
        RESULT_CHECK(SWrite("", 0, "mPlayerActiveArray[ i ]", outfile, &m_playerStates[i]));
        RESULT_CHECK(SWrite("", 0, "PlType[ i ]", outfile, &m_playerTypes[i]));
        RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "PlCivilization[ i ]", outfile, &m_playerCivilizations[i]));
        RESULT_CHECK(SWrite("", 0, "PlayerPosture[ i ]", outfile, &m_playerPostures[i]));
    }
    RESULT_CHECK(SWrite("", 0, "victory_conquest", outfile, &m_victoryConquest));
    short zero = 0;
    RESULT_CHECK(SWrite("", 0, "0", outfile, &zero));
    zero = 0;
    RESULT_CHECK(SWrite("", 0, "0", outfile, &zero));
    float time = 0.0f;
    RESULT_CHECK(SWrite("", 0, "0.0f", outfile, &time));
    RESULT_CHECK(m_scenarioName.WriteShortLengthNoNullTerminator(outfile));
    RESULT_CHECK(m_description.writeStringId(outfile));
    RESULT_CHECK(m_hints.writeStringId(outfile));
    RESULT_CHECK(m_winMessage.writeStringId(outfile));
    RESULT_CHECK(m_lossMessage.writeStringId(outfile));
    RESULT_CHECK(m_historicalNotes.writeStringId(outfile));
    RESULT_CHECK(m_scoutMessage.writeStringId(outfile));
    RESULT_CHECK(m_description.writeNonLocalizedString(outfile));
    RESULT_CHECK(m_hints.writeNonLocalizedString(outfile));
    RESULT_CHECK(m_winMessage.writeNonLocalizedString(outfile));
    RESULT_CHECK(m_lossMessage.writeNonLocalizedString(outfile));
    RESULT_CHECK(m_historicalNotes.writeNonLocalizedString(outfile));
    RESULT_CHECK(m_scoutMessage.writeNonLocalizedString(outfile));
    RESULT_CHECK(m_movie.WriteShortLengthNoNullTerminator(outfile));
    RESULT_CHECK(m_winMovie.WriteShortLengthNoNullTerminator(outfile));
    RESULT_CHECK(m_lossMovie.WriteShortLengthNoNullTerminator(outfile));
    RESULT_CHECK(m_missionBitmap.WriteShortLengthNoNullTerminator(outfile));
    if (m_missionBitmap.Length() != 0) {
        String file("%s.bmp", m_missionBitmap.cString());
        DibPicture *picture = new DibPicture(file.cString(), StoragePoint::ROOT, 0, 0, NULL, 0);
        // TODO(decomp): a picture that could not be read replaces none
        // the scenario has (and is not freed).
        if (picture->m_bitmapInfo != NULL || m_missionPicture == NULL)
            m_missionPicture.reset(picture);
    } else if (m_missionPicture == NULL) {
        m_missionPicture.reset(new DibPicture());
    }
    RESULT_CHECK(m_missionPicture->write(outfile));
    for (unsigned int i = 0; i < 16; i++)
        RESULT_CHECK(m_buildListFileNames[i].WriteShortLengthNoNullTerminator(outfile));
    for (unsigned int i = 0; i < 16; i++)
        RESULT_CHECK(m_cityPlanFileNames[i].WriteShortLengthNoNullTerminator(outfile));
    for (unsigned int i = 0; i < 16; i++)
        RESULT_CHECK(m_aiRulesFileNames[i].WriteShortLengthNoNullTerminator(outfile));
    for (unsigned int i = 0; i < 16; i++) {
        if (m_buildListFileNames[i].Length() != 0) {
            String path = findDataSetFile(m_buildListFileNames[i], 0, StoragePoint::AI,
                                          m_dlcOptions.pointer->m_dataSet.pointer);
            if (g_fileSystem->FileExists(path.cString(), StoragePoint::AI))
                RESULT_CHECK(g_fileSystem->loadFileToMemoryBuffer(m_buildListFileData[i],
                                                                  FilePath(StoragePoint::AI, path)));
        }
        if (m_cityPlanFileNames[i].Length() != 0) {
            String path("%s.cty", m_cityPlanFileNames[i].cString());
            if (g_fileSystem->FileExists(path.cString(), StoragePoint::AI))
                RESULT_CHECK(g_fileSystem->loadFileToMemoryBuffer(m_cityPlanFileData[i],
                                                                  FilePath(StoragePoint::AI, path)));
        }
        if (m_aiRulesFileNames[i].Length() != 0) {
            String baseName = GetBaseName(m_aiRulesFileNames[i]);
            String found = findDataSetFile(baseName, 1, StoragePoint::AI, m_dlcOptions.pointer->m_dataSet.pointer);
            if (found.Length() == 0) {
                if (m_aiRulesFileData[i].size() == 0 && m_playerStates[i] != 0)
                    return Result(0, "", 0, "Failed to find ai file for scenario embedding, and embedded data is empty!: %s",
                                  baseName.cString());
            } else {
                RESULT_CHECK(g_fileSystem->loadFileToMemoryBuffer(m_aiRulesFileData[i],
                                                                  FilePath(StoragePoint::NONE, found.cString())));
            }
        }
        int buildListFileDataSize = m_buildListFileData[i].end() - m_buildListFileData[i].begin();
        int cityPlanFileDataSize = m_cityPlanFileData[i].end() - m_cityPlanFileData[i].begin();
        int aiRulesFileDataSize = m_aiRulesFileData[i].end() - m_aiRulesFileData[i].begin();
        RESULT_CHECK(SWrite("", 0, "buildListFileDataSize", outfile, &buildListFileDataSize));
        RESULT_CHECK(SWrite("", 0, "cityPlanFileDataSize", outfile, &cityPlanFileDataSize));
        RESULT_CHECK(SWrite("", 0, "aiRulesFileDataSize", outfile, &aiRulesFileDataSize));
        if (buildListFileDataSize > 0)
            RESULT_CHECK(WriteArray("", 0, "& mBuildListFileData[ i ][ 0 ]", outfile, &m_buildListFileData[i][0],
                                    buildListFileDataSize));
        if (cityPlanFileDataSize > 0)
            RESULT_CHECK(WriteArray("", 0, "& mCityPlanFileData[ i ][ 0 ]", outfile, &m_cityPlanFileData[i][0],
                                    cityPlanFileDataSize));
        if (aiRulesFileDataSize > 0)
            RESULT_CHECK(WriteArray("", 0, "& mAiRulesFileData[ i ][ 0 ]", outfile, &m_aiRulesFileData[i][0],
                                    aiRulesFileDataSize));
    }
    RESULT_CHECK(SWrite("", 0, "mAiRulesType", outfile, &m_aiRulesTypes));
    int end = -99;
    RESULT_CHECK(SWrite("", 0, "-99", outfile, &end));
    return Result();
}

// 0x548d30
Result ScenarioText::writeNonLocalizedString(Stream *stream) const
{
    RESULT_CHECK(m_text.WriteShortLengthNoNullTerminator(stream));
    return Result();
}

// 0x548e90
Result ScenarioText::writeStringId(Stream *stream) const
{
    RESULT_CHECK(SWrite("", 0, "mStringId", stream, &m_textId));
    return Result();
}

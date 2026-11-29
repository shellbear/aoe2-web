// taistrmd.cpp: the game's strategy AI and its victory rules (taistrmd.h).
// Partly reconstructed: the module's constructor of a new game, its
// destructor and the main AI's setter; the rules' constructor and
// destructor, the update (slot 12: the victory point aimed at, the
// conditions, a pass of the player's script rules), the victory type's
// conditions (0x51b570), the rules' 0x5196f0 and 0x519760, and the
// script's load (0x51aaf0), the save (slot 15), the load constructor. Not
// reconstructed yet: the rest.
//
// Original path: not known; game/ai/taistrmd.cpp is provisional.
//
// Not written here (the compiler's and the library's):
//   0x5194d0               the deleting destructor
//   0x519500               VictoryConditionRuleSystem's deleting destructor
//   0x519530               a std::function's lambda copied (slot 0)
//   0x519550               std::string's destruction of a range
//   0x519670               the same std::function's target (slot 3)
//   0x519680               std::allocator<std::string>'s allocation

#include "game/ai/taistrmd.h"

#include "ucs2utf8.h"

#include <string.h>
#include <windows.h>

#include <functional>
#include <unordered_map>

#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "game/ai/aiexpertengine.h"
#include "game/ai/taiactns.h"
#include "game/ai/taiscript.h"
#include "game/ai/aiexpert.h"
#include "game/ai/aiscripts.h"
#include "game/ai/taimdmd.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/campaign/scenarioserver.h"
#include "game/dlc/dlccampaign.h"
#include "game/game.h"
#include "game/world.h"
#include "game/dlc/gamedataset.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "victoryconditions.h"
#include "engine/core/timesystem.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// The formatting into a buffer the executable inlines, with a size of
// 0x1000 whatever the buffer's (as world.cpp's).
static inline unsigned int formatText(char *buffer, unsigned int size, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, size, format, 1, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5,
                                      FormatArgument a6)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6};
    return FormatToBuffer(buffer, 0x1000, format, 7, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5,
                                      FormatArgument a6, FormatArgument a7, FormatArgument a8)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8};
    return FormatToBuffer(buffer, 0x1000, format, 9, arguments);
}

// 0x518210
// The load: what the save (slot 15) writes, each list's values added once.
TribeStrategyAIModule::TribeStrategyAIModule(int player, Result *result, Stream *stream)
    : StrategyAIModule(0, player), m_mainAI(NULL)
{
    unk_0x630 = 0;
    m_errorFile[0] = 0;
    m_errorLine = 0;
    m_errorDetail[0] = 0;
    m_errorCode = 22;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad368);
    if (result->failure)
        return;
    *result = stream->Read(&m_victoryType, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_victoryTargetId, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_victoryObjectId, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_victoryObjectMasterId, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_victoryX1, 0x10);
    if (result->failure)
        return;
    *result = stream->Read(&m_victoryX2, 0x10);
    if (result->failure)
        return;
    *result = stream->Read(&m_victoryAttribute, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_victoryAmount, 4);
    if (result->failure)
        return;
    *result = stream->Read(&unk_0x13c, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 1.5f) {
        *result = stream->Read(&unk_0x630, 4);
        if (result->failure)
            return;
    }
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad364);
    if (result->failure)
        return;
    *result = m_scriptFile.ReadIntLengthNoNullTerminator(stream);
    if (result->failure)
        return;
    int count;
    int value;
    *result = stream->Read(&count, 4);
    if (result->failure)
        return;
    for (int i = 0; i < count; i++) {
        *result = stream->Read(&value, 4);
        if (result->failure)
            return;
        m_conditionTypes.add(value);
    }
    *result = stream->Read(&count, 4);
    if (result->failure)
        return;
    for (int i = 0; i < count; i++) {
        *result = stream->Read(&value, 4);
        if (result->failure)
            return;
        m_waitingConditions.add(value);
    }
    *result = stream->Read(&count, 4);
    if (result->failure)
        return;
    for (int i = 0; i < count; i++) {
        *result = stream->Read(&value, 4);
        if (result->failure)
            return;
        m_metConditions.add(value);
    }
    if (g_readVersion >= 9.71f) {
        *result = stream->Read(&m_expertPlayer, 4);
        if (result->failure)
            return;
    }
    m_lastRunCounts = 0;
    m_lastRunTime = 0;
    m_scriptError = 0;
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad36c);
}

// 0x5189b0
// 0.957: the stores and the calls are the executable's, in its order; the
// executable stores the last three zeros from a register (as floats or as
// a chain of assignments it does not either; layout only, two attempts).
TribeStrategyAIModule::TribeStrategyAIModule(int unused, int player)
    : StrategyAIModule(unused, player), m_mainAI(NULL), m_victoryType(-1), m_scriptFile(getDefaultAiScript()),
      m_victoryTargetId(-1), m_victoryTargetMasterId(-1), m_victoryObjectId(-1), m_victoryObjectMasterId(-1), m_victoryAttribute(-1), m_victoryAmount(-1), unk_0x13c(0)
{
    unk_0x630 = 0;
    m_errorFile[0] = 0;
    m_errorLine = 0;
    m_errorDetail[0] = 0;
    m_errorCode = 22;
    m_victoryX1 = -1.0f;
    m_victoryY1 = -1.0f;
    unk_0x11c = -1.0f;
    m_victoryX2 = -1.0f;
    m_victoryY2 = -1.0f;
    unk_0x12c = -1.0f;
    m_lastRunCounts = 0;
    m_lastRunTime = 0;
    m_scriptError = 0;
}

// 0x518bc0
VictoryConditionRuleSystem::VictoryConditionRuleSystem()
{
    for (int i = 0; i < 300; i++)
        m_values[i] = -1;
    m_values[0] = 34;
    m_values[1] = 0;
    m_values[2] = 66;
    m_values[3] = 2;
    m_values[4] = 2;
    m_values[5] = -1;
    m_values[16] = 4;
    m_values[18] = 4;
    m_values[19] = 50;
    m_values[20] = 25;
    m_values[22] = 12;
    m_values[23] = 10;
    m_values[24] = 75;
    m_values[25] = 1;
    m_values[26] = 10;
    m_values[28] = 4;
    m_values[29] = 85;
    m_values[32] = 100;
    m_values[34] = 50;
    m_values[35] = 0;
    m_values[36] = 0;
    m_values[37] = 0;
    m_values[38] = 0;
    m_values[39] = 0;
    m_values[41] = 4;
    m_values[42] = 0;
    m_values[43] = 1;
    m_values[44] = 1;
    m_values[45] = 0;
    m_values[50] = 0;
    m_values[51] = 0;
    m_values[52] = 0;
    m_values[53] = 0;
    m_values[54] = 0;
    m_values[55] = 0;
    m_values[56] = 7;
    m_values[57] = 3;
    m_values[58] = 0;
    m_values[59] = 1;
    m_values[60] = 5;
    m_values[61] = 0;
    m_values[62] = 1;
    m_values[63] = 2;
    m_values[66] = 0;
    m_values[67] = 0;
    m_values[68] = 0;
    m_values[69] = 0;
    m_values[70] = 0;
    m_values[72] = 2;
    m_values[73] = 12;
    m_values[74] = 20;
    m_values[75] = 3;
    m_values[76] = 15;
    m_values[77] = 50;
    m_values[78] = 0;
    m_values[79] = 0;
    m_values[80] = 0;
    m_values[81] = 0;
    m_values[82] = 0;
    m_values[83] = 0;
    m_values[86] = 25;
    m_values[87] = 100;
    m_values[89] = -25;
    m_values[90] = 0;
    m_values[92] = 5;
    m_values[93] = 1;
    m_values[94] = 0;
    m_values[98] = 1;
    m_values[99] = 10;
    m_values[100] = 3;
    m_values[101] = 1;
    m_values[102] = 15;
    m_values[103] = 0;
    m_values[104] = 0;
    m_values[105] = 0;
    m_values[106] = -1;
    m_values[107] = -1;
    m_values[108] = -1;
    m_values[109] = 0;
    m_values[110] = 0;
    m_values[111] = 0;
    m_values[112] = 300;
    m_values[114] = 25;
    m_values[115] = 10;
    m_values[116] = 10;
    m_values[117] = 0;
    m_values[118] = 0;
    m_values[119] = 0;
    m_values[120] = 0;
    m_values[122] = 100;
    m_values[123] = 0;
    m_values[124] = 0;
    m_values[125] = 0;
    m_values[126] = 0;
    m_values[127] = 0;
    m_values[128] = -1;
    m_values[129] = 0;
    m_values[130] = 0;
    m_values[131] = 3;
    m_values[132] = 0;
    m_values[133] = 0;
    m_values[134] = 0;
    m_values[135] = 1;
    m_values[136] = 15;
    m_values[138] = 0;
    m_values[139] = 0;
    m_values[140] = 0;
    m_values[141] = 0;
    m_values[142] = 0;
    m_values[143] = 0;
    m_values[144] = 0;
    m_values[145] = 10;
    m_values[146] = 50;
    m_values[147] = 10;
    m_values[148] = 20;
    m_values[149] = 40;
    m_values[155] = 10;
    m_values[156] = 0;
    m_values[157] = 0;
    m_values[158] = 0;
    m_values[159] = 0;
    m_values[160] = 50;
    m_values[163] = 3;
    m_values[164] = 3;
    m_values[165] = 3;
    m_values[166] = 3;
    m_values[167] = 2;
    m_values[168] = 50;
    m_values[169] = 10;
    m_values[170] = 200;
    m_values[171] = 250;
    m_values[172] = 150;
    m_values[173] = 200;
    m_values[178] = 10;
    m_values[179] = 30;
    m_values[184] = 20;
    m_values[185] = 50;
    m_values[186] = 0;
    m_values[187] = 0;
    m_values[188] = 1;
    m_values[189] = 50;
    m_values[190] = 3000;
    m_values[191] = 2000;
    m_values[192] = 1500;
    m_values[193] = 3000;
    m_values[194] = 1;
    m_values[195] = 25;
    m_values[196] = 1;
    m_values[197] = 120;
    m_values[198] = 50;
    m_values[199] = 25;
    m_values[200] = 50;
    m_values[201] = 0;
    m_values[202] = 25;
    m_values[203] = 0;
    m_values[204] = 5;
    m_values[212] = 0;
    m_values[213] = 0;
    m_values[214] = 0;
    m_values[215] = 1;
    m_values[216] = 50;
    m_values[217] = 0;
    m_values[218] = 100;
    m_values[219] = 100;
    m_values[221] = 3;
    m_values[222] = 10;
    m_values[224] = 0;
    m_values[225] = 1;
    m_values[226] = 0;
    m_values[227] = 75;
    m_values[228] = 75;
    m_values[229] = 0;
    m_values[230] = 20;
    m_values[231] = 0;
    m_values[232] = 0;
    m_values[233] = -1;
    m_values[234] = -1;
    m_values[235] = -1;
    m_values[236] = -1;
    m_values[237] = -1;
    m_values[238] = -1;
    m_values[239] = -1;
    m_values[240] = 1;
    m_values[241] = 0;
    m_values[242] = 0;
    m_values[243] = -1;
    m_values[244] = 0;
    m_values[245] = 0;
    m_values[247] = 0;
    m_values[249] = 0;
    m_values[256] = 300;
    m_values[259] = 100;
    m_values[266] = 0;
    m_values[268] = 20;
    m_values[269] = 0;
    m_values[270] = 0;
    m_values[264] = 0;
    m_values[291] = 100;
    ref_ptr<DlcCampaignScenario> rules = g_game->world->getScenarioRules();
    if (rules.pointer != NULL) {
        std::unordered_map<DlcCampaignGroupValue, int> &values = rules.pointer->m_campaign->m_group->m_intValues.m_values;
        std::unordered_map<DlcCampaignGroupValue, int>::iterator value = values.find(static_cast<DlcCampaignGroupValue>(0));
        if (value != values.end())
            m_values[256] = value->second;
    }
}

// 0x519420, 0x5194d0 (deleting)
TribeStrategyAIModule::~TribeStrategyAIModule()
{
}

// 0x5194c0, 0x519500 (deleting)
VictoryConditionRuleSystem::~VictoryConditionRuleSystem()
{
}

// 0x4773c0 (folded: the linker's one body for the functions of two
// arguments that return 0; see the header's TODO)
int VictoryConditionRuleSystem::FUN_004773c0(WorldPlayer *player, int condition)
{
    return 0;
}

// 0x5196f0
int VictoryConditionRuleSystem::getTypeState(WorldPlayer *, int type)
{
    switch (type) {
    case 1:
    case 2:
    case 12:
    case 13:
    case 14:
    case 16:
    case 17:
    case 18:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
    case 48:
    case 49:
        return -2;
    default:
        return 0;
    }
}

// 0x519760
// A condition type's strategic numbers, from the rules' values of the same
// numbers, into the player's tactical AI (each case's list generated from
// the instructions); the number 229 (whether the difficulty scales them)
// first. 1, or 0 for a victory type above 12 or a type without numbers.
int VictoryConditionRuleSystem::setTypeNumbers(WorldPlayer *player, int victoryType, int type)
{
    if ((unsigned int)victoryType > 12)
        return 0;
    player->m_ai->m_tacticalAI.setStrategicNumber(229, m_values[229]);
    switch (type) {
    case 1:
        player->m_ai->m_tacticalAI.setStrategicNumber(0, m_values[0]);
        player->m_ai->m_tacticalAI.setStrategicNumber(1, m_values[1]);
        player->m_ai->m_tacticalAI.setStrategicNumber(2, m_values[2]);
        player->m_ai->m_tacticalAI.setStrategicNumber(3, m_values[3]);
        player->m_ai->m_tacticalAI.setStrategicNumber(4, m_values[4]);
        player->m_ai->m_tacticalAI.setStrategicNumber(5, m_values[5]);
        player->m_ai->m_tacticalAI.setStrategicNumber(35, m_values[35]);
        player->m_ai->m_tacticalAI.setStrategicNumber(100, m_values[100]);
        player->m_ai->m_tacticalAI.setStrategicNumber(225, m_values[225]);
        player->m_ai->m_tacticalAI.setStrategicNumber(117, m_values[117]);
        player->m_ai->m_tacticalAI.setStrategicNumber(118, m_values[118]);
        player->m_ai->m_tacticalAI.setStrategicNumber(119, m_values[119]);
        player->m_ai->m_tacticalAI.setStrategicNumber(120, m_values[120]);
        player->m_ai->m_tacticalAI.setStrategicNumber(156, m_values[156]);
        player->m_ai->m_tacticalAI.setStrategicNumber(159, m_values[159]);
        player->m_ai->m_tacticalAI.setStrategicNumber(158, m_values[158]);
        player->m_ai->m_tacticalAI.setStrategicNumber(157, m_values[157]);
        player->m_ai->m_tacticalAI.setStrategicNumber(160, m_values[160]);
        player->m_ai->m_tacticalAI.setStrategicNumber(142, m_values[142]);
        player->m_ai->m_tacticalAI.setStrategicNumber(148, m_values[148]);
        player->m_ai->m_tacticalAI.setStrategicNumber(149, m_values[149]);
        player->m_ai->m_tacticalAI.setStrategicNumber(203, m_values[203]);
        player->m_ai->m_tacticalAI.setStrategicNumber(163, m_values[163]);
        player->m_ai->m_tacticalAI.setStrategicNumber(164, m_values[164]);
        player->m_ai->m_tacticalAI.setStrategicNumber(166, m_values[166]);
        player->m_ai->m_tacticalAI.setStrategicNumber(165, m_values[165]);
        player->m_ai->m_tacticalAI.setStrategicNumber(167, m_values[167]);
        player->m_ai->m_tacticalAI.setStrategicNumber(179, m_values[179]);
        player->m_ai->m_tacticalAI.setStrategicNumber(256, m_values[256]);
        player->m_ai->m_tacticalAI.setStrategicNumber(222, m_values[222]);
        player->m_ai->m_tacticalAI.setStrategicNumber(212, m_values[212]);
        player->m_ai->m_tacticalAI.setStrategicNumber(213, m_values[213]);
        player->m_ai->m_tacticalAI.setStrategicNumber(214, m_values[214]);
        player->m_ai->m_tacticalAI.setStrategicNumber(224, m_values[224]);
        player->m_ai->m_tacticalAI.setStrategicNumber(169, m_values[169]);
        player->m_ai->m_tacticalAI.setStrategicNumber(170, m_values[170]);
        player->m_ai->m_tacticalAI.setStrategicNumber(171, m_values[171]);
        player->m_ai->m_tacticalAI.setStrategicNumber(172, m_values[172]);
        player->m_ai->m_tacticalAI.setStrategicNumber(173, m_values[173]);
        player->m_ai->m_tacticalAI.setStrategicNumber(190, m_values[190]);
        player->m_ai->m_tacticalAI.setStrategicNumber(191, m_values[191]);
        player->m_ai->m_tacticalAI.setStrategicNumber(192, m_values[192]);
        player->m_ai->m_tacticalAI.setStrategicNumber(193, m_values[193]);
        player->m_ai->m_tacticalAI.setStrategicNumber(204, m_values[204]);
        break;
    case 2:
        player->m_ai->m_tacticalAI.setStrategicNumber(16, m_values[16]);
        player->m_ai->m_tacticalAI.setStrategicNumber(26, m_values[26]);
        player->m_ai->m_tacticalAI.setStrategicNumber(36, m_values[36]);
        player->m_ai->m_tacticalAI.setStrategicNumber(37, m_values[37]);
        player->m_ai->m_tacticalAI.setStrategicNumber(93, m_values[93]);
        player->m_ai->m_tacticalAI.setStrategicNumber(94, m_values[94]);
        player->m_ai->m_tacticalAI.setStrategicNumber(98, m_values[98]);
        player->m_ai->m_tacticalAI.setStrategicNumber(131, m_values[131]);
        player->m_ai->m_tacticalAI.setStrategicNumber(143, m_values[143]);
        player->m_ai->m_tacticalAI.setStrategicNumber(247, m_values[247]);
        player->m_ai->m_tacticalAI.setStrategicNumber(226, m_values[226]);
        player->m_ai->m_tacticalAI.setStrategicNumber(227, m_values[227]);
        player->m_ai->m_tacticalAI.setStrategicNumber(228, m_values[228]);
        player->m_ai->m_tacticalAI.setStrategicNumber(230, m_values[230]);
        player->m_ai->m_tacticalAI.setStrategicNumber(231, m_values[231]);
        player->m_ai->m_tacticalAI.setStrategicNumber(232, m_values[232]);
        player->m_ai->m_tacticalAI.setStrategicNumber(233, m_values[233]);
        player->m_ai->m_tacticalAI.setStrategicNumber(234, m_values[234]);
        player->m_ai->m_tacticalAI.setStrategicNumber(235, m_values[235]);
        player->m_ai->m_tacticalAI.setStrategicNumber(236, m_values[236]);
        player->m_ai->m_tacticalAI.setStrategicNumber(237, m_values[237]);
        player->m_ai->m_tacticalAI.setStrategicNumber(238, m_values[238]);
        player->m_ai->m_tacticalAI.setStrategicNumber(239, m_values[239]);
        player->m_ai->m_tacticalAI.setStrategicNumber(240, m_values[240]);
        player->m_ai->m_tacticalAI.setStrategicNumber(241, m_values[241]);
        player->m_ai->m_tacticalAI.setStrategicNumber(266, m_values[266]);
        player->m_ai->m_tacticalAI.setStrategicNumber(269, m_values[269]);
        player->m_ai->m_tacticalAI.setStrategicNumber(268, m_values[268]);
        player->m_ai->m_tacticalAI.setStrategicNumber(270, m_values[270]);
        break;
    case 12:
        player->m_ai->m_tacticalAI.setStrategicNumber(18, m_values[18]);
        break;
    case 13:
        player->m_ai->m_tacticalAI.setStrategicNumber(19, m_values[19]);
        break;
    case 14:
        player->m_ai->m_tacticalAI.setStrategicNumber(20, m_values[20]);
        break;
    case 16:
        player->m_ai->m_tacticalAI.setStrategicNumber(22, m_values[22]);
        player->m_ai->m_tacticalAI.setStrategicNumber(72, m_values[72]);
        player->m_ai->m_tacticalAI.setStrategicNumber(57, m_values[57]);
        player->m_ai->m_tacticalAI.setStrategicNumber(92, m_values[92]);
        break;
    case 17:
        player->m_ai->m_tacticalAI.setStrategicNumber(23, m_values[23]);
        break;
    case 18:
        player->m_ai->m_tacticalAI.setStrategicNumber(24, m_values[24]);
        break;
    case 21:
        player->m_ai->m_tacticalAI.setStrategicNumber(25, m_values[25]);
        player->m_ai->m_tacticalAI.setStrategicNumber(28, m_values[28]);
        player->m_ai->m_tacticalAI.setStrategicNumber(38, m_values[38]);
        player->m_ai->m_tacticalAI.setStrategicNumber(39, m_values[39]);
        break;
    case 22:
        player->m_ai->m_tacticalAI.setStrategicNumber(29, m_values[29]);
        break;
    case 23:
        player->m_ai->m_tacticalAI.setStrategicNumber(32, m_values[32]);
        player->m_ai->m_tacticalAI.setStrategicNumber(145, m_values[145]);
        break;
    case 24:
        player->m_ai->m_tacticalAI.setStrategicNumber(34, m_values[34]);
        break;
    case 25:
        player->m_ai->m_tacticalAI.setStrategicNumber(75, m_values[75]);
        break;
    case 26:
        player->m_ai->m_tacticalAI.setStrategicNumber(41, m_values[41]);
        break;
    case 27:
        player->m_ai->m_tacticalAI.setStrategicNumber(43, m_values[43]);
        player->m_ai->m_tacticalAI.setStrategicNumber(44, m_values[44]);
        player->m_ai->m_tacticalAI.setStrategicNumber(42, m_values[42]);
        player->m_ai->m_tacticalAI.setStrategicNumber(45, m_values[45]);
        break;
    case 28:
    case 30:
        break;
    case 29:
        player->m_ai->m_tacticalAI.setStrategicNumber(102, m_values[102]);
        player->m_ai->m_tacticalAI.setStrategicNumber(103, m_values[103]);
        player->m_ai->m_tacticalAI.setStrategicNumber(104, m_values[104]);
        player->m_ai->m_tacticalAI.setStrategicNumber(134, m_values[134]);
        break;
    case 31:
        player->m_ai->m_tacticalAI.setStrategicNumber(135, m_values[135]);
        player->m_ai->m_tacticalAI.setStrategicNumber(136, m_values[136]);
        player->m_ai->m_tacticalAI.setStrategicNumber(200, m_values[200]);
        break;
    case 32:
        player->m_ai->m_tacticalAI.setStrategicNumber(50, m_values[50]);
        player->m_ai->m_tacticalAI.setStrategicNumber(51, m_values[51]);
        player->m_ai->m_tacticalAI.setStrategicNumber(52, m_values[52]);
        player->m_ai->m_tacticalAI.setStrategicNumber(53, m_values[53]);
        player->m_ai->m_tacticalAI.setStrategicNumber(54, m_values[54]);
        player->m_ai->m_tacticalAI.setStrategicNumber(55, m_values[55]);
        player->m_ai->m_tacticalAI.setStrategicNumber(56, m_values[56]);
        player->m_ai->m_tacticalAI.setStrategicNumber(70, m_values[70]);
        break;
    case 33:
        player->m_ai->m_tacticalAI.setStrategicNumber(58, m_values[58]);
        player->m_ai->m_tacticalAI.setStrategicNumber(59, m_values[59]);
        player->m_ai->m_tacticalAI.setStrategicNumber(60, m_values[60]);
        break;
    case 34:
        player->m_ai->m_tacticalAI.setStrategicNumber(61, m_values[61]);
        player->m_ai->m_tacticalAI.setStrategicNumber(62, m_values[62]);
        player->m_ai->m_tacticalAI.setStrategicNumber(63, m_values[63]);
        break;
    case 35:
        player->m_ai->m_tacticalAI.setStrategicNumber(66, m_values[66]);
        player->m_ai->m_tacticalAI.setStrategicNumber(216, m_values[216]);
        break;
    case 36:
        player->m_ai->m_tacticalAI.setStrategicNumber(67, m_values[67]);
        player->m_ai->m_tacticalAI.setStrategicNumber(68, m_values[68]);
        player->m_ai->m_tacticalAI.setStrategicNumber(69, m_values[69]);
        break;
    case 37:
        player->m_ai->m_tacticalAI.setStrategicNumber(71, m_values[71]);
        break;
    case 38:
        player->m_ai->m_tacticalAI.setStrategicNumber(73, m_values[73]);
        player->m_ai->m_tacticalAI.setStrategicNumber(74, m_values[74]);
        break;
    case 39:
        player->m_ai->m_tacticalAI.setStrategicNumber(76, m_values[76]);
        break;
    case 40:
        player->m_ai->m_tacticalAI.setStrategicNumber(77, m_values[77]);
        player->m_ai->m_tacticalAI.setStrategicNumber(78, m_values[78]);
        player->m_ai->m_tacticalAI.setStrategicNumber(79, m_values[79]);
        player->m_ai->m_tacticalAI.setStrategicNumber(80, m_values[80]);
        player->m_ai->m_tacticalAI.setStrategicNumber(81, m_values[81]);
        player->m_ai->m_tacticalAI.setStrategicNumber(82, m_values[82]);
        player->m_ai->m_tacticalAI.setStrategicNumber(83, m_values[83]);
        player->m_ai->m_tacticalAI.setStrategicNumber(89, m_values[89]);
        player->m_ai->m_tacticalAI.setStrategicNumber(90, m_values[90]);
        player->m_ai->m_tacticalAI.setStrategicNumber(106, m_values[106]);
        player->m_ai->m_tacticalAI.setStrategicNumber(107, m_values[107]);
        player->m_ai->m_tacticalAI.setStrategicNumber(108, m_values[108]);
        player->m_ai->m_tacticalAI.setStrategicNumber(109, m_values[109]);
        player->m_ai->m_tacticalAI.setStrategicNumber(110, m_values[110]);
        player->m_ai->m_tacticalAI.setStrategicNumber(111, m_values[111]);
        player->m_ai->m_tacticalAI.setStrategicNumber(122, m_values[122]);
        player->m_ai->m_tacticalAI.setStrategicNumber(123, m_values[123]);
        player->m_ai->m_tacticalAI.setStrategicNumber(144, m_values[144]);
        player->m_ai->m_tacticalAI.setStrategicNumber(184, m_values[184]);
        player->m_ai->m_tacticalAI.setStrategicNumber(185, m_values[185]);
        break;
    case 41:
        player->m_ai->m_tacticalAI.setStrategicNumber(243, m_values[243]);
        player->m_ai->m_tacticalAI.setStrategicNumber(245, m_values[245]);
        player->m_ai->m_tacticalAI.setStrategicNumber(244, m_values[244]);
        player->m_ai->m_tacticalAI.setStrategicNumber(249, m_values[249]);
        player->m_ai->m_tacticalAI.setStrategicNumber(264, m_values[264]);
        break;
    case 42:
        player->m_ai->m_tacticalAI.setStrategicNumber(86, m_values[86]);
        player->m_ai->m_tacticalAI.setStrategicNumber(87, m_values[87]);
        player->m_ai->m_tacticalAI.setStrategicNumber(202, m_values[202]);
        player->m_ai->m_tacticalAI.setStrategicNumber(168, m_values[168]);
        break;
    case 43:
        player->m_ai->m_tacticalAI.setStrategicNumber(101, m_values[101]);
        player->m_ai->m_tacticalAI.setStrategicNumber(155, m_values[155]);
        player->m_ai->m_tacticalAI.setStrategicNumber(186, m_values[186]);
        player->m_ai->m_tacticalAI.setStrategicNumber(187, m_values[187]);
        player->m_ai->m_tacticalAI.setStrategicNumber(194, m_values[194]);
        player->m_ai->m_tacticalAI.setStrategicNumber(196, m_values[196]);
        player->m_ai->m_tacticalAI.setStrategicNumber(197, m_values[197]);
        player->m_ai->m_tacticalAI.setStrategicNumber(188, m_values[188]);
        player->m_ai->m_tacticalAI.setStrategicNumber(195, m_values[195]);
        player->m_ai->m_tacticalAI.setStrategicNumber(189, m_values[189]);
        player->m_ai->m_tacticalAI.setStrategicNumber(198, m_values[198]);
        player->m_ai->m_tacticalAI.setStrategicNumber(199, m_values[199]);
        player->m_ai->m_tacticalAI.setStrategicNumber(215, m_values[215]);
        player->m_ai->m_tacticalAI.setStrategicNumber(217, m_values[217]);
        player->m_ai->m_tacticalAI.setStrategicNumber(218, m_values[218]);
        player->m_ai->m_tacticalAI.setStrategicNumber(219, m_values[219]);
        player->m_ai->m_tacticalAI.setStrategicNumber(221, m_values[221]);
        break;
    case 44:
        player->m_ai->m_tacticalAI.setStrategicNumber(99, m_values[99]);
        break;
    case 45:
        player->m_ai->m_tacticalAI.setStrategicNumber(105, m_values[105]);
        break;
    case 46:
        player->m_ai->m_tacticalAI.setStrategicNumber(112, m_values[112]);
        break;
    case 47:
        player->m_ai->m_tacticalAI.setStrategicNumber(114, m_values[114]);
        player->m_ai->m_tacticalAI.setStrategicNumber(115, m_values[115]);
        player->m_ai->m_tacticalAI.setStrategicNumber(116, m_values[116]);
        player->m_ai->m_tacticalAI.setStrategicNumber(146, m_values[146]);
        player->m_ai->m_tacticalAI.setStrategicNumber(147, m_values[147]);
        break;
    case 48:
        player->m_ai->m_tacticalAI.setStrategicNumber(124, m_values[124]);
        player->m_ai->m_tacticalAI.setStrategicNumber(125, m_values[125]);
        player->m_ai->m_tacticalAI.setStrategicNumber(126, m_values[126]);
        player->m_ai->m_tacticalAI.setStrategicNumber(127, m_values[127]);
        player->m_ai->m_tacticalAI.setStrategicNumber(128, m_values[128]);
        player->m_ai->m_tacticalAI.setStrategicNumber(129, m_values[129]);
        player->m_ai->m_tacticalAI.setStrategicNumber(130, m_values[130]);
        player->m_ai->m_tacticalAI.setStrategicNumber(132, m_values[132]);
        player->m_ai->m_tacticalAI.setStrategicNumber(133, m_values[133]);
        player->m_ai->m_tacticalAI.setStrategicNumber(178, m_values[178]);
        player->m_ai->m_tacticalAI.setStrategicNumber(201, m_values[201]);
        break;
    case 49:
        player->m_ai->m_tacticalAI.setStrategicNumber(138, m_values[138]);
        player->m_ai->m_tacticalAI.setStrategicNumber(139, m_values[139]);
        player->m_ai->m_tacticalAI.setStrategicNumber(140, m_values[140]);
        player->m_ai->m_tacticalAI.setStrategicNumber(141, m_values[141]);
        break;
    default:
        return 0;
    }
    return 1;
}

// 0x51aaf0, 0x519580 (lambda)
// 0.988 (the format's argument passed by value): the
// rest is a frame slot (layout only).
Result TribeStrategyAIModule::loadScript(const DlcOptions *dlcOptions)
{
    Result result = m_expert->loadScript(
        m_expertPlayer, m_scriptFile,
        [dlcOptions](const String &name, FilePath *file) { return resolveAiFile(dlcOptions, name, file); },
        reinterpret_cast<AIErrorInfo *>(m_errorFile));
    if (result)
        return Result("", 0);
    char text[0x40];
    formatText(text, 0x40, "Player %d AI Script Error\n", getPlayer());
    result.lines.insert(result.lines.begin(), std::string(text));
    m_expert->resetPlayer(m_expertPlayer);
    m_scriptError = 1;
    return Result(result);
}

// 0x51ad60
// 0.984, the last marker's check written out the same way: the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// The file's successes are written
// `Result("", 0)` as the executable's were (docs/levers.md, Result's successes).
// Slot 15, the save: a marker, the victory type, +0x104 (+0x108 is not
// written), +0x10c, +0x110, the two places at +0x114 and +0x124 (16 bytes
// each), +0x134 to +0x13c and +0x630; a marker, the script's file (its
// length and characters), the three lists (each its count and values), the
// symbol table's entry, a marker. The
// last marker's check written out at the function's scope, not in the
// macro's block, gives the executable's success path. The writes and
// their order match; both call ManagedArray<int>::operator[]'s out-of-line
// copy (0x4d87d0; checked).
Result TribeStrategyAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad368));
    RESULT_CHECK(stream->Write(&m_victoryType, 4));
    RESULT_CHECK(stream->Write(&m_victoryTargetId, 4));
    RESULT_CHECK(stream->Write(&m_victoryObjectId, 4));
    RESULT_CHECK(stream->Write(&m_victoryObjectMasterId, 4));
    RESULT_CHECK(stream->Write(&m_victoryX1, 0x10));
    RESULT_CHECK(stream->Write(&m_victoryX2, 0x10));
    RESULT_CHECK(stream->Write(&m_victoryAttribute, 4));
    RESULT_CHECK(stream->Write(&m_victoryAmount, 4));
    RESULT_CHECK(stream->Write(&unk_0x13c, 4));
    RESULT_CHECK(stream->Write(&unk_0x630, 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad364));
    RESULT_CHECK(m_scriptFile.WriteIntLengthNoNullTerminator(stream));
    int value = m_conditionTypes.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_conditionTypes.m_count; i++) {
        value = m_conditionTypes[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_waitingConditions.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_waitingConditions.m_count; i++) {
        value = m_waitingConditions[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_metConditions.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_metConditions.m_count; i++) {
        value = m_metConditions[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK(stream->Write(&m_expertPlayer, 4));
    const Result checked = writeMarker(stream, "AiMarker3", DAT_00aad36c);
    if (!checked.failure)
        checked.inspected = true;
    else
        return checked;
    return Result("", 0);
}

// 0x51b500
int TribeStrategyAIModule::setScriptFile(const String &file)
{
    m_scriptFile = file;
    return 1;
}

// 0x51b520
void TribeStrategyAIModule::setMainAI(TribeMainDecisionAIModule *mainAI, int loading)
{
    m_mainAI = mainAI;
    m_expert = static_cast<World *>(mainAI->m_player2->m_world)->m_aiExpert;
    if (m_expert != NULL && loading == 0)
        m_expertPlayer = m_expert->addPlayerWithSymbols(10000);
}

// 0x51b570
void TribeStrategyAIModule::setVictoryType(int victoryType)
{
    m_victoryType = victoryType;
    m_conditionTypes.m_count = 0;
    m_conditionTypes.addUnique(1);
    m_conditionTypes.addUnique(2);
    m_conditionTypes.addUnique(12);
    m_conditionTypes.addUnique(13);
    m_conditionTypes.addUnique(14);
    m_conditionTypes.addUnique(16);
    m_conditionTypes.addUnique(17);
    m_conditionTypes.addUnique(18);
    m_conditionTypes.addUnique(21);
    m_conditionTypes.addUnique(22);
    m_conditionTypes.addUnique(23);
    m_conditionTypes.addUnique(24);
    m_conditionTypes.addUnique(25);
    m_conditionTypes.addUnique(26);
    m_conditionTypes.addUnique(27);
    m_conditionTypes.addUnique(28);
    m_conditionTypes.addUnique(29);
    m_conditionTypes.addUnique(30);
    m_conditionTypes.addUnique(31);
    m_conditionTypes.addUnique(32);
    m_conditionTypes.addUnique(33);
    m_conditionTypes.addUnique(34);
    m_conditionTypes.addUnique(35);
    m_conditionTypes.addUnique(36);
    m_conditionTypes.addUnique(37);
    m_conditionTypes.addUnique(38);
    m_conditionTypes.addUnique(39);
    m_conditionTypes.addUnique(40);
    m_conditionTypes.addUnique(41);
    m_conditionTypes.addUnique(42);
    m_conditionTypes.addUnique(43);
    m_conditionTypes.addUnique(44);
    m_conditionTypes.addUnique(45);
    m_conditionTypes.addUnique(46);
    m_conditionTypes.addUnique(47);
    m_conditionTypes.addUnique(48);
    m_conditionTypes.addUnique(49);
    for (int i = 0; i < m_conditionTypes.m_count; i++) {
        if (m_victoryRules.getTypeState(m_mainAI->m_player2, m_conditionTypes[i]) == -2) {
            if (m_victoryRules.setTypeNumbers(m_mainAI->m_player2, m_victoryType, m_conditionTypes[i]) == 1)
                m_waitingConditions.addUnique(m_conditionTypes[i]);
            else
                m_metConditions.addUnique(m_conditionTypes[i]);
        }
    }
}

// 0x51bf00
// The calls, their arguments and the stores are the executable's in its
// order, with the out-of-line instances of strcpy_s and strcat_s for the
// arrays' sizes (0x488530, 0x4d06b0, 0x517cf0, 0x517cd0). The clock is TimeSystem::GetMilliseconds
// (0x4706d0).
int TribeStrategyAIModule::update(int unk)
{
    // The player's first victory point: what the strategy aims at.
    if (++unk_0x13c >= 0) {
        int type = 11;
        unk_0x13c = 0;
        RGE_Victory_Point *point = m_mainAI->m_worldPlayer->m_victoryConditions->getPoint(0);
        if (point != NULL) {
            type = point->m_type;
            if (point->m_target != NULL) {
                m_victoryTargetId = point->m_target->m_id;
                m_victoryTargetMasterId = point->m_target->m_master->m_id;
            }
            if (point->m_object != NULL) {
                m_victoryObjectId = point->m_object->m_id;
                m_victoryObjectMasterId = point->m_object->m_master->m_id;
            }
            m_victoryX1 = point->m_x1;
            m_victoryY1 = point->m_y1;
            unk_0x11c = 1.0f;
            m_victoryX2 = point->m_x2;
            m_victoryY2 = point->m_y2;
            unk_0x12c = 1.0f;
            m_victoryAttribute = point->m_attribute;
            m_victoryAmount = point->m_amount;
        }
        if (type != m_victoryType)
            setVictoryType(type);
    }

    // The first condition waiting (+0x154): when the rules say it is met
    // (they never do, FUN_004773c0), it moves to the met ones (+0x168).
    // TODO(decomp): a count of 101 that the first condition sets to 0; what
    // the source counted is not known.
    int condition = -1;
    int left = 101;
    for (int i = 0; i < m_waitingConditions.m_count; i++) {
        if (left > 0) {
            condition = m_waitingConditions[i];
            left = 0;
        }
    }
    if (condition != -1 && m_victoryRules.FUN_004773c0(m_mainAI->m_player2, condition) == 1) {
        m_waitingConditions.remove(condition);
        m_metConditions.addUnique(condition);
    }

    // The condition types: each one the rules cannot judge (-1, which
    // getTypeState never gives) gets its numbers.
    for (int i = 0; i < m_conditionTypes.m_count; i++) {
        if (m_victoryRules.getTypeState(m_mainAI->m_player2, m_conditionTypes[i]) == -1)
            m_victoryRules.setTypeNumbers(m_mainAI->m_player2, m_victoryType, m_conditionTypes[i]);
    }

    // The player's rules.
    setAIFactPlayer(m_mainAI->m_player2);
    setAIActionPlayer(m_mainAI->m_player2);
    if (m_expert != NULL) {
        if (m_scriptError != 0) {
            // The script's error, shown once over the screen.
            m_scriptError = 0;
            ScreenPanel *top = g_screenStack->getTop();
            if (top != NULL) {
                char error[256];
                char title[30];
                char player[16];
                char file[16];
                char line[16];
                char message[256];
                CopyText(error, AIExpert::getErrorText(m_errorCode));
                CopyText(title, "AI Script Error");
                CopyText(player, "Player");
                CopyText(file, "File");
                CopyText(line, "Line");
                if (m_errorLine != -1)
                    formatText(message,
                               "                                           %s\n\n    %s %d\n    %s:  %s%s\n    %s %d: %s",
                               title, player, m_mainAI->m_player2->m_index, file, m_errorFile,
                               g_game->getGameOptions()
                                   .pointer->mrefDlcOptions.pointer->m_dataSet.pointer->m_extensions.getExtension(1),
                               line, m_errorLine, error);
                else
                    formatText(message, "                                           %s\n\n    %s %d\n    %s:  %s%s\n    %s",
                               title, player, m_mainAI->m_player2->m_index, file, m_errorFile,
                               g_game->getGameOptions()
                                   .pointer->mrefDlcOptions.pointer->m_dataSet.pointer->m_extensions.getExtension(1),
                               error);
                if (m_errorDetail[0] != 0) {
                    strcat_s(message, ": ");
                    strcat_s(message, m_errorDetail);
                }
                top->popupOKDialog(message, "OKDialog", std::function<void()>());
            }
        } else if (m_mainAI->m_player2->m_gameStatus == 0) {
            DWORD start = TimeSystem::GetMilliseconds();
            m_expert->run(m_expertPlayer, (AIRunCounts *)&m_lastRunCounts);
            m_lastRunTime = TimeSystem::GetMilliseconds() - start;
        }
    }
    return 1;
}

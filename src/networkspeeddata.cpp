// networkspeeddata.cpp: the settings that pace a multiplayer game's turns
// (networkspeeddata.h), their table and the file's command-line option.
// Partly reconstructed: the start (the constructor, the option and the
// table) and the small functions; see below for what is left.
//
// The file runs from 0x7599a0 to 0x75a1c6. The compiler emits a file's
// functions in the order of their decorated names: the template instance
// first (`??$`), then the constructors (NetworkSpeedData's, then Setting's,
// `??0NetworkSpeedData@@` sorting before `??0Setting@NetworkSpeedData@@`),
// then the functions with an upper-case name and those with a lower-case
// one. In front of it, 0x759900 is a constructor (`??0`), which cannot follow
// the template instance in one file; behind it, 0x75a1d0 and 0x75a230 are
// constructors again (of a class that counts its instances in 0xaf52ec,
// just behind this file's table). The static initialisers 476 to 478
// (0x424790, 0x424850, 0x4249b0) make the category, the option and the
// table; the file's data runs from the instance (0xaf4f80) to the end of the
// table (0xaf52ec).
//
// Not reconstructed yet:
//   0x7599a0   SyncLogger's log with three arguments, an instance of a
//              function template of SyncLogger's header that this file is the
//              first to use (logSettings logs a name and two values)
//   0x759e40   logSettings: writes the mode and every setting to the sync log
//              (synclogger.cpp is not reconstructed)
//   0x75a0a0   setValuesFromLobby: reads each setting from the Steam lobby's
//              data under its key (ISteamMatchmaking::GetLobbyData, which
//              platform/include/steam/steam_api.h does not declare yet)

#include "networkspeeddata.h"

#include <stddef.h>
#include <string.h>

#include "engine/core/commandline.h"
#include "engine/localization/localizationmanager.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/comm/com_speed.h"
#include "game/comm/commhandler/commhandler.h"

// Defined here.

NetworkSpeedData *g_networkSpeedData;

// 0x424790 (static initialiser 476)
// The file's options. ENSEMBLENETSPEED makes the game use the original
// Ensemble values.
static CommandLineCategory s_options("NetworkSpeedData");
// 0x424850 (static initialiser 477)
static FlagCommandLineHandler s_ensembleSpeedsOption(&s_options, "ENSEMBLENETSPEED",
                                                     "Use network timing speeds from original Ensemble game");

// 0x4249b0 (static initialiser 478)
// The settings, with the original game's values (0xaf5030).
static NetworkSpeedData::Setting s_settings[NetworkSpeedData::SettingCount] = {
    {NetworkSpeedData::WaitTurnsBetweenAdjustments, "WaitTurnsBetweenAdjustments", 5},
    {NetworkSpeedData::MinBufferGranularity, "MinBufferGranularity", 30},
    {NetworkSpeedData::MaxBufferGranularity, "MaxBufferGranularity", 150},
    {NetworkSpeedData::GranularityAdjustTurnAverage, "GranularityAdjustTurnAverage", 50},
    {NetworkSpeedData::LatencyPadding, "LatencyPadding", 100},
    {NetworkSpeedData::MinBufferFrames, "MinBufferFrames", 4},
    {NetworkSpeedData::MaxBufferFrames, "MaxBufferFrames", 20},
    {NetworkSpeedData::StandardTurnMs, "StandardTurnMs", 500},
    {NetworkSpeedData::FastTurnMs, "FastTurnMs", 250},
    {NetworkSpeedData::StartSpeedControlTurn, "StartSpeedControlTurn", 20},
    {NetworkSpeedData::StartingBufferFrames, "StartingBufferFrames", 10},
    {NetworkSpeedData::StartingBufferGranularity, "StartingBufferGranularity", 90},
    {NetworkSpeedData::SmallBufferFrameIncrement, "SmallBufferFrameIncrement", 1},
    {NetworkSpeedData::LargeBufferFrameIncrement, "LargeBufferFrameIncrement", 3},
    {NetworkSpeedData::MinAllowableLatencyMs, "MinAllowableLatencyMs", 30},
    {NetworkSpeedData::MaxAllowableLatencyMs, "MaxAllowableLatencyMs", 6000},
    {NetworkSpeedData::MaxDownwardAdjustmentMs, "MaxDownwardAdjustmentMs", 250},
    {NetworkSpeedData::MaxUpwardAdjustmentMs, "MaxUpwardAdjustmentMs", 750},
    {NetworkSpeedData::MinGranularityChange, "MinGranularityChange", 10},
    {NetworkSpeedData::MaxAllowableTurnLength, "MaxAllowableTurnLength", 2000},
    {NetworkSpeedData::NetSpeedStartingMode, "NetSpeedStartingMode", 0},
    {NetworkSpeedData::NoSpeedControlGranularity, "NoSpeedControlGranularity", 60},
    {NetworkSpeedData::NoSpeedControlBufferFrames, "NoSpeedControlBufferFrames", 5},
    {NetworkSpeedData::NoLagGranularity, "NoLagGranularity", 60},
    {NetworkSpeedData::NoLagBufferFrames, "NoLagBufferFrames", 1},
};

// The text of a key in the player's language, or an empty text.
static inline const char *localizedText(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// 0x759bb0
NetworkSpeedData::NetworkSpeedData()
{
    g_networkSpeedData = this;
    m_mode = HOST_SETTINGS;
    m_settings = s_settings;
}

// 0x759bd0
NetworkSpeedData::Setting::Setting(int index, const char *name, unsigned int value)
    : m_index(index), m_name(name)
{
    m_value = m_ensembleValue = value;
    m_key = String("NetSpd_%s", m_name);
}

// 0x759cd0
unsigned int NetworkSpeedData::GetEffectiveValue(int id) const
{
    switch (m_mode) {
    case ENSEMBLE:
        return m_settings[id].m_ensembleValue;
    case HOST_SETTINGS:
    case NO_SPEED_CONTROL:
    case NO_LAG:
        return m_settings[id].m_value;
    default:
        return 0;
    }
}

// 0x759d20
String NetworkSpeedData::GetModeName() const
{
    switch (m_mode) {
    case ENSEMBLE:
        return String(localizedText("NETSPEED_ENSEMBLE"));
    case HOST_SETTINGS:
        return String(localizedText("NETSPEED_HOSTSETTINGS"));
    case NO_SPEED_CONTROL:
        return String(localizedText("NETSPEED_NOSPEEDCONTROL"));
    case NO_LAG:
        return String(localizedText("NETSPEED_NOLAG"));
    default:
        return String("UnknownMode");
    }
}

// 0x759e20
void NetworkSpeedData::addOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_options);
}

// 0x759ff0
// 0xff stands for the setting NetSpeedStartingMode's value; the comm
// handler's pace of the turns starts again under the new mode.
void NetworkSpeedData::setMode(int mode)
{
    if (mode == 0xff)
        mode = m_settings[NetSpeedStartingMode].m_value;
    m_mode = mode;
    g_commHandler->m_speed->reset();
}

// 0x75a020
bool NetworkSpeedData::setValue(const char *name, unsigned int value)
{
    for (int i = 0; i < SettingCount; i++) {
        Setting &setting = m_settings[i];
        if (strcmp(name, setting.m_name) == 0) {
            unsigned int atLeastOne = value > 1 ? value : 1;
            setting.m_value = atLeastOne < 10000 ? atLeastOne : 10000;
            return true;
        }
    }
    return false;
}

// 0x75a1c0
bool NetworkSpeedData::useEnsembleSpeeds() const
{
    return s_ensembleSpeedsOption.m_set;
}

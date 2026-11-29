// networkspeeddata.h: the settings that pace a multiplayer game's turns
// (buffer frames, turn lengths, latency limits), with the values the original
// Ensemble game used and the ones in effect.
//
// Original path: networkspeeddata.cpp is a path the executable passes (its
// log messages, 0x759e40); the header's name is assumed from it. The class
// name is from RTTI (Singleton<NetworkSpeedData>); the names of the settings
// are the texts the file gives them ("WaitTurnsBetweenAdjustments",
// "NetSpd_%s"), the names of the modes the keys of their texts
// ("NETSPEED_ENSEMBLE"). The other names are ours.

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "engine/strings/strings.h"

class CommandLine;
class NetworkSpeedData;

// The one there is (0xaf4f80): the constructor sets it, the engine's stop
// deletes it.
extern NetworkSpeedData *g_networkSpeedData;

class NetworkSpeedData {
public:
    // The settings, by their index in the table.
    enum Id {
        WaitTurnsBetweenAdjustments = 0,
        MinBufferGranularity = 1,
        MaxBufferGranularity = 2,
        GranularityAdjustTurnAverage = 3,
        LatencyPadding = 4,
        MinBufferFrames = 5,
        MaxBufferFrames = 6,
        StandardTurnMs = 7,
        FastTurnMs = 8,
        StartSpeedControlTurn = 9,
        StartingBufferFrames = 10,
        StartingBufferGranularity = 11,
        SmallBufferFrameIncrement = 12,
        LargeBufferFrameIncrement = 13,
        MinAllowableLatencyMs = 14,
        MaxAllowableLatencyMs = 15,
        MaxDownwardAdjustmentMs = 16,
        MaxUpwardAdjustmentMs = 17,
        MinGranularityChange = 18,
        MaxAllowableTurnLength = 19,
        NetSpeedStartingMode = 20,
        NoSpeedControlGranularity = 21,
        NoSpeedControlBufferFrames = 22,
        NoLagGranularity = 23,
        NoLagBufferFrames = 24,
        SettingCount = 25,
    };

    // Which values are in effect.
    enum Mode {
        ENSEMBLE = 0,           // the original game's values
        HOST_SETTINGS = 1,      // the values the host set
        NO_SPEED_CONTROL = 2,
        NO_LAG = 3,
    };

    // One setting: its name, the key it is kept under ("NetSpd_<name>"), and
    // its value, which starts as the original game's.
    class Setting {
    public:
        Setting(int index, const char *name, unsigned int value);

        int m_index;                    // +0x0
        const char *m_name;             // +0x4
        String m_key;                   // +0x8
        unsigned int m_value;           // +0x14, in effect unless the mode is ENSEMBLE
        unsigned int m_ensembleValue;   // +0x18
    };

    // The engine's start creates the one there is; it uses the file's table
    // of settings and starts with the host's settings.
    NetworkSpeedData();                                         // 0x759bb0
    static Result create()
    {
        new NetworkSpeedData();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_networkSpeedData;
        return Result("", 0);
    }

    // The value of a setting under the current mode; 0 for a mode that is not
    // known.
    unsigned int GetEffectiveValue(int id) const;              // 0x759cd0
    // The name of the current mode, for the player.
    String GetModeName() const;                                 // 0x759d20
    // Sets the mode (0xff for NetSpdStartingMode's value) and tells the
    // game's communications.
    void setMode(int mode);                                     // 0x759ff0
    // Adds the file's command-line options (ENSEMBLENETSPEED).
    static void addOptions(CommandLine *commandLine);           // 0x759e20
    // Sets the setting of a name to a value kept between 1 and 10000;
    // whether a setting has the name.
    bool setValue(const char *name, unsigned int value);       // 0x75a020
    // Whether the command line asked for the original game's values
    // (ENSEMBLENETSPEED).
    bool useEnsembleSpeeds() const;                             // 0x75a1c0

    Setting *m_settings;    // +0x0, the file's table of SettingCount settings
    int m_mode;             // +0x4, a Mode
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(NetworkSpeedData::Setting, m_key) == 0x8, "");
static_assert(offsetof(NetworkSpeedData::Setting, m_value) == 0x14, "");
static_assert(offsetof(NetworkSpeedData::Setting, m_ensembleValue) == 0x18, "");
static_assert(sizeof(NetworkSpeedData::Setting) == 0x1c, "");
static_assert(offsetof(NetworkSpeedData, m_mode) == 0x4, "");
static_assert(sizeof(NetworkSpeedData) == 0x8, "");
#endif

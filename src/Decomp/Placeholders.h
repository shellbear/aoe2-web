// Code and data that are not reconstructed yet, declared by address:
// FUN_<address> for a function, DAT_<address> for a global, TYPE_<address>
// for a class whose name is not known (after its constructor or its global).
// A declaration moves to the header of its own file when that file is
// reconstructed, and its callers then use the real name.
//
// Types here declare only the members reconstructed code uses so far, at their
// offsets in the original layout (unk_0x<offset> until named). Class names are
// from RTTI where it has them.

#pragma once

#include "engine/serialize/stream.h"
#include <stddef.h>
#include <stdio.h>

#include <array>
#include <functional>
#include <string>
#include <vector>

#include <windows.h>

#include "engine/core/callback.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "engine/strings/stringlist.h"
#include "engine/strings/strings.h"

class CommandLine;
class GameOptions;

// The function the linker folded the empty functions of several files to:
// a registration of reflected types and two command-line categories that
// have nothing to add in this build.
void FUN_0044a090();

// Adds the command-line category of a part of the engine or the game
// (CommandLine::addCategory with its static category): 0x44a090 is the
// folded empty function again, so two parts add nothing.
void FUN_0044a090(CommandLine *commandLine);

// The AI scripts' actions that do nothing: set-author-name, -email and
// -version (one argument) and up-get-object-data (two), the folded empty
// function again (game/ai/taiactns.cpp). An action is called with as many
// arguments as it is defined with, so each count has its own declaration.
void FUN_0044a090(int unk);
void FUN_0044a090(int unk1, int unk2);

// The debugging log's printf-like log (a variadic method of TDebuggingLog, so
// the log goes on the stack as the first argument, as for this free
// function): this build compiles its body to nothing, folded at 0x44a090
// too.
class TDebuggingLog;
void FUN_0044a090(TDebuggingLog *log, const char *format, ...);

// The subsystems (class names from RTTI, as Singleton<T>'s argument). Each
// has a static create() and destroy() returning a Result; those defined in
// the subsystem's header are inlined into Singleton<T>, the others called.
// The binary tells `class` from `struct` here: /sdl zeroes a new object
// before its constructor only when its type is a class with a pointer
// member, so the types the binary zeroes are classes with one, and those it
// does not have none (TimeSystem is a struct by RTTI).

class GameMusicManager {
public:
    static Result create();             // 0x62a850
    static Result destroy();            // 0x62b120
    // The manager (0x62a830, the one at 0xaf2c4c), and the music it plays
    // (game/sound/gamemusicmanager.h): a track started (0x62a9f0; the
    // callers pass 0 as the second argument) and a track stopped if it is
    // the one playing (0x62b0f0).
    static GameMusicManager *getInstance();
    void playTrack(int track, int unk);
    void stopTrack(int track);
};

namespace sound {
class Mixer {
public:
    static Result create();             // 0x46b390
    static Result destroy();            // 0x46b510
    // The mixer (0x46b330 returns the one kept at 0xada230), and whether it
    // is silent (0x46b500; the option NOSOUND).
    static Mixer *get();
    void setSilent(bool silent);
    // The volume of a channel (0x46b340, 0 to 2; 0 is the movies'), and the
    // master volume (0x46b360), as factors.
    float getKindVolume(int channel);
    float getMasterVolume();
    // 0 when the mixer is silent, 1 otherwise (0x46b370).
    float getUnmutedFactor();
    // The volume of a kind of sound and the master volume, as factors; each
    // is kept in its option too (5 and 6), as a percentage (0x46b440, 0x46b4a0).
    void setKindVolume(int channel, float volume);
    void setMasterVolume(float volume);
    // Its data, which its constructor (0x46b260, not reconstructed) fills:
    // the master volume, whether it is silent (the NOSOUND option) and the
    // volume of each kind of sound (0 the movies', 1 the effects, 2 the
    // music). The three the sound code reads, 0x14 bytes in all.
    float m_masterVolume;               // +0x0
    bool m_silent;                      // +0x4
    std::array<float, 3> m_kindVolume;  // +0x8
};
}

// A mod (class name not known; 0x440 bytes, a class /sdl zeroes; the mods'
// file, from 0x7cc040): its name, the files it has in each storage point,
// its directories, whether it is enabled. ModManager's 0x7cd7c0 fills one
// with the mod a file comes from (the main menu asks it so). Its constructor
// is 0x7d0580 (the browser's has no mods to describe); its destructor is the
// compiler's.
class ModPackage {
public:
    ModPackage();                                          // 0x7d0580
    std::vector<String> *getFiles(StoragePoint point);  // 0x7d20d0
    const String &getDirectory(StoragePoint point);         // 0x7d2100
    // Whether the mod has a data file (.dat) of its own (0x7d2980), and
    // whether it has a file in a storage point (0x7d2760).
    bool hasDataFile();
    bool hasFile(StoragePoint point, const String &file);
    // 0x7d2270: the CRC of the data files the mod replaces (each of its
    // files, "%s\\%s" of its directory), which a game's setup sends in place
    // of the data set's.
    unsigned int getDataChecksum();
    int unk_0x0;                                            // +0x0
    String m_name;                                          // +0x4, empty for none
    int unk_0x10[4];                                        // +0x10
    StringList unk_0x20[34];                                // +0x20, the files of each storage point (0x7d20d0)
    StringList unk_0x3d8;                                   // +0x3d8
    String unk_0x3f4;                                       // +0x3f4, its directory
    int unk_0x400[2];                                       // +0x400
    int unk_0x408;                                          // +0x408, 4 for a directory of its own
    int unk_0x40c;                                          // +0x40c
    int unk_0x410[2];                                       // +0x410
    bool m_isEnabled;                                         // +0x418, enabled
    bool unk_0x419;                                         // +0x419
    bool unk_0x41a;                                         // +0x41a
    std::vector<void *> unk_0x41c;                          // +0x41c
    int unk_0x428;                                          // +0x428
    int unk_0x42c;                                          // +0x42c
    int unk_0x430;                                          // +0x430
    String unk_0x434;                                       // +0x434
};

namespace ui {
class Drawable;
}
class ModManager;
extern ModManager *g_modManager;
class ModManager {
public:
    ModManager();                       // 0x7ccc40, sets g_modManager
    ~ModManager();                      // 0x7ccd40
    static Result create()
    {
        new ModManager();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_modManager;
        g_modManager = NULL;
        return Result("", 0);
    }
    // Reconstructed in modmanager.cpp: the time of the C runtime as a
    // FILETIME (0x7cd140) and as a SYSTEMTIME (0x7cfaa0); whether the option
    // NOMODS was given (0x7ce430); what the game does once the mods are
    // validated: the rest of its setup, the mods screen's icons, the
    // pre-order achievement and the data sets' mods (0x7ce440).
    void TimetToFileTime(const time_t &time, FILETIME *fileTime);
    static bool isDisabled();
    void onModsValidated();
    SYSTEMTIME timetToSystemTime(time_t time);
    // 0x7cd7c0: the file name for a path in a storage point, in the first
    // mod that has the file, or else in the game's own directory.
    const String &getFilePath(StoragePoint point, const String &path, int unk);
    // 0x7cd9c0: the directory of a storage point, that of the mod of an index
    // or the game's own for -1 (or a mod that is not there), and the path
    // behind it, in a static String that the next call overwrites.
    const String &getModPath(StoragePoint point, const String &path, int mod);
    // 0x7cdac0: the file name for a path in a storage point, in the mod of
    // an id (and 0x7ce240's third argument), or else in the game's own
    // directory (an id of 0), in a static String that the next call
    // overwrites.
    const String &getFilePathInMod(StoragePoint point, const String &path, unsigned long long modId, int unk);
    // 0x7ce2a0: the mod whose directory is a path, without regard to case,
    // or NULL (a campaign's file asks for the mod it is in).
    ModPackage *getModByDirectory(const String &folder);
    // 0x7ce330: the first of the mods that has a data file of its own
    // (ModPackage::hasDataFile) and whose +0x41a is set: the mod that
    // replaces the game's data, or NULL.
    ModPackage *getDataMod();
    // 0x7ce240: the mod of a Steam Workshop id, of any kind (0) or with a
    // directory of its own (1: its +0x408 is 4), or NULL.
    ModPackage *getModByWorkshopId(unsigned long long id, int kind);
    // 0x7cf9f0: makes a mod the one in use: each mod is told whether it is
    // (0x7d2ad0).
    void setModInUse(ModPackage *mod);
    // 0x7ce380: the mod at an index.
    ModPackage *getMod(unsigned int index);
    // Two of the mods screen's icons: a data set's (0x655e60) and a
    // published mod's with a newer version (0x655ec0). The game setup
    // screen's Game tab marks the data sets' mods with them.
    ref_ptr<ui::Drawable> getIconDataSet();
    ref_ptr<ui::Drawable> getIconPublishedNewer();
    std::vector<ModPackage *> m_mods;     // +0x0, the mods
    char unk_0xc[0x456];
    bool m_modsReady;                         // +0x462, set once the game made the mods ready
    char unk_0x463[0x1];
    // +0x464, the icons of the mods screen (onModsValidated loads them).
    ref_ptr<ui::Drawable> m_iconAny;            // +0x464, ui\icon-any.png
    ref_ptr<ui::Drawable> m_iconDataSet;        // +0x468, ui\mm-dataset-icon-16x16.png
    ref_ptr<ui::Drawable> m_iconLegacy;         // +0x46c, ui\mm-legacy1-icon-16x16.png
    ref_ptr<ui::Drawable> m_iconPublished;      // +0x470, ui\mm-published2-icon-16x16.png
    ref_ptr<ui::Drawable> m_iconPublishedNewer; // +0x474, ui\mm-published4-icon-16x16.png
    ref_ptr<ui::Drawable> m_iconSubscribed;     // +0x478, ui\mm-subscribed2-icon-16x16.png
    ref_ptr<ui::Drawable> m_iconUnpublished;    // +0x47c, ui\mm-unpublished1-icon-16x16.png
};
// Set while the mods log what they do (0xaf5894).
extern void *DAT_00af5894;

class RegistryOptions;
extern RegistryOptions *g_registryOptions;
class RegistryOptions {
public:
    RegistryOptions();                  // 0x44cb80, sets g_registryOptions
    ~RegistryOptions();                 // 0x44cc60, clears it
    static Result create()
    {
        new RegistryOptions();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_registryOptions;
        return Result("", 0);
    }
    // 0x44ccd0: the text option of a name, or null; 0x44ccf0 sets it.
    const char *getTextOption(const char *name);
    void setTextOption(const char *name, const char *value);
    // 0x44cd20: the number option at an index (0 to 19), 0 for another;
    // 0x44cfc0 sets one, kept within its table entry's bounds, and writes
    // it to the registry (engine/registryoptions.cpp).
    int getNumberOption(unsigned int index);
    void setNumberOption(unsigned int index, int value);
    // 0x44cf10: the options written to the registry.
    void writeOptions();
    // An entry of the table of number options (0x30 bytes; the executable's
    // at 0xaaca40, 20 of them, filled by its static initialiser 134).
    struct NumberOption {
        int index;                      // +0x0
        char name[32];                  // +0x4, its value's name in the key
        int defaultValue;               // +0x24
        int least;                      // +0x28
        int most;                       // +0x2c
    };
    class RegistryKey *m_key;           // +0x0, the game's key of the registry
    int m_numbers[20];                  // +0x4
    const NumberOption *m_numberTable;  // +0x54 (0xaaca40)
};

class SteamSystem {
public:
    static Result create();             // 0x4701f0
    static Result destroy();            // 0x4702e0, folded with Unit's
};

class SyncLogger;
extern SyncLogger *g_syncLogger;
class SyncLogger {
public:
    SyncLogger();                       // 0x7672f0
    static Result create()
    {
        g_syncLogger = new SyncLogger();
        return Result("", 0);
    }
    // 0x81e930: inline in SyncLogger's header, kept out of line (see above).
    static Result destroy();
    // 0x76bbb0: the line of the code that last held the random numbers unsafe
    // (+0x50); the first argument is not read.
    void FUN_0076bbb0(const char *file, int *line);
    // 0x76bc60: whether a category of the log is on (its entry in the table at
    // 0xaae410; category 2 only while +0x44 is clear).
    bool FUN_0076bc60(int category);
    // Not reconstructed yet: told that a game starts (0x76a4c0; the comm
    // handler's startGameState passes 1).
    void FUN_0076a4c0(int unk);
    // Not reconstructed yet: told by the world's destructor that the world
    // is gone (0x76e1b0).
    void FUN_0076e1b0();
    // Not reconstructed yet: the start (0) or the end (1) of a timed stretch
    // of a file's code, by its name (0x76dca0; the world player's "Host
    // create AI").
    void FUN_0076dca0(int end, const char *name, const char *file, int line);
    // 0x76ce40: the game's random numbers allowed (+0x48) or not; when not,
    // the place of the code that holds them unsafe kept (+0x4c, +0x50).
    // The world player's AI set-up holds them unsafe meanwhile.
    void FUN_0076ce40(bool allowed, const char *file, int line);
    // The log's mode set (+0x28; 0x76ce60) and a turn begun ("BEGIN TURN",
    // 0x76c0f0): the comm handler's doInGameCycle, each turn.
    void FUN_0076ce60(int mode);
    void FUN_0076c0f0(unsigned int turn);
    // commhandler.cpp's: two numbers (0x578400).
    void FUN_00578400(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const unsigned int &a1);
    // game/ui/votedialog.cpp's: a player and a literal text (0x6aeae0: the
    // template's instances for the texts' array types, folded into one; the
    // callers push the literal's address, as a pointer passed by value
    // does), a text and a player (0x6aecb0).
    void FUN_006aeae0(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const char *a1);
    void FUN_006aecb0(const char *file, int line, int category, const char *format, const char *const &a0,
                      const unsigned int &a1);
    // commhandler.cpp's: four numbers (0x5781d0).
    void FUN_005781d0(const char *file, int line, int category, const char *format, const int &a0,
                      const unsigned int &a1, const unsigned int &a2, const unsigned int &a3);
    // commhandler.cpp's: a player's turns acknowledged (0x5787e0).
    void FUN_005787e0(const char *file, int line, int category, const char *format, const int &a0,
                      const char *const &a1, const unsigned int &a2, const unsigned int &a3, const char *const &a4);
    // The log's template (SyncLogger's header) for a message with a file and
    // line, a category and a format; its instances lie in
    // game/basegame.cpp: none, one and two arguments.
    void FUN_0053ce20(const char *file, int line, int category, const char *format);
    // The instances game/world.cpp's new game calls: two floats (0x6881e0),
    // three (0x6883c0), and a monastery's parameters (0x6885e0).
    void FUN_006881e0(const char *file, int line, int category, const char *format, const float &a0,
                      const float &a1);
    void FUN_006883c0(const char *file, int line, int category, const char *format, const float &a0,
                      const float &a1, const float &a2);
    void FUN_006885e0(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const float &a2, const float &a3, const int &a4, const int &a5,
                      const unsigned int &a6);
    void FUN_0053cfe0(const char *file, int line, int category, const char *format, const int &a0);
    void FUN_0053d1a0(const char *file, int line, int category, const char *format, const int &a0, const int &a1);
    // command.cpp's: a unit of a command and an order's target logged
    // (0x804c40, 0x804eb0).
    void FUN_00804c40(const char *file, int line, int category, const char *format, const int &a0,
                      const String &a1, const int &a2, const float &a3, const float &a4, const float &a5);
    void FUN_00804eb0(const char *file, int line, int category, const char *format, const String &a0,
                      const int &a1, const String &a2, const float &a3, const float &a4, const float &a5);
    void FUN_0053d370(const char *file, int line, int category, const char *format, const int &a0,
                      const unsigned int &a1);
    void FUN_0053d540(const char *file, int line, int category, const char *format, const unsigned int &a0);
    // move_obj.cpp's: a text and a String (0x7f2550).
    void FUN_007f2550(const char *file, int line, int category, const char *format, const String &a0,
                      const String &a1);
    // move_obj.cpp's setGroupPath: a path's number, a target, a range and
    // a kind (0x8a05a0), and a point's index and place (0x7f1a80).
    void FUN_008a05a0(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const float &a2, const int &a3);
    void FUN_007f1a80(const char *file, int line, int category, const char *format, const int &a0,
                      const float &a1, const float &a2, const float &a3);
    // move_obj.cpp's addMove: its arguments (0x89f6f0) and a speed
    // (0x7f2150).
    void FUN_0089f6f0(const char *file, int line, int category, const char *format, const int &a0,
                      const float &a1, const float &a2, const float &a3, const float &a4, const int &a5,
                      const int &a6, const int &a7);
    void FUN_007f2150(const char *file, int line, int category, const char *format, const float &a0);
    // move_obj.cpp's slot 164: an object's number and two Strings
    // (0x8a1140).
    void FUN_008a1140(const char *file, int line, int category, const char *format, const int &a0,
                      const String &a1, const String &a2);
    // path.cpp's log of a path's numbers (0x7fdab0): six ints (0x7fc960),
    // two flags (0x7fd010), four ints (0x7fc730), the flags, state, range,
    // pause and count (0x7fd1e0), and an int and a float (0x7fcbd0).
    void FUN_007fc960(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2, const int &a3, const int &a4, const int &a5);
    void FUN_007fd010(const char *file, int line, int category, const char *format, const bool &a0,
                      const bool &a1);
    void FUN_007fc730(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2, const int &a3);
    void FUN_007fd1e0(const char *file, int line, int category, const char *format, const bool &a0,
                      const bool &a1, const bool &a2, const char *const &a3, const float &a4, const float &a5,
                      const int &a6);
    void FUN_007fcbd0(const char *file, int line, int category, const char *format, const int &a0,
                      const float &a1);
    // move_obj.cpp's path search (doIntelligentMovementUpdate): its object
    // and place (0x8a09e0), three ints (0x5ac7f0, com_sync.cpp's range),
    // a place and a radius (0x7f2310), an int and two floats (0x89f4e0), a
    // pause (0x89f9b0), a unit in the way (0x89fbc0), a yaw (0x89fea0),
    // three ints (0x8a07d0) and two (0x7f1cc0).
    void FUN_008a09e0(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const float &a1, const float &a2, const float &a3, const float &a4);
    void FUN_005ac7f0(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2);
    void FUN_007f2310(const char *file, int line, int category, const char *format, const float &a0,
                      const float &a1, const float &a2, const float &a3);
    void FUN_0089f4e0(const char *file, int line, int category, const char *format, const int &a0,
                      const float &a1, const float &a2);
    void FUN_0089f9b0(const char *file, int line, int category, const char *format, const int &a0,
                      const float &a1, const unsigned char &a2);
    void FUN_0089fbc0(const char *file, int line, int category, const char *format, const int &a0,
                      const char *const &a1, const float &a2, const float &a3, const float &a4, const float &a5,
                      const float &a6, const unsigned int &a7, const int &a8);
    void FUN_0089fea0(const char *file, int line, int category, const char *format, const float &a0,
                      const int &a1);
    void FUN_008a07d0(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2);
    void FUN_007f1cc0(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1);
    // motion.cpp's updateMovement: a unit in the group's way (0x7f1e90).
    void FUN_007f1e90(const char *file, int line, int category, const char *format, const int &a0,
                      const char *const &a1, const float &a2, const float &a3, const float &a4, const float &a5,
                      const float &a6, const unsigned int &a7);
    // move_obj.cpp's slot 180 (checkAcceleration): its object, place and
    // destination (0x8a0c40), and the centre of its turn, the way from it
    // and its length (0x8a0070).
    void FUN_008a0c40(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const float &a1, const float &a2, const float &a3, const float &a4, const float &a5,
                      const float &a6);
    void FUN_008a0070(const char *file, int line, int category, const char *format, const float &a0,
                      const float &a1, const float &a2, const float &a3, const float &a4, const float &a5,
                      const float &a6);
    // move_obj.cpp's slot 177 (calculateYawAngle): its object, the step,
    // the angle and two Strings (0x8a0ef0), and two vectors (0x8a0320).
    void FUN_008a0ef0(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const float &a1, const float &a2, const String &a3, const String &a4);
    void FUN_008a0320(const char *file, int line, int category, const char *format, const float &a0,
                      const float &a1, const float &a2, const float &a3, const float &a4, const float &a5);
    // motion.cpp's calculateYawAngle: one String (0x7666e0).
    void FUN_007666e0(const char *file, int line, int category, const char *format, const String &a0);
    // path.cpp's: a moving object's step logged (0x7fcda0).
    void FUN_007fcda0(const char *file, int line, int category, const char *format, const String &a0,
                      const int &a1, const int &a2, const float &a3, const String &a4, const float &a5);
    // The same for a String (0x5efbd0).
    void FUN_005efbd0(const char *file, int line, int category, const char *format, const String &a0);
    // The random map's script (randommapscriptcontrollerbase.cpp): a file, a
    // line and a text (0x5f8d00).
    void FUN_005f8d00(const char *file, int line, int category, const char *format, const char *const &a0,
                      const int &a1, const char *const &a2);
    // The instances the start of a level (launchlevel.cpp) calls, with a
    // slot's number (an unsigned long: its one-argument instance is not
    // basegame.cpp's unsigned int one), texts and counts.
    void FUN_0056b100(const char *file, int line, int category, const char *format, const unsigned long &a0);
    void FUN_0075c950(const char *file, int line, int category, const char *format, const unsigned long &a0,
                      const char *const &a1);
    void FUN_0075cb20(const char *file, int line, int category, const char *format, const unsigned long &a0,
                      const char *const &a1, const char *const &a2, const unsigned int &a3, const char *const &a4);
    void FUN_0075cd70(const char *file, int line, int category, const char *format, const unsigned long &a0,
                      const char *const &a1, const String &a2, const char *const &a3);
    void FUN_0075cfa0(const char *file, int line, int category, const char *format, const unsigned long &a0,
                      const String &a1);
    void FUN_005785d0(const char *file, int line, int category, const char *format, const unsigned long &a0,
                      const unsigned int &a1, const unsigned int &a2);
    void FUN_005ae1a0(const char *file, int line, int category, const char *format, const char *const &a0);
    // The random map's objects (game/randommap/rmm_obj.cpp): a line's
    // object, group flag, groups and land (0x5f5c60), one number (0x5acf60)
    // and a land's place, radii and index (0x5f60e0).
    void FUN_005f5c60(const char *file, int line, int category, const char *format, const int &a0,
                      const unsigned char &a1, const int &a2, const int &a3);
    void FUN_005acf60(const char *file, int line, int category, const char *format, const int &a0);
    // com_sync.cpp's: an unsigned long (0x5ad120; 0x5acf60's is a long).
    void FUN_005ad120(const char *file, int line, int category, const char *format, const unsigned long &a0);
    // And its out-of-sync checks' and their log's (0x5ae6f0, 0x5aea50): a
    // game's id (0x5ae360), a record added (0x5adb40) and one listed
    // (0x5aca00), two numbers (0x5ad2e0), three (0x5ad720), six
    // (0x5ad4b0) and seven (0x5accd0), a player's resignation (0x5ade10), a
    // double (0x5adfe0) and the Windows version (0x5ad930).
    // com_q.cpp's: the command GetNextItemOrdered gives (0x5aabe0; its
    // first argument goes by value).
    void FUN_005aabe0(const char *file, int line, int category, const char *format, const char *a0,
                      const unsigned int &a1, const unsigned int &a2, const unsigned int &a3);
    void FUN_005ae360(const char *file, int line, int category, const char *format,
                      const unsigned long long &a0);
    void FUN_005adb40(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const int &a1, const int &a2, const int &a3, const int &a4, const int &a5, const int &a6,
                      const int &a7, const int &a8);
    void FUN_005aca00(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2, const int &a3, const int &a4, const unsigned int &a5,
                      const int &a6, const int &a7, const int &a8);
    void FUN_005ad2e0(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1);
    void FUN_005ad720(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2);
    void FUN_005ad4b0(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2, const int &a3, const int &a4, const int &a5);
    void FUN_005accd0(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const int &a1, const int &a2, const int &a3, const int &a4, const int &a5, const int &a6);
    void FUN_005ade10(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const char &a1);
    void FUN_005adfe0(const char *file, int line, int category, const char *format, const double &a0);
    void FUN_005ad930(const char *file, int line, int category, const char *format, const unsigned long &a0,
                      const unsigned long &a1, const unsigned long &a2);
    // The world player's checksums (worldplayerbase.cpp's 0x74e230): its
    // index and name (0x74a5f0), an attribute (0x74a130), an object
    // (0x74a300).
    void FUN_0074a5f0(const char *file, int line, int category, const char *format, const int &a0,
                      const String &a1);
    void FUN_0074a130(const char *file, int line, int category, const char *format, const int &a0,
                      const float &a1);
    void FUN_0074a300(const char *file, int line, int category, const char *format, const String &a0,
                      const int &a1, const int &a2, const float &a3, const String &a4, const String &a5,
                      const String &a6, const unsigned char &a7, const int &a8, const int &a9);
    void FUN_005f60e0(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2, const int &a3, const int &a4);
    // And its placings': a land's object, group flag, place and index
    // (0x5f5e90), a group's object, place and player (0x5f6330), an object at
    // a place (0x5f6560).
    void FUN_005f5e90(const char *file, int line, int category, const char *format, const int &a0,
                      const unsigned char &a1, const int &a2, const int &a3, const int &a4);
    void FUN_005f6330(const char *file, int line, int category, const char *format, const int &a0,
                      const int &a1, const int &a2, const int &a3);
    void FUN_005f6560(const char *file, int line, int category, const char *format, const int &a0,
                      const float &a1, const float &a2);
    // An object's setup (stat_obj.cpp's init, 0x8b0f60): its master's name,
    // its id, its master's id, its place and its owner's name.
    void FUN_008b0f60(const char *file, int line, int category, const char *format, const String &a0,
                      const int &a1, const short &a2, const float &a3, const float &a4, const float &a5,
                      const String &a6);
    // An active sprite's setup (asprite.cpp, 0x82f8d0): its sprite's name,
    // the object's id and its master's name.
    void FUN_0082f8d0(const char *file, int line, int category, const char *format, const char (&a0)[21],
                      const int &a1, const char *const &a2);
    // The world's time moved on (game/baseworld.cpp's 0x72d150).
    void FUN_00728ea0(const char *file, int line, int category, const char *format, const unsigned int &a0,
                      const unsigned long &a1);
    // The world's restrictions' kinds (game/baseworld.cpp's 0x737e30).
    void FUN_00729070(const char *file, int line, int category, const char *format, const int &a0,
                      const char *const &a1, const int &a2);
    void FUN_0075d170(const char *file, int line, int category, const char *format, const char *const &a0,
                      const int &a1, const unsigned int &a2, const int &a3);
    void *unk_0x0;
    char unk_0x4[0x20];
    // +0x24: the turn the last "BEGIN TURN" gave (0x76c0f0; the clock's
    // text shows it in a multiplayer game, game/ui/tribepaneltime.cpp).
    unsigned int m_turn;
    char unk_0x28[0x4];
    // +0x2c: the world's load of a saved game tells the log of a game's
    // start (FUN_0076a4c0 with 2) unless it is 1 or 3.
    int unk_0x2c;
    char unk_0x30[5];
    // +0x35: a desync is told with a question (else with a notice:
    // TRIBE_Command::executeGame).
    bool unk_0x35;
    char unk_0x36[0xe];
    // +0x44: while set, category 2 is off, and the world's turn times its
    // update ("baseworld update").
    unsigned int unk_0x44;
    // +0x48, true from the constructor on: the game's random numbers may be
    // used; debug_rand and debug_srand complain while it is false.
    bool unk_0x48;
    char unk_0x49[3];
    const char *unk_0x4c;   // +0x4c, see FUN_0076ce40
    int unk_0x50;           // +0x50
    char unk_0x54[0x40];
    // +0x94, a random seed the log's settings give the host, or a negative
    // number for none (the start of a level reads it directly).
    int m_explicitRandomSeed;
    // +0x98, a random seed the log's settings give the world's new game, or a
    // negative number for none ("Using explicity random seed %d for game
    // from SyncLogger settings").
    int m_explicitGameRandomSeed;
    // +0x9c, a random seed the log's settings give the random map's making,
    // or a negative number for none ("Using explicity random seed %d for
    // map from SyncLogger settings", TRIBE_Map's 0x861b00).
    int m_explicitMapRandomSeed;
    char unk_0xa0[0x4];
    // +0xa4: the first turn found out of step, 0 before (the synchroniser's
    // check of a record, game/comm/com_sync.cpp's 0x5aeff0, sets it once).
    unsigned int m_firstOutOfSyncTurn;
    char unk_0xa8[0xc];
    // +0xb4 to +0xc4, the statistics of the computer players' gathered
    // orders (RGE_Command::flushAIOrders): the total, the most in one turn
    // and that turn, the count of the current turn and that turn.
    unsigned int m_aiOrdersTotal;               // +0xb4
    unsigned int m_aiOrdersMost;                // +0xb8
    unsigned int m_aiOrdersMostTurn;            // +0xbc
    unsigned int m_aiOrdersThisTurn;            // +0xc0
    unsigned int m_aiOrdersTurn;                // +0xc4
    char unk_0xc8[0x90];
};

class TOSServices;
extern TOSServices *g_osServices;
class TOSServices {
public:
    TOSServices();                      // 0x82ae00
    ~TOSServices();                     // 0x82ae80
    // 0x82b180: shows the player an error.
    void showError(int unk, const char *title, const char *message, const char *file, int line);
    // The time of day as the operating system gives it (12 bytes; the date
    // and time class at 0x4375a0 has the same six fields).
    struct TimeOfDay {
        unsigned short year;     // +0x0
        unsigned short month;    // +0x2
        unsigned short day;      // +0x4
        unsigned short hour;     // +0x6
        unsigned short minute;   // +0x8
        unsigned short second;   // +0xa
    };
    // 0x82b3a0: the time of day.
    TimeOfDay getTimeOfDay();
    // The date as the operating system gives it (6 bytes: the first three
    // fields of the time of day).
    struct CalendarDate {
        unsigned short year;     // +0x0
        unsigned short month;    // +0x2, 1 for January
        unsigned short day;      // +0x4
    };
    // Not reconstructed yet: today's date (0x82b360; the world's new game
    // names its autosave with it).
    CalendarDate getDate();
    // 0x82aee0: the bits per pixel of the primary display; 0x82af10: the
    // desktop's size.
    unsigned int getDisplayBitsPerPixel();
    void getDesktopSize(unsigned int *width, unsigned int *height);
    // 0x4c8ad0: keeps the game's window (+0xc).
    void FUN_004c8ad0(HWND window);
    static Result create()
    {
        g_osServices = new TOSServices();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_osServices;
        g_osServices = NULL;
        return Result("", 0);
    }
    void *unk_0x0;
    char unk_0x4[0x8];
    HWND m_window;                       // +0xc, the game's window
};

class ToolManager {
public:
    static Result create();             // 0x7cb6b0
    static Result destroy();            // 0x7cbaa0
    static ToolManager *get(); // the instance
    void onFileSystemReady();                // tells the tools the file system is ready
    // 0x7cb780: runs a task of the tools (the command-line tools' and the
    // main menu's "Modify Scenario Dependencies"), reporting to a log.
    void runTask(class ToolTask *task);
};

class DlcOptions;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;

// A player of the world: WorldPlayerBase and WorldPlayer
// (game/world/worldplayerbase.h, game/world/worldplayer.h).
class CommPlayer;
#include "game/world/worldplayer.h"


class GameOptions;
// game/settings/gameoptionsplayer.h's index of a player in the world.
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;

// The world (BaseWorld, World), its map and the classes it owns:
// game/baseworld.h and game/world.h.
#include "game/world.h"

class GameOptions;

// The header of a saved game (SaveGameFileHeader): its own header now,
// game/filetypes/savegame/savegamefileheader.h.
#include "game/filetypes/savegame/savegamefileheader.h"

// Stream: engine/serialize/stream.h.

// A key of the registry (class name not known; 0x110 bytes, a class that
// /sdl zeroes before its constructor).
class RegistryKey {
public:
    RegistryKey(const char *path);      // 0x82c810, opens or makes the key
    ~RegistryKey();                     // 0x82c8a0
    // 0x82c9d0: a REG_SZ value of a name read (RegQueryValueExA, 0xff
    // bytes at most) into m_text, which it returns (NULL when the read
    // fails): from the user's key (+0x4) when `user` is set, else from the
    // machine's read-only key (+0x8).
    const char *getStringValue(bool user, const char *name);
    // 0x82ca30, 0x82ca70: a binary (REG_BINARY) and a text (REG_SZ) value
    // set, in the user's key (+0x4) when `user` is set, else in the
    // machine's (+0x0).
    bool setBinaryValue(bool user, const char *name, const void *data, int size);
    bool setStringValue(bool user, const char *name, const char *text, int size);
    // 0x82cab0: sets a number value (REG_DWORD) of a name, in the second
    // handle (+0x4) when `second` is set, else in the first.
    bool setNumberValue(bool second, const char *name, int value);
    // The constructor opens (or makes) the path in three keys: the
    // machine's with all access, the user's, the machine's to read.
    HKEY m_machineKey;                  // +0x0, under HKEY_LOCAL_MACHINE
    HKEY m_userKey;                     // +0x4, under HKEY_CURRENT_USER
    HKEY m_machineReadKey;              // +0x8, under HKEY_LOCAL_MACHINE, KEY_QUERY_VALUE
    DWORD m_disposition;                // +0xc, RegCreateKeyExA's, of the last key opened
    char m_text[0x100];                 // +0x10, the last text read
};

// The debugging log (TDebuggingLog, by RTTI; 0xcf0 bytes). Slot 0 is its
// deleting destructor.
class TDebuggingLog {
public:
    TDebuggingLog();                                        // 0x8191b0
    virtual ~TDebuggingLog();                               // slot 0
    void setLogToFile(int unk);
    void setLogToOutput(int unk);
    void setTimestampMilliseconds(int unk);
    int m_timestampMilliseconds;        // +0x4, 1: the times in milliseconds (0x819470 stores the flag)
    char unk_0x8[0xce0];
    // +0xce8: the log's file, closed with fclose (0x8192c0). A pointer
    // member: /sdl has the new'd log zeroed before its constructor
    // (0x542220's memset of 0xcf0 bytes), which a class of ints only is not.
    FILE *m_file;
    int unk_0xcec;                      // +0xcec
};

#if AOE2_LAYOUT_CHECKS
// The sizes the binary allocates.
static_assert(offsetof(RegistryKey, m_text) == 0x10, "");
static_assert(sizeof(RegistryKey) == 0x110, "");
static_assert(offsetof(TDebuggingLog, m_timestampMilliseconds) == 0x4, "");
static_assert(offsetof(TDebuggingLog, m_file) == 0xce8, "");
static_assert(sizeof(TDebuggingLog) == 0xcf0, "");
static_assert(offsetof(ModManager, m_modsReady) == 0x462, "");
static_assert(offsetof(ModManager, m_iconAny) == 0x464, "");
static_assert(offsetof(ModManager, m_iconUnpublished) == 0x47c, "");
static_assert(sizeof(ModManager) == 0x480, "");
static_assert(offsetof(ModPackage, m_name) == 0x4, "");
static_assert(offsetof(ModPackage, unk_0x20) == 0x20, "");
static_assert(offsetof(ModPackage, unk_0x3f4) == 0x3f4, "");
static_assert(offsetof(ModPackage, unk_0x408) == 0x408, "");
static_assert(offsetof(ModPackage, m_isEnabled) == 0x418, "");
static_assert(offsetof(ModPackage, unk_0x41c) == 0x41c, "");
static_assert(offsetof(ModPackage, unk_0x434) == 0x434, "");
static_assert(sizeof(ModPackage) == 0x440, "");
static_assert(sizeof(RegistryOptions) == 0x58, "");
static_assert(offsetof(RegistryOptions, m_numbers) == 0x4, "");
static_assert(offsetof(RegistryOptions, m_numberTable) == 0x54, "");
static_assert(sizeof(RegistryOptions::NumberOption) == 0x30, "");
static_assert(sizeof(SyncLogger) == 0x158, "");
static_assert(sizeof(TOSServices) == 0x10, "");
static_assert(offsetof(SyncLogger, unk_0x48) == 0x48, "");
static_assert(offsetof(SyncLogger, unk_0x35) == 0x35, "");
#endif

// A buffer of 100 characters for a number written as text (0xada368).
extern char DAT_00ada368[100];
// The distance between a repairer and its target, less 2 (TRIBE_Action_Repair
// keeps it here; nothing else reads it).
extern float g_repairDistance;

// The eight neighbours of a tile, as steps in x (0xab1b5c) and y
// (0xab1b7c): (1, 0) first, then each next one around.
extern int DAT_00ab1b5c[8];
extern int DAT_00ab1b7c[8];


// Whether a master is a farm's (0x32 or 0x4a3; 0x4aa9c0, __cdecl, among
// RGE_Action_Gather's code: written in act_gath.cpp under this name).
bool FUN_004aa9c0(int id);

// Whether the units' debugging log is on (0xaeefd0: nothing in the
// executable sets it), and the unit whose lines it takes (0xaad42c), -1
// for every unit (RGE_Static_Object::logDebug).
extern int DAT_00aeefd0;
extern int DAT_00aad42c;

// The size of a form's buttons (0xaaceb4, 125, and 0xaaceb8, 30;
// ui::FormLayout::createButtons, engine/ui/formfield.cpp).
extern int DAT_00aaceb4;
extern int DAT_00aaceb8;

// A switch the construction AI tests (0xaeefc8: nothing in the executable
// sets it): 1 lets every place do (TribeConstructionAIModule).
extern int DAT_00aeefc8;

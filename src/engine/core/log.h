// log.h: the engine's log. Every part of the game writes its messages to a
// channel of the one log (Loggg), named by the caller ("Main", ...); each
// channel is a text file in this session's folder of logs,
// "<logs>\<year>.<month>.<day>-<hour><minute>.<second>\<channel>.txt".
//
// Original path: not known; engine/core/log.h is provisional. The class name
// Loggg is from RTTI (Singleton<Loggg>), as are LogProxy and
// DebugOutputLogger. "channel" is the original's word (the LOGCONSOLE
// option's description); Loggg::Channel and every member name are ours.
//
// A log call names the source file (as a wide string) and line it comes from,
// the channel, whether the message ends a line, the message's format and its
// arguments: Loggg::log, a function template of this header. The executable
// calls its instances, one per list of argument types, out of line (they are
// templates not declared inline, so the first file that uses one holds it):
// 0x49b5b0 is the one without arguments, 0x49b6a0 the one for a String,
// 0x7d36f0 the one for an unsigned 64-bit number and a text. Each finds the
// channel and hands on to Channel::log, the template that formats the message
// (0x49b500, 0x49b5e0 and 0x7d3610 for the same three). Every call in the
// executable passes true for the line end. The message is made with String's
// formatting constructors (a String of the format alone without arguments),
// so each argument becomes a FormatArgument where it is formatted. Scored
// with a scratch file that repeats these addresses on explicit
// instantiations: the six are the same bytes.
//
// The log writes only to its files. The LOGCONSOLE option marks a channel
// for the console (Channel::m_console), but nothing in this build reads the
// mark.

#pragma once

#include <stdio.h>
#include <string.h>

#include "engine/core/intrusivetree.h"
#include "engine/core/strformat.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class CommandLine;

// What some parts of the engine report to (LogProxy, by RTTI): a single
// virtual function that takes a message. The parts that take one are handed
// the proxy by their caller; DebugOutputLogger drops the messages in this
// build. The log itself does not use them.
class LogProxy {
public:
    virtual void log(const char *message) = 0;
    virtual ~LogProxy() = default;

    // A message formatted with formatString (keyvaluefileparser.h), then
    // reported. A template: each file that uses it defines it (the file
    // upgrade's instance is 0x5edac0). The name is ours, with a capital
    // initial as its instance sorts in front of the standard library's.
    template <typename... Arguments>
    void Log(const char *format, Arguments... arguments);
};

class DebugOutputLogger : public LogProxy {
public:
    // 0x43a3d0 (folded)
    virtual void log(const char *message) {}
};

// The log (0xacf8f8), created by Loggg::create and destroyed by
// Loggg::destroy.
class Loggg;
extern Loggg *g_log;

class Loggg {
public:
    // A channel of the log: its file, opened when the first message comes.
    class Channel {
    public:
        // The file of the channel `name` in the folder `directory`.
        Channel(const char *directory, String name);                       // 0x42b3d0
        // Closes the file.
        ~Channel();                                                         // 0x42ba30

        // Closes the file; the next message opens it again.
        void close();                                                       // 0x42c100
        // Appends a message to the file, and a line end unless `newLine` is
        // false or the message ends with one. The source file and line are
        // not written.
        void write(const wchar_t *file, int line, bool newLine, const char *message); // 0x42c850

        // Formats a message and writes it.
        template <typename... Arguments>
        void log(const wchar_t *file, int line, bool newLine, const char *format, const Arguments &... arguments);

        String m_name;              // +0x0
        String m_path;              // +0xc, the file
        FILE *m_file;               // +0x18, null until a message comes
        // +0x1c, set by the LOGCONSOLE option. Nothing reads it in this
        // build: the messages only go to the files.
        bool m_console;
        IntrusiveTreeLink m_link;   // +0x20, in Loggg::m_channels
    };

    // Orders the channels by their names, as strcmp does.
    struct ChannelNameOrder {
        int operator()(const Channel &channel, const Channel &other) const
        {
            return strcmp(channel.m_name.cString(), other.m_name.cString());
        }
        int operator()(const Channel &channel, const String &name) const
        {
            return strcmp(channel.m_name.cString(), name.cString());
        }
    };

    // Makes this session's folder of logs (and the folder of logs, when there
    // is none), and deletes all but the ten newest sessions' folders. A
    // folder that cannot be made ends the program.
    Loggg();                                                                // 0x42b500

    // Creates the log, then runs the callbacks of the log's options that
    // were given on the command line.
    static Result create();                                                 // 0x42c690
    // Deletes the log, which closes its files.
    static Result destroy();                                                // 0x42c780
    // Adds the log's options to the command line.
    static void addOptions(CommandLine *commandLine);                       // 0x42c760

    // Closes the files of all channels.
    void closeFiles();                                                      // 0x42c120
    // Deletes the folders of the sessions before the ten newest.
    void deleteOldSessions();                                               // 0x42c150
    // The channel of that name, made the first time it is asked for.
    Channel *getChannel(const char *name);                                  // 0x42c570
    // This session's folder of logs, and its name (with a '\' at the end).
    const char *getDirectory() const;                                       // 0x42c670
    const char *getSessionName() const;                                     // 0x42c680

    // Logs a message to a channel; see the top of this file.
    template <typename... Arguments>
    void log(const wchar_t *file, int line, const char *channel, bool newLine, const char *format,
             const Arguments &... arguments);

    // +0x0, owns the channels
    IntrusiveTree<Channel, &Channel::m_link, ChannelNameOrder, true> m_channels;
    String m_directory;     // +0x20, "<logs>\<session>\"
    String m_sessionName;   // +0x2c, "<year>.<month>.<day>-<hour><minute>.<second>\"
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Loggg::Channel, m_path) == 0xc, "");
static_assert(offsetof(Loggg::Channel, m_file) == 0x18, "");
static_assert(offsetof(Loggg::Channel, m_console) == 0x1c, "");
static_assert(offsetof(Loggg::Channel, m_link) == 0x20, "");
static_assert(sizeof(Loggg::Channel) == 0x30, "");
static_assert(offsetof(Loggg, m_directory) == 0x20, "");
static_assert(offsetof(Loggg, m_sessionName) == 0x2c, "");
static_assert(sizeof(Loggg) == 0x38, "");
#endif

// 0x49b500 (no arguments), 0x49b5e0 (String), 0x7d3610 (unsigned long long,
// const char *)
template <typename... Arguments>
void Loggg::Channel::log(const wchar_t *file, int line, bool newLine, const char *format,
                         const Arguments &... arguments)
{
    String message(format, arguments...);
    write(file, line, newLine, message.cString());
}

// 0x49b5b0 (no arguments), 0x49b6a0 (String), 0x7d36f0 (unsigned long long,
// const char *)
template <typename... Arguments>
void Loggg::log(const wchar_t *file, int line, const char *channel, bool newLine, const char *format,
                const Arguments &... arguments)
{
    getChannel(channel)->log(file, line, newLine, format, arguments...);
}

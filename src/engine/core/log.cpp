// log.cpp: the engine's log (log.h).
//
// The file runs from 0x42b280 to 0x42c8e0; a file of three functions of a
// Mersenne twister follows (0x42c8e0 to 0x42ca30, with the static initialiser
// 128), then engine/core/strformat.cpp. In front of it lies indent.cpp. The
// static initialisers 126 and 127 (0x40fe50, 0x40ff10) make its category and
// option, and its data runs from the option classes' virtual tables
// (0x9ae490) to "ab+".
//
// The compiler emits a file's functions in the order of their decorated
// names; here the ones the static option needs come first, out of that order
// (the deleting destructors of ValueCommandLineHandler and
// StringCommandLineHandler, 0x42b280 and 0x42b2f0, then the lambda's
// std::function members), as errors.cpp's lambda's do. The names here are
// ours and do not all fit the order: a name between "closeFiles" and
// "create" for each of 0x42c150 to 0x42c680 reads badly.
//
// Not written here, as they come from templates or from the compiler:
//   0x42b280, 0x42b2f0     the deleting destructors of ValueCommandLineHandler
//                          and StringCommandLineHandler
//   0x42b390, 0x42b3c0     std::function's _Copy/_Move (folded) and
//                          _Target_type for the lambda (0x42b3a0 is its body)
//   0x42b880               ~shared_ptr<Result::FailureInfo>
//   0x42b8b0, 0x42b960     the destructors of std::vector<std::string> and
//                          std::vector<TFileInfo>
//   0x42bab0, 0x42bb30     Result's and TFileInfo's implicit destructors,
//   0x42bb80               ValueCommandLineHandler's, kept out of line for
//                          the unwinding
// 0x42c680 (getSessionName) is also the code of other classes' getters the
// linker folded with it (the AI's calls at 0x52c640 and on).

// fopen, as the original calls it (the secure C runtime would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "engine/core/log.h"

#include <stdio.h>
#include <string.h>

#include <string>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/errors.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/strformat.h"
#include "engine/filesystem.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// Defined here.

Loggg *g_log;

// 0x40fe50 (static initialiser 126)
// The log's options. LOGCONSOLE=<channel> marks a channel for the console.
static CommandLineCategory s_options("Log");

// 0x40ff10 (static initialiser 127), 0x42b3a0 (lambda)
static StringCommandLineHandler s_consoleOption(&s_options, "LOGCONSOLE", "Log a specific channel to the console window",
                                                [](const String &channel) {
                                                    g_log->getChannel(channel.cString())->m_console = true;
                                                });


// 0x42b280 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ValueCommandLineHandler::~ValueCommandLineHandler);

// 0x42b2f0 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(StringCommandLineHandler::~StringCommandLineHandler);

// 0x42b3d0
// The path is formatted twice: the second time it is the format, with the
// mode the file was once opened with ("wb+") as its argument, which changes
// nothing as long as the path holds no '%'.
Loggg::Channel::Channel(const char *directory, String name)
    : m_name(std::move(name)),
      m_path(String("%s%s.txt", directory, m_name.cString()).cString(), "wb+"),
      m_file(NULL),
      m_console(false)
{
}

// 0x42b500
Loggg::Loggg()
{
    FatalOnFailure(g_fileSystem->AddStoragePoint(StoragePoint::LOG_FILES, String("Logs\\"), StoragePoint::ROOT, 6));
    TOSServices::TimeOfDay now = g_osServices->getTimeOfDay();
    const char *logs = g_fileSystem->GetStoragePointPath(StoragePoint::LOG_FILES).cString();
    m_sessionName.Format("%04d.%02d.%02d-%02d%02d.%02d\\", now.year, now.month, now.day, now.hour, now.minute,
                         now.second);
    m_directory = String("%s%s", logs, m_sessionName.cString());
    if (!g_fileSystem->DirectoryExists(m_directory.cString(), StoragePoint::NONE))
        FatalOnFailure(g_fileSystem->CreateDirectory(m_directory.cString(), StoragePoint::NONE));
    deleteOldSessions();
}

// 0x42b860
template
IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::~IntrusiveTree();

// 0x42b870
// The destructor of the static category's tree of options.
template
IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::~IntrusiveTree();

// 0x42ba30
Loggg::Channel::~Channel()
{
    if (m_file != NULL) {
        fflush(m_file);
        fclose(m_file);
    }
}

// 0x42bb30
// TFileInfo's destructor (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(TFileInfo::~TFileInfo);

// 0x42bbe0
template
Loggg::Channel *IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::Find<String>(const String &key);

// 0x42bd10
template
Loggg::Channel *IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::FromLink(IntrusiveTreeLink *link);

// 0x42bd20
template
Loggg::Channel *IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::GetFirst();

// 0x42bd60
template
Loggg::Channel *IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::GetNext(Loggg::Channel *element);

// 0x42bda0
template
void IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::Insert(Loggg::Channel *element);

// 0x42be90
template
void IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::InsertHelp(IntrusiveTreeLink *z);

// 0x42bf80
template
void IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::Remove(Loggg::Channel *element);

// 0x42c050
template
void IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::RemoveAll();

// 0x42c0a0
template
void IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::RemoveAll();

// 0x42c0f0
template
IntrusiveTreeLink *IntrusiveTree<Loggg::Channel, &Loggg::Channel::m_link, Loggg::ChannelNameOrder, true>::ToLink(Loggg::Channel *element);

// 0x42c100
void Loggg::Channel::close()
{
    if (m_file != NULL) {
        fclose(m_file);
        m_file = NULL;
    }
}

// 0x42c120
void Loggg::closeFiles()
{
    for (Channel *channel = m_channels.GetFirst(); channel != NULL; channel = m_channels.GetNext(channel))
        channel->close();
}

// 0x42c150
// The sessions' folders are listed oldest first (by their names, which are
// their dates). Whether a folder was deleted is not looked at; converting the
// result to bool marks it inspected.
//
// Same calls and branches (same 0.88). TODO(decomp): after the result of the
// deletion is destroyed, the executable tests it again and, by its value,
// destroys one of two String temporaries (at -0xec and -0xf8) if a flag says
// it was made; nothing sets the flags. That is the cleanup of a conditional
// expression whose two branches each made a String, of which only the cleanup
// survived (a log message compiled out?); the forms tried here (a conditional
// expression discarded, inside __noop) either keep the branches or drop the
// cleanup too. 
void Loggg::deleteOldSessions()
{
    std::vector<TFileInfo> sessions;
    StringList folders;
    g_fileSystem->FindAllMatchingFiles("*", StoragePoint::LOG_FILES, &sessions, &folders, (FindFlags)3);
    unsigned int count = sessions.size();
    if (count > 10) {
        for (unsigned int i = 0; i < count - 10; i++) {
            TFileInfo session = sessions[i];
            String folder = *folders.get(session.directory);
            String name = session.name;
            String path("%s%s", folder, name);
            bool deleted = g_fileSystem->DeleteDirectory(path.cString(), (DeleteRule)2, StoragePoint::NONE);
            static_cast<void>(deleted);
        }
    }
}

// 0x42c570
Loggg::Channel *Loggg::getChannel(const char *name)
{
    Channel *channel = m_channels.Find(String(name));
    if (channel == NULL) {
        channel = new Channel(getDirectory(), name);
        m_channels.Insert(channel);
    }
    return channel;
}

// 0x42c670
const char *Loggg::getDirectory() const
{
    return m_directory.cString();
}

// 0x42c680
const char *Loggg::getSessionName() const
{
    return m_sessionName.cString();
}

// 0x42c690
Result Loggg::create()
{
    g_log = new Loggg();
    s_options.apply();
    return Result();
}

// 0x42c760
void Loggg::addOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_options);
}

// 0x42c780
Result Loggg::destroy()
{
    delete g_log;
    g_log = NULL;
    return Result();
}

// 0x42c850
void Loggg::Channel::write(const wchar_t *file, int line, bool newLine, const char *message)
{
    size_t length = strlen(message);
    if (length == 0)
        return;
    if (m_file == NULL)
        m_file = fopen(m_path.cString(), "ab+");
    bool ended = !newLine || message[length - 1] == '\n';
    if (m_file != NULL) {
        fwrite(message, strlen(message), 1, m_file);
        if (!ended)
            fwrite("\n", 1, 1, m_file);
    }
}

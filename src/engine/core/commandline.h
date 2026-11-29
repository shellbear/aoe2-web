// commandline.h: the program's command line and the options the engine's
// parts take from it.
//
// Original path: not known. The classes of the options are named by RTTI
// (CommandLineHandler, FlagCommandLineHandler, ValueCommandLineHandler,
// NumberCommandLineHandler, StringCommandLineHandler); CommandLine,
// CommandLineCategory and CommandLineOption, the file names
// engine/core/commandline.cpp and engine/core/commandlinehandler.cpp and the
// names of all members are ours.
//
// How it works: each part of the engine that takes options has a category
// (a static CommandLineCategory, named after the part) and static handlers
// that put themselves in it, one per option. At start-up the engine creates
// the one CommandLine, has each part add its category to it, and hands it the
// text the program was started with. parse() cuts the text at its spaces and
// lets every handler look for its option among the words. When a part is
// ready it calls its category's apply(), which runs the callback of each of
// its options that was given.
//
// The handlers of a category are ordered by name. A name may be taken by
// handlers of several categories: CommandLine keeps, for each name, the
// handlers that have it (CommandLineOption). help() gives the text that
// describes an option; nothing that is left in this build calls it.

#pragma once

#include <string.h>

#include <functional>
#include <vector>

#include "engine/core/intrusivetree.h"
#include "engine/strings/strings.h"

class CommandLine;
class CommandLineCategory;

// The command line (0xace57c): its constructor sets it, its destructor
// clears it.
extern CommandLine *g_commandLine;

// Orders the objects of the command line by their names, as strcmp does.
struct CommandLineNameOrder {
    template <typename T>
    int operator()(const T &element, const T &other) const
    {
        return strcmp(element.m_name.cString(), other.m_name.cString());
    }
    template <typename T>
    int operator()(const T &element, const String &name) const
    {
        return strcmp(element.m_name.cString(), name.cString());
    }
};

// One option of the command line: a word to look for, what it means, and what
// to do with it.
class CommandLineHandler {
public:
    // Puts the handler in its category.
    CommandLineHandler(CommandLineCategory *category, const String &name, const String &description);
    // Takes the handler out of its category.
    virtual ~CommandLineHandler();

    // Looks for the option among the words of the command line.
    virtual void parse(const std::vector<String> &arguments) = 0;
    // Runs the option's callback if the option was given.
    virtual void apply() const = 0;
    // The option described for the player, indented by `depth` steps. The
    // slot is pure, but it has a body: the name and the description, which
    // each handler's own help() starts with.
    virtual String help(int depth) const = 0;

    IntrusiveTreeLink m_categoryLink;  // +0x4, in the category's handlers
    IntrusiveTreeLink m_optionLink;    // +0x14, among the handlers of the same name
    String m_name;                     // +0x24, the word on the command line
    String m_description;              // +0x30
    CommandLineCategory *m_category;   // +0x3c
};

// The handlers of one part of the engine. The parts define theirs as static
// objects and add them to the command line at start-up.
class CommandLineCategory {
public:
    CommandLineCategory(const String &name) : m_name(name) {}

    // Runs the callbacks of the options that were given; a part calls it
    // when it is ready for them.
    void apply() const;
    // Lets every handler look for its option.
    void parse(const std::vector<String> &arguments);

    IntrusiveTreeLink m_link;      // +0x0, in CommandLine::m_categories
    IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder>
        m_handlers;                // +0x10
    String m_name;                 // +0x30
};

// The handlers that take one name, whatever their category. CommandLine
// creates and owns them.
class CommandLineOption {
public:
    CommandLineOption(const String &name) : m_name(name) {}

    IntrusiveTreeLink m_link;      // +0x0, in CommandLine::m_options
    IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder>
        m_handlers;                // +0x10
    String m_name;                 // +0x30
};

// The command line. The engine's start-up creates the one there is
// (FUN_0081c540) and its shutdown deletes it (FUN_0081e770), which inlines
// the destructor.
class CommandLine {
public:
    CommandLine();
    ~CommandLine() { g_commandLine = NULL; }

    // Adds a part's category, and its handlers under their names.
    void addCategory(CommandLineCategory *category);
    // The words the program was started with, each followed by a space;
    // "none" when there were none. Main logs it.
    String getLaunchOptions() const;
    // Cuts the text the program was started with into words at its spaces,
    // and lets every handler look for its option among them.
    void parse(const char *commandLine);

    std::vector<String> m_arguments;   // +0x0, the words, in order
    IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder>
        m_categories;                  // +0xc
    IntrusiveTree<CommandLineOption, &CommandLineOption::m_link, CommandLineNameOrder, true>
        m_options;                     // +0x2c
};

// An option that is given or not: the word itself. Its deleting destructor
// (0x4717a0) lies in the first file that creates one.
//
// The handlers below take their name and description as texts: the Strings
// CommandLineHandler's constructor takes are made for that call and
// destroyed right after it, in the static initialisers that make the options
// and in the constructors' out-of-line copies (0x53de60, 0x53e0f0, 0x53e270).
class FlagCommandLineHandler : public CommandLineHandler {
public:
    FlagCommandLineHandler(CommandLineCategory *category, const char *name, const char *description,
                           std::function<void()> callback = std::function<void()>())
        : CommandLineHandler(category, name, description), m_set(false), m_callback(std::move(callback))
    {
    }

    void parse(const std::vector<String> &arguments) override;
    void apply() const override;
    String help(int depth) const override;

    bool m_set;                         // +0x40, the word was given
    std::function<void()> m_callback;   // +0x48
};

// An option with a value: the name, '=' and the value, as one word.
class ValueCommandLineHandler : public CommandLineHandler {
public:
    ValueCommandLineHandler(CommandLineCategory *category, const char *name, const char *description)
        : CommandLineHandler(category, name, description), m_set(false)
    {
    }

    void parse(const std::vector<String> &arguments) override;
    String help(int depth) const override;
    // What help() shows for the value.
    virtual String valueSyntax() const = 0;

    // A copy of the value; 0x7619a0 is a copy the compiler kept out of line.
    String getValue() const { return m_value; }

    bool m_set;        // +0x40, the option was given
    String m_value;    // +0x44, the text behind the '='
};

// An option whose value is a number. It has no callback: the parts read the
// value when they need it.
class NumberCommandLineHandler : public ValueCommandLineHandler {
public:
    NumberCommandLineHandler(CommandLineCategory *category, const char *name, const char *description)
        : ValueCommandLineHandler(category, name, description)
    {
    }

    // The linker folded it with the game's other empty functions (0x44a090).
    void apply() const override {}
    String valueSyntax() const override;

    // The number: the value read as a number, without its fraction. The
    // compiler kept it out of line (0x62f2f0, in game/game.cpp's span).
    int getNumber() const
    {
        double number = getValue().ToFloat(0.0f);
        return (int)number;
    }
};

// An option whose value is a text, handed to a callback.
class StringCommandLineHandler : public ValueCommandLineHandler {
public:
    StringCommandLineHandler(CommandLineCategory *category, const char *name, const char *description,
                             std::function<void(const String &)> callback = std::function<void(const String &)>())
        : ValueCommandLineHandler(category, name, description), m_callback(std::move(callback))
    {
    }

    void apply() const override;
    String valueSyntax() const override;

    // Copies the value into a buffer when the option was given. The
    // executable calls its instances, one per size of buffer (game/basegame.cpp
    // keeps 0x53d700 for 260 characters, which calls the copy 0x53cce0).
    template <size_t N>
    void copyValue(char (&buffer)[N]) const;
    // Copies the value into a buffer (0x53cce0).
    template <size_t N>
    void copyValueTo(char (&buffer)[N]) const;

    std::function<void(const String &)> m_callback;   // +0x50
};

template <size_t N>
void StringCommandLineHandler::copyValue(char (&buffer)[N]) const
{
    if (m_set)
        copyValueTo(buffer);
}

template <size_t N>
void StringCommandLineHandler::copyValueTo(char (&buffer)[N]) const
{
    strcpy_s(buffer, getValue().cString());
}

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(IntrusiveTreeLink) == 0x10, "");
static_assert(offsetof(CommandLineHandler, m_categoryLink) == 0x4, "");
static_assert(offsetof(CommandLineHandler, m_optionLink) == 0x14, "");
static_assert(offsetof(CommandLineHandler, m_name) == 0x24, "");
static_assert(offsetof(CommandLineHandler, m_description) == 0x30, "");
static_assert(offsetof(CommandLineHandler, m_category) == 0x3c, "");
static_assert(sizeof(CommandLineHandler) == 0x40, "");
static_assert(offsetof(CommandLineCategory, m_handlers) == 0x10, "");
static_assert(offsetof(CommandLineCategory, m_name) == 0x30, "");
static_assert(sizeof(CommandLineCategory) == 0x3c, "");
static_assert(offsetof(CommandLineOption, m_handlers) == 0x10, "");
static_assert(offsetof(CommandLineOption, m_name) == 0x30, "");
static_assert(sizeof(CommandLineOption) == 0x3c, "");
static_assert(offsetof(CommandLine, m_categories) == 0xc, "");
static_assert(offsetof(CommandLine, m_options) == 0x2c, "");
static_assert(sizeof(CommandLine) == 0x4c, "");
static_assert(offsetof(FlagCommandLineHandler, m_set) == 0x40, "");
static_assert(offsetof(FlagCommandLineHandler, m_callback) == 0x48, "");
static_assert(sizeof(FlagCommandLineHandler) == 0x70, "");
static_assert(offsetof(ValueCommandLineHandler, m_set) == 0x40, "");
static_assert(offsetof(ValueCommandLineHandler, m_value) == 0x44, "");
static_assert(sizeof(ValueCommandLineHandler) == 0x50, "");
static_assert(sizeof(NumberCommandLineHandler) == 0x50, "");
static_assert(offsetof(StringCommandLineHandler, m_callback) == 0x50, "");
static_assert(sizeof(StringCommandLineHandler) == 0x78, "");
#endif

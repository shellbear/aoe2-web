// enumcommandlinehandler.h: the options of the command line whose value is
// one of the names of an enumeration (EnumCommandLineHandler<T>, by RTTI: the
// only instance is EnumCommandLineHandler<SteamApp::SubscriptionState>, in
// engine/steam/steamapp.cpp). Its names, their values and what they mean are
// a table the option is given. The option is given as its name, '_' and one
// of the table's names, as one word: "BASEGAME_HIDDEN".
//
// Original path: not known; engine/core/enumcommandlinehandler.h is
// provisional. The names here are ours. They fit the order of the decorated
// names in engine/steam/steamapp.cpp: the table's constructor (0x46f730)
// sorts in front of the handler's (0x46f780), so the table is a template
// whose name sorts before EnumCommandLineHandler; the copy constructor of an
// entry (0x46f990) sorts behind std::vector's and in front of SteamApp's,
// so the entry's name sorts before "SteamApp". Among the handler's methods,
// getValue (0x46ff10) lies between apply and help, and isSet (0x4700d0)
// between steamapp.cpp's adder (installSteamAppOptions) and parse.
//
// The members are defined below the class, which under /Ob1 keeps them out
// of line: steamapp.cpp has their instances. The destructor is the
// compiler's (inline: each SteamApp's static destructor expands it, and the
// deleting destructor, slot 0, is 0x46fc80).

#pragma once

#include <stddef.h>

#include <algorithm>
#include <functional>
#include <vector>

#include "engine/core/commandline.h"
#include "engine/core/indent.h"
#include "engine/strings/strings.h"

// The names an EnumCommandLineHandler<T> accepts: on the command line, the
// option's name, '_' and one of these names gives the option that value.
template <typename T>
class CommandLineEnumValues {
public:
    struct Entry {
        String name;            // +0x0
        T value;                // +0xc
        String description;     // +0x10
    };

    CommandLineEnumValues(const std::vector<Entry> &entries);
    // The entries, in order. Called, not inlined (the handler's parse,
    // 0x4700e0): the linker folded it with the functions that return their
    // `this` (0x436a60).
    const std::vector<Entry> &entries() const;

    std::vector<Entry> m_entries;   // +0x0
};

template <typename T>
CommandLineEnumValues<T>::CommandLineEnumValues(const std::vector<Entry> &entries) : m_entries(entries)
{
}

template <typename T>
const std::vector<typename CommandLineEnumValues<T>::Entry> &CommandLineEnumValues<T>::entries() const
{
    return m_entries;
}

// An option whose value is one of the names of a table. The callback, when
// there is one, gets the value when the category applies its options.
template <typename T>
class EnumCommandLineHandler : public CommandLineHandler {
public:
    EnumCommandLineHandler(CommandLineCategory *category, const CommandLineEnumValues<T> *values, const char *name,
                           const char *description, std::function<void(T)> callback = std::function<void(T)>());

    void parse(const std::vector<String> &arguments) override;     // slot 1
    void apply() const override;                                    // slot 2
    String help(int depth) const override;                          // slot 3

    // The value given, and whether one was.
    T getValue() const;
    bool isSet() const;

    bool m_set;                                 // +0x40, a name of the table was given
    T m_value;                                  // +0x44, its value
    std::function<void(T)> m_callback;          // +0x48
    const CommandLineEnumValues<T> *m_values;   // +0x70, the table
};

template <typename T>
EnumCommandLineHandler<T>::EnumCommandLineHandler(CommandLineCategory *category,
                                                  const CommandLineEnumValues<T> *values, const char *name,
                                                  const char *description, std::function<void(T)> callback)
    : CommandLineHandler(category, name, description), m_set(false), m_callback(std::move(callback)),
      m_values(values)
{
}

// Every name of the table is looked for; the last one given wins.
template <typename T>
void EnumCommandLineHandler<T>::parse(const std::vector<String> &arguments)
{
    for (const typename CommandLineEnumValues<T>::Entry &entry : m_values->entries()) {
        String option = m_name + "_" + entry.name;
        if (arguments.end() != std::find(arguments.begin(), arguments.end(), option)) {
            m_value = entry.value;
            m_set = true;
        }
    }
}

template <typename T>
void EnumCommandLineHandler<T>::apply() const
{
    if (m_set && m_callback)
        m_callback(m_value);
}

template <typename T>
T EnumCommandLineHandler<T>::getValue() const
{
    return m_value;
}

// The option's line, then one line for each name of the table.
template <typename T>
String EnumCommandLineHandler<T>::help(int depth) const
{
    String text = CommandLineHandler::help(depth);
    for (const typename CommandLineEnumValues<T>::Entry &entry : m_values->entries())
        text += Indent(depth + 1) + m_name + "_" + entry.name + " : " + entry.description + "\n";
    return text;
}

template <typename T>
bool EnumCommandLineHandler<T>::isSet() const
{
    return m_set;
}

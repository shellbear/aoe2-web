// commandlinehandler.cpp: the handlers of the command line's options
// (commandline.h).
//
// The file runs from 0x428250 to 0x428c40; engine/core/errors.cpp follows.
// That a file starts at 0x428250 is certain: the compiler emits a file's
// functions in the order of their decorated names, and a constructor (`??0`)
// never follows names like those in front of it. This may have been more than
// one file: with the names used here the order starts again at Flag's apply
// (0x428790), String's apply (0x4288e0) and Value's help (0x428a00), as if the
// handler classes had files of their own. The real names are not known, so
// where such files began is not settled. The data lies in the same order:
// CommandLineHandler's virtual table (0x9ae420), "=<Number>", "=<String>",
// then Value's texts.
//
// The constructors of the handler classes are inlined where the static
// handlers are made, and their virtual tables and deleting destructors lie
// with the first file that makes one: Value's and String's at 0x42b280 and
// 0x42b2f0, Flag's at 0x4717a0, Number's at 0x53c680.

#include "engine/core/commandline.h"
#include "engine/core/indent.h"

#include <algorithm>


// 0x428250
CommandLineHandler::CommandLineHandler(CommandLineCategory *category, const String &name, const String &description)
    : m_name(name), m_description(description), m_category(category)
{
    m_category->m_handlers.Insert(this);
}

// 0x428300, 0x428370 (deleting)
// The deleting destructor the compiler makes of it, slot 0 of the virtual
// table, follows at 0x428370 (0x40 bytes).
CommandLineHandler::~CommandLineHandler()
{
    m_category->m_handlers.Remove(this);
}

// 0x4283a0
template
void IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::Insert(CommandLineHandler *element);

// 0x428490
template
void IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::InsertHelp(IntrusiveTreeLink *z);

// 0x428580
template
void IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::Remove(CommandLineHandler *element);

// 0x428640
String CommandLineHandler::help(int depth) const
{
    String text;
    text += Indent(depth) + " " + m_name + " : " + m_description + "\n";
    return text;
}

// 0x428790
void FlagCommandLineHandler::apply() const
{
    if (m_set && m_callback)
        m_callback();
}

// 0x4287b0
// The result is a named String: /sdl zeroes it before the call fills it.
String FlagCommandLineHandler::help(int depth) const
{
    String text = CommandLineHandler::help(depth);
    return text;
}

// 0x428820
void FlagCommandLineHandler::parse(const std::vector<String> &arguments)
{
    m_set = arguments.end() != std::find(arguments.begin(), arguments.end(), m_name);
}

// 0x428870
String NumberCommandLineHandler::valueSyntax() const
{
    return "=<Number>";
}

// 0x4288e0
// The callback gets a copy of the value. The executable keeps the copy alive
// with a flag, set to 0 on entry and to 1 once the copy is made, as for a
// temporary made in only one branch of an expression; none of the forms tried
// here (the if below, a conditional expression, a named copy) builds it the
// same way. Same calls and branches (same 0.83).
void StringCommandLineHandler::apply() const
{
    if (m_set && m_callback)
        m_callback(String(m_value));
}

// 0x428990
String StringCommandLineHandler::valueSyntax() const
{
    return "=<String>";
}

// 0x428a00
// The value's syntax starts with "=<" itself, so the line reads
// "NAME=<=<Number>>".
String ValueCommandLineHandler::help(int depth) const
{
    String text = CommandLineHandler::help(depth);
    text += Indent(depth + 1) + m_name + "=<" + valueSyntax() + ">\n";
    return text;
}

// 0x428b40
// The first word that holds "NAME=" decides: the value is what follows the
// first '=' from there on.
void ValueCommandLineHandler::parse(const std::vector<String> &arguments)
{
    String prefix = m_name + "=";
    for (const String &argument : arguments) {
        int start = argument.Find(prefix.cString(), 0);
        if (start != -1) {
            int equals = argument.Find("=", start);
            if (equals != -1) {
                m_value = argument.SubString(equals + 1, 0);
                m_set = true;
            }
            break;
        }
    }
}

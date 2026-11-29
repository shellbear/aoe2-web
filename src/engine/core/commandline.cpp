// commandline.cpp: the command line and its categories (commandline.h).
//
// The file runs from 0x426720 to 0x428250. The compiler emits a file's
// functions in the order of their decorated names: here the function
// templates, the constructors and destructors, the names in upper case, then
// those in lower case. CommandLineHandler's constructor at 0x428250 starts
// that order again, so a file of its own starts there
// (engine/core/commandlinehandler.cpp). In front of this file lie the date and
// time functions (0x426490 to 0x426720, which nothing here calls) and the
// copies of String's constructor and destructor and of the `vector
// constructor iterator` that the linker kept from the file before.
//
// Besides its own functions the file holds the code the compiler generated
// for it from templates. The intrusive tree's are named at their addresses
// below by explicit instantiations. The standard library's are not written:
// std::vector<String>'s _Emplace_reallocate (0x426730), destructor (0x426b60),
// _Destroy (0x427950), _Umove (0x427980) and its copying counterpart
// (0x427a30), _Xlength (0x427ae0), the allocator's construct (0x426970) and
// deallocate (0x427ed0); std::_Uninitialized_backout's destructor (0x426a90);
// std::string's destructor (0x426ae0), _Xlen (0x427ad0), append (0x427c50)
// and assign (0x427dd0); std::allocator<char>::allocate (0x427bf0). Nothing
// left here appends to a std::string: the file probably had a function that
// nothing called, which the linker removed (the help text of all options,
// perhaps, which would explain m_options: the texts " : " and "\n" of help()
// lie in front of this file's own).

#include "engine/core/commandline.h"

#include <string>

CommandLine *g_commandLine;

// 0x426720 (for every tree of the game)
template
bool IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::IsValid<IntrusiveTreeLink>(IntrusiveTreeLink *pointer);

// 0x4269a0 (for every tree of the game)
template
IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::IntrusiveTree();

// 0x4269b0
CommandLine::CommandLine()
{
    g_commandLine = this;
}

// 0x426a30
template
IntrusiveTree<CommandLineOption, &CommandLineOption::m_link, CommandLineNameOrder, true>::~IntrusiveTree();

// 0x426a70
// Exact: a non-owning tree's Remove does not hold the
// element's delete (engine/core/intrusivetree.h, IntrusiveTreeOwner), which
// would give this destructor an exception frame around its tail call.
template
IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::~IntrusiveTree();

// 0x426a80
template
IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::~IntrusiveTree();

// 0x426c10
template
CommandLineOption *IntrusiveTree<CommandLineOption, &CommandLineOption::m_link, CommandLineNameOrder, true>::Find<String>(const String &key);

// 0x426d40 (also ToLink, for every tree whose link is at offset 0)
template
CommandLineCategory *IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::FromLink(IntrusiveTreeLink *link);

// 0x426d50
template
CommandLineHandler *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::FromLink(IntrusiveTreeLink *link);

// 0x426d60
template
CommandLineHandler *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::FromLink(IntrusiveTreeLink *link);

// 0x426d70 (also the options')
template
CommandLineCategory *IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::GetFirst();

// 0x426db0
template
CommandLineHandler *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::GetFirst();

// 0x426df0
template
CommandLineHandler *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::GetFirst();

// 0x426e30 (also the options')
template
CommandLineCategory *IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::GetNext(CommandLineCategory *element);

// 0x426e70
template
CommandLineHandler *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::GetNext(CommandLineHandler *element);

// 0x426eb0
template
CommandLineHandler *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::GetNext(CommandLineHandler *element);

// 0x426ef0 (also the options')
template
void IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::Insert(CommandLineCategory *element);

// 0x426fe0
template
void IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::Insert(CommandLineHandler *element);

// 0x4270d0 (also the options')
template
void IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::InsertHelp(IntrusiveTreeLink *z);

// 0x4271c0
template
void IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::InsertHelp(IntrusiveTreeLink *z);

// 0x4272b0 (for every tree of the game)
template
void IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::LeftRotate(IntrusiveTreeLink *x);

// 0x427300 (for every tree of the game)
template
IntrusiveTreeLink *IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::Predecessor(IntrusiveTreeLink *x);

// 0x427360
template
void IntrusiveTree<CommandLineOption, &CommandLineOption::m_link, CommandLineNameOrder, true>::Remove(CommandLineOption *element);

// 0x427490
template
void IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::Remove(CommandLineCategory *element);

// 0x427550
template
void IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::Remove(CommandLineHandler *element);

// 0x427610
template
void IntrusiveTree<CommandLineOption, &CommandLineOption::m_link, CommandLineNameOrder, true>::RemoveAll();

// 0x427660
template
void IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::RemoveAll();

// 0x4276b0
template
void IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::RemoveAll();

// 0x427700 (for every tree of the game)
template
void IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::RemoveFixUp(IntrusiveTreeLink *x);

// 0x427860 (for every tree of the game)
template
void IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::Reset();

// 0x427880 (for every tree of the game)
template
void IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::RightRotate(IntrusiveTreeLink *y);

// 0x4278d0 (for every tree of the game)
template
IntrusiveTreeLink *IntrusiveTree<CommandLineCategory, &CommandLineCategory::m_link, CommandLineNameOrder, false>::Successor(IntrusiveTreeLink *x);

// 0x427930
template
IntrusiveTreeLink *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_optionLink, CommandLineNameOrder, false>::ToLink(CommandLineHandler *element);

// 0x427940
template
IntrusiveTreeLink *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::ToLink(CommandLineHandler *element);

// 0x427af0
void CommandLine::addCategory(CommandLineCategory *category)
{
    m_categories.Insert(category);
    for (CommandLineHandler *handler = category->m_handlers.GetFirst(); handler != NULL;
         handler = category->m_handlers.GetNext(handler)) {
        CommandLineOption *option = m_options.Find(handler->m_name);
        if (option == NULL) {
            option = new CommandLineOption(handler->m_name);
            m_options.Insert(option);
        }
        option->m_handlers.Insert(handler);
    }
}

// 0x427f10
String CommandLine::getLaunchOptions() const
{
    String text;
    for (const String &argument : m_arguments) {
        text += argument;
        text += " ";
    }
    if (text.Length() == 0)
        return "none";
    return text;
}

// 0x428020
void CommandLine::parse(const char *commandLine)
{
    const char *at = commandLine;
    const char *word = at;
    for (;; at++) {
        if (*at == ' ' || *at == '\0') {
            if (word != at) {
                std::string text(word, at - word);
                m_arguments.push_back(String(text.c_str()));
            }
            word = at + 1;
            if (*at == '\0')
                break;
        }
    }
    for (CommandLineCategory *category = m_categories.GetFirst(); category != NULL;
         category = m_categories.GetNext(category))
        category->parse(m_arguments);
}

// 0x4281c0
template
const CommandLineHandler *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::first() const;

// 0x4281d0
template
const CommandLineHandler *IntrusiveTree<CommandLineHandler, &CommandLineHandler::m_categoryLink, CommandLineNameOrder, false>::next(const CommandLineHandler *element) const;

// 0x4281e0
void CommandLineCategory::apply() const
{
    for (const CommandLineHandler *handler = m_handlers.first(); handler != NULL; handler = m_handlers.next(handler))
        handler->apply();
}

// 0x428210
void CommandLineCategory::parse(const std::vector<String> &arguments)
{
    for (CommandLineHandler *handler = m_handlers.GetFirst(); handler != NULL;
         handler = m_handlers.GetNext(handler))
        handler->parse(arguments);
}

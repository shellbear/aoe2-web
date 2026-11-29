// aiexpert.cpp: the AI's script reader and interpreter (aiexpert.h).
//
// Original path: game/ai/aiexpert.cpp (source anchor 0x4d5630). The file runs
// from 0x4d3060 to 0x4d6150 (aifact.cpp's AIFact follows). Written: the
// constructor, the destructor and the definitions of the scripts' names,
// which the world's createAi reaches; the error texts (0x4d36b0); the reader
// (0x4d3ca0 to 0x4d6000: a script's load 0x4d48f0, a file's 0x4d4480, the
// tokenizer 0x4d3f60, the readers of the directives 0x4d5390, of the
// statements 0x4d4d60, of load-random 0x4d5630, of a rule 0x4d5af0 and its
// facts and actions 0x4d50f0, 0x4d4b40, the stacks of files and of
// `#load-if`s, the error report 0x4d5f10), and a player's reset (0x4d37f0).
// Not reconstructed yet: the constructor that reads the expert from a saved
// game (0x4d32a0).
//
// The strcpy_s array templates are called out of line here as in the
// executable (crtsecuretemplates.h); their instances are the
// same code as ucs2utf8.h's CopyText<N>, claimed where they lie (0x4c9020
// in aibldmd.cpp, 0x4d3040 here; 0x488530 for 256 characters).

#include "game/ai/aiexpert.h"

#include "ucs2utf8.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "engine/core/strformat.h"
#include "engine/filesystem/filepath.h"
#include "engine/result.h"
#include "game/basegame.h"
#include "game/game.h"

// 0x4d3040
template
void CopyText<128>(char (&buffer)[128], const char *text);

// 0x4d3060
AIExpert::AIExpert(short maxRules, short maxFacts, short maxActions, short maxPlayers)
    : AIExpertEngine(maxRules, maxFacts, maxActions, maxPlayers), m_symbols(0x3f5)
{
    m_playerSymbols = new SymbolTable *[maxPlayers];
    for (int i = 0; i < maxPlayers; i++)
        m_playerSymbols[i] = NULL;
    m_itemCount = 0;
    m_ruleName = -1;
    m_player = 0;
    m_hasRule = 0;
    m_active = 1;
    m_tokenType = 0;
    m_token[0] = 0;
    m_tokenEnd = 0;
    m_file = NULL;
    m_line[0] = 0;
    m_lineNext = m_line;
    m_fileName = 0;
    m_lineNumber = 0;
    m_error = 0;
    m_fileDepth = 0;
    m_conditionDepth = 0;
    for (int i = 0; i < 0x32; i++)
        m_conditions[i] = 0;
}

// 0x4d32a0
// TODO(decomp): the engine's result is copied and assigned back, as the
// executable does.
AIExpert::AIExpert(Result *result, Stream *stream) : AIExpertEngine(result, stream), m_symbols(0x3f5)
{
    *result = Result(*result);
    if (result->failure == nullptr) {
        m_playerSymbols = new SymbolTable *[m_maxPlayers];
        for (int i = 0; i < m_maxPlayers; i++)
            m_playerSymbols[i] = NULL;
    }
}

// 0x4d3440
// The line cleared byte by byte: the executable's rep stosd (a memset call
// in this build).
inline AIFileEntry::AIFileEntry() : m_lineNext(0), m_fileName(0), m_lineNumber(0)
{
    for (unsigned int i = 0; i < sizeof(m_line); i++)
        m_line[i] = 0;
}

// 0x4d34c0, 0x4d3680 (deleting)
AIExpert::~AIExpert()
{
    for (int i = 0; i < m_maxPlayers; i++) {
        if (m_playerSymbols[i] != NULL)
            delete m_playerSymbols[i];
    }
    if (m_playerSymbols != NULL)
        delete[] m_playerSymbols;
}

// 0x4d36b0
const char *AIExpert::getErrorText(int code)
{
    const char *text = "ERR9001: Unexpected error";
    switch (code) {
    case 0:
        return "ERR2012: Constant Already Defined";
    case 1:
        return "ERR5001: File open failed";
    case 2:
        return "ERR5002: File read failed";
    case 3:
        return "ERR2005: Invalid identifier";
    case 4:
        return "ERR2003: Invalid keyword";
    case 5:
        return "ERR3001: Invalid preprocessor directive";
    case 6:
        return "ERR6001: List full";
    case 7:
        return "ERR2008: Missing arrow";
    case 8:
        return "ERR2011: Missing closing parenthesis";
    case 9:
        return "ERR2010: Missing closing quote";
    case 10:
        return "ERR3006: Missing #end-if";
    case 11:
        return "ERR2006: Missing file name";
    case 12:
        return "ERR2004: Missing identifier";
    case 13:
        return "ERR2002: Missing keyword";
    case 14:
        return "ERR2007: Missing left-hand side (LHS) of the rule";
    case 15:
        return "ERR2001: Missing opening parenthesis";
    case 16:
        return "ERR3002: Missing preprocessor symbol";
    case 17:
        return "ERR2009: Missing right-hand side (RHS) of the rule";
    case 18:
        return "ERR8001: No rules";
    case 19:
        return "ERR3003: Preprocessor nesting too deep";
    case 20:
        return "ERR6002: Rule too long";
    case 21:
        return "ERR6003: String table full";
    case 22:
        return "ERR9000: Undocumented error";
    case 23:
        return "ERR3004: Unexpected #else";
    case 24:
        return "ERR3005: Unexpected #end-if";
    case 26:
        text = "ERR2013: Unexpected end-of-file";
        break;
    }
    return text;
}

// 0x4d37f0
int AIExpert::resetPlayer(int player)
{
    if (!AIExpertEngine::resetPlayer(player))
        return 0;
    if (m_playerSymbols[player] != NULL)
        delete m_playerSymbols[player];
    m_playerSymbols[player] = new SymbolTable(0xd3);
    return 1;
}

// 0x4d38c0
int AIExpert::addPlayerWithSymbols(short maxRules)
{
    int index = addPlayer(maxRules);
    if (index != -1)
        m_playerSymbols[index] = new SymbolTable(0xd3);
    return index;
}

// 0x4d3950
int AIExpert::defineAction(const char *name, char argumentCount, AIActionFunction function)
{
    int error = 0;
    if (m_symbols.find(name, 0) != NULL)
        error = 4;
    int index = addAction(argumentCount, function);
    if (index == -1)
        error |= 1;
    if (!(error & 1)) {
        AISymbol symbol;
        symbol.kind = 0;
        symbol.value = (short)index;
        if (m_symbols.insert(name, symbol)->value != symbol.value)
            error |= 2;
    }
    return error != 0 ? 0 : 8;
}

// 0x4d39e0
int AIExpert::defineOperator(const char *name, short value)
{
    int error = 0;
    if (m_symbols.find(name, 1) != NULL)
        error = 4;
    AISymbol symbol;
    symbol.kind = 1;
    symbol.value = value;
    if (m_symbols.insert(name, symbol)->value != symbol.value)
        error |= 2;
    return error != 0 ? 0 : 8;
}

// 0x4d3a60
int AIExpert::defineConstant(const char *name, short value)
{
    int error = 0;
    if (m_symbols.find(name, 2) != NULL)
        error = 4;
    AISymbol symbol;
    symbol.kind = 2;
    symbol.value = value;
    if (m_symbols.insert(name, symbol)->value != symbol.value)
        error |= 2;
    return error != 0 ? 0 : 8;
}

// 0x4d3ae0
int AIExpert::defineFact(const char *name, int kind, char argumentCount, AIFactFunction function)
{
    int error = 0;
    if (m_symbols.find(name, 3) != NULL)
        error = 4;
    int index = addFact(kind, argumentCount, function);
    if (index == -1)
        error |= 1;
    if (!(error & 1)) {
        AISymbol symbol;
        symbol.kind = 3;
        symbol.value = (short)index;
        if (m_symbols.insert(name, symbol)->value != symbol.value)
            error |= 2;
    }
    return error != 0 ? 0 : 8;
}

// 0x4d3b80
int AIExpert::definePlayerConstant(int player, const char *name, int value)
{
    int error = 0;
    if (m_playerSymbols[player]->find(name, 2) != NULL)
        error = 4;
    AISymbol symbol;
    symbol.kind = 2;
    symbol.value = (short)value;
    if (m_playerSymbols[player]->insert(name, symbol)->value != symbol.value)
        error |= 2;
    return error != 0 ? 0 : 8;
}

// 0x4d3c10
int AIExpert::definePlayerSymbol(int player, const char *name)
{
    int error = 0;
    if (m_playerSymbols[player]->find(name, 5) != NULL)
        error = 4;
    AISymbol symbol;
    symbol.kind = 5;
    symbol.value = 1;
    if (m_playerSymbols[player]->insert(name, symbol)->value != symbol.value)
        error |= 2;
    return error != 0 ? 0 : 8;
}

// 0x4d3ca0
short AIExpert::defineRuleName(const char *name)
{
    AISymbol *symbol = m_playerSymbols[m_player]->find(name, 4);
    if (symbol != NULL)
        return symbol->value;
    int index = addRuleName(m_player);
    if (index == -1)
        return -1;
    AISymbol defined;
    defined.kind = 4;
    defined.value = (short)index;
    m_playerSymbols[m_player]->insert(name, defined);
    return (short)index;
}

// 0x4d3d50
int AIExpert::defineSymbol(const char *name)
{
    int error = 0;
    if (m_symbols.find(name, 5) != NULL)
        error = 4;
    AISymbol symbol;
    symbol.kind = 5;
    symbol.value = 1;
    if (m_symbols.insert(name, symbol)->value != symbol.value)
        error |= 2;
    return error != 0 ? 0 : 8;
}

// 0x4d3dd0
AISymbol *AIExpert::findSymbol(const char *name, char kind)
{
    AISymbol *symbol = m_playerSymbols[m_player]->find(name, kind);
    if (symbol == NULL)
        symbol = m_symbols.find(name, kind);
    return symbol;
}

// 0x4d3e10
int AIExpert::readClosingParenthesis()
{
    int token = nextToken();
    if (token != 2) {
        if (token == 1)
            setError(26, NULL);
        return 0;
    }
    if (m_tokenType != 3) {
        setError(8, NULL);
        return 0;
    }
    return 1;
}

// 0x4d3e50
String AIErrorInfo::description() const
{
    return String("AI file Error: '%s' Line %d\n\n%s", m_file, m_line, m_message);
}

// 0x4d3f20
int AIExpert::readSymbol()
{
    int token = nextToken();
    if (token != 2) {
        if (token == 1)
            setError(26, NULL);
        return 0;
    }
    if (m_tokenType != 1) {
        setError(16, NULL);
        return 0;
    }
    return 1;
}

// 0x4d3f60
// 0.912 (the line's length is a one-element array, lever ag, which
// moves the frame's slots to the executable's): the
// calls, tests and stores are the executable's in order; it
// shares one call of setError between the read error and the missing
// quote (a shared exit with the error's number, tried: the
// compiler here still makes two calls, 0.841), and keeps the end-of-file
// flag in a register (layout only).
int AIExpert::nextToken()
{
    m_tokenEnd = m_token;
    m_token[0] = 0;
    m_tokenType = 0;
    m_text.SetBufferSize(0x100);
    char c;
    char *next;
    int type;
    for (;;) {
        c = *m_lineNext;
        switch (c) {
        case '\t':
        case '\n':
        case ' ':
            m_lineNext++;
            continue;
        case 0:
        case ';': {
            m_lineNumber++;
            if (m_file.pointer->m_position >= m_file.pointer->m_size || !m_file.pointer->Read(&m_text)) {
                if (m_file.pointer->m_lastError != 0) {
                    setError(2, NULL);
                    return 0;
                }
                return 1;
            }
            unsigned int length[1] = {Min<unsigned int>(m_text.Length(), 0xff)};
            memcpy_s(m_line, sizeof(m_line), m_text.cString(), length[0]);
            m_line[length[0]] = 0;
            m_lineNext = m_line;
            continue;
        }
        case '"':
            next = m_lineNext + 1;
            m_tokenType = 4;
            m_lineNext = next;
            type = 4;
            break;
        case '(':
            *m_tokenEnd = c;
            m_tokenEnd++;
            m_lineNext++;
            *m_tokenEnd = 0;
            m_tokenType = 2;
            return 2;
        case ')':
            *m_tokenEnd = c;
            m_tokenEnd++;
            m_lineNext++;
            *m_tokenEnd = 0;
            m_tokenType = 3;
            return 2;
        default:
            *m_tokenEnd = c;
            type = 1;
            m_tokenEnd++;
            m_lineNext++;
            next = m_lineNext;
            m_tokenType = 1;
            break;
        }
        break;
    }
    int closed = 0;
    if (type == 1) {
        for (;;) {
            c = *next;
            switch (c) {
            case 0:
            case '(':
            case ')':
            case ';':
                *m_tokenEnd = 0;
                return 2;
            case '\t':
            case '\n':
            case ' ':
                m_lineNext = next + 1;
                *m_tokenEnd = 0;
                return 2;
            default:
                *m_tokenEnd = c;
                m_tokenEnd++;
                m_lineNext++;
                next = m_lineNext;
                break;
            }
        }
    }
    do {
        c = *next;
        if (c == 0 || c == '\n') {
            setError(9, NULL);
            return 0;
        }
        if (c == '"') {
            next++;
            closed = 1;
            m_lineNext = next;
        } else {
            *m_tokenEnd = c;
            m_tokenEnd++;
            m_lineNext++;
            next = m_lineNext;
        }
    } while (!closed);
    *m_tokenEnd = 0;
    return 2;
}

// 0x4d43b0 (game/game.h declares it)
unsigned int formatMessage(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// A message formatted into a buffer, its argument taken by value (made where
// the text is formatted; inline).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// 0x4d43f0
int AIExpert::isConditionStackEmpty()
{
    return m_conditionDepth == 0;
}

// 0x4d4400
int AIExpert::isConditionStackFull()
{
    return m_conditionDepth == 0x32;
}

// 0x4d4410
int AIExpert::topCondition()
{
    return m_conditions[m_conditionDepth - 1];
}

// 0x4d4420
int AIExpert::countItem()
{
    m_itemCount++;
    if (m_itemCount >= 32) {
        setError(20, NULL);
        return 0;
    }
    return 1;
}

// 0x4d4440
void AIExpert::clearError()
{
    m_error->m_file[0] = 0;
    m_error->m_line = -1;
    m_error->m_message[0] = 0;
    m_error->m_code = 25;
}

// 0x4d4480
Result AIExpert::load(const char *name)
{
    m_fileName = name;
    FilePath path;
    const Result found = m_findFile(String(name), &path);
    if (found.failure) {
        setError(1, NULL);
        return found;
    }
    found.inspected = true;
    m_file = NULL;
    {
        const Result opened = g_fileSystem->OpenFile(&m_file, path, 0x1204);
        if (opened.failure)
            return opened;
        opened.inspected = true;
    }
    int conditionDepth = m_conditionDepth;
    m_line[0] = 0;
    m_lineNext = m_line;
    m_lineNumber = 0;
    int token = nextToken();
    while (token == 2) {
        if (m_tokenType == 1) {
            if (!readDirective()) {
                m_file = NULL;
                return Result(0, "", 0, m_error->description().cString());
            }
        } else {
            if (m_tokenType != 2) {
                setError(15, NULL);
                m_file = NULL;
                return Result(0, "", 0, m_error->description().cString());
            }
            if (!readStatement()) {
                m_file = NULL;
                return Result(0, "", 0, m_error->description().cString());
            }
        }
        token = nextToken();
    }
    m_file = NULL;
    if (token == 0)
        return Result(0, "", 0, "Ai lexical analysis failed");
    if (conditionDepth == m_conditionDepth)
        return Result("", 0);
    setError(10, NULL);
    return Result(0, "", 0, m_error->description().cString());
}

// 0x4d48f0
Result AIExpert::loadScript(int player, const String &file, std::function<Result(const String &, FilePath *)> findFile,
                            AIErrorInfo *error)
{
    m_player = player;
    m_error = error;
    m_findFile = findFile;
    m_hasRule = 0;
    m_active = 1;
    m_fileDepth = 0;
    m_conditionDepth = 0;
    for (int i = 0; i < 0x32; i++)
        m_conditions[i] = 0;
    clearError();
    {
        const Result loaded = load(file.cString());
        if (loaded.failure)
            return loaded;
        loaded.inspected = true;
    }
    if (m_hasRule == 0) {
        setError(18, NULL);
        return Result(0, "", 0, "%s ai file must have at least one rule", file.cString());
    }
    return Result("", 0);
}

// 0x4d4b40
int AIExpert::readAction()
{
    int token = nextToken();
    if (token == 2) {
        if (m_tokenType == 1) {
            AISymbol *symbol = m_symbols.find(m_token, 0);
            if (symbol == NULL) {
                char message[0x80];
                formatText(message, "ERR2004: Missing identifier: %s", m_token);
                setError(3, message);
                return 0;
            }
            int argumentCount = m_actions[symbol->value].getArgumentCount();
            m_rule.m_items[m_itemCount].m_kind = 1;
            m_rule.m_items[m_itemCount].m_symbol = symbol->value;
            for (int i = 0; i < argumentCount; i++) {
                token = nextToken();
                if (token != 2)
                    goto unexpectedEnd;
                int value;
                if (m_tokenType == 1) {
                    if (isdigit(m_token[0]) || m_token[0] == '+' || m_token[0] == '-') {
                        value = atoi(m_token);
                    } else {
                        AISymbol *constant = findSymbol(m_token, 2);
                        if (constant == NULL) {
                            char message[0x80];
                            formatMessage(message, "ERR2004: Missing identifier: %s", m_token);
                            setError(3, message);
                            return 0;
                        }
                        value = constant->value;
                    }
                } else if (m_tokenType == 4) {
                    if (m_active != 0) {
                        value = addString(m_token);
                        if (value == -1) {
                            setError(21, NULL);
                            return 0;
                        }
                    } else {
                        value = 0;
                    }
                } else {
                    setError(12, NULL);
                    return 0;
                }
                switch (i) {
                case 0:
                    m_rule.m_items[m_itemCount].m_argument1 = value;
                    break;
                case 1:
                    m_rule.m_items[m_itemCount].m_argument2 = value;
                    break;
                case 2:
                    m_rule.m_items[m_itemCount].m_argument3 = value;
                    break;
                case 3:
                    m_rule.m_items[m_itemCount].m_argument4 = value;
                    break;
                }
            }
            return readClosingParenthesis();
        }
        setError(12, NULL);
        return 0;
    }
unexpectedEnd:
    if (token == 1)
        setError(26, NULL);
    return 0;
}

// 0x4d4d60
// 0.959: the frame's slots.
int AIExpert::readStatement()
{
    int token = nextToken();
    if (token == 2) {
        if (m_tokenType != 1) {
            setError(13, NULL);
            return 0;
        }
        if (strcmp(m_token, "load") == 0) {
            token = nextToken();
            if (token == 2) {
                if (m_tokenType != 4) {
                    setError(11, NULL);
                    return 0;
                }
                char file[0x101];
                CopyText(file, m_token);
                if (!readClosingParenthesis())
                    return 0;
                pushFile();
                int succeeded = load(file) ? 1 : 0;
                popFile();
                return succeeded;
            }
        } else if (strcmp(m_token, "load-random") == 0) {
            return readLoadRandom();
        } else if (strcmp(m_token, "defrule") == 0) {
            m_itemCount = 0;
            m_ruleName = -1;
            m_rule.reset();
            if (!readRule())
                return 0;
            m_hasRule = 1;
            if (m_active == 0)
                return 1;
            m_rule.m_enabled = 1;
            if (addRule(m_player, m_ruleName, &m_rule) == -1) {
                setError(6, NULL);
                return 0;
            }
            return 1;
        } else if (strcmp(m_token, "defconst") == 0) {
            token = nextToken();
            if (token == 2) {
                if (m_tokenType != 1) {
                    setError(12, NULL);
                    return 0;
                }
                char name[0x100];
                CopyText(name, m_token);
                token = nextToken();
                if (token == 2) {
                    if (m_tokenType != 1) {
                        setError(12, NULL);
                        return 0;
                    }
                    int value;
                    if (isdigit(m_token[0]) || m_token[0] == '+' || m_token[0] == '-') {
                        value = (unsigned short)atoi(m_token);
                    } else {
                        AISymbol *constant = findSymbol(m_token, 2);
                        if (constant == NULL) {
                            char message[0x80];
                            formatMessage(message, "ERR2004: Missing identifier: %s", m_token);
                            setError(3, message);
                            return 0;
                        }
                        value = (unsigned short)constant->value;
                    }
                    if (!readClosingParenthesis())
                        return 0;
                    if (m_active == 0)
                        return 1;
                    if (definePlayerConstant(m_player, name, value) == 0) {
                        setError(0, name);
                        return 0;
                    }
                    return 1;
                }
            }
        } else {
            char message[0x80];
            formatMessage(message, "ERR2003: Invalid keyword: %s", m_token);
            setError(4, message);
            return 0;
        }
    }
    if (token == 1)
        setError(26, NULL);
    return 0;
}

// 0x4d50f0
int AIExpert::readFact(int opened)
{
    int token;
    if (opened == 0) {
        token = nextToken();
        if (token != 2)
            goto unexpectedEnd;
        if (m_tokenType != 2) {
            setError(15, NULL);
            return 0;
        }
    }
    token = nextToken();
    if (token == 2) {
        if (m_tokenType == 1) {
            AISymbol *symbol = m_symbols.find(m_token, 1);
            if (symbol != NULL) {
                m_rule.m_items[m_itemCount].m_kind = 2;
                m_rule.m_items[m_itemCount].m_symbol = symbol->value;
                if (!countItem() || !readFact(0))
                    return 0;
                if (symbol->value != 0 && (!countItem() || !readFact(0)))
                    return 0;
                return readClosingParenthesis();
            }
            symbol = m_symbols.find(m_token, 3);
            if (symbol == NULL) {
                char message[0x80];
                formatText(message, "ERR2004: Missing identifier: %s", m_token);
                setError(3, message);
                return 0;
            }
            int argumentCount = m_facts[symbol->value].getArgumentCount();
            m_rule.m_items[m_itemCount].m_kind = 3;
            m_rule.m_items[m_itemCount].m_symbol = symbol->value;
            for (int i = 0; i < argumentCount; i++) {
                token = nextToken();
                if (token != 2)
                    goto unexpectedEnd;
                if (m_tokenType != 1) {
                    setError(12, NULL);
                    return 0;
                }
                int value;
                if (isdigit(m_token[0]) || m_token[0] == '+' || m_token[0] == '-') {
                    value = atoi(m_token);
                } else {
                    AISymbol *constant = findSymbol(m_token, 2);
                    if (constant == NULL) {
                        char message[0x80];
                        formatMessage(message, "ERR2004: Missing identifier: %s", m_token);
                        setError(3, message);
                        return 0;
                    }
                    value = constant->value;
                }
                switch (i) {
                case 0:
                    m_rule.m_items[m_itemCount].m_argument1 = value;
                    break;
                case 1:
                    m_rule.m_items[m_itemCount].m_argument2 = value;
                    break;
                case 2:
                    m_rule.m_items[m_itemCount].m_argument3 = value;
                    break;
                case 3:
                    m_rule.m_items[m_itemCount].m_argument4 = value;
                    break;
                }
            }
            return readClosingParenthesis();
        }
        setError(12, NULL);
        return 0;
    }
unexpectedEnd:
    if (token == 1)
        setError(26, NULL);
    return 0;
}

// 0x4d5390
int AIExpert::readDirective()
{
    int directive;
    if (strcmp(m_token, "#load-if-defined") == 0) {
        directive = 1;
    } else if (strcmp(m_token, "#load-if-not-defined") == 0) {
        directive = 2;
    } else if (strcmp(m_token, "#else") == 0) {
        directive = 3;
    } else if (strcmp(m_token, "#end-if") == 0) {
        directive = 4;
    } else {
        char message[0x80];
        formatText(message, "ERR3001: Invalid preprocessor directive: %s", m_token);
        setError(5, message);
        return 0;
    }
    switch (directive) {
    case 1:
    case 2: {
        if (isConditionStackFull()) {
            setError(19, NULL);
            return 0;
        }
        if (!readSymbol())
            return 0;
        pushCondition();
        int defined = 0;
        if (findSymbol(m_token, 5) != NULL)
            defined = 1;
        if (directive == 1)
            m_active = m_active != 0 && defined != 0 ? 1 : 0;
        else
            m_active = m_active != 0 && defined == 0 ? 1 : 0;
        return 1;
    }
    case 3:
        if (isConditionStackEmpty()) {
            setError(23, NULL);
            return 0;
        }
        if (topCondition() != 0 && m_active == 0)
            m_active = 1;
        else
            m_active = 0;
        return 1;
    case 4:
        if (isConditionStackEmpty()) {
            setError(24, NULL);
            return 0;
        }
        popCondition();
        return 1;
    }
    return 0;
}

// 0x4d5630
// 0.935 (the tests of the token's kind in states 0 and 2 are written
// as switches, the executable's subtraction ladders, lever
// an): the frame's slots and the layout of the found file's test's blocks
// (layout only); the draw is the executable's (debug_rand, line 1852).
// load-random: (load-random <percent> "<file>" ... ["<file>"]): the draw
// (0 to 99) picks the file whose percentage's range holds it, the files
// found by the finder only; a last file without a percentage is read when
// none was. A file that cannot be found is passed over.
int AIExpert::readLoadRandom()
{
    int state = 0;
    int roll = debug_rand(__FILE__, 1852) % 100;
    int rollEnd = roll + 1;
    int total = 0;
    int percent = 0;
    int loaded = 0;
    int token = nextToken();
    while (token == 2) {
        int kind;
        if (m_tokenType == 1 && (isdigit(m_token[0]) || m_token[0] == '+')) {
            kind = 1;
        } else if (m_tokenType == 4) {
            kind = 2;
        } else if (m_tokenType == 3) {
            kind = 3;
        } else {
            setError(12, NULL);
            return 0;
        }
        switch (state) {
        case 0:
            switch (kind) {
            case 1:
                percent = atoi(m_token);
                state = 1;
                break;
            case 2: {
                char file[0x101];
                CopyText(file, m_token);
                if (!readClosingParenthesis())
                    return 0;
                pushFile();
                int succeeded = load(file) ? 1 : 0;
                popFile();
                return succeeded;
            }
            default:
                setError(12, NULL);
                return 0;
            }
            break;
        case 1: {
            if (kind != 2) {
                setError(12, NULL);
                return 0;
            }
            int start = total;
            total += percent;
            state = kind;
            String name(m_token);
            FilePath path;
            Result found = m_findFile(name, &path);
            if (found && !loaded && rollEnd > start && roll < total) {
                char file[0x101];
                CopyText(file, m_token);
                pushFile();
                bool failed = !load(file);
                popFile();
                if (failed)
                    return 0;
                loaded = 1;
            }
            break;
        }
        case 2:
            switch (kind) {
            case 1:
                percent = atoi(m_token);
                state = 1;
                break;
            case 2: {
                char file[0x101];
                CopyText(file, m_token);
                if (!readClosingParenthesis())
                    return 0;
                if (loaded)
                    return 1;
                pushFile();
                int succeeded = load(file) ? 1 : 0;
                popFile();
                return succeeded;
            }
            case 3:
                return 1;
            }
            break;
        }
        token = nextToken();
    }
    if (token == 1)
        setError(26, NULL);
    return 0;
}

// 0x4d5af0
int AIExpert::readRule()
{
    int hasItem = 0;
    int token = nextToken();
    while (token == 2) {
        if (m_tokenType == 2) {
            if (hasItem && !countItem())
                return 0;
        } else {
            if (hasItem) {
                if (m_tokenType == 1 && strcmp(m_token, "=>") == 0)
                    goto actions;
                setError(7, NULL);
                return 0;
            }
            if (!isalpha(m_token[0])) {
                setError(14, NULL);
                return 0;
            }
            if (m_active != 0)
                m_ruleName = defineRuleName(m_token);
        }
        if (!readFact(1))
            return 0;
        hasItem = 1;
        token = nextToken();
    }
    goto unexpectedEnd;
actions:
    hasItem = 0;
    m_rule.m_factCount = m_itemCount + 1;
    token = nextToken();
    while (token == 2) {
        if (m_tokenType != 2) {
            m_rule.m_itemCount = m_itemCount + 1;
            if (!hasItem) {
                setError(17, NULL);
                return 0;
            }
            if (m_tokenType != 3) {
                setError(8, NULL);
                return 0;
            }
            return 1;
        }
        if (!countItem())
            return 0;
        if (!readAction())
            return 0;
        hasItem = 1;
        token = nextToken();
    }
unexpectedEnd:
    if (token == 1)
        setError(26, NULL);
    return 0;
}

// 0x4d5c70
void AIExpert::popFile()
{
    m_fileDepth--;
    AIFileEntry *entry = &m_files[m_fileDepth];
    m_file = entry->m_file;
    m_fileName = m_files[m_fileDepth].m_fileName;
    m_lineNext = m_files[m_fileDepth].m_lineNext;
    m_lineNumber = m_files[m_fileDepth].m_lineNumber;
    CopyText(m_line, m_files[m_fileDepth].m_line);
    m_files[m_fileDepth] = AIFileEntry();
}

// 0x4d5e20
void AIExpert::popCondition()
{
    m_conditionDepth--;
    m_active = m_conditions[m_conditionDepth];
}

// 0x4d5e40
void AIExpert::pushFile()
{
    m_files[m_fileDepth].m_file = m_file;
    m_files[m_fileDepth].m_fileName = m_fileName;
    m_files[m_fileDepth].m_lineNext = m_lineNext;
    m_files[m_fileDepth].m_lineNumber = m_lineNumber;
    CopyText(m_files[m_fileDepth].m_line, m_line);
    m_fileDepth++;
}

// 0x4d5ef0
void AIExpert::pushCondition()
{
    m_conditions[m_conditionDepth] = m_active;
    m_conditionDepth++;
}

// 0x4d5f10
// 0.941: strcpy_s (see above).
void AIExpert::setError(int code, const char *message)
{
    if (m_error == NULL)
        return;
    CopyText(m_error->m_file, m_fileName != NULL ? m_fileName : "");
    switch (code) {
    case 0:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 19:
    case 20:
    case 21:
    case 23:
    case 24:
    case 26:
        m_error->m_line = m_lineNumber;
        break;
    default:
        code = 22;
    case 1:
    case 18:
        m_error->m_line = -1;
        break;
    }
    if (message != NULL)
        CopyText(m_error->m_message, message);
    else
        CopyText(m_error->m_message, getErrorText(code));
    m_error->m_code = code;
}

// 0x4773c0 (the linker's one body for functions of two arguments that
// return 0)
int AIExpert::FUN_004773c0(const char *, short)
{
    return 0;
}

// 0x4d6000
// The world's save of its computer players' script reader: the engine's
// part.
Result AIExpert::save(Stream *outfile)
{
    {
        const Result checked = AIExpertEngine::save(outfile);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

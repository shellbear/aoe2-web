// aiexpert.h: the AI's script reader and interpreter (AIExpert, by RTTI):
// the rule engine (aiexpertengine.h) with the table of the names the scripts
// use, the rule being read, and the stack of the files being read. The world
// makes one for all its computer players (World::createAi, its +0x208), then
// defines the scripts' names into it (0x4f1f20, 0x4e7a60, 0x4f7310...).
//
// Original path: game/ai/aiexpert.cpp (source anchor 0x4d5630); the header's
// name follows. The class name is from RTTI; every other name is ours.

#pragma once

#include <string.h>

#include <functional>

#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/strings/strings.h"
#include "game/ai/aiexpertengine.h"
#include "game/ai/airule.h"
#include "symboltable.h"

// A file the reader has open: the file, the line it was reading and where
// in it, the file's name and the line's number. 0x110 bytes; the expert
// keeps a stack of 10 (`load` nests them: 0x4d5e40 pushes the file being
// read, 0x4d5c70 takes it back).
struct AIFileEntry {
    // Inline, defined in aiexpert.cpp under its copy kept out of line for
    // the array's construction (0x4d3440; lever ca). Its destructor is the
    // compiler's: ref_ptr<TFile>'s (0x4394b0).
    inline AIFileEntry();

    ref_ptr<TFile> m_file;      // +0x0
    char m_line[0x100];         // +0x4
    char *m_lineNext;           // +0x104
    const char *m_fileName;     // +0x108
    int m_lineNumber;           // +0x10c
};

// What the reader reports of an error: the file, the line (-1 for none),
// the message and its code (AIExpert::getErrorText's). 0x18c bytes; the
// strategy AI keeps one (its +0x648 to +0x7d4). The Definitive Edition
// writes it to a scenario as it is ("errorInfo").
struct AIErrorInfo {
    // 0x4d3e50: "AI file Error: '<file>' Line <line>\n\n<message>".
    String description() const;

    char m_file[0x101];         // +0x0
    int m_line;                 // +0x104
    char m_message[0x80];       // +0x108
    int m_code;                 // +0x188
};

class AIExpert : public AIExpertEngine {
public:
    // 0x4d32a0: the expert read back from a saved game (World's load
    // calls it): the engine's part, then the players' symbol tables
    // (none yet) once that succeeded.
    AIExpert(Result *result, class Stream *stream);
    AIExpert(short maxRules, short maxFacts, short maxActions, short maxPlayers);  // 0x4d3060
    virtual ~AIExpert();        // slot 0, 0x4d3680 (deleting), 0x4d34c0

    // The definitions of the scripts' names (kinds 0, 1, 2, 3 and 5 of
    // AISymbol). Each returns 8, or 0 when the name was there already (4)
    // or kept another value (2).
    int defineAction(const char *name, char argumentCount, AIActionFunction function);  // 0x4d3950
    int defineOperator(const char *name, short value);                                  // 0x4d39e0
    int defineConstant(const char *name, short value);                                  // 0x4d3a60
    int defineFact(const char *name, int kind, char argumentCount, AIFactFunction function); // 0x4d3ae0
    // The same into one player's table (the player's index in the expert):
    // a constant, and a symbol (my-player-number, my-civ, BRITON-CIV...).
    int definePlayerConstant(int player, const char *name, int value);                  // 0x4d3b80
    int definePlayerSymbol(int player, const char *name);                               // 0x4d3c10
    // Defines a symbol the scripts' `#load-if-defined` tests.
    int defineSymbol(const char *name);                                                 // 0x4d3d50
    // TODO(decomp): the tables call a method of two arguments that defines
    // nothing and returns 0 (the linker's one body for such functions,
    // 0x4773c0) for four names: "king-of-the-hill" (30) and three
    // "amount-..." ones. What the source called is not known.
    int FUN_004773c0(const char *name, short value);
    // A player's tables (AIExpertEngine::addPlayer, room for a number of
    // rules: the strategy AI asks for 10000) and its own symbol table (211
    // buckets); the player's entry, or -1. Named by its address until the
    // strategy AI's call (taistrmd.cpp) takes a name.
    int addPlayerWithSymbols(short maxRules);   // 0x4d38c0
    // 0x4d36b0: the text of an error code (a __cdecl function of
    // aiexpert.cpp; the strategy AI's error dialog shows it).
    static const char *getErrorText(int code);
    // 0x4d48f0: a player's script read (by its entry, from its file; the
    // files it loads found by `findFile`, an error reported into `error`):
    // a failure with the error's text, or "%s ai file must have at least
    // one rule" for a script without one.
    Result loadScript(int player, const String &file, std::function<Result(const String &, FilePath *)> findFile,
                      AIErrorInfo *error);
    // 0x4d37f0: a player's tables emptied (the engine's resetPlayer) and its
    // symbol table made again (211 buckets): after a script's error, and
    // by the world's createAi once its scripts are read. 0 for a player it
    // does not have, else 1.
    int resetPlayer(int player);

    // The reader, in the order of the executable.
    // 0x4d3ca0: the number of a rule's name in the player's table (kind 4),
    // a new one (0x4d2170) for a name it does not know; -1 when there is no
    // room.
    short defineRuleName(const char *name);
    // 0x4d3dd0: a name of a kind in the player's table, else in the
    // expert's.
    AISymbol *findSymbol(const char *name, char kind);
    // 0x4d3e10, 0x4d3f20: the next token must be a ')' (1), or a name (1);
    // else an error and 0.
    int readClosingParenthesis();
    int readSymbol();
    // 0x4d3f60: the next token of the file into m_token (its type into
    // m_tokenType: 1 a name, 2 '(', 3 ')', 4 a quoted text): 2; 1 at the
    // end of the file, 0 on an error. ';' starts a comment to the end of
    // the line.
    int nextToken();
    // 0x4d43f0, 0x4d4400, 0x4d4410: whether no `#load-if` is open, whether
    // 50 are, and whether the innermost one's enclosing part was read.
    int isConditionStackEmpty();
    int isConditionStackFull();
    int topCondition();
    // 0x4d4420: one more item for the rule being read; 0 (and an error)
    // past 31.
    int countItem();
    // 0x4d4440: the error report emptied (code 25).
    void clearError();
    // 0x4d4480: a file read, found by the finder: its directives and
    // statements in turn.
    Result load(const char *name);
    // 0x4d6000: the script reader's part of a saved
    // game (the world's save writes it first when there is one).
    Result save(Stream *outfile);
    // 0x4d4b40: an action of a rule, after its '(': its name and arguments
    // (numbers, constants, texts kept in the string table).
    int readAction();
    // 0x4d4d60: a statement after its '(': load, load-random, defrule or
    // defconst.
    int readStatement();
    // 0x4d50f0: a fact of a rule (after its '(' when `opened`): an
    // operator with its one or two facts, or a fact with its arguments.
    int readFact(int opened);
    // 0x4d5390: a directive (#load-if-defined, #load-if-not-defined, #else,
    // #end-if).
    int readDirective();
    // 0x4d5630: load-random: the percentages and their files, one of them
    // read by a draw (or the last, unconditional one).
    int readLoadRandom();
    // 0x4d5af0: a rule after defrule: its facts, "=>", its actions.
    int readRule();
    // 0x4d5c70, 0x4d5e20, 0x4d5e40, 0x4d5ef0: the file stack's pop, the
    // condition stack's pop, the file stack's push, the condition stack's
    // push.
    void popFile();
    void popCondition();
    void pushFile();
    void pushCondition();
    // 0x4d5f10: an error of a code reported (with a message, or the code's
    // text), at the line being read or none.
    void setError(int code, const char *message);

    SymbolTable m_symbols;              // +0x38, 1013 buckets
    SymbolTable **m_playerSymbols;      // +0x40, one a player (the 4th number)
    int m_itemCount;                    // +0x44, the rule's items read
    AIRule m_rule;                      // +0x48, the rule being read
    int m_ruleName;                     // +0x358, the rule's name's number, -1
    int m_player;                       // +0x35c, the player's entry
    int m_hasRule;                      // +0x360, a rule was read
    // +0x364, what is read is kept (not in a `#load-if` part left out), 1
    int m_active;
    int m_tokenType;                    // +0x368
    char m_token[0x100];                // +0x36c
    char *m_tokenEnd;                   // +0x46c
    ref_ptr<TFile> m_file;              // +0x470, the file being read
    char m_line[0x100];                 // +0x474, the line being read
    char *m_lineNext;                   // +0x574
    const char *m_fileName;             // +0x578
    int m_lineNumber;                   // +0x57c
    AIErrorInfo *m_error;               // +0x580
    int m_fileDepth;                    // +0x584
    AIFileEntry m_files[10];            // +0x588
    int m_conditionDepth;               // +0x1028
    int m_conditions[0x32];             // +0x102c, each `#load-if`'s m_active before it
    int unk_0x10f4;                     // +0x10f4
    std::function<Result(const String &, FilePath *)> m_findFile;   // +0x10f8
    String m_text;                      // +0x1120, the line read
    int unk_0x112c;                     // +0x112c
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(sizeof(AIFileEntry) == 0x110, "");
static_assert(offsetof(AIExpert, m_rule) == 0x48, "");
static_assert(offsetof(AIExpert, m_file) == 0x470, "");
static_assert(offsetof(AIExpert, m_files) == 0x588, "");
static_assert(offsetof(AIExpert, m_findFile) == 0x10f8, "");
static_assert(offsetof(AIExpert, m_conditionDepth) == 0x1028, "");
static_assert(offsetof(AIExpert, m_text) == 0x1120, "");
static_assert(sizeof(AIErrorInfo) == 0x18c, "");
static_assert(sizeof(AIExpert) == 0x1130, "");
#endif

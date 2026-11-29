// symboltable.h: the table of names the AI's script reader knows (the
// expert's +0x38 and one per player): a hash table of chained entries, each a
// name with a kind and a value.
//
// Original path: not known; symboltable.h is provisional, after what the
// class does. The class has no virtual function (no RTTI): its name and its
// members' are ours. Its code lies in the old RGE files' range, between the
// pathing system's heap (0x801e90) and pathsys.cpp's AI symbols (0x802710).

#pragma once

// What a name stands for: its kind (0 an action, 1 a logical operator, 2 a
// constant, 3 a fact, 4 a constant the script defines, 5 a symbol a
// `#load-if-defined` tests) and its value (the index of the action or the
// fact, the constant's value; 1 for a symbol). 4 bytes.
struct AISymbol {
    char kind;          // +0x0
    short value;        // +0x2
};

class SymbolTable {
public:
    // An entry: the next of its bucket, its own copy of the name, and what
    // the name stands for. 0xc bytes.
    struct Entry {
        Entry *next;        // +0x0
        char *name;         // +0x4
        AISymbol symbol;    // +0x8
    };

    SymbolTable(int bucketCount);               // 0x801f50
    ~SymbolTable();                             // 0x801fa0
    // The entry of a name and kind: the one there, or a new one at the end
    // of its bucket with the symbol given (a symbol already there keeps its
    // value). Returns the entry's symbol.
    AISymbol *insert(const char *name, const AISymbol &symbol); // 0x801ff0
    void clear();                               // 0x8020f0
    // The symbol of a name and kind, or null.
    AISymbol *find(const char *name, char kind); // 0x802160
    int hash(const char *name);                 // 0x8021d0

    int m_bucketCount;      // +0x0
    Entry **m_buckets;      // +0x4
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AISymbol) == 4, "");
static_assert(sizeof(SymbolTable::Entry) == 0xc, "");
static_assert(sizeof(SymbolTable) == 8, "");
#endif

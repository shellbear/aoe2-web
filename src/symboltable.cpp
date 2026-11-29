// symboltable.cpp: the table of names the AI's script reader knows
// (symboltable.h).
//
// Original path: not known (provisional). The file runs from 0x801f50 to
// 0x802260: the constructor, the destructor, the insertion, the clearing,
// the search and the hash.

// The old code copies with strcpy, which /sdl rejects without this.
#define _CRT_SECURE_NO_WARNINGS

#include "symboltable.h"

#include <stdlib.h>
#include <string.h>

// 0x801f50
SymbolTable::SymbolTable(int bucketCount)
{
    m_bucketCount = bucketCount;
    m_buckets = new Entry *[bucketCount];
    for (int i = 0; i < m_bucketCount; i++)
        m_buckets[i] = NULL;
}

// 0x801fa0
// Its exception frame with no state is the destructor's (noexcept) around
// clear, which may throw under /EHa: clear calls free, a C function (exact
// with the names malloc'd and freed as the
// executable does).
SymbolTable::~SymbolTable()
{
    clear();
    delete[] m_buckets;
}

// 0x801ff0
AISymbol *SymbolTable::insert(const char *name, const AISymbol &symbol)
{
    int index = hash(name);
    Entry *previous = NULL;
    Entry *entry;
    for (entry = m_buckets[index]; entry != NULL; entry = entry->next) {
        if (strcmp(name, entry->name) == 0 && entry->symbol.kind == symbol.kind)
            return &entry->symbol;
        previous = entry;
    }
    entry = new Entry;
    entry->next = NULL;
    // The name's copy is malloc'd (0x8ea489), not made by new[].
    entry->name = (char *)malloc(strlen(name) + 1);
    entry->symbol = symbol;
    strcpy(entry->name, name);
    if (previous == NULL)
        m_buckets[index] = entry;
    else
        previous->next = entry;
    return &entry->symbol;
}

// 0x8020f0
void SymbolTable::clear()
{
    for (int i = 0; i < m_bucketCount; i++) {
        Entry *entry = m_buckets[i];
        while (entry != NULL) {
            Entry *next = entry->next;
            free(entry->name);  // free, 0x8ea484: insert malloc'd it
            delete entry;
            entry = next;
        }
    }
    for (int i = 0; i < m_bucketCount; i++)
        m_buckets[i] = NULL;
}

// 0x802160
AISymbol *SymbolTable::find(const char *name, char kind)
{
    for (Entry *entry = m_buckets[hash(name)]; entry != NULL; entry = entry->next) {
        if (strcmp(name, entry->name) == 0 && entry->symbol.kind == kind)
            return &entry->symbol;
    }
    return NULL;
}

// 0x8021d0
// 0.936 (`rest` declared first, its frame slot
// the executable's; lever declup): the same loads, sums and
// division; the executable keeps one more register and walks the last
// bytes with two pointers.
// The sum of the name's whole 4-byte words, plus its last bytes read as one
// word, modulo the count of buckets.
int SymbolTable::hash(const char *name)
{
    unsigned int rest = 0;
    unsigned int length = 0;
    while (name[length] != 0)
        length++;
    const unsigned int *word = (const unsigned int *)name;
    unsigned int sum = 0;
    for (unsigned int words = length >> 2; words != 0; words--)
        sum += *word++;
    name = (const char *)word;
    char *restBytes = (char *)&rest;
    while (*name != 0) {
        *restBytes = *name;
        name++;
        restBytes++;
    }
    int index = (rest + sum) % m_bucketCount;
    if (index < 0)
        index = -index;
    return index;
}

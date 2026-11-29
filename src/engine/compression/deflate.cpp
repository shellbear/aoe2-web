// deflate.cpp: see deflate.h.
//
// The file runs from 0x428e70 to 0x42b072: errors.cpp's message boxes lie in
// front of it (0x428e50) and indent.cpp behind it (0x42b080). It is C code
// over one state, which every entry point makes current through file-level
// globals (0xace5a8 on): the window, the hash chains, the symbols of the
// block being made and its trees live in the state; the bit writer's and the
// tree builder's working values in the globals.
//
// How it encodes: the input is copied into a 32 KB window in pieces of 4 KB;
// each position's three bytes are hashed (13 bits) into chains of earlier
// positions, which a match is searched along (as many links as the level
// says). Literals and matches are kept as symbols (a byte, or the length less
// 3 and a 16-bit distance, with a flag bit each, 32 to a word) until 0x3000
// of them make a block, which is written with the fixed codes, with codes of
// its own (dynamic) or stored, as the block kind says or as is smallest.
//
// The words of the window and of the symbols are read and written at any
// address, as x86 (and wasm) allow.
//
// Checked by tools/deflate_check.py: every scenario under game/ re-encodes
// to the bytes the original wrote (level 75, the smallest block, greedy:
// the settings the game writes with), and zlib decodes random inputs back
// with every kind of block and matcher.
//
// The names are ours: nothing in the executable names this code.

#include "engine/compression/deflate.h"

#include <stddef.h>

// The encoder's state: 0x38180 bytes, which the caller allocates.
struct DeflateState {
    unsigned char window[0x9102];       // +0x0, 32 KB and a copy of its first 0x1102 bytes behind them
    unsigned short heads[0x2000];       // +0x9102, the last position of each hash, 0xffff for none
    unsigned short previous[0x8000];    // +0xd102, the position before each in its hash's chain
    unsigned short next[0x8000];        // +0x1d102, the position after each in its chain, or its hash | 0x8000
    unsigned char symbols[0x9002];      // +0x2d102, the block's literals (1 byte) and matches (3 bytes)
    unsigned char *symbolEnd;           // +0x36104
    int symbolCount;                    // +0x36108, counted 32 at a time
    unsigned int flags[0x180];          // +0x3610c, a bit for each symbol, set for a match
    unsigned int *flagsAt;              // +0x3670c
    int flagBitsLeft;                   // +0x36710, in the word at flagsAt
    unsigned int blockStart;            // +0x36714, the window position of the block's first byte
    unsigned int blockEnd;              // +0x36718
    int blockSize;                      // +0x3671c, the bytes the block's symbols stand for
    int literalFreq[0x120];             // +0x36720
    int distanceFreq[0x20];             // +0x36ba0
    int lengthFreq[0x13];               // +0x36c20, of the code lengths' codes
    int literalLength[0x120];           // +0x36c6c
    int distanceLength[0x20];           // +0x370ec
    int lengthLength[0x13];             // +0x3716c
    unsigned int literalCode[0x120];    // +0x371b8
    unsigned int distanceCode[0x20];    // +0x37638
    unsigned int lengthCode[0x13];      // +0x376b8
    int lengths[0x140];                 // +0x37704, the literals' and distances' code lengths in a row
    int runs[0x140];                    // +0x37c04, those lengths as the codes 0 to 18 and their extra values
    int *runsEnd;                       // +0x38104
    int literalCount;                   // +0x38108, the literal codes sent (257 or more)
    int distanceCount;                  // +0x3810c, the distance codes sent (1 or more)
    unsigned int savedBitBuffer;        // +0x38110, the globals between two calls
    int savedBitCount;                  // +0x38114
    int savedCountOnly;                 // +0x38118
    unsigned int bitEstimate;           // +0x3811c, the bits counted while only counting
    unsigned int position;              // +0x38120, in the window
    int lookahead;                      // +0x38124, the bytes from position on not encoded yet
    unsigned int limit;                 // +0x38128, where encoding stops for now
    int savedMatchLength;               // +0x3812c
    unsigned int savedMatchPosition;    // +0x38130
    int level;                          // +0x38134, how many links of a chain are searched
    int blockKind;                      // +0x38138, 0 fixed, 1 dynamic, else the smallest
    int greedy;                         // +0x3813c, 0 for lazy matching
    int finishing;                      // +0x38140, the input's end was given
    int wrapped;                        // +0x38144, the window has been filled once
    unsigned int hashPosition;          // +0x38148, the 4 KB piece of the window being filled
    unsigned int windowEnd;             // +0x3814c, where the next input is copied to
    int pieceRoom;                      // +0x38150, what the piece can still take
    const unsigned char *input;         // +0x38154
    int inputLeft;                      // +0x38158
    const unsigned char *inputStart;    // +0x3815c
    int inputSize;                      // +0x38160
    unsigned char *outBuffer;           // +0x38164
    int outSize;                        // +0x38168
    DeflateFlush flush;                 // +0x3816c
    unsigned char *savedOut;            // +0x38170
    int savedOutLeft;                   // +0x38174
    void *context;                      // +0x38178
    unsigned int magic;                 // +0x3817c, 0x12345678 while started, 0xabcd1234 ended
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DeflateState, heads) == 0x9102, "");
static_assert(offsetof(DeflateState, symbols) == 0x2d102, "");
static_assert(offsetof(DeflateState, symbolEnd) == 0x36104, "");
static_assert(offsetof(DeflateState, flagsAt) == 0x3670c, "");
static_assert(offsetof(DeflateState, literalFreq) == 0x36720, "");
static_assert(offsetof(DeflateState, lengths) == 0x37704, "");
static_assert(offsetof(DeflateState, runsEnd) == 0x38104, "");
static_assert(offsetof(DeflateState, position) == 0x38120, "");
static_assert(offsetof(DeflateState, level) == 0x38134, "");
static_assert(offsetof(DeflateState, magic) == 0x3817c, "");
static_assert(sizeof(DeflateState) == 0x38180, "");
#endif

// The current state and the working values (0xace5a8 to 0xacf5f8).
static DeflateState *g_state;           // 0xace5a8
static unsigned char *g_window;         // 0xace5ac
static unsigned short *g_heads;         // 0xace5b0
static unsigned short *g_previous;      // 0xace5b4
static unsigned short *g_next;          // 0xace5b8
static int g_level;                     // 0xace5bc
static int g_matchLength;               // 0xace5c0
static unsigned int g_matchPosition;    // 0xace5c4
static unsigned char *g_out;            // 0xace5c8
static int g_outLeft;                   // 0xace5cc
static unsigned int g_bitBuffer;        // 0xace5d0
static int g_bitCount;                  // 0xace5d4
static int g_countOnly;                 // 0xace5d8, only count the bits (into bitEstimate)
static int g_codeCount;                 // 0xace5dc, the symbols with a code
static int g_heap[0x122];               // 0xace5e0, from 1
static int g_link[0x120];               // 0xacea68, the symbols merged under each, -1 ends
static int g_sorted[0x120];             // 0xaceee8, the symbols by their code length
static int g_lengthCount[0x22];         // 0xacf368, the codes of each length
static int g_nextCode[0x22];            // 0xacf3f0
static int g_lengths[0x120];            // 0xacf478

// The tables (0xaab918 to 0xaac530).

// 0xaab918: the order the code length codes are sent in
static unsigned char s_lengthOrder[19] = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15,
};

// 0xaab930: the literal/length code of each length less 3
static unsigned short s_lengthCode[256] = {
    257, 258, 259, 260, 261, 262, 263, 264, 265, 265, 266, 266, 267, 267, 268, 268,
    269, 269, 269, 269, 270, 270, 270, 270, 271, 271, 271, 271, 272, 272, 272, 272,
    273, 273, 273, 273, 273, 273, 273, 273, 274, 274, 274, 274, 274, 274, 274, 274,
    275, 275, 275, 275, 275, 275, 275, 275, 276, 276, 276, 276, 276, 276, 276, 276,
    277, 277, 277, 277, 277, 277, 277, 277, 277, 277, 277, 277, 277, 277, 277, 277,
    278, 278, 278, 278, 278, 278, 278, 278, 278, 278, 278, 278, 278, 278, 278, 278,
    279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279,
    280, 280, 280, 280, 280, 280, 280, 280, 280, 280, 280, 280, 280, 280, 280, 280,
    281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281,
    281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281, 281,
    282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282,
    282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282, 282,
    283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283,
    283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283, 283,
    284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284,
    284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 284, 285,
};

// 0xaabb30: the extra bits' count of each length less 3
static unsigned char s_lengthExtraBits[256] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0,
};

// 0xaabc30: the mask of those extra bits
static unsigned char s_lengthExtraMask[256] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31,
    31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31,
    31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31,
    31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 0,
};

// 0xaabd30: the distance code of each distance less 1 below 0x200
static unsigned char s_nearDistanceCode[512] = {
    0, 1, 2, 3, 4, 4, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 9, 9,
    10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
    14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
    14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
};

// 0xaabf30: its extra bits' count
static unsigned char s_nearDistanceExtraBits[512] = {
    0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
};

// 0xaac130: the mask of those extra bits
static unsigned char s_nearDistanceExtraMask[512] = {
    0, 0, 0, 0, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31,
    31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31,
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63,
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63,
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63,
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
};

// 0xaac330: the distance code of each distance less 1 from 0x200 on, by its bits 8 and up
static unsigned char s_farDistanceCode[128] = {
    0, 0, 18, 19, 20, 20, 21, 21, 22, 22, 22, 22, 23, 23, 23, 23, 24, 24, 24, 24, 24, 24, 24, 24, 25, 25, 25, 25, 25, 25, 25, 25,
    26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27,
    28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
    29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29,
};

// 0xaac3b0: its extra bits' count
static unsigned char s_farDistanceExtraBits[128] = {
    0, 0, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
    13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
};

// 0xaac430: the mask of those extra bits
static unsigned short s_farDistanceExtraMask[128] = {
    0, 0, 255, 255, 511, 511, 511, 511, 1023, 1023, 1023, 1023, 1023, 1023, 1023, 1023,
    2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047, 2047,
    4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095,
    4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095,
    8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191,
    8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191,
    8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191,
    8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191, 8191,
};


static int FlushBlock(int last);
static int SendTrees();
static int DeflateInput();
static void ResetChains();
static void ForgetPositions(unsigned int position);
static int FillWindow();
static int Encode();
static int EncodeRest();
static int EncodeFast();
static int EncodeGreedy();
static int EncodeLazy();
static int EncodeTo(unsigned int end);
static int NextFlagWord();
static void FindLongestMatch(unsigned int position);
static int AlignBits();
static int FinishStream();
static int FlushOutput();
static void InsertPositions(unsigned int position, unsigned int count);
static void BuildTree(int count, int *freq, int *lengths);
static void SiftDown(int *heap, int *freq, int size, int at);
static void LimitLengths(int maximum);
static void MakeCodes(int count, int *lengths, int maximum, unsigned int *codes);
static void SortByLength(int count, int *lengths);
static void BuildLengthTree();
static void BuildDynamicTrees();
static void BuildFixedTrees();
static void CopyInts(int *to, const int *from, int count);
static void FillInts(int *to, int value, int count);
static void CopyBytes(void *to, const void *from, int count);
static void FillBytes(void *to, unsigned char value, unsigned int count);
static int PutBits(unsigned int value, int count);
static int *PutRun(int *out, int length, int count);
static int *PutZeroRun(int *out, int count);
static int StartDynamicBlock();
static int WriteStoredBlock();
static int StartFixedBlock();

// The symbols of a literal and of a match, appended to the block.
#define PUT_LITERAL(s, value)                                                                                  \
    {                                                                                                          \
        *(s)->symbolEnd = (value);                                                                             \
        (s)->symbolEnd++;                                                                                      \
        (s)->position++;                                                                                       \
        (s)->lookahead--;                                                                                      \
        (s)->blockSize++;                                                                                      \
        *(s)->flagsAt <<= 1;                                                                                   \
    }
#define PUT_MATCH(s, length, distance)                                                                         \
    {                                                                                                          \
        *(s)->symbolEnd = (unsigned char)((length) - 3);                                                       \
        (s)->symbolEnd++;                                                                                      \
        *(unsigned short *)(s)->symbolEnd = (unsigned short)(distance);                                        \
        (s)->symbolEnd += 2;                                                                                   \
        (s)->position += (length);                                                                             \
        (s)->lookahead -= (length);                                                                            \
        (s)->blockSize += (length);                                                                            \
        *(s)->flagsAt = *(s)->flagsAt * 2 | 1;                                                                 \
    }
// One byte into the output buffer, which is handed on first when full.
#define PUT_BYTE(value)                                                                                        \
    {                                                                                                          \
        while (--g_outLeft < 0) {                                                                              \
            g_outLeft++;                                                                                       \
            if (FlushOutput() != 0)                                                                            \
                return 1;                                                                                      \
        }                                                                                                      \
        *g_out++ = (unsigned char)(value);                                                                     \
    }

// 0x428e70
// Writes the block's symbols with its codes, then the end of the block.
// 0.853: the calls and tests match; the executable widens the tables' bytes
// as it loads them and keeps the flag word's pointer in its frame.
static int WriteSymbols()
{
    int bitsLeft = 0;
    int flags = 0;
    int count = g_state->symbolCount;
    const unsigned char *at = g_state->symbols;
    const unsigned int *flagAt = g_state->flags;
    for (; count > 0; count--) {
        if (bitsLeft == 0) {
            flags = *flagAt++;
            bitsLeft = 32;
        }
        unsigned int value = *at;
        if (flags < 0) {
            unsigned int distance = *(const unsigned short *)(at + 1);
            unsigned int code = s_lengthCode[value];
            if (PutBits(g_state->literalCode[code], g_state->literalLength[code]) != 0)
                return 1;
            if (PutBits(s_lengthExtraMask[value] & value, s_lengthExtraBits[value]) != 0)
                return 1;
            distance--;
            unsigned int mask;
            int extraBits;
            if (distance < 0x200) {
                code = s_nearDistanceCode[distance];
                if (PutBits(g_state->distanceCode[code], g_state->distanceLength[code]) != 0)
                    return 1;
                extraBits = s_nearDistanceExtraBits[distance];
                mask = s_nearDistanceExtraMask[distance];
            }
            else {
                code = s_farDistanceCode[distance >> 8];
                if (PutBits(g_state->distanceCode[code], g_state->distanceLength[code]) != 0)
                    return 1;
                extraBits = s_farDistanceExtraBits[distance >> 8];
                mask = s_farDistanceExtraMask[distance >> 8];
            }
            if (PutBits(mask & distance, extraBits) != 0)
                return 1;
            at += 3;
        }
        else {
            at++;
            if (PutBits(g_state->literalCode[value], g_state->literalLength[value]) != 0)
                return 1;
        }
        bitsLeft--;
        flags <<= 1;
    }
    if (PutBits(g_state->literalCode[256], g_state->literalLength[256]) != 0)
        return 1;
    return 0;
}

// 0x429020
// Writes the block (not the last one) in its kind, or in the smallest of
// the three when the kind lets it choose, and starts the next one; with
// `last`, writes an empty fixed block that ends the stream behind it.
static int FlushBlock(int last)
{
    g_state->blockEnd = g_state->position;
    if (g_state->symbolCount != 0) {
        if (PutBits(0, 1) != 0)
            return 1;
        int failed;
        if (g_state->blockKind == 0) {
            BuildFixedTrees();
            failed = StartFixedBlock();
        }
        else if (g_state->blockKind == 1) {
        dynamic:
            BuildDynamicTrees();
        dynamicBuilt:
            failed = StartDynamicBlock();
        }
        else {
            if (g_state->symbolCount >= 0x80) {
                // A larger one: its own codes or stored.
                if (g_state->blockSize >= 0x3999)
                    goto dynamic;
                g_countOnly = 1;
                g_state->bitEstimate = 0;
                BuildDynamicTrees();
                if (StartDynamicBlock() != 0)
                    return 1;
                if (WriteSymbols() != 0)
                    return 1;
                g_countOnly = 0;
                unsigned int storedBits = g_state->blockSize * 8 + 0x22;
                unsigned int odd = (g_bitCount + 2) & 7;
                if (odd != 0)
                    storedBits += 8 - odd;
                if (g_state->bitEstimate <= storedBits) {
                    if (StartDynamicBlock() != 0)
                        return 1;
                    if (WriteSymbols() != 0)
                        return 1;
                    goto next;
                }
            }
            else {
                // A small block: the fixed codes, codes of its own or
                // stored, whichever is smallest.
                g_countOnly = 1;
                g_state->bitEstimate = 0;
                BuildFixedTrees();
                if (StartFixedBlock() != 0)
                    return 1;
                if (WriteSymbols() != 0)
                    return 1;
                unsigned int fixedBits = g_state->bitEstimate;
                g_state->bitEstimate = 0;
                BuildDynamicTrees();
                if (StartDynamicBlock() != 0)
                    return 1;
                if (WriteSymbols() != 0)
                    return 1;
                g_countOnly = 0;
                unsigned int storedBits = g_state->blockSize * 8 + 0x22;
                unsigned int odd = (g_bitCount + 2) & 7;
                if (odd != 0)
                    storedBits += 8 - odd;
                if (fixedBits <= storedBits || g_state->bitEstimate <= storedBits) {
                    if (fixedBits < g_state->bitEstimate) {
                        BuildFixedTrees();
                        failed = StartFixedBlock();
                        goto built;
                    }
                    goto dynamicBuilt;
                }
            }
            g_countOnly = 0;
            if (WriteStoredBlock() != 0)
                return 1;
            goto next;
        }
    built:
        if (failed != 0)
            return 1;
        if (WriteSymbols() != 0)
            return 1;
    }
next:
    g_state->flagsAt = g_state->flags;
    g_state->symbolEnd = g_state->symbols;
    g_state->flagBitsLeft = 0x20;
    g_state->symbolCount = 0;
    g_state->blockSize = 0;
    g_state->blockStart = g_state->blockEnd;
    if (last == 0)
        return 0;
    if (PutBits(1, 1) == 0) {
        BuildFixedTrees();
        if (StartFixedBlock() == 0 && WriteSymbols() == 0)
            return 0;
    }
    return 1;
}

// 0x4292a0
// The header of a dynamic block: the counts, the code lengths' code and
// the literals' and distances' code lengths in it.
static int SendTrees()
{
    if (PutBits(g_state->literalCount - 0x101, 5) == 0 && PutBits(g_state->distanceCount - 1, 5) == 0) {
        int count;
        for (count = 0x12; count >= 0; count--) {
            if (g_state->lengthLength[s_lengthOrder[count]] != 0)
                break;
        }
        count++;
        if (count < 4)
            count = 4;
        if (PutBits(count - 4, 4) == 0) {
            for (int i = 0; i < count; i++) {
                if (PutBits(g_state->lengthLength[s_lengthOrder[i]], 3) != 0)
                    return 1;
            }
            for (int *at = g_state->runs; at < g_state->runsEnd;) {
                int code = *at++;
                if (PutBits(g_state->lengthCode[code], g_state->lengthLength[code]) != 0)
                    return 1;
                if (code == 16) {
                    if (PutBits(*at++, 2) != 0)
                        return 1;
                }
                else if (code == 17) {
                    if (PutBits(*at++, 3) != 0)
                        return 1;
                }
                else if (code == 18) {
                    if (PutBits(*at++, 7) != 0)
                        return 1;
                }
            }
            return 0;
        }
    }
    return 1;
}

// 0x4293e0
unsigned int DeflateStateSize()
{
    return sizeof(DeflateState);
}

// 0x4293f0
int Deflate(void *state, const void *data, unsigned int size, int end)
{
    g_state = (DeflateState *)state;
    if (state == NULL || g_state->magic != 0x12345678)
        return 2;
    g_state->inputSize = size;
    g_state->inputLeft = size;
    g_state->finishing = end;
    g_heads = g_state->heads;
    g_previous = g_state->previous;
    g_next = g_state->next;
    g_level = g_state->level;
    g_matchLength = g_state->savedMatchLength;
    g_matchPosition = g_state->savedMatchPosition;
    g_bitBuffer = g_state->savedBitBuffer;
    g_bitCount = g_state->savedBitCount;
    g_countOnly = g_state->savedCountOnly;
    g_out = g_state->savedOut;
    g_outLeft = g_state->savedOutLeft;
    g_state->inputStart = (const unsigned char *)data;
    g_state->input = (const unsigned char *)data;
    g_window = g_state->window;
    int result = DeflateInput();
    g_state->savedMatchLength = g_matchLength;
    g_state->savedCountOnly = g_countOnly;
    g_state->savedMatchPosition = g_matchPosition;
    g_state->savedOut = g_out;
    g_state->savedBitBuffer = g_bitBuffer;
    g_state->savedOutLeft = g_outLeft;
    g_state->savedBitCount = g_bitCount;
    return result;
}

// 0x429530
void DeflateEnd(void *state)
{
    g_state = (DeflateState *)state;
    g_state->magic = 0xabcd1234;
}

// 0x429550
// The level kept within 1 to 1500 by two ternaries (the executable's cmovl
// and cmovg on the parameter; same 1.000, the rest the
// order of two loads).
int DeflateInit(void *state, int level, int blockKind, int greedy, void *buffer, unsigned int bufferSize,
                DeflateFlush flush, void *context)
{
    level = level < 1 ? 1 : level;
    g_state = (DeflateState *)state;
    level = level > 1500 ? 1500 : level;
    g_state->pieceRoom = 0x1000;
    g_state->level = level;
    g_state->blockKind = blockKind;
    g_state->greedy = greedy;
    g_state->outSize = bufferSize;
    g_state->savedOutLeft = bufferSize;
    g_state->flush = flush;
    g_state->outBuffer = (unsigned char *)buffer;
    g_state->savedOut = (unsigned char *)buffer;
    g_state->context = context;
    ResetChains();
    g_state->magic = 0x12345678;
    return 0;
}

// 0x4295e0
// Copies the input into the window a piece at a time and encodes each full
// piece; at the input's end (with `end`), encodes the rest and ends the
// stream. 0 when the input is used up, 1 when the stream ended or a flush
// failed.
static int DeflateInput()
{
    for (;;) {
        if (FillWindow() != 0 && g_state->finishing == 0)
            return 0;
        if (g_state->wrapped != 0)
            ForgetPositions(g_state->hashPosition);
        InsertPositions(g_state->hashPosition, g_state->lookahead);
        if (g_state->hashPosition == 0)
            CopyBytes(g_state->window + 0x8000, g_state->window, 0x1102);
        if (EncodeTo(g_state->hashPosition) != 0)
            return 1;
        g_state->hashPosition += 0x1000;
        if (g_state->hashPosition == 0x8000) {
            g_state->hashPosition = 0;
            g_state->wrapped = 1;
        }
        if (g_state->finishing != 0 && g_state->inputLeft == 0) {
            if (EncodeRest() == 0 && FinishStream() == 0 && AlignBits() == 0 && FlushOutput() == 0)
                g_state->magic = 0xabcd1234;
            return 1;
        }
        g_state->lookahead = 0;
    }
}

// 0x4296f0
static void ResetChains()
{
    DeflateState *state = g_state;
    for (int i = 0; i < 0x8000; i++) {
        state->next[i] = 0xffff;
        state->previous[i] = 0xffff;
    }
    unsigned int *heads = (unsigned int *)state->heads;
    for (int i = 0; i < 0x1000; i++)
        heads[i] = 0xffffffff;
    state->flagBitsLeft = 0x20;
    state->flagsAt = state->flags;
    state->symbolEnd = state->symbols;
}

// 0x429760
// Unlinks the 4 KB of positions from `position` on, which the window is
// about to overwrite, from the chains.
static void ForgetPositions(unsigned int position)
{
    for (unsigned int end = position + 0x1000; position < end; position++) {
        unsigned int link = g_next[position];
        if ((link & 0x8000) == 0)
            g_previous[link] = 0xffff;
        else if (link != 0xffff)
            g_heads[link & 0x7fff] = 0xffff;
    }
}

// 0x4297c0
// Copies input into the window's current piece: 0 when the piece is full,
// 1 when the input ran out first (at the end the rest of the piece is
// zeroed).
static int FillWindow()
{
    int count = g_state->inputLeft;
    if (g_state->pieceRoom <= count)
        count = g_state->pieceRoom;
    CopyBytes(g_window + g_state->windowEnd, g_state->input, count);
    g_state->pieceRoom -= count;
    g_state->input += count;
    g_state->inputLeft -= count;
    g_state->lookahead += count;
    g_state->windowEnd = (g_state->windowEnd + count) & 0x7fff;
    if (g_state->pieceRoom != 0) {
        if (g_state->finishing != 0)
            FillBytes(g_window + g_state->windowEnd, 0, g_state->pieceRoom);
        return 1;
    }
    g_state->pieceRoom = 0x1000;
    return 0;
}

// 0x429860
static int Encode()
{
    if (g_state->greedy == 0)
        return EncodeLazy();
    if (g_level < 4)
        return EncodeFast();
    return EncodeGreedy();
}

// 0x429890
// Encodes everything still in the window.
static int EncodeRest()
{
    g_state->limit = 0xffff;
    return Encode();
}

// 0x4298b0
// The lowest levels: only the chain's latest position is tried.
static int EncodeFast()
{
    while (g_state->lookahead != 0) {
        unsigned int position = g_state->position;
        if (position >= g_state->limit)
            break;
        g_matchPosition = g_previous[position & 0x7fff];
        if (g_matchPosition != 0xffff) {
            const short *there = (const short *)(g_window + g_matchPosition);
            const short *here = (const short *)(g_window + position);
            if (*there == *here) {
                const short *a = there;
                const short *b = here;
                int count = 32;
                while (*++a == *++b && *++a == *++b && *++a == *++b && *++a == *++b && --count > 0)
                    ;
                int length;
                if (count == 0)
                    length = 258;
                else
                    length = (int)(((const unsigned char *)a - g_window - g_matchPosition) >> 1) * 2
                             + ((char)*a == (char)*b);
                g_matchLength = length;
                if (length > g_state->lookahead) {
                    g_matchLength = g_state->lookahead;
                    length = g_state->lookahead;
                    if (length <= 2) {
                        PUT_LITERAL(g_state, *(const unsigned char *)here);
                        goto counted;
                    }
                }
                unsigned int distance = (position - g_matchPosition) & 0x7fff;
                if (length == 3 && distance >= 0x4000) {
                    PUT_LITERAL(g_state, *(const unsigned char *)here);
                }
                else {
                    PUT_MATCH(g_state, length, distance);
                }
            }
            else {
                PUT_LITERAL(g_state, *(const unsigned char *)here);
            }
        }
        else {
            PUT_LITERAL(g_state, g_window[position]);
        }
    counted:
        if (--g_state->flagBitsLeft == 0 && NextFlagWord() != 0)
            return 1;
    }
    g_state->position &= 0x7fff;
    return 0;
}

// 0x429ab0
// Greedy matching: the longest match at each position is taken.
static int EncodeGreedy()
{
    while (g_state->lookahead != 0) {
        unsigned int position = g_state->position;
        if (position >= g_state->limit)
            break;
        if (g_previous[position & 0x7fff] == 0xffff) {
            PUT_LITERAL(g_state, g_window[position]);
            if (--g_state->flagBitsLeft == 0 && NextFlagWord() != 0)
                return 1;
            continue;
        }
        g_matchLength = 2;
        FindLongestMatch(position);
        if (g_matchLength != 2) {
            if (g_matchLength > g_state->lookahead)
                g_matchLength = g_state->lookahead;
            if (g_matchLength > 2) {
                unsigned int distance = (position - g_matchPosition) & 0x7fff;
                if (g_matchLength != 3 || distance < 0x4000) {
                    PUT_MATCH(g_state, g_matchLength, distance);
                    goto counted;
                }
            }
        }
        PUT_LITERAL(g_state, g_window[position]);
    counted:
        if (--g_state->flagBitsLeft == 0 && NextFlagWord() != 0)
            return 1;
    }
    g_state->position &= 0x7fff;
    return 0;
}

// 0x429c50
// Lazy matching: a match short of 128 bytes is put off while the next
// position has a longer one.
static int EncodeLazy()
{
    while (g_state->lookahead != 0) {
        unsigned int position = g_state->position;
        if (position >= g_state->limit)
            break;
        if (g_previous[position & 0x7fff] == 0xffff) {
            PUT_LITERAL(g_state, g_window[position]);
        }
        else {
            g_matchLength = 2;
            FindLongestMatch(position);
            unsigned int matchPosition = g_matchPosition;
            int length = g_matchLength;
            if (length == 2) {
                PUT_LITERAL(g_state, g_window[position]);
            }
            else {
                while (length < 0x80) {
                    unsigned int at = g_state->position;
                    if (g_previous[(at + 1) & 0x7fff] == 0xffff)
                        break;
                    FindLongestMatch(at + 1);
                    if (g_state->lookahead - 1 < g_matchLength)
                        g_matchLength = g_state->lookahead - 1;
                    if (g_matchLength <= length)
                        break;
                    PUT_LITERAL(g_state, g_window[at]);
                    matchPosition = g_matchPosition;
                    length = g_matchLength;
                    if (--g_state->flagBitsLeft == 0 && NextFlagWord() != 0)
                        return 1;
                }
                if (g_state->lookahead < length && g_state->lookahead < 3) {
                    PUT_LITERAL(g_state, g_window[g_state->position]);
                }
                else {
                    if (g_state->lookahead < length)
                        length = g_state->lookahead;
                    unsigned int distance = (g_state->position - matchPosition) & 0x7fff;
                    if (length == 3 && distance > 0x3fff) {
                        PUT_LITERAL(g_state, g_window[g_state->position]);
                    }
                    else {
                        PUT_MATCH(g_state, length, distance);
                    }
                }
            }
        }
        if (--g_state->flagBitsLeft == 0 && NextFlagWord() != 0)
            return 1;
    }
    g_state->position &= 0x7fff;
    return 0;
}

// 0x429ed0
// Encodes up to 0xefd bytes past `end`, the start of the piece just copied.
static int EncodeTo(unsigned int end)
{
    unsigned int count = (end - g_state->position) & 0x7fff;
    g_state->lookahead += count;
    g_state->limit = count + 0xefd + g_state->position;
    return Encode();
}

// 0x429f10
static int NextFlagWord()
{
    g_state->flagsAt++;
    g_state->symbolCount += 0x20;
    g_state->flagBitsLeft = 0x20;
    if (g_state->symbolCount == 0x3000)
        return FlushBlock(0);
    return 0;
}

// 0x429f50
// Searches the chain of `position` (at most the level's count of links) for
// a match longer than g_matchLength, into g_matchLength and
// g_matchPosition.
static void FindLongestMatch(unsigned int position)
{
    unsigned int candidate = position & 0x7fff;
    const short *here = (const short *)(g_window + position);
    short end = *(const short *)(g_window + g_matchLength + position - 1);
    const unsigned char *ends = g_window + g_matchLength - 1;
    short first = *here;
    int links = g_level;
    // The chain is followed four links to a turn.
#define NEXT_LINK()                                                                                            \
    candidate = g_previous[candidate];                                                                         \
    links--;                                                                                                   \
    if (candidate == 0xffff)                                                                                   \
        return;
    for (;;) {
        if (links <= 0)
            return;
        NEXT_LINK();
        if (*(const short *)(ends + candidate) == end)
            goto compare;
        NEXT_LINK();
        if (*(const short *)(ends + candidate) == end)
            goto compare;
        NEXT_LINK();
        if (*(const short *)(ends + candidate) == end)
            goto compare;
        NEXT_LINK();
        if (*(const short *)(ends + candidate) != end)
            continue;
    compare:
        const short *there = (const short *)(g_window + candidate);
        if (*there != first)
            continue;
        const short *a = here;
        const short *b = there;
        int count = 32;
        while (*++a == *++b && *++a == *++b && *++a == *++b && *++a == *++b && --count > 0)
            ;
        if (count == 0) {
            g_matchPosition = candidate;
            g_matchLength = 258;
            return;
        }
        int length = (int)(a - here) * 2 + ((char)*a == (char)*b);
        if (length > g_matchLength) {
            g_matchPosition = candidate;
            g_matchLength = length;
            end = *(const short *)(g_window + length + position - 1);
            ends = g_window + length - 1;
        }
    }
#undef NEXT_LINK
}

// 0x42a0d0
// Pads the bits to a byte (a stored block's length follows).
static int AlignBits()
{
    if (PutBits(0, 7) != 0)
        return 1;
    g_bitCount = 0;
    return 0;
}

// 0x42a100
// Fills the last flag word and writes the last block.
static int FinishStream()
{
    DeflateState *state = g_state;
    int left = state->flagBitsLeft;
    if (left != 0x20) {
        state->symbolCount += 0x20 - left;
        while (left != 0) {
            *state->flagsAt <<= 1;
            left = --state->flagBitsLeft;
        }
        state->flagsAt++;
        state->flagBitsLeft = 0x20;
    }
    return FlushBlock(1);
}

// 0x42a150
static int FlushOutput()
{
    if (g_state->flush(g_state->context, g_state->outBuffer, g_state->outSize - g_outLeft) != 0)
        return 1;
    g_out = g_state->outBuffer;
    g_outLeft = g_state->outSize;
    return 0;
}

// 0x42a1b0
// Puts `count` positions from `position` on into their hash chains; the
// last two, which have no three bytes yet, are left out of any.
static void InsertPositions(unsigned int position, unsigned int count)
{
    for (unsigned int i = (int)(count - 2) < 0 ? 0 : count - 2; i < count; i++) {
        g_next[position + i] = 0xffff;
        g_previous[position + i] = 0xffff;
    }
    if ((int)count > 2) {
        unsigned int end = count - 2 + position;
        unsigned int hash = g_window[position] << 5 ^ g_window[position + 1];
        for (; position < end; position++) {
            hash = (hash & 0xff) << 5 ^ g_window[position + 2];
            g_next[position] = (unsigned short)(hash | 0x8000);
            unsigned short head = g_heads[hash];
            g_previous[position] = head;
            if (head != 0xffff)
                g_next[head] = (unsigned short)position;
            g_heads[hash] = (unsigned short)position;
        }
    }
}

// 0x42a2c0
// The Huffman code lengths of `count` symbols from their frequencies
// (unlimited: LimitLengths limits them).
static void BuildTree(int count, int *freq, int *lengths)
{
    if (count > 0) {
        for (int i = 0; i < count; i++)
            g_link[i] = -1;
        for (int i = 0; i < count; i++)
            lengths[i] = 0;
    }
    int size = 1;
    for (int i = 0; i < count; i++) {
        if (freq[i] != 0)
            g_heap[size++] = i;
    }
    size--;
    if (size < 2) {
        if (size != 0)
            lengths[g_heap[1]] = 1;
        return;
    }
    for (int at = size >> 1; at != 0; at--)
        SiftDown(g_heap, freq, size, at);
    do {
        int least = g_heap[1];
        g_heap[1] = g_heap[size--];
        SiftDown(g_heap, freq, size, 1);
        int other = g_heap[1];
        freq[other] += freq[least];
        SiftDown(g_heap, freq, size, 1);
        int at = other;
        int last;
        do {
            last = at;
            lengths[last]++;
            at = g_link[last];
        } while (g_link[last] != -1);
        g_link[last] = least;
        do {
            lengths[least]++;
            least = g_link[least];
        } while (least != -1);
    } while (size != 1);
}

// 0x42a3e0
static void SiftDown(int *heap, int *freq, int size, int at)
{
    int symbol = heap[at];
    for (int child = at * 2; child <= size; child = at * 2) {
        if (child < size) {
            int right = heap[child + 1];
            int left = heap[child];
            if (freq[right] < freq[left] || (freq[left] == freq[right] && left < right))
                child++;
        }
        int other = heap[child];
        if (freq[symbol] < freq[other])
            break;
        if (freq[symbol] == freq[other] && other < symbol)
            break;
        heap[at] = other;
        at = child;
    }
    heap[at] = symbol;
}

// 0x42a470
// Makes the code lengths counted by SortByLength no longer than `maximum`,
// as a complete code.
static void LimitLengths(int maximum)
{
    if (g_codeCount > 1) {
        for (int i = maximum + 1; i <= 32; i++)
            g_lengthCount[maximum] += g_lengthCount[i];
        int total = 0;
        for (int i = maximum; i > 0; i--)
            total += g_lengthCount[i] << (maximum - i);
        if (total != 1 << maximum) {
            for (total -= 1 << maximum; total != 0; total--) {
                g_lengthCount[maximum]--;
                for (int i = maximum - 1; i > 0; i--) {
                    if (g_lengthCount[i] != 0) {
                        g_lengthCount[i]--;
                        g_lengthCount[i + 1] += 2;
                        break;
                    }
                }
            }
        }
    }
}

// 0x42a550
// Gives the symbols sorted by SortByLength their limited lengths, and each
// symbol its code (bit-reversed, as deflate writes them). 0.882: the loops
// match; the registers and the order of two loads differ.
// `reversed` declared at the top of its block (declup.py,
// 0.901).
static void MakeCodes(int count, int *lengths, int maximum, unsigned int *codes)
{
    if (g_codeCount == 0)
        return;
    for (int i = 0; i < count; i++)
        codes[i] = 0;
    int k = 0;
    for (int length = 1; length <= maximum; length++) {
        for (int i = 0; i < g_lengthCount[length]; i++)
            g_lengths[k++] = length;
    }
    int code = 0;
    g_nextCode[1] = 0;
    for (int length = 1; length < maximum; length++) {
        code = (code + g_lengthCount[length]) * 2;
        g_nextCode[length + 1] = code;
    }
    for (int i = 0; i < g_codeCount; i++)
        lengths[g_sorted[i]] = g_lengths[i];
    for (int i = 0; i < count; i++) {
        int length = lengths[i];
        if (length != 0) {
            unsigned int reversed = 0;
            unsigned int value = g_nextCode[length]++;
            for (; length > 0; length--) {
                reversed = reversed * 2 | (value & 1);
                value >>= 1;
            }
            codes[i] = reversed;
        }
    }
}

// 0x42a650
// Counts the codes of each length and sorts the symbols by their lengths.
static void SortByLength(int count, int *lengths)
{
    g_codeCount = 0;
    FillInts(g_lengthCount, 0, 0x21);
    for (int i = 0; i < count; i++)
        g_lengthCount[lengths[i]]++;
    int start = 0;
    for (int length = 1; length <= 32; length++) {
        g_nextCode[length] = start;
        start += g_lengthCount[length];
    }
    for (int i = 0; i < count; i++) {
        int length = lengths[i];
        if (length != 0) {
            g_sorted[g_nextCode[length]++] = i;
            g_codeCount++;
        }
    }
}

// 0x42a6f0
// The code lengths' code: the literals' and distances' lengths as runs, and
// a code of their frequencies, at most 7 bits long.
static void BuildLengthTree()
{
    int repeats = 0;
    int last = 0xff;
    int zeros = 0;
    FillInts(g_state->lengthFreq, 0, 0x13);
    for (g_state->literalCount = 0x11d; g_state->literalCount >= 0; g_state->literalCount--) {
        if (g_state->literalLength[g_state->literalCount] != 0)
            break;
    }
    int count = g_state->literalCount + 1;
    if (count < 0x101)
        count = 0x101;
    g_state->literalCount = count;
    for (g_state->distanceCount = 0x1d; g_state->distanceCount >= 0; g_state->distanceCount--) {
        if (g_state->distanceLength[g_state->distanceCount] != 0)
            break;
    }
    g_state->distanceCount = g_state->distanceCount + 1 < 1 ? 1 : g_state->distanceCount + 1;
    int *at = g_state->lengths;
    CopyInts(at, g_state->literalLength, count);
    CopyInts(g_state->lengths + g_state->literalCount, g_state->distanceLength, g_state->distanceCount);
    int *out = g_state->runs;
    for (count = g_state->literalCount + g_state->distanceCount; count > 0; count--) {
        int length = *at;
        if (length == 0) {
            if (repeats != 0) {
                out = PutRun(out, last, repeats);
                repeats = 0;
            }
            if (++zeros == 0x8a) {
                out = PutZeroRun(out, 0x8a);
                zeros = 0;
            }
        }
        else {
            if (zeros != 0) {
                out = PutZeroRun(out, zeros);
                zeros = 0;
            }
            if (length == last) {
                if (++repeats == 6) {
                    out = PutRun(out, last, 6);
                    repeats = 0;
                }
            }
            else {
                if (repeats != 0) {
                    out = PutRun(out, last, repeats);
                    repeats = 0;
                }
                g_state->lengthFreq[length]++;
                *out++ = length;
            }
        }
        last = length;
        at++;
    }
    if (repeats != 0)
        out = PutRun(out, last, repeats);
    else if (zeros != 0)
        out = PutZeroRun(out, zeros);
    g_state->runsEnd = out;
    BuildTree(0x13, g_state->lengthFreq, g_state->lengthLength);
    SortByLength(0x13, g_state->lengthLength);
    LimitLengths(7);
    MakeCodes(0x13, g_state->lengthLength, 7, g_state->lengthCode);
}

// 0x42a910
// The block's own codes, from its symbols' frequencies.
static void BuildDynamicTrees()
{
    DeflateState *state = g_state;
    int flags = 0;
    const unsigned int *flagAt = state->flags;
    const unsigned char *at = state->symbols;
    // TODO(decomp): the executable never sets this before the loop: it
    // zeroes edx before the first FillInts call and counts on it after
    // (FillInts happens to leave edx alone).
    int bitsLeft = 0;
    FillInts(state->literalFreq, 0, 0x120);
    FillInts(state->distanceFreq, 0, 0x20);
    for (int count = state->symbolCount; count > 0; count--) {
        if (bitsLeft == 0) {
            flags = *flagAt++;
            bitsLeft = 32;
        }
        if (flags < 0) {
            unsigned int distance = *(const unsigned short *)(at + 1) - 1;
            state->literalFreq[s_lengthCode[*at]]++;
            if (distance < 0x200)
                state->distanceFreq[s_nearDistanceCode[distance]]++;
            else
                state->distanceFreq[s_farDistanceCode[distance >> 8]]++;
            at += 3;
        }
        else {
            state->literalFreq[*at]++;
            at++;
        }
        flags <<= 1;
        bitsLeft--;
    }
    state->literalFreq[256]++;
    BuildTree(0x120, state->literalFreq, state->literalLength);
    SortByLength(0x120, state->literalLength);
    LimitLengths(15);
    MakeCodes(0x120, state->literalLength, 15, state->literalCode);
    BuildTree(0x20, state->distanceFreq, state->distanceLength);
    SortByLength(0x20, state->distanceLength);
    LimitLengths(15);
    MakeCodes(0x20, state->distanceLength, 15, state->distanceCode);
    BuildLengthTree();
}

// 0x42aa80
// The fixed codes of deflate.
static void BuildFixedTrees()
{
    DeflateState *state = g_state;
    FillInts(state->literalLength, 8, 0x90);
    FillInts(state->literalLength + 0x90, 9, 0x70);
    FillInts(state->literalLength + 0x100, 7, 0x18);
    FillInts(state->literalLength + 0x118, 8, 8);
    SortByLength(0x120, state->literalLength);
    MakeCodes(0x120, state->literalLength, 15, state->literalCode);
    FillInts(state->distanceLength, 5, 0x20);
    SortByLength(0x20, state->distanceLength);
    MakeCodes(0x20, state->distanceLength, 15, state->distanceCode);
}

// 0x42ab20
static void CopyInts(int *to, const int *from, int count)
{
    for (; count != 0; count--)
        *to++ = *from++;
}

// 0x42ab50
static void FillInts(int *to, int value, int count)
{
    for (; count != 0; count--)
        *to++ = value;
}

// 0x42ab70
static void CopyBytes(void *to, const void *from, int count)
{
    if (count >= 16) {
        unsigned int blocks = (unsigned int)count >> 4;
        count -= blocks * 16;
        do {
            ((unsigned int *)to)[0] = ((const unsigned int *)from)[0];
            ((unsigned int *)to)[1] = ((const unsigned int *)from)[1];
            ((unsigned int *)to)[2] = ((const unsigned int *)from)[2];
            ((unsigned int *)to)[3] = ((const unsigned int *)from)[3];
            to = (unsigned int *)to + 4;
            from = (const unsigned int *)from + 4;
        } while (--blocks != 0);
    }
    for (; count != 0; count--) {
        *(unsigned char *)to = *(const unsigned char *)from;
        to = (unsigned char *)to + 1;
        from = (const unsigned char *)from + 1;
    }
}

// 0x42abe0
static void FillBytes(void *to, unsigned char value, unsigned int count)
{
    unsigned char *at = (unsigned char *)to;
    for (; count != 0; count--)
        *at++ = value;
}

// 0x42ac10
// Appends `count` bits of `value` to the output (or only counts them).
// 0.896: the branches and stores match; the executable keeps the shifted
// count in another register and lays the byte-at-a-time paths out apart.
static int PutBits(unsigned int value, int count)
{
    if (g_countOnly != 0) {
        g_state->bitEstimate += count;
        return 0;
    }
    g_bitBuffer |= value << g_bitCount;
    g_bitCount += count;
    if (g_bitCount >= 8) {
        if (g_bitCount >= 16) {
            g_outLeft -= 2;
            if (g_outLeft >= 0) {
                *(unsigned short *)g_out = (unsigned short)g_bitBuffer;
                g_out += 2;
            }
            else {
                g_outLeft += 2;
                PUT_BYTE(g_bitBuffer);
                PUT_BYTE(g_bitBuffer >> 8);
            }
            g_bitCount -= 16;
            g_bitBuffer >>= 16;
        }
        else {
            PUT_BYTE(g_bitBuffer);
            g_bitCount -= 8;
            g_bitBuffer >>= 8;
        }
    }
    return 0;
}

// 0x42adb0
// A run of a non-zero code length: the code 16 for 3 to 6 repeats.
static int *PutRun(int *out, int length, int count)
{
    if (count < 3) {
        g_state->lengthFreq[length] += count;
        for (int i = count; i != 0; i--)
            *out++ = length;
        return out;
    }
    g_state->lengthFreq[16]++;
    *out++ = 16;
    *out++ = count - 3;
    return out;
}

// 0x42ae10
// A run of zeros: the code 17 for 3 to 10, 18 for 11 to 138.
static int *PutZeroRun(int *out, int count)
{
    if (count < 3) {
        g_state->lengthFreq[0] += count;
        for (int i = count; i != 0; i--)
            *out++ = 0;
        return out;
    }
    if (count > 10) {
        g_state->lengthFreq[18]++;
        *out++ = 18;
        *out++ = count - 11;
        return out;
    }
    g_state->lengthFreq[17]++;
    *out++ = 17;
    *out++ = count - 3;
    return out;
}

// 0x42ae90
static int StartDynamicBlock()
{
    if (PutBits(2, 2) == 0 && SendTrees() == 0)
        return 0;
    return 1;
}

// 0x42aeb0
// The block stored: its length, the length's complement and the bytes.
static int WriteStoredBlock()
{
    if (PutBits(0, 2) != 0)
        return 1;
    if (AlignBits() != 0)
        return 1;
    PUT_BYTE(g_state->blockSize);
    PUT_BYTE(g_state->blockSize >> 8);
    PUT_BYTE(~g_state->blockSize);
    PUT_BYTE(~g_state->blockSize >> 8);
    unsigned int at = g_state->blockStart;
    for (int count = g_state->blockSize; count > 0; count--) {
        PUT_BYTE(g_window[at]);
        at = (at + 1) & 0x7fff;
    }
    return 0;
}

// 0x42b060
static int StartFixedBlock()
{
    return PutBits(1, 2) != 0;
}

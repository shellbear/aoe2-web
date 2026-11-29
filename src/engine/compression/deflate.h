// deflate.h: the compressor of the game's files (the "Ensemble data" that
// RgeFile and TFileSystem write compressed): a deflate encoder (RFC 1951,
// raw: no zlib or gzip header) that works on one state at a time, through
// file-level globals the entry points set.
//
// Original path: not known; engine/compression/deflate.cpp is provisional.
// The code lies between errors.cpp's message boxes (0x428e50) and indent.cpp
// (0x42b080), C code working on one global state. The decoder the game
// reads with (0x401d95, 0x401d9b) is another unit.

#pragma once

// The writer the encoder hands each full output buffer to: the context it
// was given, the bytes and their count; non-zero for a failure.
typedef int (*DeflateFlush)(void *context, const void *data, unsigned int size);

// 0x4293e0: the size of the encoder's state (0x38180 bytes), which the
// caller allocates.
unsigned int DeflateStateSize();
// 0x429550: starts an encoder in `state`. `level` is how many earlier places
// of a hash chain a match is looked for in (1 to 1500; 3 or less takes the
// fast encoder); `blockKind` 0 writes fixed-code blocks only, 1 dynamic
// ones only, anything else the smallest of fixed, dynamic and stored;
// `greedy` 0 takes lazy matching. The output is written into `buffer` and
// handed to `flush` with `context` each time `bufferSize` bytes are made.
int DeflateInit(void *state, int level, int blockKind, int greedy, void *buffer, unsigned int bufferSize,
                DeflateFlush flush, void *context);
// 0x4293f0: encodes `size` bytes; with `end`, everything still held is
// written out and the stream is ended. 0 when done, 1 when a flush failed, 2
// for a state that is not started.
int Deflate(void *state, const void *data, unsigned int size, int end);
// 0x429530: ends the state: Deflate refuses it until it is started again.
void DeflateEnd(void *state);

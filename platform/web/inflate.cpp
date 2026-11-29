// The game's inflater, for the browser (0x401d95, 0x401d9b).
//
// The executable's inflater is not C++: it is hand-written assembly at the
// start of .text (0x401000 to 0x401eaf), a coroutine that keeps its caller's
// frame and stack pointers in its state (+0xad88, +0xad8c) and resumes
// through a jump table (0x401524) on the state's +0xa958. It cannot be
// rewritten as source the original compiler would make, so the browser gets
// an inflater of its own with the same interface. Raw deflate (RFC 1951, no
// zlib header: what engine/compression/deflate.cpp writes) decodes to the
// same bytes whatever decodes it.
//
// The interface, from its callers (engine/filesystem.cpp's TFile::Read,
// engine/filesystem/rgefile.cpp): the state is FUN_00401d95() bytes the
// caller zeroes once per stream; each call inflates from `input` at
// `inputOffset`, `*inputSize` bytes there, into `output` at `outputOffset`,
// until `*outputSize` bytes are made or the stream ends, and leaves in the two
// sizes the bytes used and the bytes made. The callers always pass every
// compressed byte that is left, so only the output side resumes: a call can
// stop in the middle of a block, of a stored run or of a match. -2 is a
// failure; 0 otherwise. The last argument (the state's +0xad80 in the
// executable) is 1 at every call and is not used here.

#include <stddef.h>
#include <string.h>

namespace {

const int kWindowSize = 0x8000;
const unsigned int kStateSize = 0xad90;

// A canonical Huffman code: the number of codes of each length and the
// symbols in their codes' order (as zlib's puff.c decodes).
struct Huffman {
    short counts[16];
    short symbols[288];
};

enum Mode {
    MODE_BLOCK = 0,     // a block's header next
    MODE_STORED,        // copying a stored block
    MODE_CODES,         // decoding a block's codes
    MODE_DONE,          // the last block ended
};

struct InflateState {
    int mode;
    int lastBlock;
    unsigned int bits;          // bits taken from the input and not used yet
    int bitCount;
    int storedLeft;             // the bytes of the stored block left to copy
    int matchLeft;              // the bytes of a match left to copy
    int matchDistance;
    unsigned int windowPosition;    // the window's next byte
    unsigned int windowFill;        // how much of the window holds output
    Huffman literals;
    Huffman distances;
    unsigned char window[kWindowSize];
};

static_assert(sizeof(InflateState) <= kStateSize, "the inflater's state must fit the executable's");

struct Call {
    InflateState *state;
    const unsigned char *input;
    int inputLeft;
    int inputUsed;
    unsigned char *output;
    int outputLeft;
    int outputMade;
    bool failed;
};

// The next `count` bits, least significant first; a failure when the input
// ends first.
unsigned int takeBits(Call &call, int count)
{
    InflateState &state = *call.state;
    while (state.bitCount < count) {
        if (call.inputLeft == 0) {
            call.failed = true;
            return 0;
        }
        state.bits |= (unsigned int)call.input[call.inputUsed] << state.bitCount;
        call.inputUsed++;
        call.inputLeft--;
        state.bitCount += 8;
    }
    unsigned int value = state.bits & ((1u << count) - 1);
    state.bits >>= count;
    state.bitCount -= count;
    return value;
}

void putByte(Call &call, unsigned char value)
{
    InflateState &state = *call.state;
    call.output[call.outputMade++] = value;
    call.outputLeft--;
    state.window[state.windowPosition] = value;
    state.windowPosition = (state.windowPosition + 1) & (kWindowSize - 1);
    if (state.windowFill < (unsigned int)kWindowSize)
        state.windowFill++;
}

// A symbol of a code, a bit at a time; -1 for a failure.
int decodeSymbol(Call &call, const Huffman &huffman)
{
    int code = 0;
    int first = 0;
    int index = 0;
    for (int length = 1; length < 16; length++) {
        code |= (int)takeBits(call, 1);
        if (call.failed)
            return -1;
        int count = huffman.counts[length];
        if (code - count < first)
            return huffman.symbols[index + (code - first)];
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -1;
}

// The code of a list of lengths; false when the lengths make no code.
bool buildCode(Huffman &huffman, const short *lengths, int count)
{
    memset(huffman.counts, 0, sizeof huffman.counts);
    for (int i = 0; i < count; i++)
        huffman.counts[lengths[i]]++;
    if (huffman.counts[0] == count)
        return true;
    int left = 1;
    for (int length = 1; length < 16; length++) {
        left <<= 1;
        left -= huffman.counts[length];
        if (left < 0)
            return false;
    }
    short offsets[16];
    offsets[1] = 0;
    for (int length = 1; length < 15; length++)
        offsets[length + 1] = offsets[length] + huffman.counts[length];
    for (int i = 0; i < count; i++) {
        if (lengths[i] != 0)
            huffman.symbols[offsets[lengths[i]]++] = (short)i;
    }
    return true;
}

const short kLengthBase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                               31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
const short kLengthExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const short kDistanceBase[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
const short kDistanceExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

void buildFixedCodes(InflateState &state)
{
    short lengths[288];
    int i = 0;
    for (; i < 144; i++)
        lengths[i] = 8;
    for (; i < 256; i++)
        lengths[i] = 9;
    for (; i < 280; i++)
        lengths[i] = 7;
    for (; i < 288; i++)
        lengths[i] = 8;
    buildCode(state.literals, lengths, 288);
    for (i = 0; i < 30; i++)
        lengths[i] = 5;
    buildCode(state.distances, lengths, 30);
}

bool readDynamicCodes(Call &call)
{
    InflateState &state = *call.state;
    static const short order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    int literalCount = (int)takeBits(call, 5) + 257;
    int distanceCount = (int)takeBits(call, 5) + 1;
    int lengthCount = (int)takeBits(call, 4) + 4;
    if (call.failed || literalCount > 286 || distanceCount > 30)
        return false;
    short lengths[320];
    int i = 0;
    for (; i < lengthCount; i++)
        lengths[order[i]] = (short)takeBits(call, 3);
    for (; i < 19; i++)
        lengths[order[i]] = 0;
    if (call.failed)
        return false;
    Huffman lengthCode;
    if (!buildCode(lengthCode, lengths, 19))
        return false;
    int index = 0;
    while (index < literalCount + distanceCount) {
        int symbol = decodeSymbol(call, lengthCode);
        if (symbol < 0)
            return false;
        if (symbol < 16) {
            lengths[index++] = (short)symbol;
            continue;
        }
        short value = 0;
        int repeat;
        if (symbol == 16) {
            if (index == 0)
                return false;
            value = lengths[index - 1];
            repeat = 3 + (int)takeBits(call, 2);
        }
        else if (symbol == 17)
            repeat = 3 + (int)takeBits(call, 3);
        else
            repeat = 11 + (int)takeBits(call, 7);
        if (call.failed || index + repeat > literalCount + distanceCount)
            return false;
        while (repeat-- > 0)
            lengths[index++] = value;
    }
    if (lengths[256] == 0)
        return false;
    return buildCode(state.literals, lengths, literalCount)
           && buildCode(state.distances, lengths + literalCount, distanceCount);
}

// Inflates until the output is full or the stream ends; false for a failure.
bool run(Call &call)
{
    InflateState &state = *call.state;
    while (call.outputLeft > 0) {
        if (state.matchLeft > 0) {
            unsigned int from = (state.windowPosition - state.matchDistance) & (kWindowSize - 1);
            putByte(call, state.window[from]);
            state.matchLeft--;
            continue;
        }
        switch (state.mode) {
        case MODE_DONE:
            return true;
        case MODE_BLOCK: {
            if (state.lastBlock) {
                state.mode = MODE_DONE;
                return true;
            }
            state.lastBlock = (int)takeBits(call, 1);
            int type = (int)takeBits(call, 2);
            if (call.failed)
                return false;
            if (type == 0) {
                state.bits = 0;
                state.bitCount = 0;
                if (call.inputLeft < 4)
                    return false;
                const unsigned char *p = call.input + call.inputUsed;
                int length = p[0] | (p[1] << 8);
                int check = p[2] | (p[3] << 8);
                if (length != (~check & 0xffff))
                    return false;
                call.inputUsed += 4;
                call.inputLeft -= 4;
                state.storedLeft = length;
                state.mode = MODE_STORED;
            }
            else if (type == 1) {
                buildFixedCodes(state);
                state.mode = MODE_CODES;
            }
            else if (type == 2) {
                if (!readDynamicCodes(call))
                    return false;
                state.mode = MODE_CODES;
            }
            else
                return false;
            break;
        }
        case MODE_STORED:
            if (state.storedLeft == 0) {
                state.mode = MODE_BLOCK;
                break;
            }
            if (call.inputLeft == 0)
                return false;
            putByte(call, call.input[call.inputUsed]);
            call.inputUsed++;
            call.inputLeft--;
            state.storedLeft--;
            break;
        case MODE_CODES: {
            int symbol = decodeSymbol(call, state.literals);
            if (symbol < 0)
                return false;
            if (symbol < 256) {
                putByte(call, (unsigned char)symbol);
                break;
            }
            if (symbol == 256) {
                state.mode = MODE_BLOCK;
                break;
            }
            symbol -= 257;
            if (symbol >= 29)
                return false;
            int length = kLengthBase[symbol] + (int)takeBits(call, kLengthExtra[symbol]);
            int distanceSymbol = decodeSymbol(call, state.distances);
            if (distanceSymbol < 0 || distanceSymbol >= 30)
                return false;
            int distance = kDistanceBase[distanceSymbol] + (int)takeBits(call, kDistanceExtra[distanceSymbol]);
            if (call.failed || (unsigned int)distance > state.windowFill)
                return false;
            state.matchLeft = length;
            state.matchDistance = distance;
            break;
        }
        default:
            return false;
        }
    }
    return true;
}

} // namespace

unsigned int FUN_00401d95()
{
    return kStateSize;
}

int FUN_00401d9b(const void *input, int inputOffset, int *inputSize, void *output, int outputOffset, int *outputSize,
                 void *state, int)
{
    Call call;
    call.state = static_cast<InflateState *>(state);
    call.input = static_cast<const unsigned char *>(input) + inputOffset;
    call.inputLeft = *inputSize;
    call.inputUsed = 0;
    call.output = static_cast<unsigned char *>(output) + outputOffset;
    call.outputLeft = *outputSize;
    call.outputMade = 0;
    call.failed = false;
    bool ok = run(call);
    *inputSize = call.inputUsed;
    *outputSize = call.outputMade;
    return ok && !call.failed ? 0 : -2;
}

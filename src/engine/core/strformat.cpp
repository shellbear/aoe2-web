// strformat.cpp: the engine's formatter (strformat.h).
//
// A format in the manner of printf is read into a list of commands, one for
// each run of the format's own text and one for each conversion; reading it
// checks each conversion against the type of its argument and measures what
// it will write. The text's length is then known, the caller provides a
// buffer, and the commands write into it.
//
// The format: '%' [position '$'] [flags] [width] ['.' precision] [length]
// conversion, with "%%" for '%'. The flags are '-', '+', ' ', '#' and ','
// (groups of digits; integers only), a width that starts with '0' pads with
// zeros; the lengths hh, h, l, ll, L, j, z and t are checked against the
// argument's size but change nothing. The conversions: '!' (the bits of the
// value), 'b' and 'B' (false or true), 'c' and 'C', 'd' and 'i', 'u', 'o', 'x'
// and 'X', 'f' and 'F', 'p' and 'P', 's' and 'S'. A floating-point number is
// written exactly, from its bits, with at most 17 significant digits (zeros
// after them); an infinity or NaN as Microsoft's C runtime once did,
// "1.#INF00". 'e' and 'E' are measured with an exponent but written as 'f' is
// (into the length measured without it); 'a', 'A', 'g' and 'G' are taken and
// write nothing.
//
// Original path: engine/core/strformat.cpp (its error report passes it). The
// file runs from 0x42ca30 to 0x42fe80 and is complete; its data from "false"
// (0x9ae560) to the literals 0.0f and 0.0 (0x9ae79c, 0x9ae7a0), and from
// 0xaac538 to 0xaac990 in .data. engine/strings/stringlist.cpp follows
// (0x42fe80 on, its function templates first). In front of it lies the
// Mersenne twister's file (engine/core/mersennetwister.cpp, 0x42c8e0 to
// 0x42ca30). The names here are ours; the type names "float", "bool", "long",
// "double", "wchar_t" and "<unknown>" that follow the format texts in the
// data (0x9ae6b4 on, used by the C runtime) suggest the file had a function
// naming the argument types that nothing called.
//
// Scores (tools/compare.py): 34 of 62 functions the same bytes, the mean
// 0.97. Below 0.90 are Measure (0.87), WriteBits, WriteHex, WriteDecimal and
// WriteFloat (0.86 to 0.89) and ParseFormat (0.88): the same branches and
// calls, laid out with other stack slots and registers. The formatter was
// checked natively against a set of formats (integers, widths, groups,
// positions, texts, floats with rounding, infinities and NaNs).

// wctomb and mbtowc, as the original calls them (the secure C runtime would
// warn).
#define _CRT_SECURE_NO_WARNINGS

#include "engine/core/strformat.h"

#include <stdlib.h>
#include <string.h>

#include "engine/errorhandler.h"
#include "engine/strings/strings.h"

// Defined here.

// The characters the formatter reads and writes (0xaac538 to 0xaac540), and
// their wide forms, wchar_t values kept in ints (0xaac544 to 0xaac564).
char g_formatPercent = '%';
char g_formatFill = ' ';            // what pads a field
char g_formatBitSeparator = ' ';    // between groups of four bits
char g_formatGroupSeparator = ',';  // between groups of digits
char g_formatDecimalPoint = '.';
char g_formatMinus = '-';
char g_formatPlus = '+';
char g_formatSpace = ' ';           // the sign of the flag ' '
char g_formatInvalid = '~';         // a character that cannot be written
int g_wideFormatPercent = L'%';
int g_wideFormatFill = L' ';
int g_wideFormatBitSeparator = L' ';
int g_wideFormatGroupSeparator = L',';
int g_wideFormatDecimalPoint = L'.';
int g_wideFormatMinus = L'-';
int g_wideFormatPlus = L'+';
int g_wideFormatSpace = L' ';
int g_wideFormatInvalid = L'~';

// The texts of a null text, of false and true, of infinities and NaNs, each
// in lower case and in upper case (0xaac568 to 0xaac5e4).
const char *g_nullTexts[2] = {"(null)", "(NULL)"};
const wchar_t *g_wideNullTexts[2] = {L"(null)", L"(NULL)"};
const char *g_boolTexts[2][2] = {{"false", "true"}, {"FALSE", "TRUE"}};
const wchar_t *g_wideBoolTexts[2][2] = {{L"false", L"true"}, {L"FALSE", L"TRUE"}};
// [upper case][NaN][negative]
const char *g_specialTexts[2][2][2] = {{{"inf", "-inf"}, {"nan", "-nan"}}, {{"INF", "-INF"}, {"NAN", "-NAN"}}};
const wchar_t *g_wideSpecialTexts[2][2][2] = {{{L"inf", L"-inf"}, {L"nan", L"-nan"}},
                                              {{L"INF", L"-INF"}, {L"NAN", L"-NAN"}}};
// What a floating-point conversion writes of infinities and NaNs after
// "1.", as Microsoft's C runtime once did ("1.#INF00"), narrow and wide.
struct FormatTexts {
    const char *narrow;
    const wchar_t *wide;
};
FormatTexts g_infinityText = {"#INF", L"#INF"};
FormatTexts g_nanText = {"#QNAN", L"#QNAN"};

// The most significant digits a floating-point number is written with; the
// digits after them are zeros (0xaac5e8).
unsigned int g_significantDigits = 17;

// The flags '-', '+', ' ', '#' and ',' (0xaac5ec).
unsigned int g_flagBits[5] = {0x1, 0x2, 0x4, 0x8, 0x20};

// The class of each character in a conversion (0xaac600): 0 not allowed,
// 1 '%', 2 a digit, 3 '$', 4 '.', 5 '*' (taken and ignored), 6 to 10 the
// flags, 11 to 16 the lengths (h, l, j, z, t, L), 17 '@' (ignored too), 18 to
// 39 the conversions (FormatConversion below), 40 'n' (ignored).
signed char g_formatCharacterClasses[0x80] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    8, 18, 0, 9, 3, 1, 0, 0, 0, 0, 5, 7, 10, 6, 4, 0,         // ' ' to '/'
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0,           // '0' to '?'
    17, 28, 20, 22, 0, 30, 26, 32, 0, 0, 0, 0, 16, 0, 0, 0,   // '@' to 'O'
    37, 0, 0, 39, 0, 0, 0, 0, 35, 0, 0, 0, 0, 0, 0, 0,        // 'P' to '_'
    0, 27, 19, 21, 23, 29, 25, 31, 11, 23, 13, 0, 12, 0, 40, 33, // '`' to 'o'
    36, 0, 0, 38, 15, 24, 0, 0, 34, 0, 14, 0, 0, 0, 0, 0,     // 'p' to DEL
};

// The flags of the lengths h, l, j, z, t and L (0xaac680).
unsigned int g_lengthBits[6] = {0x100, 0x400, 0x2000, 0x4000, 0x8000, 0x1000};

// What a conversion character makes: the conversion and flags (upper case,
// wide).
struct FormatConversionCharacter {
    int conversion;
    unsigned int flags;
    int unk_0x8;
    int unk_0xc;
};

// What each conversion takes: the type of argument it expects and that
// type's size.
struct FormatConversionType {
    int type;
    unsigned int size;
};


// The conversion characters, from '!' (class 18) to 'S' (class 39)
// (0xaac698).
FormatConversionCharacter g_formatConversionCharacters[22] = {
    {1, 0x0},                   // '!'
    {2, 0x0},                   // 'b'
    {2, 0x40},                  // 'B'
    {3, 0x0},                   // 'c'
    {3, 0x1000000},             // 'C'
    {4, 0x0},                   // 'd', 'i'
    {5, 0x0},                   // 'u'
    {9, 0x0},                   // 'f'
    {9, 0x40},                  // 'F'
    {8, 0x0},                   // 'a'
    {8, 0x40},                  // 'A'
    {10, 0x0},                  // 'e'
    {10, 0x40},                 // 'E'
    {11, 0x0},                  // 'g'
    {11, 0x40},                 // 'G'
    {6, 0x0},                   // 'o'
    {7, 0x0},                   // 'x'
    {7, 0x40},                  // 'X'
    {12, 0x0},                  // 'p'
    {12, 0x40},                 // 'P'
    {13, 0x0},                  // 's'
    {13, 0x1000000},            // 'S'
};

// For each conversion (0xaac7f8).
FormatConversionType g_formatConversionTypes[14] = {
    {31, 0xffffffff}, {31, 0}, {12, 1}, {0, 4}, {2, 4}, {7, 4}, {7, 4},
    {7, 4}, {11, 8}, {11, 8}, {11, 8}, {11, 8}, {29, 4}, {15, 4},
};

// The flags each conversion allows (0xaac868): the low six bits for '-', '+',
// ' ', '#', '0' and ',', 0x200000 for a precision.
unsigned int g_formatAllowedFlags[14] = {
    0x0, 0x29, 0x1, 0x1, 0x200037, 0x200031, 0x200039, 0x200039,
    0x20001f, 0x20001f, 0x20001f, 0x20001f, 0x9, 0x200001,
};

// The conversions each type of argument takes, one bit for each conversion:
// those it takes as it is (0xaac8a0), and those it takes otherwise
// (0xaac918). A format is read with either or both.
unsigned int g_formatExactConversions[30] = {
    0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0xea, 0xea, 0xea, 0xea, 0xea,
    0xf02, 0xf02, 0x6, 0x2a, 0x2000, 0x3002, 0x3002, 0x3002, 0x3002, 0x1002,
    0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002,
};
unsigned int g_formatOtherConversions[30] = {
    0xe4, 0xe4, 0xe4, 0xe4, 0xe4, 0x14, 0x14, 0x14, 0x14, 0x14,
    0x80, 0x80, 0xf0, 0x10, 0x0, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
};

// What a float or a double is made of (0x27 bytes).
struct FloatParts {
    FloatParts();
    void setDouble(double value);
    void classify(unsigned int maxExponent, unsigned int mantissaBits, int exponentBits);
    void setFloat(float value);

    int exponent;                   // +0x0, without the bias
    unsigned int biasedExponent;    // +0x4
    unsigned long long mantissa;    // +0x8, with the implicit bit of a normal number
    union {
        unsigned long long bits;    // +0x10, the value as it is stored
        double doubleValue;
        float floatValue;
    };
    int precision;                  // +0x18, the bits of the mantissa, with the implicit one
    int exponentBits;               // +0x1c
    bool valid;                     // +0x20
    bool negative;                  // +0x21
    bool zero;                      // +0x22
    bool nan;                       // +0x23
    bool quietNan;                  // +0x24
    bool infinity;                  // +0x25
    bool denormal;                  // +0x26
};

// A number of up to 34 words of 32 bits, the most significant first; the
// floating-point conversions keep a number's integer and fraction in two.
class Bignum {
public:
    Bignum(int bits);
    // Divides by a small number; returns the remainder.
    unsigned int divide(unsigned int divisor);
    void init(int bits);
    // ORs `value` into the word `index`.
    void orWord(unsigned int value, int index);
    // ORs `value` in so that its bit 0 lands `shift` bits from the end.
    void orBits(unsigned int value, int shift);
    // The same, `position` bits from the start.
    void orBitsFromStart(unsigned int value, int position);
    // Multiplies by a small number; returns what carries out of the top.
    unsigned int multiply(unsigned int factor);
    bool nonZero() const;

    int bits;                       // +0x0
    int words;                      // +0x4
    int last;                       // +0x8, the least significant word that is not 0
    int first;                      // +0xc, the most significant one
    bool zero;                      // +0x10
    unsigned int data[34];          // +0x14
};

// How a floating-point number is written in decimal: its digits, and how
// rounding changes them.
struct FloatLayout {
    int kind;                       // +0x0, 1 as it is, 2 rounded up, 3 rounded up to a new digit,
                                    //       4 and 5 infinity, 6 and 7 NaN (the second negative)
    bool integerNotZero;            // +0x4
    bool fractionNotZero;           // +0x5
    unsigned int textLength;        // +0x8, the length of "nan" or "-nan"
    unsigned int firstDigit;        // +0xc, the count of integer digits up to the first not 0
    unsigned int integerDigits;     // +0x10
    unsigned int firstFractionDigit; // +0x14
    unsigned int fractionDigits;    // +0x18
    unsigned int droppedDigits;     // +0x1c, integer digits past the significant ones, written as 0
    unsigned int extraZeros;        // +0x20, fraction digits past the significant ones
};

// The flags of a conversion.
struct FormatFlags {
    unsigned int left : 1;          // 0 '-'
    unsigned int plus : 1;          // 1 '+'
    unsigned int space : 1;         // 2 ' '
    unsigned int alternate : 1;     // 3 '#'
    unsigned int zeros : 1;         // 4 '0'
    unsigned int groups : 1;        // 5 ','
    unsigned int upper : 1;         // 6 an upper-case conversion
    unsigned int unused7 : 1;
    unsigned int h : 1;             // 8
    unsigned int hh : 1;            // 9
    unsigned int l : 1;             // 10
    unsigned int ll : 1;            // 11
    unsigned int L : 1;             // 12
    unsigned int j : 1;             // 13
    unsigned int z : 1;             // 14
    unsigned int t : 1;             // 15
    unsigned int unused16 : 3;
    unsigned int sized : 1;         // 19 a length was given
    unsigned int widthGiven : 1;    // 20
    unsigned int precisionGiven : 1; // 21
    unsigned int point : 1;         // 22 '.'
    unsigned int unused23 : 1;
    unsigned int wide : 1;          // 24 'C' or 'S'
    unsigned int unused25 : 6;
    unsigned int escaped : 1;       // 31 a run of text that holds "%%"
};

// One piece of the text a format makes (0x20 bytes): a run of the format's
// own text, or an argument converted.
struct FormatCommand {
    FormatCommand()
        : kind(0), conversion(0), argument(0), warnings(0), flags(0), width(0), precision(0), floatKind(0),
          unk_0x16(0), unk_0x18(0), unk_0x1a(0), length(0), fieldLength(0)
    {
        integerDigits = 0;
        fractionDigits = 0;
        leadingZeros = 0;
        hasPoint = 0;
        hasSign = 0;
        exponentDigits = 0;
    }
    void setFloatLayout(unsigned short digits, unsigned short fraction, unsigned char hasSign,
                        unsigned char hasPoint, unsigned short zeros, unsigned char exponent);

    unsigned char kind;             // +0x0, 0 text, 1 an argument
    unsigned char conversion;       // +0x1, 1 to 13 (g_formatConversionCharacters)
    unsigned char argument;         // +0x2, its index
    unsigned char warnings;         // +0x3, what did not fit the argument
    union {
        unsigned int flags;         // +0x4
        FormatFlags flag;
    };
    unsigned short width;           // +0x8
    unsigned short precision;       // +0xa
    union {
        const char *text;           // +0xc, a run of text
        struct {                    // a floating-point number
            unsigned short integerDigits;   // +0xc
            unsigned short fractionDigits;  // +0xe
            unsigned short leadingZeros;    // +0x10
            unsigned char hasPoint : 4;     // +0x12
            unsigned char hasSign : 4;
            unsigned char exponentDigits;   // +0x13
        };
    };
    unsigned short floatKind;       // +0x14, FloatLayout::kind
    unsigned short unk_0x16;        // +0x16
    unsigned short unk_0x18;        // +0x18
    unsigned short unk_0x1a;        // +0x1a
    unsigned short length;          // +0x1c, of the converted text
    unsigned short fieldLength;     // +0x1e, with the padding
};

// What reading a format gives.
struct FormatParse {
    int error;                      // +0x0, 0 when the format was read
    int count;                      // +0x4, of commands
    unsigned int length;            // +0x8, of the text
    int errorStart;                 // +0xc, where the conversion that failed starts
    int errorEnd;                   // +0x10, and where it failed
};


#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(FloatParts, bits) == 0x10, "");
static_assert(offsetof(FloatParts, denormal) == 0x26, "");
static_assert(offsetof(Bignum, data) == 0x14, "");
static_assert(sizeof(Bignum) == 0x9c, "");
static_assert(sizeof(FloatLayout) == 0x24, "");
static_assert(offsetof(FormatCommand, floatKind) == 0x14, "");
static_assert(offsetof(FormatCommand, fieldLength) == 0x1e, "");
static_assert(sizeof(FormatCommand) == 0x20, "");
static_assert(sizeof(FormatParse) == 0x14, "");
#endif

static void LayOutFloat(const FloatParts *parts, FloatLayout *layout, unsigned int precision);
static void SplitFloat(const FloatParts *parts, Bignum *integer, Bignum *fraction);
static unsigned int Pad(char *output, const FormatCommand *command);
static unsigned int WriteBits(char *output, const FormatArgument *argument, const FormatCommand *command);
static unsigned int WriteBool(char *output, const FormatArgument *argument, const FormatCommand *command);
static unsigned int WriteChar(char *output, const FormatArgument *argument, const FormatCommand *command);
static unsigned int WriteHex(char *output, const FormatArgument *argument, const FormatCommand *command);
static unsigned int WriteDecimal(char *output, const FormatArgument *argument, const FormatCommand *command);
static unsigned int WritePointer(char *output, const FormatArgument *argument, const FormatCommand *command);
static unsigned int WriteFloat(char *output, const FormatArgument *argument, const FormatCommand *command);
static unsigned int WriteText(char *output, const FormatArgument *argument, const FormatCommand *command);
static unsigned int WriteSpecialFloat(int kind, char *output, const FormatCommand *command);
static void ReportError(const char *message, const char *file, int line);

// A bit of a command's flags by its number: the executable shifts the word
// and tests its low bit, which an inline taking the number gives (lever cf).
static inline bool commandFlag(unsigned int flags, int bit)
{
    return (flags >> bit & 1) != 0;
}

// 0x42ca30
// Copies `count` characters (String's copyBytes is the same code, and the
// linker kept this copy for both).
template <typename T>
void CopyCharacters(T *destination, const T *source, unsigned int count)
{
    for (unsigned int i = 0; i != count; ++i)
        destination[i] = source[i];
}

// Writes `count` zeros.
inline void FillZeros(char *destination, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++)
        destination[i] = '0';
}

// 0x42ca60
FloatParts::FloatParts()
    : exponent(0), biasedExponent(0), mantissa(0), bits(0), precision(0), exponentBits(0), valid(false),
      negative(false), zero(false), nan(false), quietNan(false), infinity(false), denormal(false)
{
}

// 0x42cab0
Bignum::Bignum(int bits)
{
    init(bits);
}

// 0x42cad0
// Counts the digits of the integer part (dividing it by ten) and of the
// fraction (multiplying it by ten) and decides how rounding to `precision`
// digits after the point and to the significant digits changes them.
static void LayOutFloat(const FloatParts *parts, FloatLayout *layout, unsigned int precision)
{
    layout->kind = 0;
    layout->integerNotZero = false;
    layout->fractionNotZero = false;
    layout->textLength = 0;
    layout->firstDigit = 0;
    layout->integerDigits = 0;
    layout->firstFractionDigit = 0;
    layout->fractionDigits = 0;
    layout->droppedDigits = 0;
    layout->extraZeros = 0;
    if (parts->zero) {
        layout->integerNotZero = true;
        layout->firstDigit = 1;
        layout->integerDigits = 1;
        return;
    }
    if (parts->infinity) {
        layout->kind = parts->negative + 4;
        return;
    }
    if (parts->nan) {
        layout->kind = parts->negative + 6;
        layout->textLength = strlen(g_specialTexts[0][1][parts->negative]);
        return;
    }
    int bits = (1 << (parts->exponentBits - 1)) + parts->precision;
    Bignum integer(bits);
    Bignum fraction(bits);
    SplitFloat(parts, &integer, &fraction);
    layout->kind = 1;
    bool notZero = integer.nonZero();
    layout->integerNotZero = notZero;
    unsigned int digits = 0;
    bool foundDigit = false;
    bool foundNotNine = false;
    bool limited = g_significantDigits != 0;
    unsigned int nines = 0;
    int lastDigit = -1;
    while (notZero) {
        int digit = integer.divide(10);
        digits++;
        if (digit != 0 && !foundDigit) {
            foundDigit = true;
            layout->firstDigit = digits;
        }
        if (!foundNotNine && digit != 9)
            foundNotNine = true;
        if (digit != 9) {
            nines = 0;
            lastDigit = digit;
        }
        else
            nines++;
        notZero = integer.nonZero();
    }
    layout->integerDigits = digits;
    if (limited && digits >= g_significantDigits) {
        layout->extraZeros = precision;
        int next = digits == g_significantDigits ? fraction.multiply(10) : -1;
        if (nines >= g_significantDigits && (nines > g_significantDigits || lastDigit >= 5 || next >= 5)) {
            layout->integerDigits = digits + 1;
            layout->firstDigit = digits + 1;
            layout->kind = 3;
            return;
        }
        if (digits > g_significantDigits) {
            SplitFloat(parts, &integer, &fraction);
            for (unsigned int count = digits - g_significantDigits; count != 0; count--)
                next = integer.divide(10);
        }
        layout->droppedDigits = digits - g_significantDigits;
        layout->firstDigit = digits - g_significantDigits + 1;
        if (next >= 5)
            layout->kind = 2;
        return;
    }
    notZero = fraction.nonZero();
    layout->fractionNotZero = notZero;
    unsigned int count = 0;
    bool foundFractionDigit = false;
    bool notNine = false;
    unsigned int wanted = precision;
    if (limited && wanted > g_significantDigits - digits) {
        layout->extraZeros = wanted - (g_significantDigits - digits);
        wanted = g_significantDigits - digits;
    }
    while (notZero && count < wanted) {
        int digit = fraction.multiply(10);
        count++;
        if (digit != 0 && !foundFractionDigit) {
            layout->firstFractionDigit = count;
            foundFractionDigit = true;
        }
        if (!notNine && digit != 9)
            notNine = true;
        notZero = fraction.nonZero();
    }
    layout->fractionDigits = count;
    // The next digit tested signed, as the
    // executable's jl (a digit: the same either way).
    if (!fraction.nonZero() || (int)fraction.multiply(10) < 5)
        return;
    if (!notNine && !foundNotNine) {
        layout->integerDigits = digits + 1;
        layout->firstDigit = digits + 1;
        layout->kind = 3;
        return;
    }
    layout->kind = 2;
}

// 0x42ce90
// Drops the flags and the precision the conversion does not allow, and the
// flags that contradict others, and records each in the warnings.
static void CheckFlags(FormatCommand *command)
{
    if (command == NULL || command->kind == 0)
        return;
    unsigned int flags = command->flags;
    bool hasPrecision = commandFlag(flags, 21);
    unsigned int conversion = command->conversion;
    if (hasPrecision && (g_formatAllowedFlags[conversion] & 0x200000) == 0) {
        command->warnings |= 0x40;
        flags &= 0xff9fffff;
        command->flags = flags;
        command->precision = 0;
        hasPrecision = false;
    }
    unsigned int allowed = g_formatAllowedFlags[conversion] & 0x3f;
    if ((allowed & flags) != (flags & 0x3f)) {
        command->warnings |= 0x8;
        flags &= allowed | 0xffffffc0;
        command->flags = flags;
    }
    bool left = flags & 1;
    bool plus = commandFlag(flags, 1);
    bool space = commandFlag(flags, 2);
    bool zeros = commandFlag(flags, 4);
    bool groups = commandFlag(flags, 5);
    bool integer = conversion == 4 || conversion == 5 || conversion == 6 || conversion == 7;
    if (zeros && (left || groups || (hasPrecision && integer))) {
        command->warnings |= 0x10;
        command->flags = flags & ~0x10;
    }
    if (plus && space) {
        command->warnings |= 0x10;
        command->flags = flags & ~0x4;
    }
}

// 0x42cfa0
// Compares the argument with what the conversion and its length expect, and
// records what differs in the warnings.
static void CheckSize(FormatCommand *command, const FormatArgument *argument)
{
    unsigned int conversion = command->conversion;
    if (argument->isNumber()) {
        bool isUnsigned = argument->isUnsigned();
        if (conversion == 4) {
            if (isUnsigned)
                command->warnings |= 0x1;
        }
        else if (conversion - 5 <= 2 && !isUnsigned)
            command->warnings |= 0x1;
    }
    unsigned int size = argument->size();
    FormatFlags flags = command->flag;
    unsigned int expected = g_formatConversionTypes[conversion].size;
    bool sized = flags.sized;
    if (sized) {
        bool integer = conversion == 4 || conversion == 5 || conversion == 6 || conversion == 7;
        bool floating = conversion == 9 || conversion == 10 || conversion == 11;
        bool hh = flags.hh;
        if (hh)
            expected = integer ? 1 : -1;
        bool h = flags.h;
        if (h)
            expected = integer ? 2 : -1;
        bool l = flags.l;
        if (l) {
            if (integer)
                expected = 4;
            else if (conversion == 3)
                expected = 2;
            else if (conversion == 13)
                expected = 4;
            else if (floating)
                command->warnings |= 0x20;
            else
                expected = -1;
        }
        bool ll = flags.ll;
        if (ll)
            expected = integer ? 8 : -1;
        bool L = flags.L;
        if (L)
            expected = floating ? 8 : -1;
        bool j = flags.j;
        if (j)
            expected = integer ? 4 : -1;
        bool z = flags.z;
        if (z)
            expected = integer ? 4 : -1;
        bool t = flags.t;
        if (t)
            expected = integer ? 4 : -1;
        if (expected == -1)
            command->warnings |= 0x4;
    }
    if ((conversion != 3 || sized || size >= expected) && size != expected)
        command->warnings |= 0x2;
}

// 0x42d130
unsigned int Bignum::divide(unsigned int divisor)
{
    if (zero)
        return 0;
    unsigned int remainder = 0;
    unsigned int any = 0;
    for (unsigned int i = first; i < (unsigned int)words; i++) {
        unsigned long long value = ((unsigned long long)remainder << 32) + data[i];
        data[i] = (unsigned int)(value / divisor);
        remainder = (unsigned int)(value % divisor);
        any |= data[i];
    }
    zero = any == 0;
    first += data[first] == 0;
    return remainder;
}

// 0x42d1c0
// Converts one argument at `output` and returns the length written.
static unsigned int Convert(char *output, unsigned int space, const FormatCommand *command,
                            const FormatArgument *argument)
{
    if (output == NULL || command == NULL || argument == NULL || space == 0)
        return 0;
    unsigned int conversion = command->conversion;
    if (conversion == 0 || conversion >= 14)
        return 0;
    unsigned int bit = 1 << conversion;
    if ((g_formatExactConversions[argument->type] & bit) == 0 && (g_formatOtherConversions[argument->type] & bit) == 0)
        return 0;
    unsigned int written = 0;
    switch (conversion) {
    case 1:
        return WriteBits(output, argument, command);
    case 2:
        return WriteBool(output, argument, command);
    case 3:
        return WriteChar(output, argument, command);
    case 4:
    case 5:
        return WriteDecimal(output, argument, command);
    case 6:
    case 7:
        return WriteHex(output, argument, command);
    case 9:
    case 10:
    case 11:
        return WriteFloat(output, argument, command);
    case 12:
        return WritePointer(output, argument, command);
    case 13:
        written = WriteText(output, argument, command);
    }
    return written;
}

// 0x42d310
// Writes the text of the commands into `buffer`, which holds `size`
// characters, and returns the length written.
static unsigned int WriteCommands(unsigned int size, char *buffer, unsigned int count, FormatArgument **arguments,
                                  unsigned int commandCount, const FormatCommand *commands)
{
    unsigned int written = 0;
    if (buffer == NULL || size == 0 || commandCount == 0 || commands == NULL || (count > 0 && arguments == NULL))
        return 0;
    for (unsigned int i = 0; i < commandCount; i++) {
        const FormatCommand *command = &commands[i];
        switch (command->kind) {
        case 0: {
            unsigned int length = size - written;
            if (command->fieldLength + written <= size)
                length = command->fieldLength;
            char *output = buffer + written;
            bool escaped = command->flags >> 31;
            if (escaped) {
                if (length != 0) {
                    written += length;
                    const char *text = command->text;
                    do {
                        char c = *text++;
                        if (c == '%' && *text == c)
                            text++;
                        *output++ = c;
                    } while (--length != 0);
                }
            }
            else {
                CopyCharacters(output, command->text, length);
                written += length;
            }
            break;
        }
        case 1:
            written += Convert(buffer + written, size - written, command, arguments[command->argument]);
            break;
        default:
            ReportError("Illegal Output Command Encountered", __FILE__, __LINE__); // :4973
            return written;
        }
        if (written >= size)
            break;
    }
    return written;
}

// 0x42d430
// The length of a wide text converted to multibyte characters; with
// `limited`, up to the character that goes past `limit`.
static unsigned int WideTextLength(const wchar_t *text, bool limited, unsigned int limit)
{
    if (text == NULL || *text == 0)
        return 0;
    unsigned int length = 0;
    char buffer[8];
    for (wchar_t c = *text; c != 0; c = *++text) {
        int bytes = wctomb(buffer, c);
        if (bytes < 0)
            return 0;
        if (bytes == 0)
            break;
        if (limited && bytes + length > limit)
            break;
        length += bytes;
    }
    return length;
}

// 0x42d4b0
static int DecimalDigits(unsigned int value)
{
    if (value < 100000) {
        if (value < 10)
            return 1;
        if (value < 100)
            return 2;
        if (value < 1000)
            return 3;
        return value < 10000 ? 4 : 5;
    }
    if (value < 1000000)
        return 6;
    if (value < 10000000)
        return 7;
    if (value < 100000000)
        return 8;
    return value < 1000000000 ? 9 : 10;
}

// 0x42d530
static int DecimalDigits64(unsigned long long value)
{
    int digits = 0;
    if (value > 0xffffffff) {
        value /= 1000000000;
        digits = 9;
        if (value > 0xffffffff) {
            value /= 100;
            digits = 11;
        }
    }
    return DecimalDigits((unsigned int)value) + digits;
}

// 0x42d580
static int HexDigits(unsigned int value)
{
    int digits = 1;
    for (; (value & 0xfffffff0) != 0; value >>= 4)
        digits++;
    return digits;
}

// 0x42d5b0
static int HexDigits64(unsigned long long value)
{
    int digits = 1;
    for (; (value & 0xfffffffffffffff0) != 0; value >>= 4)
        digits++;
    return digits;
}

// 0x42d5f0
static int OctalDigits(unsigned int value)
{
    int digits = 1;
    for (; (value & 0xfffffff8) != 0; value >>= 3)
        digits++;
    return digits;
}

// 0x42d620
static int OctalDigits64(unsigned long long value)
{
    int digits = 1;
    for (; (value & 0xfffffffffffffff8) != 0; value >>= 3)
        digits++;
    return digits;
}

// 0x42d660
bool FormatArgument::isTrue() const
{
    if (type == Bool)
        return boolValue;
    return !isZero();
}

// 0x42d680
char FormatArgument::toChar() const
{
    switch (type) {
    case Char:
        return charValue;
    case Short:
        return (char)shortValue;
    case Int:
        return (char)intValue;
    case Long:
        return (char)longValue;
    case LongLong:
        return (char)longLongValue;
    case UnsignedChar:
        return unsignedCharValue;
    case UnsignedShort:
        return (char)unsignedShortValue;
    case UnsignedInt:
        return (char)unsignedIntValue;
    case UnsignedLong:
        return (char)unsignedLongValue;
    case UnsignedLongLong:
        return (char)unsignedLongLongValue;
    default:
        return g_formatInvalid;
    }
}

// 0x42d6b0
// The value's address, for the bits of every type but String.
const void *FormatArgument::value() const
{
    switch (type) {
    case Char:
    case Short:
    case Int:
    case Long:
    case LongLong:
    case UnsignedChar:
    case UnsignedShort:
    case UnsignedInt:
    case UnsignedLong:
    case UnsignedLongLong:
    case Float:
    case Double:
    case Bool:
    case WideChar:
    case Text:
    case Text16:
    case Text17:
    case WideText:
    case Pointer19:
    case Pointer20:
    case Pointer21:
    case Pointer22:
    case Pointer23:
    case Pointer24:
    case Pointer25:
    case Pointer26:
    case Pointer27:
    case Pointer28:
    case Pointer29:
        return this;
    default:
        return NULL;
    }
}

// 0x42d700
unsigned int FormatArgument::size() const
{
    switch (type) {
    case LongLong:
    case UnsignedLongLong:
    case Double:
        return 8;
    case Char:
    case UnsignedChar:
    case Bool:
        return 1;
    case Short:
    case UnsignedShort:
    case WideChar:
        return 2;
    case Int:
    case Long:
    case UnsignedInt:
    case UnsignedLong:
    case Float:
    case StringType:
    case Text:
    case Text16:
    case Text17:
    case WideText:
    case Pointer19:
    case Pointer20:
    case Pointer21:
    case Pointer22:
    case Pointer23:
    case Pointer24:
    case Pointer25:
    case Pointer26:
    case Pointer27:
    case Pointer28:
    case Pointer29:
        return 4;
    default:
        return 0;
    }
}

// 0x42d770
// The conversion '@' stands for with an argument of this type.
static bool DefaultConversion(const FormatArgument *argument, int *characterClass)
{
    if (argument != NULL) {
        switch (argument->type) {
        case FormatArgument::Char:
        case FormatArgument::Short:
        case FormatArgument::Int:
        case FormatArgument::Long:
        case FormatArgument::LongLong:
            *characterClass = 23;
            return true;
        case FormatArgument::UnsignedChar:
        case FormatArgument::UnsignedShort:
        case FormatArgument::UnsignedInt:
        case FormatArgument::UnsignedLong:
        case FormatArgument::UnsignedLongLong:
            *characterClass = 24;
            return true;
        case FormatArgument::Float:
        case FormatArgument::Double:
            *characterClass = 25;
            return true;
        case FormatArgument::Bool:
            *characterClass = 19;
            return true;
        case FormatArgument::WideChar:
            *characterClass = 21;
            return true;
        case FormatArgument::StringType:
        case FormatArgument::Text:
        case FormatArgument::Text16:
        case FormatArgument::Text17:
        case FormatArgument::WideText:
            *characterClass = 38;
            return true;
        case FormatArgument::Pointer19:
        case FormatArgument::Pointer20:
        case FormatArgument::Pointer21:
        case FormatArgument::Pointer22:
        case FormatArgument::Pointer23:
        case FormatArgument::Pointer24:
        case FormatArgument::Pointer25:
        case FormatArgument::Pointer26:
        case FormatArgument::Pointer27:
        case FormatArgument::Pointer28:
        case FormatArgument::Pointer29:
            *characterClass = 36;
            return true;
        default:
            *characterClass = 0;
        }
    }
    return false;
}

// 0x42d840
// Measures what the conversion writes: the length of the text, and with the
// padding of the width. Floating-point conversions also record the layout of
// their digits. False for a floating-point conversion of an argument that is
// not a float or a double.
//
// 'g' and 'a' measure nothing (and write nothing); 'e' measures the exponent
// for the layout but leaves it out of the length, and is written as 'f' is.
// 0.875: the executable keeps the flags' bools in other frame
// slots (the zero flag shifted and masked in memory) and subtracts a sum
// computed once for the zeros of 'f' and 'e'; naming that sum here lowers
// the score (0.868), so the expression stays. Layout-only after two tries.
// `separators` is declared at its first use
// (declup.py).
static bool Measure(FormatCommand *command, const FormatArgument *argument)
{
    unsigned int flags = command->flags;
    bool widthGiven = commandFlag(flags, 20);
    bool point = commandFlag(flags, 22);
    bool zeros = commandFlag(flags, 4);
    bool groups = commandFlag(flags, 5);
    bool plus = commandFlag(flags, 1);
    bool precisionGiven = commandFlag(flags, 21);
    bool space = commandFlag(flags, 2);
    bool alternate = commandFlag(flags, 3);
    unsigned int width = widthGiven ? command->width : 0;
    unsigned int precision = precisionGiven ? command->precision : 0;
    unsigned char conversion = command->conversion;
    unsigned int length = 0;
    if (conversion == 1) {
        unsigned int size = argument->size();
        length = size * 8;
        if (groups)
            length += size * 2 - 1;
    }
    else if (conversion == 2) {
        if (argument->isTrue())
            length = strlen(g_boolTexts[0][1]);
        else
            length = strlen(g_boolTexts[0][0]);
    }
    else if (conversion == 3) {
        bool wide = commandFlag(flags, 10);
        if (!wide && !argument->isWideChar())
            length = 1;
        else {
            char buffer[4];
            int bytes = wctomb(buffer, argument->toWideChar());
            if (bytes < 0) {
                command->length = 0;
                command->fieldLength = 0;
                return true;
            }
            length = bytes;
        }
    }
    else if (conversion == 4 || conversion == 5) {
        unsigned int sign = argument->isSigned() ? argument->isNegative() : 0;
        unsigned int digits;
        if (argument->is64Bits())
            digits = DecimalDigits64(argument->magnitude64());
        else
            digits = DecimalDigits(argument->magnitude());
        if (precisionGiven) {
            digits = precision <= digits ? digits : precision;
            if (precision == 0 && argument->isZero())
                digits = 0;
        }
        unsigned int separators = 0;
        if (groups && digits > 3)
            separators = (digits - 1) / 3;
        if ((plus || space) && conversion == 4)
            sign = 1;
        if (widthGiven && zeros && digits + sign < width)
            digits = width - sign;
        length = digits + separators + sign;
    }
    else if (conversion == 9 || conversion == 10 || conversion == 11) {
        unsigned int sign = 0;
        unsigned int hasPoint = 0;
        unsigned int separators = 0;
        unsigned int padding = 0;
        unsigned int exponentPadding = 0;
        FloatParts parts;
        switch (argument->type) {
        case FormatArgument::Float:
            parts.setFloat(argument->floatValue);
            break;
        case FormatArgument::Double:
            parts.setDouble(argument->doubleValue);
            break;
        default:
            return false;
        }
        unsigned int digitsAfter = point ? precision : 6;
        if (parts.negative || plus || space)
            sign = 1;
        FloatLayout layout;
        layout.kind = 0;
        layout.integerNotZero = false;
        layout.fractionNotZero = false;
        layout.textLength = 0;
        layout.firstDigit = 0;
        layout.integerDigits = 0;
        layout.firstFractionDigit = 0;
        layout.fractionDigits = 0;
        layout.droppedDigits = 0;
        layout.extraZeros = 0;
        LayOutFloat(&parts, &layout, digitsAfter);
        if ((unsigned int)(layout.kind - 4) <= 3) {
            if (layout.kind == 4 || layout.kind == 5 || layout.kind == 6 || layout.kind == 7) {
                // "1.#INF00", as many digits as the precision asks.
                unsigned int extra = digitsAfter != 0 || alternate ? 2 : 1;
                layout.textLength = digitsAfter + extra + sign;
                if (widthGiven && zeros && layout.textLength < width)
                    padding = width - layout.textLength;
            }
            command->floatKind = layout.kind;
            command->integerDigits = layout.textLength;
            command->unk_0x16 = padding;
            length = layout.textLength + padding;
        }
        else if (conversion == 9) {
            unsigned int integerDigits = layout.integerDigits;
            if (integerDigits == 0)
                integerDigits = 1;
            if (digitsAfter != 0 || alternate)
                hasPoint = 1;
            if (groups && integerDigits > 3)
                separators = (integerDigits - 1) / 3;
            unsigned int zeroCount;
            if (widthGiven && zeros && digitsAfter + hasPoint + integerDigits + sign < width)
                zeroCount = width - (digitsAfter + hasPoint + integerDigits + sign);
            else
                zeroCount = 0;
            length = digitsAfter + zeroCount + separators + hasPoint + integerDigits + sign;
            command->setFloatLayout(integerDigits, digitsAfter, sign, hasPoint, zeroCount, 0);
            command->floatKind = layout.kind;
            command->unk_0x16 = layout.droppedDigits;
            command->unk_0x18 = layout.extraZeros;
            command->unk_0x1a = layout.firstDigit;
        }
        else if (conversion == 10) {
            unsigned int pointCount = digitsAfter != 0 || alternate ? 1 : 0;
            int exponent = layout.integerNotZero ? layout.integerDigits - 1 : -(int)layout.firstFractionDigit;
            int exponentDigits = DecimalDigits(abs(exponent));
            if (exponentDigits < 3)
                exponentDigits = 3;
            exponentDigits += 2;
            if (widthGiven && zeros && exponentDigits + digitsAfter + pointCount + sign + 1 < width)
                exponentPadding = width - (exponentDigits + digitsAfter + pointCount + sign + 1);
            length = digitsAfter + 1 + sign + exponentPadding + pointCount;
            command->setFloatLayout(1, digitsAfter, sign, pointCount, exponentPadding, exponentDigits);
        }
    }
    else if (conversion == 6) {
        unsigned int digits;
        if (argument->isNegative())
            digits = (argument->size() * 8 + 2) / 3;
        else if (argument->is64Bits())
            digits = OctalDigits64(argument->magnitude64());
        else
            digits = OctalDigits(argument->magnitude());
        unsigned int plain = argument->isZero() ? digits - 1 : digits;
        if (precisionGiven) {
            digits = precision <= digits ? digits : precision;
            if (precision == 0 && argument->isZero())
                digits = 0;
        }
        if (alternate && digits == plain)
            digits++;
        if (widthGiven && zeros && digits < width)
            digits = width;
        length = digits;
    }
    else if (conversion == 7 || conversion == 12) {
        unsigned int prefix = alternate * 2;
        unsigned int digits;
        if (conversion == 7 && alternate && argument->isZero())
            prefix = 0;
        if (conversion == 12)
            digits = argument->size() * 2;
        else if (argument->isNegative())
            digits = argument->size() * 2;
        else if (argument->is64Bits())
            digits = HexDigits64(argument->magnitude64());
        else
            digits = HexDigits(argument->magnitude());
        if (precisionGiven) {
            digits = precision <= digits ? digits : precision;
            if (precision == 0 && argument->isZero())
                digits = 0;
        }
        if (widthGiven && zeros && prefix + digits < width)
            digits = width - prefix;
        length = digits + prefix;
    }
    else if (conversion == 13) {
        if (argument->isText()) {
            if (argument->isWideText()) {
                const wchar_t *text = argument->wideTextValue;
                if (text == NULL)
                    text = g_wideNullTexts[0];
                length = WideTextLength(text, precisionGiven, precision);
            }
            else {
                length = argument->textLength();
                if (precisionGiven && length > precision)
                    length = precision;
            }
        }
    }
    command->length = length;
    if (widthGiven && length < width)
        length = width;
    command->fieldLength = length;
    return true;
}

// 0x42df50
// A text argument's characters (a String's buffer); null for the others.
const char *FormatArgument::text() const
{
    if (type >= StringType && type <= Text17) {
        if (type == StringType) {
            if (stringValue == NULL)
                return NULL;
            return stringValue->cString();
        }
        return textValue;
    }
    return NULL;
}

// 0x42df70
unsigned int FormatArgument::textLength() const
{
    if (type >= StringType && type <= Text17) {
        if (type == StringType) {
            if (stringValue != NULL)
                return stringValue->Length();
        }
        else if (textValue != NULL)
            return strlen(textValue);
    }
    return 0;
}

// 0x42dfa0
// The value without its sign, in 32 bits.
unsigned int FormatArgument::magnitude() const
{
    switch (type) {
    case UnsignedChar:
        return unsignedCharValue;
    case UnsignedShort:
        return unsignedShortValue;
    case UnsignedInt:
    case UnsignedLong:
        return unsignedIntValue;
    case Char:
        return charValue < 0 ? -charValue : charValue;
    case Short:
        return shortValue < 0 ? -shortValue : shortValue;
    case Int:
    case Long:
        if (intValue < 0)
            return -intValue;
        return intValue;
    default:
        return 0;
    }
}

// 0x42e010
unsigned long long FormatArgument::magnitude64() const
{
    switch (type) {
    case UnsignedLong:
        return unsignedLongValue;
    case UnsignedLongLong:
        return unsignedLongLongValue;
    case Long:
        return abs(longValue);
    case LongLong:
        if (longLongValue < 0)
            return -longLongValue;
        return longLongValue;
    default:
        return magnitude();
    }
}

// 0x42e080
// The value as a wide character: a wide character as it is, the others
// converted from their low byte; the invalid character when that fails.
// Same 0.943 with the buffer's zeros left to
// value-initialisation. Left: the result kept in a register across the
// return test and the final choice a branch where the executable has cmove
// (register and block choice; not tried further).
wchar_t FormatArgument::toWideChar() const
{
    if (type == WideChar)
        return wideCharValue;
    char c = toChar();
    wchar_t wide[2] = {};
    int bytes = mbtowc(wide, &c, 1);
    if (bytes < 0)
        return (wchar_t)g_wideFormatInvalid;
    if (bytes == 0)
        return 0;
    return bytes == 2 ? wide[0] : (wchar_t)g_wideFormatInvalid;
}

// 0x42e120
void Bignum::init(int bits)
{
    this->bits = bits;
    words = (bits + 31) / 32;
    for (unsigned int i = 0; i < (unsigned int)words; i++)
        data[i] = 0;
    last = -1;
    first = 34;
    zero = true;
}

// 0x42e170
void FloatParts::setDouble(double value)
{
    doubleValue = value;
    unsigned int biased = (unsigned int)(bits >> 52) & 0x7ff;
    mantissa = bits & 0xfffffffffffff;
    biasedExponent = biased;
    exponent = biased - 0x3ff;
    negative = (long long)bits < 0;
    zero = (bits & 0x7fffffffffffffff) == 0;
    classify(0x7ff, 52, 11);
}

// 0x42e1f0
// Sorts out infinities, NaNs and denormals from the stored exponent, and
// adds the implicit bit of a normal number to the mantissa.
void FloatParts::classify(unsigned int maxExponent, unsigned int mantissaBits, int exponentBits)
{
    precision = mantissaBits + 1;
    this->exponentBits = exponentBits;
    valid = true;
    nan = false;
    quietNan = false;
    infinity = false;
    denormal = false;
    if (zero)
        return;
    if (biasedExponent == maxExponent) {
        if (mantissa == 0) {
            infinity = true;
            return;
        }
        nan = true;
        quietNan = (bits & (1ULL << (mantissaBits - 1))) != 0;
        return;
    }
    if (biasedExponent == 0) {
        exponent++;
        denormal = true;
        return;
    }
    mantissa |= 1ULL << mantissaBits;
}

// 0x42e2a0
void FloatParts::setFloat(float value)
{
    unsigned int raw = *reinterpret_cast<unsigned int *>(&value);
    unsigned int biased = (raw >> 23) & 0xff;
    mantissa = raw & 0x7fffff;
    exponent = biased - 0x7f;
    negative = raw >> 31;
    biasedExponent = biased;
    bits = 0;
    floatValue = value;
    zero = (raw & 0x7fffffff) == 0;
    classify(0xff, 23, 8);
}

// 0x42e310
void Bignum::orWord(unsigned int value, int index)
{
    if (index >= 0 && index < words) {
        data[index] |= value;
        if (value != 0) {
            zero = false;
            if (index > last)
                last = index;
            if (index < first)
                first = index;
        }
    }
}

// 0x42e350
void Bignum::orBits(unsigned int value, int shift)
{
    if (shift > 0 && value != 0 && shift <= (words + 1) * 32) {
        int index = words - shift / 32;
        unsigned long long shifted = (unsigned long long)value << (shift & 31);
        orWord((unsigned int)(shifted >> 32), index - 1);
        orWord((unsigned int)shifted, index);
    }
}

// 0x42e3c0
void Bignum::orBitsFromStart(unsigned int value, int position)
{
    orBits(value, (words + 1) * 32 - position);
}

// 0x42e3e0
bool FormatArgument::is64Bits() const
{
    return size() == 8;
}

// 0x42e3f0
bool FormatArgument::isNegative() const
{
    switch (type) {
    case Char:
        return (unsigned char)charValue >> 7;
    case Short:
        return (unsigned short)shortValue >> 15;
    case Int:
    case Long:
        return (unsigned int)intValue >> 31;
    case LongLong:
        return longLongValue < 0;
    case Float:
        return floatValue < 0.0f;
    case Double:
        return doubleValue < 0.0;
    default:
        return false;
    }
}

// 0x42e470
bool Bignum::nonZero() const
{
    return !zero;
}

// 0x42e480
bool FormatArgument::isNumber() const
{
    return type >= Char && type <= Bool;
}

// 0x42e490
bool FormatArgument::isSigned() const
{
    return type >= Char && type <= LongLong;
}

// 0x42e4a0
bool FormatArgument::isText() const
{
    if (type < StringType || type > Text17) {
        if (!isWideText())
            return false;
    }
    return true;
}

// 0x42e4c0
bool FormatArgument::isUnsigned() const
{
    return type >= UnsignedChar && type <= UnsignedLongLong;
}

// 0x42e4d0
bool FormatArgument::isWideChar() const
{
    return type == WideChar;
}

// 0x42e4e0
bool FormatArgument::isWideText() const
{
    return type == WideText;
}

// 0x42e4f0
bool FormatArgument::isZero() const
{
    switch (type) {
    case Char:
    case UnsignedChar:
    case Bool:
        return charValue == 0;
    case Short:
    case UnsignedShort:
        return shortValue == 0;
    case Int:
    case Long:
    case UnsignedInt:
    case UnsignedLong:
        return intValue == 0;
    case LongLong:
    case UnsignedLongLong:
        return unsignedLongLongValue == 0;
    case Float:
        return floatValue == 0.0f;
    case Double:
        return doubleValue == 0.0;
    default:
        return false;
    }
}

// 0x42e580
// Puts the integer part of the number into `integer` and its fraction into
// `fraction`, each wide enough for the largest exponent.
static void SplitFloat(const FloatParts *parts, Bignum *integer, Bignum *fraction)
{
    integer->init(1 << (parts->exponentBits - 1));
    fraction->init(parts->precision - 3 + (1 << (parts->exponentBits - 1)));
    if (!parts->zero) {
        unsigned int low = (unsigned int)parts->mantissa;
        integer->orBits(low, parts->exponent - parts->precision + 33);
        fraction->orBitsFromStart(low, parts->precision - parts->exponent - 1);
        if (parts->precision > 32) {
            unsigned int high = (unsigned int)(parts->mantissa >> 32);
            integer->orBits(high, parts->exponent - parts->precision + 65);
            fraction->orBitsFromStart(high, parts->precision - parts->exponent - 33);
        }
    }
}

// 0x42e630
unsigned int Bignum::multiply(unsigned int factor)
{
    if (zero || last < 0)
        return 0;
    unsigned int carry = 0;
    unsigned int any = 0;
    for (int i = last; i >= 0; i--) {
        unsigned long long product = (unsigned long long)factor * data[i] + carry;
        data[i] = (unsigned int)product;
        carry = (unsigned int)(product >> 32);
        any |= data[i];
    }
    zero = any == 0;
    last -= data[last] == 0;
    return carry;
}

// 0x42e6b0
// Pads the field to its width: in front of the text, whose start this
// returns, or behind it for '-' (and returns 0).
static unsigned int Pad(char *output, const FormatCommand *command)
{
    FormatFlags flags = command->flag;
    bool widthGiven = flags.widthGiven;
    if (!widthGiven || command->width <= command->length)
        return 0;
    bool left = flags.left;
    unsigned int start = left ? command->length : 0;
    unsigned int count = command->fieldLength - command->length;
    for (unsigned int i = 0; i < count; i++)
        output[start + i] = g_formatFill;
    return left ? 0 : count;
}

// 0x42e790
void FormatCommand::setFloatLayout(unsigned short digits, unsigned short fraction, unsigned char hasSign,
                                   unsigned char hasPoint, unsigned short zeros, unsigned char exponent)
{
    integerDigits = digits;
    fractionDigits = fraction;
    leadingZeros = zeros;
    this->hasPoint = hasPoint;
    this->hasSign = hasSign;
    exponentDigits = exponent;
}

// 0x42e7d0
// Takes the number read as the width, or after the point as the precision.
static bool SetNumber(int stage, int *error, unsigned int number, FormatCommand *command)
{
    if (stage == 4) {
        if (number > 0x7ff) {
            *error = 5;
            return false;
        }
        command->flags |= 0x200000;
        command->precision = number;
        return true;
    }
    if (number > 0x7ff) {
        *error = 4;
        return false;
    }
    command->flags |= 0x100000;
    command->width = number;
    return true;
}

// 0x42e830
// '!': the bits of the value, the most significant first ('#': the least),
// with ',' a space between groups of four (and of eight).
static unsigned int WriteBits(char *output, const FormatArgument *argument, const FormatCommand *command)
{
    unsigned int flags = command->flags;
    bool groups = commandFlag(flags, 5);
    bool reversed = commandFlag(flags, 3);
    unsigned int size = argument->size();
    const unsigned char *bytes = static_cast<const unsigned char *>(argument->value());
    char *out = output + Pad(output, command);
    int step = reversed * 2 - 1;
    int index = size - 1;
    if (size != 0) {
        unsigned char start = 0x80;
        if (reversed) {
            start = 1;
            index = 0;
        }
        do {
            int count = 0;
            unsigned char byte = bytes[index];
            unsigned char mask = start;
            do {
                count++;
                *out++ = ((byte & mask) != 0) + '0';
                if (groups && (count == 4 || (count == 8 && size > 1)))
                    *out++ = g_formatBitSeparator;
                mask = reversed ? (unsigned char)(mask * 2) : mask >> 1;
            } while (mask != 0);
            size--;
            index += step;
        } while (size != 0);
    }
    return command->fieldLength;
}

// 0x42e920
// 'b' and 'B': false or true.
static unsigned int WriteBool(char *output, const FormatArgument *argument, const FormatCommand *command)
{
    unsigned int flags = command->flags;
    bool isFalse = argument->isZero();
    unsigned int length = 5 - !isFalse;
    char *out = output + Pad(output, command);
    const char *text;
    const char *falseText;
    if (commandFlag(flags, 6)) {
        text = "TRUE";
        falseText = "FALSE";
    }
    else {
        text = "true";
        falseText = "false";
    }
    if (isFalse)
        text = falseText;
    for (; length != 0; length--)
        *out++ = *text++;
    return command->fieldLength;
}

// 0x42e9a0
// 'c' and 'C': a character, a wide one converted for 'C' and 'lc'.
static unsigned int WriteChar(char *output, const FormatArgument *argument, const FormatCommand *command)
{
    if (command->fieldLength == 0)
        return 0;
    char *out = output + Pad(output, command);
    if (!commandFlag(command->flags, 10) && !argument->isWideChar()) {
        *out = argument->toChar();
        return command->fieldLength;
    }
    if (command->length > 0)
        wctomb(out, argument->toWideChar());
    return command->fieldLength;
}

// 0x42ea20
// 'o', 'x' and 'X', written from the last digit back: '#' puts "0" or "0x"
// in front, ',' separates groups of three (octal) or four (hexadecimal)
// digits.
static unsigned int WriteHex(char *output, const FormatArgument *argument, const FormatCommand *command)
{
    unsigned int flags = command->flags;
    bool groups = commandFlag(flags, 5);
    bool alternate = commandFlag(flags, 3);
    bool zeros = commandFlag(flags, 4);
    bool upper = commandFlag(flags, 6);
    bool precisionGiven = commandFlag(flags, 21);
    unsigned int precision = command->precision;
    if (alternate && command->conversion == 7 && argument->isZero())
        alternate = false;
    char *start = output + Pad(output, command);
    unsigned char conversion = command->conversion;
    unsigned int shift = (conversion != 6) + 3;
    unsigned int mask = (conversion != 6) * 8 + 7;
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    unsigned int prefix;
    if (alternate)
        prefix = conversion != 6 ? 2 : 0;
    else
        prefix = 0;
    char *out = start + command->length - 1;
    bool is64 = argument->is64Bits();
    unsigned int value;
    unsigned long long value64;
    if (!is64) {
        value = argument->magnitude();
        value64 = 0;
    }
    else {
        value = 0;
        value64 = argument->magnitude64();
    }
    unsigned int group = 0;
    unsigned int count = 0;
    unsigned int zerosWritten = argument->isZero();
    if (precisionGiven && precision == 0 && argument->isZero())
        zerosWritten = 0;
    else {
        bool more;
        do {
            unsigned int current = value;
            if (is64) {
                current = (unsigned int)value64;
                value64 >>= shift;
                more = value64 > 0;
            }
            else {
                value >>= shift;
                more = value != 0;
            }
            group++;
            count++;
            *out-- = digits[mask & current];
            if (groups && group == shift) {
                if (!more)
                    break;
                *out-- = g_formatGroupSeparator;
                group = 0;
            }
        } while (more);
    }
    if (precisionGiven) {
        while (count < precision) {
            *out-- = '0';
            count++;
            group++;
            zerosWritten++;
            if (groups && group == shift) {
                if (count >= precision)
                    break;
                *out-- = g_formatGroupSeparator;
                group = 0;
            }
        }
    }
    if (zeros) {
        char *limit = output + prefix;
        if (out >= limit) {
            zerosWritten += out - limit + 1;
            do
                *out-- = '0';
            while (out >= limit);
        }
    }
    if (conversion == 6) {
        if (!alternate)
            return command->fieldLength;
        alternate = zerosWritten == 0;
    }
    if (alternate) {
        if (conversion != 6)
            *out-- = (upper ^ 1) * ' ' + 'X';
        *out = '0';
    }
    return command->fieldLength;
}

// 0x42ec80
// 'd', 'i' and 'u', written from the last digit back.
// 0.874 (the 64-bit value's test `> 0`, the executable's
// cmp/ja/test/jne); the rest is the frame's slots.
static unsigned int WriteDecimal(char *output, const FormatArgument *argument, const FormatCommand *command)
{
    unsigned int flags = command->flags;
    bool groups = commandFlag(flags, 5);
    bool plus = commandFlag(flags, 1);
    bool zeros = commandFlag(flags, 4);
    bool precisionGiven = commandFlag(flags, 21);
    unsigned int precision = command->precision;
    char *out = output + Pad(output, command) + command->length - 1;
    bool is64 = argument->is64Bits();
    bool negative = argument->isNegative();
    bool hasSign = commandFlag(flags, 2) | negative | plus;
    unsigned int value;
    unsigned long long value64;
    if (!is64) {
        value = argument->magnitude();
        value64 = 0;
    }
    else {
        value = 0;
        value64 = argument->magnitude64();
    }
    unsigned int count = 0;
    unsigned int group = 0;
    if (!precisionGiven || precision != 0 || !argument->isZero()) {
        bool more;
        do {
            char digit;
            if (is64) {
                digit = (char)(value64 % 10);
                value64 /= 10;
                more = value64 > 0;
            }
            else {
                digit = (char)(value % 10);
                value /= 10;
                more = value != 0;
            }
            *out = digit + '0';
            count++;
            out--;
            group++;
            if (groups && group == 3) {
                if (!more)
                    break;
                *out-- = g_formatGroupSeparator;
                group = 0;
            }
        } while (more);
    }
    if (precisionGiven) {
        while (count < precision) {
            *out = '0';
            count++;
            out--;
            group++;
            if (groups && group == 3) {
                if (count >= precision)
                    break;
                *out-- = g_formatGroupSeparator;
                group = 0;
            }
        }
    }
    if (zeros) {
        char *limit = hasSign ? output + 1 : output;
        for (; out >= limit; out--)
            *out = '0';
    }
    if (hasSign) {
        if (negative) {
            *out = g_formatMinus;
            return command->fieldLength;
        }
        *out = plus ? g_formatPlus : g_formatSpace;
    }
    return command->fieldLength;
}

// 0x42ee90
// 'p' and 'P': the pointer's 32 bits in hexadecimal, eight digits.
static unsigned int WritePointer(char *output, const FormatArgument *argument, const FormatCommand *command)
{
    FormatCommand hex = *command;
    hex.flags |= 0x200000;
    hex.precision = 8;
    FormatArgument value(argument->unsignedIntValue);
    return WriteHex(output, &value, &hex);
}

// 0x42eee0
// 'f' (and 'e' and 'g'): the integer digits, written from the last back as
// the integer part is divided by ten, then the fraction's digits as it is
// multiplied by ten; digits past the significant ones are zeros, and rounding
// up goes back over the digits written.
// 0.914: two ternaries in the executable's sense
// (levers mm); frame and registers otherwise, not read further.
// The digit loop's `count` is declared at the top of its
// block (declup.py).
static unsigned int WriteFloat(char *output, const FormatArgument *argument, const FormatCommand *command)
{
    unsigned int flags = command->flags;
    bool groups = commandFlag(flags, 5);
    bool plus = commandFlag(flags, 1);
    bool space = commandFlag(flags, 2);
    char *out = output + Pad(output, command);
    unsigned int integerDigits = command->integerDigits;
    unsigned int fractionDigits = command->fractionDigits;
    unsigned int hasPoint = command->hasPoint;
    unsigned int hasSign = command->hasSign;
    unsigned int zeros = command->leadingZeros;
    unsigned int kind = command->floatKind;
    unsigned int dropped = command->unk_0x16;
    unsigned int extraZeros = command->unk_0x18;
    unsigned int roundDigit = command->unk_0x1a;
    char *start = out;
    FloatParts parts;
    switch (argument->type) {
    case FormatArgument::Float:
        parts.setFloat(argument->floatValue);
        break;
    case FormatArgument::Double:
        parts.setDouble(argument->doubleValue);
        break;
    default:
        return 0;
    }
    if (kind - 4 <= 3) {
        WriteSpecialFloat(kind, out, command);
        return command->fieldLength;
    }
    if (parts.negative || plus || space)
        hasSign = 1;
    unsigned int separators;
    if (groups && integerDigits > 3)
        separators = (integerDigits - 1) / 3;
    else
        separators = 0;
    if (kind != 3 && kind != 0) {
        unsigned int count = 0;
        int bits = (1 << (parts.exponentBits - 1)) + parts.precision;
        Bignum integer(bits);
        Bignum fraction(bits);
        SplitFloat(&parts, &integer, &fraction);
        unsigned int total = separators + integerDigits + hasSign + zeros;
        char *at = out + total - 1;
        char *roundAt = at;
        if (hasSign) {
            char sign;
            if (parts.negative)
                sign = g_formatMinus;
            else
                sign = space ? g_formatSpace : g_formatPlus;
            *out = sign;
        }
        if (zeros)
            FillZeros(out + hasSign, zeros);
        unsigned int group = 0;
        do {
            count++;
            unsigned char digit = integer.divide(10);
            unsigned char written = dropped != 0 ? 0 : digit;
            dropped = dropped == 0 ? 0 : dropped - 1;
            if (groups && group == 3) {
                *at-- = g_formatGroupSeparator;
                group = 0;
            }
            roundAt = count != roundDigit ? roundAt : at;
            *at-- = written + '0';
            group++;
        } while (integer.nonZero());
        if (hasPoint > 0) {
            start[total] = g_formatDecimalPoint;
            char *fractionOut = start + total + 1;
            for (unsigned int n = fractionDigits - extraZeros; n != 0; n--) {
                roundAt = fractionOut;
                *fractionOut++ = fraction.multiply(10) + '0';
            }
            if (extraZeros)
                FillZeros(fractionOut, extraZeros);
        }
        if (kind == 2 && roundAt != NULL) {
            do {
                char c = *roundAt;
                if (c != '9') {
                    if ((unsigned char)(c - '0') <= 8)
                        *roundAt = c + 1;
                    break;
                }
                *roundAt-- = '0';
                if (*roundAt == g_formatDecimalPoint || *roundAt == g_formatGroupSeparator)
                    roundAt--;
            } while (roundAt != NULL);
        }
    }
    else {
        if (hasSign > 0) {
            char sign;
            if (parts.negative)
                sign = g_formatMinus;
            else
                sign = space ? g_formatSpace : g_formatPlus;
            *out++ = sign;
        }
        if (zeros) {
            FillZeros(out, zeros);
            out += zeros;
        }
        if (kind == 3) {
            *out++ = '1';
            integerDigits--;
        }
        if (integerDigits) {
            FillZeros(out, integerDigits);
            out += integerDigits;
        }
        if (hasPoint > 0)
            *out++ = g_formatDecimalPoint;
        if (fractionDigits)
            FillZeros(out, fractionDigits);
    }
    return command->fieldLength;
}

// 0x42f380
// An infinity or a NaN as "1.#INF00" and "1.#QNAN0": as many characters as
// the precision asks for after the point, the last rounded up when the text
// is cut before a digit of 5 or more.
// `written` is declared at its first use
// (declup.py): 0.937.
static unsigned int WriteSpecialFloat(int kind, char *output, const FormatCommand *command)
{
    unsigned int flags = command->flags;
    bool plus = commandFlag(flags, 1);
    bool space = commandFlag(flags, 2);
    bool alternate = commandFlag(flags, 3);
    bool negative = kind == 5 || kind == 7;
    bool infinity = kind == 5 || kind == 4;
    bool precisionGiven = commandFlag(flags, 21);
    unsigned int precision = precisionGiven ? command->precision : 0;
    unsigned int length = command->integerDigits;
    bool point = commandFlag(flags, 22);
    unsigned int digitsAfter = point ? precision : 6;
    unsigned int padding = command->unk_0x16;
    unsigned int written = 0;
    if (negative || plus || space) {
        char sign;
        if (negative)
            sign = g_formatMinus;
        else
            sign = space ? g_formatSpace : g_formatPlus;
        written = 1;
        *output++ = sign;
    }
    if (padding) {
        FillZeros(output, padding);
        output += padding;
        written += padding;
    }
    *output++ = '1';
    written++;
    if (digitsAfter > 0 || alternate) {
        *output++ = g_formatDecimalPoint;
        written++;
    }
    const char *text = infinity ? g_infinityText.narrow : g_nanText.narrow;
    unsigned int remaining = length - written + padding;
    for (char c = *text; c != 0; c = *++text) {
        if (remaining == 0) {
            if (*text >= '5')
                output[-1]++;
            return command->fieldLength;
        }
        *output++ = c;
        remaining--;
    }
    if (remaining != 0) {
        FillZeros(output, remaining);
        return command->fieldLength;
    }
    if (*text >= '5')
        output[-1]++;
    return command->fieldLength;
}

// 0x42f500
// 's' and 'S': the text, as long as measured; a wide text converted and
// padded with spaces where a character did not fit.
static unsigned int WriteText(char *output, const FormatArgument *argument, const FormatCommand *command)
{
    char *out = output + Pad(output, command);
    unsigned int length = command->length;
    bool wide = argument->isWideText();
    if (length != 0) {
        if (!wide) {
            const char *text = argument->text();
            if (text == NULL)
                text = "";
            for (; length != 0; length--)
                *out++ = *text++;
        }
        else {
            const wchar_t *text = argument->wideTextValue;
            if (text == NULL)
                text = g_wideNullTexts[0];
            for (wchar_t c = *text; c != 0; c = *++text) {
                if (length == 0)
                    return command->fieldLength;
                int bytes = wctomb(out, c);
                if (bytes <= 0)
                    break;
                out += bytes;
                length -= bytes;
            }
            for (; length != 0; length--)
                *out++ = g_formatFill;
        }
    }
    return command->fieldLength;
}

// 0x42f5c0
static void ReportError(const char *message, const char *file, int line)
{
    g_errorHandler->Report(2, message, file, line);
}

// 0x42f5e0
// Reads `length` characters of `format` into at most `capacity` commands.
// `mode`: 1 takes the conversions an argument's type takes as it is, 2 those
// it takes otherwise, 4 checks the arguments (with neither of the first two
// no conversion passes). False when the format cannot be read; then
// `errorStart` and `errorEnd` give the conversion and where it failed (and
// `error` is not set).
// The width's test in the
// executable's operand order (lever ll) and the total's loop alone, with no
// test of an empty list before it, as the executable's skipped loop stores
// the zero. Left: the executable keeps a return tail for each way out of
// the unrolled total loop (none, an even count, an odd one) and its
// conversion state in other frame slots; this build merges the tails.
// `numberPending` is declared at the top
// (declup.py): 0.896.
static bool ParseFormat(FormatParse *result, unsigned int mode, unsigned int length, const char *format,
                        unsigned int count, FormatArgument **arguments, int capacity, FormatCommand *commands)
{
    bool numberPending = false;
    result->length = 0;
    result->count = 0;
    result->errorStart = -1;
    result->errorEnd = -1;
    if (format == NULL) {
        result->error = 1;
        return false;
    }
    if (length >= 0x8000) {
        result->error = 3;
        return false;
    }
    unsigned int checkArguments = mode & 4;
    if (checkArguments != 0 && count != 0) {
        for (unsigned int i = 0; i < count; i++) {
            if (arguments == NULL || arguments[i] == NULL || (unsigned int)arguments[i]->type > 29) {
                result->error = 1;
                return false;
            }
        }
    }
    unsigned int position = 0;
    int conversionStart = 0;
    bool inConversion = false;
    int last = -1;
    bool inText = false;
    unsigned int argumentIndex = 0;
    bool positioned = false;
    bool inNumber = false;
    unsigned int number = 0;
    int stage = 0;
    int error;
    FormatCommand *command = commands - 1;
    for (; position < length; position++) {
        unsigned char c = format[position];
        if (!inConversion) {
            if (c == g_formatPercent) {
                if (position + 1 == length)
                    goto fail;
                if (format[position + 1] == g_formatPercent) {
                    // "%%" is a '%' of the text.
                    if (last < 0 || command->kind == 1) {
                        last++;
                        command++;
                        if (last >= capacity)
                            goto fail;
                        command->text = &format[position];
                        inText = true;
                        command->kind = 0;
                        command->flags = 0;
                        command->fieldLength = 0;
                    }
                    command->flags |= 0x80000000;
                    command->fieldLength++;
                    position++;
                }
                else {
                    last++;
                    command++;
                    if (last >= capacity)
                        goto fail;
                    command->argument = argumentIndex;
                    inText = false;
                    command->kind = 1;
                    command->conversion = 0;
                    command->width = 0;
                    command->precision = 0;
                    inConversion = true;
                    command->length = 0;
                    command->fieldLength = 0;
                    conversionStart = position;
                    command->flags = 0;
                    inNumber = false;
                    numberPending = false;
                    positioned = false;
                    number = 0;
                    stage = 0;
                }
            }
            else {
                if (!inText) {
                    last++;
                    command++;
                    if (last >= capacity)
                        goto fail;
                    command->kind = 0;
                    inText = true;
                    command->flags = 0;
                    command->text = &format[position];
                    command->fieldLength = 0;
                }
                command->fieldLength++;
            }
            continue;
        }
        int characterClass;
        if (c < 0x7f)
            characterClass = g_formatCharacterClasses[c];
        else
            characterClass = 0;
        if (characterClass == 0 || characterClass == 1)
            goto fail;
        if (characterClass == 2) {
            // A digit: of the position, the width or the precision; a first 0
            // asks for zeros.
            if (!inNumber) {
                if (stage >= 5)
                    goto fail;
                if (c == '0' && stage < 3) {
                    command->flags |= 0x10;
                    continue;
                }
                inNumber = true;
                numberPending = true;
                number = 0;
            }
            else if (number > 0x8000)
                continue;
            number = number * 10 + c - '0';
            continue;
        }
        inNumber = false;
        if (characterClass == 3) {
            // '$': the number read is the argument's position.
            if (stage > 1 || positioned || !numberPending || number < 1 || number > count)
                goto fail;
            argumentIndex = number - 1;
            positioned = true;
            numberPending = false;
            command->argument = argumentIndex;
            command->flags = 0;
            stage = 1;
        }
        if ((unsigned int)(characterClass - 6) <= 4) {
            if (stage > 2 || numberPending)
                goto fail;
            unsigned int bit = g_flagBits[characterClass - 6];
            if ((command->flags & bit) == bit)
                goto fail;
            command->flags |= bit;
            stage = 2;
        }
        if (characterClass == 4) {
            if (commandFlag(command->flags, 22) || stage >= 4)
                goto fail;
            if (numberPending) {
                if (!SetNumber(stage, &error, number, command))
                    goto fail;
                numberPending = false;
            }
            command->flags |= 0x400000;
            stage = 4;
        }
        if ((unsigned int)(characterClass - 11) <= 5) {
            if (numberPending) {
                if (!SetNumber(stage, &error, number, command))
                    goto fail;
                numberPending = false;
            }
            if (stage < 5) {
                command->flags |= g_lengthBits[characterClass - 11] | 0x80000;
                stage = 5;
            }
            else {
                if (stage != 5)
                    goto fail;
                if (characterClass == 11) {
                    // "hh"
                    if (commandFlag(command->flags, 8) == 0)
                        goto fail;
                    command->flags = (command->flags & ~0x100) | 0x200;
                }
                else {
                    // "ll"
                    if (characterClass != 12 || commandFlag(command->flags, 10) == 0)
                        goto fail;
                    command->flags = (command->flags & ~0x400) | 0x800;
                }
            }
        }
        if ((unsigned int)(characterClass - 18) <= 21) {
            if (checkArguments != 0 && argumentIndex >= count)
                goto fail;
            if (numberPending) {
                if (!SetNumber(stage, &error, number, command))
                    goto fail;
                numberPending = false;
            }
            if (checkArguments != 0) {
                if (characterClass == 17 && !DefaultConversion(arguments[argumentIndex], &characterClass))
                    goto fail;
                command->conversion = g_formatConversionCharacters[characterClass - 18].conversion;
                command->flags |= g_formatConversionCharacters[characterClass - 18].flags;
                FormatArgument **argument = &arguments[argumentIndex];
                unsigned int bit = 1 << command->conversion;
                bool exact = (mode & 1) != 0 && (g_formatExactConversions[(*argument)->type] & bit) != 0;
                bool other = (mode & 2) != 0 && (g_formatOtherConversions[(*argument)->type] & bit) != 0;
                if (!exact && !other)
                    goto fail;
                CheckFlags(command);
                CheckSize(command, *argument);
                Measure(command, *argument);
                inConversion = false;
                argumentIndex++;
            }
            else {
                int conversion;
                unsigned int conversionFlags;
                if (characterClass == 17) {
                    conversion = 0xff;
                    conversionFlags = 0;
                }
                else {
                    conversion = g_formatConversionCharacters[characterClass - 18].conversion;
                    conversionFlags = g_formatConversionCharacters[characterClass - 18].flags;
                }
                command->conversion = conversion;
                command->flags |= conversionFlags;
                unsigned short size = 8;
                if (size < command->precision)
                    size = command->precision;
                if (size < command->width)
                    size = command->width;
                command->length = size;
                command->fieldLength = size;
                CheckFlags(command);
                inConversion = false;
                argumentIndex++;
            }
        }
    }
    result->error = 0;
    result->count = last + 1;
    {
        unsigned int total = 0;
        for (int i = 0; i <= last; i++)
            total += commands[i].fieldLength;
        result->length = total;
    }
    return true;
fail:
    result->errorStart = conversionStart;
    result->errorEnd = position;
    return false;
}

// 0x42fc10
unsigned int FormatToBuffer(char *buffer, unsigned int size, const char *format, unsigned int count,
                            FormatArgument **arguments)
{
    unsigned int written = 0;
    if (buffer == NULL || format == NULL || (count != 0 && arguments == NULL))
        return 0;
    FormatCommand commands[64];
    FormatParse result;
    if (ParseFormat(&result, 7, strlen(format), format, count, arguments, 64, commands) && result.error == 0 &&
        result.length < size) {
        written = WriteCommands(size, buffer, count, arguments, result.count, commands);
        buffer[written] = 0;
    }
    return written;
}

// 0x42fd20
bool FormatWithAllocator(const char *format, unsigned int count, FormatArgument **arguments, unsigned int *length,
                         bool (*allocate)(void *context, unsigned int length, char **buffer), void *context)
{
    *length = 0;
    if (allocate == NULL || format == NULL || (count != 0 && arguments == NULL))
        return false;
    FormatCommand commands[64];
    FormatParse result;
    if (ParseFormat(&result, 7, strlen(format), format, count, arguments, 64, commands) && result.error == 0) {
        char *buffer = NULL;
        if (allocate(context, result.length, &buffer) && buffer != NULL) {
            unsigned int written = WriteCommands(result.length, buffer, count, arguments, result.count, commands);
            *length = written;
            buffer[written] = 0;
            return true;
        }
    }
    return false;
}

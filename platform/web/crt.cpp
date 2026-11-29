// The Microsoft C runtime functions the game calls that Emscripten's C library
// does not have.

#include "msvc.h"

#include <errno.h>
#include <math.h>
#include <mbstring.h>
#include <strings.h>

// The game's strcpy_s is not the C runtime's: every call of it in the
// executable, the array form's instances (0x471830, 0x485fb0, ...) and the
// three-argument calls, goes to 0x7cbb40 (CopyText, ucs2utf8.cpp), which
// copies as much of the text as fits and cuts the rest, nothing for no
// buffer or a size of 0, an empty text for no text. The same here (a text
// too long is cut, the buffer not emptied).
errno_t strcpy_s(char *destination, size_t size, const char *source)
{
    if (size == 0 || destination == NULL)
        return 0;
    if (source != NULL) {
        char *end = destination + size - 1;
        for (; *source != 0 && destination < end; source++)
            *destination++ = *source;
    }
    *destination = 0;
    return 0;
}

// Appends `source`; with too little room the destination is cleared.
errno_t strcat_s(char *destination, size_t size, const char *source)
{
    if (destination == NULL || size == 0)
        return EINVAL;
    size_t start = strnlen(destination, size);
    if (start == size) {
        destination[0] = '\0';
        return EINVAL;
    }
    size_t length = strlen(source);
    if (start + length >= size) {
        destination[0] = '\0';
        return ERANGE;
    }
    memcpy(destination + start, source, length + 1);
    return 0;
}

// Copies `count` bytes; with a destination too small for them it is cleared
// and nothing is copied.
errno_t memcpy_s(void *destination, size_t destinationSize, const void *source, size_t count)
{
    if (count == 0)
        return 0;
    if (destination == NULL)
        return EINVAL;
    if (source == NULL || destinationSize < count) {
        memset(destination, 0, destinationSize);
        return source == NULL ? EINVAL : ERANGE;
    }
    memcpy(destination, source, count);
    return 0;
}

errno_t _itoa_s(int value, char *buffer, size_t size, int radix)
{
    if (buffer == NULL || size == 0 || radix < 2 || radix > 36)
        return EINVAL;
    char digits[34];
    unsigned int magnitude = value < 0 && radix == 10 ? 0u - (unsigned int)value : (unsigned int)value;
    int count = 0;
    do {
        unsigned int digit = magnitude % radix;
        digits[count++] = (char)(digit < 10 ? '0' + digit : 'a' + digit - 10);
        magnitude /= radix;
    } while (magnitude != 0);
    size_t needed = count + (value < 0 && radix == 10) + 1;
    if (needed > size) {
        buffer[0] = '\0';
        return ERANGE;
    }
    char *out = buffer;
    if (value < 0 && radix == 10)
        *out++ = '-';
    while (count > 0)
        *out++ = digits[--count];
    *out = '\0';
    return 0;
}

// Compare ignoring case, as the C runtime's do: in the "C" locale.
int _stricmp(const char *a, const char *b)
{
    return strcasecmp(a, b);
}

// Upper case in place, as the C runtime's in the "C" locale.
unsigned char *_mbsupr(unsigned char *text)
{
    for (unsigned char *p = text; *p != 0; p++)
        if (*p >= 'a' && *p <= 'z')
            *p -= 'a' - 'A';
    return text;
}

// The characters of a text: the "C" locale's code page has one byte each.
size_t _mbslen(const unsigned char *text)
{
    return strlen(reinterpret_cast<const char *>(text));
}

// Copies at most `count` characters, padding with zeros as strncpy does.
unsigned char *_mbsncpy(unsigned char *to, const unsigned char *from, size_t count)
{
    strncpy(reinterpret_cast<char *>(to), reinterpret_cast<const char *>(from), count);
    return to;
}

unsigned char *_mbsinc(const unsigned char *current)
{
    return const_cast<unsigned char *>(current + 1);
}

// Past `count` characters, or to the end of the text when it has fewer.
unsigned char *_mbsninc(const unsigned char *text, size_t count)
{
    if (text == NULL)
        return NULL;
    size_t length = strlen(reinterpret_cast<const char *>(text));
    return const_cast<unsigned char *>(text + (count < length ? count : length));
}

// The character in front of `current`, none in front of `start`.
unsigned char *_mbsdec(const unsigned char *start, const unsigned char *current)
{
    if (current <= start)
        return NULL;
    return const_cast<unsigned char *>(current - 1);
}

unsigned char *_mbschr(const unsigned char *text, unsigned int character)
{
    return reinterpret_cast<unsigned char *>(
        const_cast<char *>(strchr(reinterpret_cast<const char *>(text), static_cast<int>(character))));
}

int _mbscmp(const unsigned char *a, const unsigned char *b)
{
    return strcmp(reinterpret_cast<const char *>(a), reinterpret_cast<const char *>(b));
}

int _strnicmp(const char *a, const char *b, size_t count)
{
    return strncasecmp(a, b, count);
}

// The collation of the "C" locale is the order of the characters' codes.
int _strnicoll(const char *a, const char *b, size_t count)
{
    return strncasecmp(a, b, count);
}

// Copies at most `count` characters and always ends the text. A text that
// does not fit leaves it empty, or with _TRUNCATE ((size_t)-1) as much of it
// as fits.
errno_t strncpy_s(char *destination, size_t size, const char *source, size_t count)
{
    if (destination == NULL || size == 0)
        return EINVAL;
    if (source == NULL) {
        destination[0] = '\0';
        return EINVAL;
    }
    size_t length = strnlen(source, count);
    if (length >= size) {
        if (count == (size_t)-1) {
            // _TRUNCATE: as much as fits.
            memcpy(destination, source, size - 1);
            destination[size - 1] = '\0';
            return 80;   // STRUNCATE
        }
        destination[0] = '\0';
        return ERANGE;
    }
    memcpy(destination, source, length);
    destination[length] = '\0';
    return 0;
}

// Formats into a buffer of `size`; a text that does not fit leaves it empty
// and returns -1, as the secure C runtime does.
int vsprintf_s(char *destination, size_t size, const char *format, va_list arguments)
{
    if (destination == NULL || size == 0)
        return -1;
    int written = vsnprintf(destination, size, format, arguments);
    if (written < 0 || (size_t)written >= size) {
        destination[0] = '\0';
        return -1;
    }
    return written;
}

// Formats as snprintf does, with the C runtime's old conventions: without
// room for the whole text it writes `count` characters, with no 0 behind them
// when the text fills the buffer exactly, and returns -1 for a text that did
// not fit. With no buffer and a count of 0 it measures the text (the game's
// formatString, engine/localization/common/keyvaluefileparser.h, does).
int sprintf_s(char *destination, size_t size, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int written = vsprintf_s(destination, size, format, arguments);
    va_end(arguments);
    return written;
}

int _snprintf(char *buffer, size_t count, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    va_list measure;
    va_copy(measure, arguments);
    int length = vsnprintf(NULL, 0, format, measure);
    va_end(measure);
    if (length >= 0 && (size_t)length < count) {
        vsnprintf(buffer, count, format, arguments);
    }
    else if (length >= 0 && count != 0) {
        char *text = (char *)malloc((size_t)length + 1);
        if (text != NULL) {
            vsnprintf(text, (size_t)length + 1, format, arguments);
            memcpy(buffer, text, count);
            free(text);
        }
    }
    va_end(arguments);
    if (buffer == NULL && count == 0)
        return length;
    return length >= 0 && (size_t)length <= count ? length : -1;
}

// The game's C runtime's rand (0x8edc9d) and srand (0x8edcbe), in place of
// the C library's (whose rand.o is then never linked): the state is the
// thread's (+0x18 of the runtime's per-thread data, set to 1 when that is
// made, 0x8f5333); the browser has one thread, so one state. The game's
// random numbers (debug_rand) and its std::random_shuffle
// (platform/web/include/algorithm) draw from it.
static unsigned int s_randState = 1;

int rand(void)
{
    s_randState = s_randState * 214013 + 2531011;
    return (int)((s_randState >> 16) & 0x7fff);
}

void srand(unsigned int seed)
{
    s_randState = seed;
}

// The float forms of the C runtime's mathematical functions.
// The executable is x86 code built with Microsoft's math.h, where cosf,
// sinf, acosf and the rest are inline `(float)cos((double)x)` and so on: the
// double function, rounded once to float (the float overloads of <cmath>
// call those, e.g. BMatrix::setRotation 0x7f18d0 and Vector3::angleTo's
// helper 0x803310 call the double cos, sin and acos). Emscripten's C library
// has float implementations of its own that differ from that in the last bit
// now and then: a bird's turn came out one bit off (a cosine rounded the other
// way), and its place a few bits off from then on. The link sends every call
// of them here (tools/build_web.py's --wrap), the executable's way.
extern "C" {
#define AOE2_DOUBLE_MATH_1(name)                                                                                       \
    float __wrap_##name##f(float x) { return (float)name((double)x); }
AOE2_DOUBLE_MATH_1(sin)
AOE2_DOUBLE_MATH_1(cos)
AOE2_DOUBLE_MATH_1(tan)
AOE2_DOUBLE_MATH_1(asin)
AOE2_DOUBLE_MATH_1(acos)
AOE2_DOUBLE_MATH_1(atan)
AOE2_DOUBLE_MATH_1(sinh)
AOE2_DOUBLE_MATH_1(cosh)
AOE2_DOUBLE_MATH_1(tanh)
AOE2_DOUBLE_MATH_1(exp)
AOE2_DOUBLE_MATH_1(log)
AOE2_DOUBLE_MATH_1(log10)
#undef AOE2_DOUBLE_MATH_1
float __wrap_atan2f(float y, float x)
{
    return (float)atan2((double)y, (double)x);
}
float __wrap_powf(float x, float y)
{
    return (float)pow((double)x, (double)y);
}
}

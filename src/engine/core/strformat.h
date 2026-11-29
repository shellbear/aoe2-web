// strformat.h: the engine's formatter, which makes a text of a format and a
// list of typed arguments (FormatArgument), and the ways the engine's code
// hands it its arguments.
//
// Original path: engine/core/strformat.cpp is the path the formatter's own
// error texts pass; the header's name is assumed from it. No name of its
// functions or of the argument type is recovered (the Definitive Edition knows
// the type as TYPE_10336d234); the names are ours.

#pragma once

#include <stddef.h>

class String;

// One argument of a formatted text: the value in its own width at +0 and a
// code for its type at +8. The codes are the kinds of value the formatter
// knows; its tables of the conversions each kind allows have one entry for
// each of the 30.
//
// Each constructor stores the code and the value and leaves the rest of the
// eight bytes as they were. The constructors are not explicit: String's
// formatting constructors and Format take the arguments by value, so the
// caller makes an argument of each value where the text is formatted
// (engine/strings/strings.h).
struct FormatArgument {
    enum Type {
        Char,                   // 0
        Short,                  // 1
        Int,                    // 2
        Long,                   // 3
        LongLong,               // 4
        UnsignedChar,           // 5
        UnsignedShort,          // 6
        UnsignedInt,            // 7
        UnsignedLong,           // 8
        UnsignedLongLong,       // 9
        Float,                  // 10
        Double,                 // 11
        Bool,                   // 12
        WideChar,               // 13
        StringType,             // 14, a String, by its address
        Text,                   // 15, a const char *
        // 16 and 17 are two other kinds of narrow text, 18 a wide one
        // (const wchar_t *), 19 to 29 kinds of pointer; nothing makes them
        // yet.
        Text16,                 // 16
        Text17,                 // 17
        WideText,               // 18
        Pointer19,              // 19 to 29, kinds of pointer
        Pointer20,
        Pointer21,
        Pointer22,
        Pointer23,
        Pointer24,
        Pointer25,
        Pointer26,
        Pointer27,
        Pointer28,
        Pointer29,
    };

    FormatArgument(char value)
    {
        type = Char;
        charValue = value;
    }
    FormatArgument(short value)
    {
        type = Short;
        shortValue = value;
    }
    FormatArgument(int value)
    {
        type = Int;
        intValue = value;
    }
    FormatArgument(long value)
    {
        type = Long;
        longValue = value;
    }
    FormatArgument(long long value)
    {
        type = LongLong;
        longLongValue = value;
    }
    FormatArgument(unsigned char value)
    {
        type = UnsignedChar;
        unsignedCharValue = value;
    }
    FormatArgument(unsigned short value)
    {
        type = UnsignedShort;
        unsignedShortValue = value;
    }
    FormatArgument(unsigned int value)
    {
        type = UnsignedInt;
        unsignedIntValue = value;
    }
    FormatArgument(unsigned long value)
    {
        type = UnsignedLong;
        unsignedLongValue = value;
    }
    FormatArgument(unsigned long long value)
    {
        type = UnsignedLongLong;
        unsignedLongLongValue = value;
    }
    FormatArgument(float value)
    {
        type = Float;
        floatValue = value;
    }
    FormatArgument(double value)
    {
        type = Double;
        doubleValue = value;
    }
    FormatArgument(bool value)
    {
        type = Bool;
        boolValue = value;
    }
    FormatArgument(wchar_t value)
    {
        type = WideChar;
        wideCharValue = value;
    }
    FormatArgument(const String &value)
    {
        type = StringType;
        stringValue = &value;
    }
    FormatArgument(const char *value)
    {
        type = Text;
        textValue = value;
    }

    // What the formatter asks of an argument (strformat.cpp).
    bool isTrue() const;                            // 0x42d660
    char toChar() const;                            // 0x42d680
    const void *value() const;                      // 0x42d6b0
    unsigned int size() const;                      // 0x42d700
    const char *text() const;                       // 0x42df50
    unsigned int textLength() const;                // 0x42df70
    unsigned int magnitude() const;                 // 0x42dfa0
    unsigned long long magnitude64() const;         // 0x42e010
    wchar_t toWideChar() const;                     // 0x42e080
    bool is64Bits() const;                          // 0x42e3e0
    bool isNegative() const;                        // 0x42e3f0
    bool isNumber() const;                          // 0x42e480
    bool isSigned() const;                          // 0x42e490
    bool isText() const;                            // 0x42e4a0
    bool isUnsigned() const;                        // 0x42e4c0
    bool isWideChar() const;                        // 0x42e4d0
    bool isWideText() const;                        // 0x42e4e0
    bool isZero() const;                            // 0x42e4f0

    union {
        unsigned long long rawValue;     // +0x0, the value as eight bytes
        char charValue;
        short shortValue;
        int intValue;
        long longValue;
        long long longLongValue;
        unsigned char unsignedCharValue;
        unsigned short unsignedShortValue;
        unsigned int unsignedIntValue;
        unsigned long unsignedLongValue;
        unsigned long long unsignedLongLongValue;
        float floatValue;
        double doubleValue;
        bool boolValue;
        wchar_t wideCharValue;
        const String *stringValue;
        const char *textValue;
        const wchar_t *wideTextValue;
    };
    Type type;                          // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(FormatArgument) == 0x10, "");
#endif

// Formats `format` with `count` arguments into a buffer it asks `allocate`
// for (called with `context`, the length of the text and where the buffer
// goes), and ends the text with a 0. `*length` is the length written, 0 when
// it failed. String::Format makes its text with it.
bool FormatWithAllocator(const char *format, unsigned int count, FormatArgument **arguments, unsigned int *length,
                         bool (*allocate)(void *context, unsigned int length, char **buffer), void *context); // 0x42fd20

// Formats `format` with `count` arguments into `buffer`, which holds `size`
// characters, and ends the text with a 0. Returns the length written: 0 when
// the format is bad or the text does not fit.
unsigned int FormatToBuffer(char *buffer, unsigned int size, const char *format, unsigned int count,
                            FormatArgument **arguments);                                    // 0x42fc10

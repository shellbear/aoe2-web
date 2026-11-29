// String: the engine's string. A pointer to the text, its length and the size
// of its buffer; a string without a buffer points at a shared empty text.
//
// Original path: not known. The Definitive Edition's has
// Engine/Strings/strings.cpp; HD keeps no path for the file. The class name
// is from RTTI (std::vector<String>, std::_Func_impl<..., String const &>).
// m_Data and m_Length, cString(), Length(), Read, Write and the names of the
// other serialising functions are the Definitive Edition's, recovered there
// from the texts of checked calls ("pS->Read(m_Data, sLen)",
// "theText.cString()"); this build has the same texts for the serialising
// functions ("m_Data", "&theLen", "requiredBufSize"). Every other name is
// ours.
//
// The translation unit runs from 0x431d60 to 0x437590. The compiler emits the
// functions of a translation unit in the order of their decorated names, and
// the linker keeps that order, so the file's functions lie in alphabetical
// order of their symbols: first the instances of templates (`??$`), then the
// constructors, destructors and operators (`??0` to `??_G`), then the
// functions with an upper-case name, then those with a lower-case one, then
// the C functions (`_`). The Definitive Edition's names fit it exactly:
// SerializeStream::Read, String::Read, ReadIntSizeIncludesNullTerminator,
// ReadShortLengthIncludesNullTerminator, ReadShortLengthNoNullTerminator, ...,
// then readFixedBufferSize, validateBufferSize, writeFixedBufferSize. The
// file in front of it (engine/strings/stringlist.cpp, 0x42fe80 to 0x431d60)
// ends with _Get_deleter (0x431a20) and the helpers of std::vector<String>
// (to 0x431d20); the file behind it starts with a date
// and time class at 0x4375a0 (`operator<`, then "%d-%d-%d %d:%d:%d").
//
// In the unit but not of String: the instances of templates at its start
// (0x431d60 to 0x4324b0: Min<unsigned int>, TFile::Read<char>, ReadArray,
// SRead, SWrite and WriteArray for char, short and int), the copy of
// Result's inline constructor from a place the compiler kept out of line
// (0x4327c0) and Stream::Skip (0x435690) are written in strings.cpp. Not
// written:
//   0x432640, 0x432840     std::vector<char>::_Resize and ~vector (library)
//   0x4328c0, 0x432920     the destructors of RefCounted and Stream
//                          (counted as library: only library code calls them)
//   0x433080 to 0x433110   the deleting destructors of RefCounted,
//                          SerializeStream and Stream (the compiler's).
//                          A SerializeStream constructed in a function
//                          emits the three in this order; no
//                          function of the unit constructs one, so the
//                          original's was dropped by the linker (never
//                          called) and nothing here can claim them
//   0x436a60 to 0x436bf0   std::string::append(count, c) and
//                          std::allocator<char>::deallocate (0x436a60 is a
//                          `return this` the linker folded many functions
//                          to, written in game/baseworld.cpp)
//   0x437000               RefCounted's slot 0, which deletes the object
//                          (written in engine/core/refcounted.cpp)
//   0x437590               __local_stdio_scanf_options, of the C runtime's
//                          headers (sscanf; library)
//
// Every function of String in the unit is written in strings.cpp.

#pragma once

#include <stddef.h>
#include <string.h>

#include <type_traits>
#include <utility>

#include "engine/core/strformat.h"
#include "engine/result.h"

class FilePath;
class Stream;

// The empty text every String without a buffer points at (0xad0380). Nothing
// refers to the 4 KB that follow it, up to the next global the code uses.
extern char g_emptyText[1];

// Helpers the engine's files share, whose header is not known; until that
// file is reconstructed this one defines them.
//
// Whether a text is null or empty. (The Definitive Edition has it out of line
// at 0x102db1ab0.)
inline bool isNullOrEmpty(const char *text)
{
    if (text == NULL)
        return true;
    return text[0] == 0;
}

// A copy of `count` bytes, and a fill. Both are inline, and the compiler's
// limits on inlining decide the rest: it inlines the copy at most of its uses
// in this file and calls its out-of-line copy at five (Replace, ResizeBuffer
// twice, SetLength, Trim, as here), and it calls the fill everywhere. Their
// out-of-line copies, 0x42ca30 and 0x42abe0, are the same bytes as the ones
// compiled here; each lies in the first file that needed it, in front of
// this one. The loop runs while `i != count`: where the count is known not to
// be 0 the compiler then drops its test in front of the loop, as the
// executable does in Assign and operator=(const char *), but not in
// operator=(const String &) and the operator+ (0x432970, 0x432be0 to
// 0x432de0), which keep it: what makes the difference there is not known.
inline void copyBytes(char *destination, const char *source, unsigned int count)
{
    for (unsigned int i = 0; i != count; ++i)
        destination[i] = source[i];
}

inline void fillBytes(char *destination, char value, unsigned int count)
{
    for (unsigned int i = 0; i != count; ++i)
        destination[i] = value;
}

// The smaller of two values, by value: called, not inlined (0x431d60, the
// instance for unsigned int, is the first function of this file).
template <typename T>
T Min(const T &first, const T &second)
{
    return first < second ? first : second;
}

// The larger of two values, by value: called, not inlined (0x456810 is the
// instance for int, which DlcPackage::GetSubscriptionState also calls for
// SteamApp::SubscriptionState).
template <typename T>
T Max(const T &first, const T &second)
{
    return first > second ? first : second;
}

class String {
public:
    // The constructors and the destructor are inlined at every use: the three
    // stores, then a call. (/sdl zeroes the object first: that is the
    // compiler.)
    String() : m_Data(g_emptyText), m_Length(0), m_Capacity(0) {}
    String(const String &other) : m_Data(g_emptyText), m_Length(0), m_Capacity(0) { *this = other; }
    // Takes the other string's buffer and leaves it empty (0x4353e3 returns a
    // local with it).
    String(String &&other) : m_Data(other.m_Data), m_Length(other.m_Length), m_Capacity(other.m_Capacity)
    {
        other.m_Data = g_emptyText;
        other.m_Length = 0;
        other.m_Capacity = 0;
    }
    String(const char *text) : m_Data(g_emptyText), m_Length(0), m_Capacity(0) { Assign(text); }
    // A formatted text: `count` arguments, each given by its address.
    String(const char *format, unsigned int count, FormatArgument **arguments)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        Format(format, count, arguments);
    }
    // A formatted text of one to fourteen arguments. Each argument is passed
    // by value: the caller makes a FormatArgument of each value (strformat.h),
    // and the list of their addresses is made here. Pass the values
    // themselves, not FormatArgument(value): the implicit conversion builds
    // each argument in its parameter's place, as the executable does, where an
    // explicit temporary is built and then copied (the commands'
    // describe functions exact once they pass the values).
    String(const char *format, FormatArgument a0)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0};
        Format(format, 1, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1};
        Format(format, 2, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2};
        Format(format, 3, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3};
        Format(format, 4, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4};
        Format(format, 5, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5};
        Format(format, 6, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6};
        Format(format, 7, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7};
        Format(format, 8, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8};
        Format(format, 9, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9};
        Format(format, 10, arguments);
    }
    // Eleven (Guid::toString).
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9, FormatArgument a10)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9, &a10};
        Format(format, 11, arguments);
    }
    // Thirteen and fourteen (the AI orders' describe functions, tcommand's
    // and command.cpp's).
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9, FormatArgument a10, FormatArgument a11, FormatArgument a12)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9, &a10, &a11, &a12};
        Format(format, 13, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9, FormatArgument a10, FormatArgument a11, FormatArgument a12, FormatArgument a13)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9, &a10, &a11, &a12, &a13};
        Format(format, 14, arguments);
    }
    // Fifteen and seventeen (the random map script's dump of its lands and
    // objects, 0x5fc410).
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9, FormatArgument a10, FormatArgument a11, FormatArgument a12, FormatArgument a13, FormatArgument a14)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9, &a10, &a11, &a12, &a13, &a14};
        Format(format, 15, arguments);
    }
    String(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9, FormatArgument a10, FormatArgument a11, FormatArgument a12, FormatArgument a13, FormatArgument a14, FormatArgument a15, FormatArgument a16)
        : m_Data(g_emptyText), m_Length(0), m_Capacity(0)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9, &a10, &a11, &a12, &a13, &a14, &a15, &a16};
        Format(format, 17, arguments);
    }
    ~String() { Free(); }

    // Exchanges the buffers with the other string, which destroys this one's:
    // the three std::swap are inlined wherever a String is assigned a
    // temporary (0x433a40, 0x435970).
    String &operator=(String &&other)
    {
        std::swap(m_Capacity, other.m_Capacity);
        std::swap(m_Data, other.m_Data);
        std::swap(m_Length, other.m_Length);
        return *this;
    }

    const char *cString() const { return m_Data; }

    // The character at an index. Out of range the const ones give the empty
    // text's 0, the others a character of their own (s_outOfRange).
    const char &operator[](int index) const { return index >= (int)m_Length ? g_emptyText[0] : m_Data[index]; }
    const char &operator[](unsigned int index) const { return index >= m_Length ? g_emptyText[0] : m_Data[index]; }
    char &operator[](int index) { return index >= (int)m_Length ? s_outOfRange : m_Data[index]; }
    char &operator[](unsigned int index) { return index >= m_Length ? s_outOfRange : m_Data[index]; }
    static char s_outOfRange;   // 0xaac990

    // Equal to a text without regard to case; an empty string equals a null
    // or empty text (0x431190, kept out of line).
    bool EqualsNoCase(const char *text) const
    {
        bool empty = isNullOrEmpty(text);
        unsigned int length = m_Length;
        if (length == 0) {
            if (empty)
                return true;
        }
        else if (!empty) {
            if (strlen(text) == length)
                return _strnicoll(m_Data, text, length) == 0;
        }
        return false;
    }
    unsigned int Length() const { return m_Length; }

    String &operator=(const String &other);                            // 0x432970
    // A null or empty text leaves the string empty.
    String &operator=(const char *text);                               // 0x4329d0
    bool operator==(const String &other) const;                        // 0x432a40
    // A null text equals an empty string.
    bool operator==(const char *text) const;                           // 0x432ab0
    bool operator!=(const String &other) const;                        // 0x432b50
    bool operator!=(const char *text) const;                           // 0x432bc0
    String operator+(const String &other) const;                       // 0x432cf0
    String operator+(const char *text) const;                          // 0x432de0
    // The order of the bytes; a shorter text is less than a longer one that
    // starts with it.
    bool operator<(const String &other) const;                         // 0x432ef0
    String &operator+=(const String &other);                           // 0x432fa0
    // A character 0 appends nothing.
    String &operator+=(char c);                                        // 0x432ff0
    String &operator+=(const char *text);                              // 0x433020

    // Removes the first `count` characters; all of them empties the string.
    void ChopLeft(unsigned int count);                                 // 0x433170
    // A buffer for `size` bytes, of BufferSize(size); null for 0.
    static char *Allocate(unsigned int size);                          // 0x4331c0
    // Gives m_Data a new buffer for `size` bytes, unless that is 0. The old
    // buffer is not freed and the text not copied: callers free first.
    void AllocateBuffer(unsigned int size);                            // 0x4331e0
    // Makes the string a copy of a text; a null text leaves it empty.
    void Assign(const char *text);                                     // 0x433210
    void Assign(const char *text, unsigned int length);                // 0x433270
    // Empties the string: frees the buffer or, with `keepBuffer`, only ends
    // the text at its start. A string without a buffer is left as it is.
    void Clear(bool keepBuffer);                                       // 0x4332c0
    // Replaces the characters a file name must not hold: '"' by '\'',
    // * / : ? | by '-', < and > by ( and ). True when it changed one.
    bool ConvertToFileName();                                          // 0x4332f0
    // A to Z to lower case, and a to z to upper case, in place.
    String &ConvertToLower();                                          // 0x4333b0
    String &ConvertToUpper();                                          // 0x4333e0
    // Whether the string ends with another, without regard to case; and
    // whether its last character is `c`.
    bool EndsWith(const String &end) const;                            // 0x433410
    bool EndsWith(char c) const;                                       // 0x4334b0
    // Appends `end` unless the string ends with it.
    void EnsureEndsWith(const String &end);                            // 0x4334e0
    // Equal without regard to case (_strnicoll 0x8e0802, which every caseless
    // String compare of the executable calls; not _strnicmp 0x8f0184).
    bool EqualsNoCase(const String &other) const;                      // 0x433510

    // Searches. Each returns the position, or -1 when there is none.
    int Find(const String &text, unsigned int start) const;            // 0x433580
    int Find(const char *text, unsigned int start) const;              // 0x4335c0
    int Find(const char *text, unsigned int start, unsigned int length) const; // 0x433610
    int FindChar(char c) const;                                        // 0x4336b0
    // The first character above ' '.
    int FindFirstNonSpace() const;                                     // 0x4336e0
    int FindNoCase(const String &text, unsigned int start) const;      // 0x433700
    int FindNoCase(const char *text, unsigned int start) const;        // 0x433740
    int FindNoCase(const char *text, unsigned int start, unsigned int length) const; // 0x433790
    // The last `c`, and the last character above ' '.
    int FindReverse(char c) const;                                     // 0x433800
    int FindReverseNonSpace() const;                                   // 0x433830
    // From `start` on: `c`, a character above ' ', one that is not.
    int FindChar(char c, unsigned int start) const;                    // 0x433860
    int FindNonSpace(unsigned int start) const;                        // 0x433890
    int FindSpace(unsigned int start) const;                           // 0x4338c0
    // Where a number starts from `start` on, or null: at a digit, or at a
    // sign in front of one; with `allowDecimal`, also at a sign in front of
    // a point and a digit, and at such a point.
    const char *FindNumber(bool allowDecimal, unsigned int start) const; // 0x4338f0

    // Frees the buffer and points m_Data at the empty text again.
    void Free();                                                       // 0x4339a0
    // The size of the buffer for `size` bytes: 32 below 16, else the next
    // power of two.
    static unsigned int BufferSize(unsigned int size);                 // 0x4339d0
    // 5381, times 33 and xor every character (djb2).
    unsigned int Hash() const;                                         // 0x433a10
    // The next word from `start` on, or the text between two '"', into
    // `token`. Returns where to go on, -1 when there is no word left.
    int NextToken(String &token, unsigned int start) const;            // 0x433a40
    // The first `count` characters.
    String Left(unsigned int count) const;                             // 0x433c20
    // A copy in lower case.
    String LowerCase() const;                                          // 0x433cc0
    // Puts `start` in front of the string (formatted as "%s%s").
    void Prepend(const String &start);                                 // 0x433d90
    // Makes the string a formatted text. Without arguments the format itself
    // is the text; a format the formatter rejects leaves it empty.
    void Format(const char *format, unsigned int count, FormatArgument **arguments); // 0x433ec0
    // Format with the arguments given one by one, as the constructors above
    // take them; without arguments the list is null.
    void Format(const char *format) { Format(format, 0, NULL); }
    void Format(const char *format, FormatArgument a0)
    {
        FormatArgument *arguments[] = {&a0};
        Format(format, 1, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1)
    {
        FormatArgument *arguments[] = {&a0, &a1};
        Format(format, 2, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2};
        Format(format, 3, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3};
        Format(format, 4, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4};
        Format(format, 5, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5};
        Format(format, 6, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6};
        Format(format, 7, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7};
        Format(format, 8, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8};
        Format(format, 9, arguments);
    }
    void Format(const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5, FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9)
    {
        FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9};
        Format(format, 10, arguments);
    }

    // Reading and writing. Read and Write keep a signature (0x0a60) in the
    // upper half of a 32-bit length; the others differ in how the length is
    // stored. Not reconstructed yet but Read.
    Result Read(Stream *pS);                                           // 0x4340d0
    Result ReadIntLengthNoNullTerminator(Stream *pS);                  // 0x4342f0
    Result ReadIntSizeIncludesNullTerminator(Stream *pS);              // 0x4345a0
    Result ReadShortLengthIncludesNullTerminator(Stream *pS);          // 0x4348e0
    Result ReadShortLengthNoNullTerminator(Stream *pS);                // 0x434ba0

    // Replaces every `find` and returns how many there were.
    int ReplaceAll(const char *find, const char *replace, bool caseSensitive); // 0x434e60
    // Replace the first `find` from `start` on and return its position, or
    // -1; the first compares bytes, the third ignores case, the second is
    // what all three call.
    int Replace(const char *find, const char *replace, unsigned int start); // 0x434ef0
    int Replace(const char *find, unsigned int findLength, const char *replace, unsigned int replaceLength,
                unsigned int start, bool caseSensitive);               // 0x434f60
    int ReplaceNoCase(const char *find, const char *replace, unsigned int start); // 0x4350b0
    // Gives the buffer the size that holds `size` bytes. A smaller buffer
    // cuts the text; without `exact` the old buffer is kept and only the
    // text is cut.
    void ResizeBuffer(unsigned int size, bool exact);                  // 0x435120
    // The last `count` characters.
    String Right(unsigned int count) const;                            // 0x435210
    // What follows the place where the characters of `text` have all been
    // met in their order; the whole string for an empty text, an empty one
    // when the text is not shorter than the string.
    String RightAfter(const char *text) const;                         // 0x4352b0
    // sscanf on the text.
    int Scanf(const char *format, ...) const;                          // 0x435410
    void SetBufferSize(unsigned int size);                             // 0x435440
    // Gives the text the length `length`: cuts it, or fills the new part with
    // `fill`. A length of 0 frees the buffer.
    void SetLength(unsigned int length, char fill);                    // 0x435460
    // The parts before and after the first `separator`, without the spaces
    // around them when `trim` is set. False when there is none.
    bool Split(char separator, String &left, String &right, bool trim) const; // 0x435970
    // Whether the string starts with another, without regard to case.
    bool StartsWith(const String &start) const;                        // 0x435b40
    // `count` characters from `start` on, or the rest for a count of 0.
    String SubString(unsigned int start, unsigned int count) const;    // 0x435be0
    // The number the text holds (atof, atoi, strtoull), or `defaultValue`.
    float ToFloat(float defaultValue) const;                           // 0x435ca0
    int ToInt(int defaultValue) const;                                 // 0x435ce0
    unsigned long long ToUInt64(unsigned long long defaultValue) const; // 0x435d10
    // Removes the last `count` characters; all of them empties the string.
    void ChopRight(unsigned int count);                                // 0x435d40
    // Removes the characters up to ' ' at both ends, and at the start.
    void Trim();                                                       // 0x435d70
    void TrimLeft();                                                   // 0x435dd0
    // Removes the first `count` characters of a string that is not empty,
    // without checking that it has that many.
    void RemoveFirst(unsigned int count);                              // 0x435e70
    // A copy without the characters up to ' ' at both ends.
    String Trimmed() const;                                            // 0x435ec0

    Result Write(Stream *pS) const;                                    // 0x4360e0
    Result WriteIntLengthNoNullTerminator(Stream *pS) const;           // 0x4362d0
    Result WriteIntSizeIncludesNullTerminator(Stream *pS) const;       // 0x4364b0
    Result WriteShortLengthIncludesNullTerminator(Stream *pS) const;   // 0x436690
    Result WriteShortLengthNoNullTerminator(Stream *pS) const;         // 0x436880

    // A number as text: "0.0", "FLT_MAX", or "%.1f" for a whole number and
    // "%.10f" for the others.
    static String fromFloat(float value);                              // 0x436c30
    // Makes the string the text of a file, repaired into UTF-8 when it is
    // not (engine/filesystem/utf8repair.h).
    Result loadFile(const FilePath &path);                             // 0x436d30
    // Reads a text kept in a buffer of a fixed size (its 0 included),
    // repaired into UTF-8 when it is not (engine/filesystem/utf8repair.h).
    // The flag is not read.
    Result readFixedBufferSize(unsigned int bufferSizeIncludingNullTerminator, Stream *pStream,
                               bool unused);                           // 0x437010
    // Fails for a size above 0x2800. Does not use the string.
    Result validateBufferSize(unsigned int requiredBufSize) const;     // 0x437240
    Result writeFixedBufferSize(unsigned int bufferSizeIncludingNullTerminator, Stream *pStream) const; // 0x437310

    char *m_Data;            // +0x0, g_emptyText when there is no buffer
    unsigned int m_Length;   // +0x4
    unsigned int m_Capacity; // +0x8, the size of the buffer; 0 while m_Data is g_emptyText
};

// A text and a string appended to it (not a member: the text comes first).
String operator+(const char *text, const String &string);              // 0x432be0

// Reads a value from a stream, its bytes as they are; a failure of the stream
// is returned. The place and the text of the call (the Definitive Edition's
// "&theLen") name the read in the failure in another build, not in this one.
// A function template outside a class, defined in
// engine/serialize/streamserializer.h (with its overloads for counted
// pointers and vectors): its instances for char, short and int lie in
// strings.cpp's span (from 0x431f90), the first file to use them. A class
// is read by its reader instead (the second template).
template <class T>
typename std::enable_if<!std::is_class<T>::value, Result>::type
SRead(const char *file, int line, const char *expression, Stream *stream, T *value);
template <class T>
typename std::enable_if<std::is_class<T>::value, Result>::type
SRead(const char *file, int line, const char *expression, Stream *stream, T *value);
// The writes that answer them (SWrite, the Definitive Edition's name): a
// value's bytes from a copy, and an array's elements one by one (char's and
// int's instances in strings.cpp's span: 0x432230, 0x4323d0, 0x4324b0).
template <class T>
typename std::enable_if<!std::is_class<T>::value, Result>::type
SWrite(const char *file, int line, const char *expression, Stream *stream, const T *value);
template <class T>
typename std::enable_if<std::is_class<T>::value, Result>::type
SWrite(const char *file, int line, const char *expression, Stream *stream, const T *value);
template <class T>
Result WriteArray(const char *file, int line, const char *expression, Stream *stream, const T *pElements,
                  unsigned int count);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(String, m_Data) == 0x0, "");
static_assert(offsetof(String, m_Length) == 0x4, "");
static_assert(offsetof(String, m_Capacity) == 0x8, "");
static_assert(sizeof(String) == 0xc, "");
#endif

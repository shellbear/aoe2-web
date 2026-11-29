// strings.cpp: see strings.h.

#include "engine/strings/strings.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

#include "Decomp/Placeholders.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/utf8repair.h"
#include "engine/serialize/serializestream.h"
#include "engine/serialize/streamserializer.h"
#include "engine/strings/formatargument.h"
#include "keptoutofline.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// Not reconstructed yet.

// Defined by this file.

char g_emptyText[1];

// What an index out of range gives a String that can be changed (0xaac990):
// a space at the start, as the executable's data has it (checked by
// datascan2.py), so a read past the end, such as the
// test for a trailing backslash at 0x4385a4, sees ' '.
char String::s_outOfRange = ' ';

// 0x430a20
// Result's constructor of a failure with a message (inline in
// engine/result.h), the copy the compiler kept out of line. It lies in
// stringlist.cpp's span, whose compile here no longer calls it; this file's
// does.
KEPT_OUT_OF_LINE_CALLED(Result::Result);

// 0x430e60
// Result::Location's destructor (the compiler's: its text's), kept out of
// line for unwinding; the linker folded the other destructors of one
// std::string with it. In stringlist.cpp's span too.
KEPT_OUT_OF_LINE_CALLED(Result::Location::~Location);

// 0x431d60
// Min<unsigned int> (strings.h), the first function of the file.
template
unsigned int Min<unsigned int>(const unsigned int &first, const unsigned int &second);

// 0x431d80
// TFile's read of a number of characters (engine/filesystem.h); only
// StringList's loadFile calls it.
template
Result TFile::Read<char>(char *data, unsigned int count);

// 0x431de0
template
Result ReadArray<char>(const char *file, int line, const char *expression, Stream *stream, char *pElements,
                       unsigned int count);

// 0x431f90
template
Result SRead<char>(const char *file, int line, const char *expression, Stream *stream, char *value);

// 0x432070
// Same 0.97 (as SRead<int>): the executable makes the result before the read
// and copies the read's result into it; what the source was is not known.
template
Result SRead<short>(const char *file, int line, const char *expression, Stream *stream, short *value);

// 0x432150
template
Result SRead<int>(const char *file, int line, const char *expression, Stream *stream, int *value);

// 0x432230
template
Result SWrite<char>(const char *file, int line, const char *expression, Stream *stream, const char *value);

// 0x432310
// short's write: the executable writes the value in place, without the copy
// the template makes for char and int, and hands the stream's result on
// directly, so it is an explicit specialization here. Same 0.96: the
// executable sets the result's flag word before the call.
// TODO(decomp): not declared in strings.h: declared there, the callers in
// other files call it with other frame slots (BaseScenario::write 0x5471f0
// would drop to 0.815), so they instantiate the template's copy form,
// which writes the same two bytes. How the original told short apart is
// not known.
template <>
Result SWrite<short>(const char *file, int line, const char *expression, Stream *stream, const short *value)
{
    return PassOn(stream->Write(value, sizeof(short)));
}

// 0x4323d0
template
Result SWrite<int>(const char *file, int line, const char *expression, Stream *stream, const int *value);

// 0x4324b0
template
Result WriteArray<char>(const char *file, int line, const char *expression, Stream *stream,
                        const char *pElements, unsigned int count);

// 0x4327c0
// Result's constructor of a success made at a place (inline in
// engine/result.h): the copy this file calls.
KEPT_OUT_OF_LINE_CALLED(Result::Result);

// 0x432970
// The executable tests the length again in front of the copy, which the
// copy helper's loop (strings.h) leaves out where it copies `length`: the
// count read again from the other string (the same value: AllocateBuffer
// changes only this one) keeps the test, 0.976; the
// rest is one register move and a push's place (a loop of its own with `<`:
// 0.867).
String &String::operator=(const String &other)
{
    if (&other != this) {
        Free();
        unsigned int length = other.m_Length;
        if (length != 0) {
            AllocateBuffer(length + 1);
            copyBytes(m_Data, other.m_Data, other.m_Length);
            m_Data[length] = 0;
            m_Length = length;
        }
    }
    return *this;
}

// 0x4329d0
String &String::operator=(const char *text)
{
    Free();
    if (!isNullOrEmpty(text)) {
        unsigned int length = strlen(text);
        if (length != 0) {
            AllocateBuffer(length + 1);
            copyBytes(m_Data, text, length);
            m_Data[length] = 0;
            m_Length = length;
        }
    }
    return *this;
}

// 0x432a40
bool String::operator==(const String &other) const
{
    if (m_Length != other.m_Length)
        return false;
    if (m_Length == 0)
        return true;
    return memcmp(m_Data, other.m_Data, m_Length) == 0;
}

// 0x432ab0
bool String::operator==(const char *text) const
{
    bool empty = isNullOrEmpty(text);
    if (m_Length == 0 && empty)
        return true;
    if (m_Length == 0 || empty)
        return false;
    if (strlen(text) != m_Length)
        return false;
    return memcmp(m_Data, text, m_Length) == 0;
}

// 0x432b50
bool String::operator!=(const String &other) const
{
    if (m_Length != other.m_Length)
        return true;
    if (m_Length == 0)
        return false;
    return memcmp(m_Data, other.m_Data, m_Length) != 0;
}

// 0x432bc0
bool String::operator!=(const char *text) const
{
    return !(*this == text);
}

// 0x432be0
// The executable tests the text's length again in front of its copy (see
// copyBytes in strings.h): same 0.99.
String operator+(const char *text, const String &string)
{
    String result;
    unsigned int textLength = 0;
    if (text != NULL)
        textLength = strlen(text);
    if (textLength != 0) {
        unsigned int stringLength = string.m_Length;
        unsigned int length = stringLength + textLength;
        result.AllocateBuffer(length + 1);
        copyBytes(result.m_Data, text, textLength);
        copyBytes(result.m_Data + textLength, string.m_Data, stringLength);
        result.m_Length = length;
        result.m_Data[length] = 0;
    }
    else {
        result = string;
    }
    return result;
}

// 0x432cf0
// The executable keeps `this` on the stack and the total length in a
// register, the other way round from here: same 0.97.
String String::operator+(const String &other) const
{
    String result;
    unsigned int length = m_Length + other.m_Length;
    if (length != 0) {
        result.AllocateBuffer(length + 1);
        copyBytes(result.m_Data, m_Data, m_Length);
        copyBytes(result.m_Data + m_Length, other.m_Data, other.m_Length);
        result.m_Length = length;
        result.m_Data[length] = 0;
    }
    return result;
}

// 0x432de0
// As 0x432cf0, and the executable tests the text's length again in front
// of its copy (see copyBytes in strings.h): same 0.94.
String String::operator+(const char *text) const
{
    String result;
    unsigned int textLength = 0;
    if (text != NULL)
        textLength = strlen(text);
    if (textLength != 0) {
        result.AllocateBuffer(m_Length + 1 + textLength);
        copyBytes(result.m_Data, m_Data, m_Length);
        copyBytes(result.m_Data + m_Length, text, textLength);
        result.m_Length = m_Length + textLength;
        result.m_Data[m_Length + textLength] = 0;
    }
    else {
        result = *this;
    }
    return result;
}

// 0x432ef0
bool String::operator<(const String &other) const
{
    if (other.m_Length != 0) {
        if (m_Length == 0)
            return true;
        int order = memcmp(m_Data, other.m_Data, Min(m_Length, other.m_Length));
        if (order < 0 || (order == 0 && m_Length < other.m_Length))
            return true;
    }
    return false;
}

// 0x432fa0
String &String::operator+=(const String &other)
{
    if (other.m_Length != 0) {
        unsigned int length = m_Length;
        SetLength(length + other.m_Length, ' ');
        char *end = m_Data + length;
        copyBytes(end, other.m_Data, other.m_Length);
    }
    return *this;
}

// 0x432ff0
String &String::operator+=(char c)
{
    if (c != 0) {
        SetLength(m_Length + 1, ' ');
        m_Data[m_Length - 1] = c;
    }
    return *this;
}

// 0x433020
String &String::operator+=(const char *text)
{
    if (text != NULL) {
        unsigned int textLength = strlen(text);
        unsigned int length = m_Length;
        if (textLength != 0) {
            SetLength(m_Length + textLength, ' ');
            copyBytes(m_Data + length, text, textLength);
        }
    }
    return *this;
}

// 0x433170
void String::ChopLeft(unsigned int count)
{
    if (count < m_Length) {
        for (unsigned int i = 0; i < m_Length; ++i) {
            char *p = m_Data + i;
            *p = i + count < m_Length ? p[count] : 0;
        }
        m_Length -= count;
    }
    else {
        Clear(false);
    }
}

// 0x4331c0
char *String::Allocate(unsigned int size)
{
    if (size == 0)
        return NULL;
    return new char[BufferSize(size)];
}

// 0x4331e0
void String::AllocateBuffer(unsigned int size)
{
    if (size != 0) {
        unsigned int capacity = BufferSize(size);
        m_Data = new char[capacity];
        m_Capacity = capacity;
    }
}

// 0x433210
void String::Assign(const char *text)
{
    Free();
    if (text != NULL) {
        unsigned int length = strlen(text);
        if (length != 0) {
            AllocateBuffer(length + 1);
            copyBytes(m_Data, text, length);
            m_Data[length] = 0;
            m_Length = length;
        }
    }
}

// 0x433270
void String::Assign(const char *text, unsigned int length)
{
    Free();
    if (text != NULL && length != 0) {
        AllocateBuffer(length + 1);
        copyBytes(m_Data, text, length);
        m_Data[length] = 0;
        m_Length = length;
    }
}

// 0x4332c0
void String::Clear(bool keepBuffer)
{
    if (m_Capacity != 0) {
        if (keepBuffer) {
            m_Length = 0;
            m_Data[0] = 0;
        }
        else {
            Free();
        }
    }
}

// 0x4332f0
bool String::ConvertToFileName()
{
    bool changed = false;
    for (unsigned int i = 0; i < m_Length; ++i) {
        switch (m_Data[i]) {
        case '<':
            m_Data[i] = '(';
            changed = true;
            break;
        case '>':
            m_Data[i] = ')';
            changed = true;
            break;
        case '"':
            m_Data[i] = '\'';
            changed = true;
            break;
        case '*':
        case '/':
        case ':':
        case '?':
        case '|':
            m_Data[i] = '-';
            changed = true;
            break;
        }
    }
    return changed;
}

// 0x4333b0
String &String::ConvertToLower()
{
    if (m_Length != 0) {
        for (unsigned int i = 0; i < m_Length; ++i) {
            char c = m_Data[i];
            if (c >= 'A' && c <= 'Z')
                m_Data[i] = c + ('a' - 'A');
        }
    }
    return *this;
}

// 0x4333e0
String &String::ConvertToUpper()
{
    if (m_Length != 0) {
        for (unsigned int i = 0; i < m_Length; ++i) {
            char c = m_Data[i];
            if (c >= 'a' && c <= 'z')
                m_Data[i] = c - ('a' - 'A');
        }
    }
    return *this;
}

// 0x433410
bool String::EndsWith(const String &end) const
{
    if (m_Length == 0)
        return false;
    String tail = Right(end.m_Length);
    return tail.EqualsNoCase(end) != 0;
}

// 0x4334b0
bool String::EndsWith(char c) const
{
    return m_Length != 0 && m_Data[m_Length - 1] == c;
}

// 0x4334e0
void String::EnsureEndsWith(const String &end)
{
    if (!EndsWith(end))
        *this += end;
}

// 0x433510
bool String::EqualsNoCase(const String &other) const
{
    const char *text = other.m_Data;
    bool empty = isNullOrEmpty(text);
    if (m_Length == 0 && empty)
        return true;
    if (m_Length == 0 || empty)
        return false;
    if (strlen(text) != m_Length)
        return false;
    return _strnicoll(m_Data, text, m_Length) == 0;
}

// 0x433580
int String::Find(const String &text, unsigned int start) const
{
    if (m_Length == 0 || text.m_Length == 0 || text.m_Length > m_Length || start > m_Length - text.m_Length)
        return -1;
    return Find(text.m_Data, start, text.m_Length);
}

// 0x4335c0
int String::Find(const char *text, unsigned int start) const
{
    if (m_Length == 0 || text == NULL || text[0] == 0)
        return -1;
    unsigned int length = strlen(text);
    if (length > m_Length || start > m_Length - length)
        return -1;
    return Find(text, start, length);
}

// 0x433610
int String::Find(const char *text, unsigned int start, unsigned int length) const
{
    if (m_Length != 0 && text != NULL && length != 0 && length <= m_Length && start <= m_Length - length) {
        for (; start <= m_Length - length; ++start) {
            if (memcmp(m_Data + start, text, length) == 0)
                return start;
        }
    }
    return -1;
}

// 0x4336b0
int String::FindChar(char c) const
{
    if (m_Length != 0) {
        for (unsigned int i = 0; i < m_Length; ++i) {
            if (m_Data[i] == c)
                return i;
        }
    }
    return -1;
}

// 0x4336e0
int String::FindFirstNonSpace() const
{
    if (m_Length != 0) {
        for (unsigned int i = 0; i < m_Length; ++i) {
            if ((unsigned char)m_Data[i] > ' ')
                return i;
        }
    }
    return -1;
}

// 0x433700
int String::FindNoCase(const String &text, unsigned int start) const
{
    if (m_Length == 0 || text.m_Length == 0 || text.m_Length > m_Length || start > m_Length - text.m_Length)
        return -1;
    return FindNoCase(text.m_Data, start, text.m_Length);
}

// 0x433740
int String::FindNoCase(const char *text, unsigned int start) const
{
    if (m_Length == 0 || text == NULL || text[0] == 0)
        return -1;
    unsigned int length = strlen(text);
    if (length > m_Length || start > m_Length - length)
        return -1;
    return FindNoCase(text, start, length);
}

// 0x433790
int String::FindNoCase(const char *text, unsigned int start, unsigned int length) const
{
    if (m_Length != 0 && text != NULL && length != 0 && length <= m_Length && start <= m_Length - length) {
        for (; start <= m_Length - length; ++start) {
            if (_strnicoll(m_Data + start, text, length) == 0)
                return start;
        }
    }
    return -1;
}

// 0x433800
int String::FindReverse(char c) const
{
    for (unsigned int i = m_Length; i != 0; --i) {
        if (m_Data[i - 1] == c)
            return i - 1;
    }
    return -1;
}

// 0x433830
int String::FindReverseNonSpace() const
{
    for (unsigned int i = m_Length; i != 0; --i) {
        if ((unsigned char)m_Data[i - 1] > ' ')
            return i - 1;
    }
    return -1;
}

// 0x433860
int String::FindChar(char c, unsigned int start) const
{
    if (m_Length != 0 && start < m_Length) {
        for (; start < m_Length; ++start) {
            if (m_Data[start] == c)
                return start;
        }
    }
    return -1;
}

// 0x433890
int String::FindNonSpace(unsigned int start) const
{
    if (m_Length != 0 && start < m_Length) {
        for (; start < m_Length; ++start) {
            if ((unsigned char)m_Data[start] > ' ')
                return start;
        }
    }
    return -1;
}

// 0x4338c0
int String::FindSpace(unsigned int start) const
{
    if (m_Length != 0 && start < m_Length) {
        for (; start < m_Length; ++start) {
            if ((unsigned char)m_Data[start] <= ' ')
                return start;
        }
    }
    return -1;
}

// 0x4338f0
const char *String::FindNumber(bool allowDecimal, unsigned int start) const
{
    if (m_Length == 0 || start >= m_Length)
        return NULL;
    for (; start < m_Length; ++start) {
        unsigned char c = m_Data[start];
        if (c <= ' ')
            continue;
        char next = start + 1 < m_Length ? m_Data[start + 1] : 0;
        if ((char)c >= '0' && (char)c <= '9')
            return m_Data + start;
        if (c == '+' || c == '-') {
            if (next >= '0' && next <= '9')
                return m_Data + start;
            if (next != '.' || !allowDecimal || start + 2 == m_Length)
                return NULL;
            char after = m_Data[start + 2];
            if (!(after >= '0' && after <= '9'))
                return NULL;
            return m_Data + start;
        }
        if (c == '.' && allowDecimal) {
            if (!(next >= '0' && next <= '9'))
                return NULL;
            return m_Data + start;
        }
    }
    return NULL;
}

// 0x4339a0
void String::Free()
{
    if (m_Data != NULL) {
        if (m_Capacity > 0)
            delete[] m_Data;
        m_Data = g_emptyText;
        m_Capacity = 0;
        m_Length = 0;
    }
}

// 0x4339d0
unsigned int String::BufferSize(unsigned int size)
{
    if (size < 0x10)
        return 0x20;
    --size;
    size |= size >> 1;
    size |= size >> 2;
    size |= size >> 4;
    size |= size >> 8;
    size |= size >> 16;
    return size + 1;
}

// 0x433a10
unsigned int String::Hash() const
{
    unsigned int hash = 5381;
    const char *text = m_Data;
    if (text != NULL) {
        for (char c = *text; c != 0; c = *++text)
            hash = hash * 33 ^ c;
    }
    return hash;
}

// 0x433a40
int String::NextToken(String &token, unsigned int start) const
{
    int first = FindNonSpace(start);
    if (first != -1) {
        if (m_Data[first] == '"') {
            int last = Find("\"", first + 1);
            if (last != -1) {
                token = SubString(first + 1, last - first - 1);
                return last + 1;
            }
            token = SubString(first + 1, m_Length - first);
            return m_Length;
        }
        int last = FindSpace(first + 1);
        if (last != -1) {
            token = SubString(first, last - first);
            return last;
        }
        token = SubString(first, m_Length - first);
        return m_Length;
    }
    token.Clear(false);
    return -1;
}

// 0x433c20
String String::Left(unsigned int count) const
{
    String result;
    if (m_Length != 0 && count != 0) {
        if (count > m_Length)
            count = m_Length;
        result.Assign(m_Data, count);
    }
    return result;
}

// 0x433cc0
String String::LowerCase() const
{
    String result;
    if (m_Length != 0) {
        result.AllocateBuffer(m_Length + 1);
        result.m_Length = m_Length;
        // The terminator is copied as well.
        for (unsigned int i = 0; i <= m_Length; ++i) {
            char c = m_Data[i];
            result.m_Data[i] = c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
        }
    }
    return result;
}

// 0x433d90
void String::Prepend(const String &start)
{
    FormatArgument first(start);
    FormatArgument second(*this);
    FormatArgument *arguments[2] = {&first, &second};
    String result("%s%s", 2, arguments);
    *this = result;
}

// 0x433e60
// What the formatter calls for the buffer of the text: the string at
// `context` gets one that holds `length` characters.
static bool FormatAllocate(void *context, unsigned int length, char **buffer)
{
    String *string = static_cast<String *>(context);
    *buffer = NULL;
    if (string == NULL || length == 0)
        return false;
    if (string->m_Capacity > 0)
        string->Free();
    unsigned int capacity = String::BufferSize(length + 1);
    char *data = String::Allocate(capacity);
    data[length] = 0;
    string->m_Capacity = capacity;
    string->m_Data = data;
    string->m_Length = length;
    *buffer = data;
    return true;
}

// 0x433ec0
void String::Format(const char *format, unsigned int count, FormatArgument **arguments)
{
    if (m_Capacity > 0)
        Free();
    if (format != NULL && format[0] != 0) {
        unsigned int length = 0;
        if (count == 0 || arguments == NULL)
            *this = format;
        else if (!FormatWithAllocator(format, count, arguments, &length, FormatAllocate, this))
            Clear(false);
    }
}

// 0x433f60
Result SerializeStream::Read(void *data, unsigned int size)
{
    RESULT_CHECK(m_stream->Read(data, size));
    m_count += size;
    return Result("", 0);
}

// 0x4340d0
// The length is kept with the signature 0x0a60 in its upper half.
Result String::Read(Stream *pS)
{
    Clear(false);
    int theLen;
    RESULT_CHECK(SRead("", 0, "&theLen", pS, &theLen));
    if ((theLen & 0xffff0000) != 0x0a600000)
        return Result("", 0, "Error Loading String, signature bits not found");
    unsigned int length = theLen & 0xffff;
    if (length == 0)
        return Result("", 0);
    AllocateBuffer(length + 1);
    RESULT_CHECK(pS->Read(m_Data, length));
    m_Data[length] = 0;
    m_Length = length;
    return Result("", 0);
}

// 0x4342f0
// A 32-bit length, then the text without its 0.
// Exact with the success written `Result("", 0)`, which the executable
// expands (the default constructor would be called out of line).
Result String::ReadIntLengthNoNullTerminator(Stream *pS)
{
    Clear(false);
    unsigned int stringLength = 0;
    RESULT_CHECK(SRead("", 0, "&stringLength", pS, &stringLength));
    std::string s;
    s.resize(stringLength);
    RESULT_CHECK(ReadArray("", 0, "& s[ 0 ]", pS, &s[0], stringLength));
    RESULT_CHECK(RepairUtf8(s));
    *this = s.c_str();
    return Result("", 0);
}

// 0x4345a0
// A 32-bit size that counts the text's 0 (checked against the largest
// buffer), then the text and its 0; a size of 0 is an empty text.
// Exact with the empty text's success expanded, as in the executable
// (not called out of line).
Result String::ReadIntSizeIncludesNullTerminator(Stream *pS)
{
    Clear(false);
    unsigned int requiredBufSize = 0;
    RESULT_CHECK(SRead("", 0, "&requiredBufSize", pS, &requiredBufSize));
    RESULT_CHECK(validateBufferSize(requiredBufSize));
    if (requiredBufSize < 1)
        return Result("", 0);
    std::string s;
    s.resize(requiredBufSize - 1);
    RESULT_CHECK(ReadArray("", 0, "& s[ 0 ]", pS, &s[0], requiredBufSize));
    RESULT_CHECK(RepairUtf8(s));
    *this = s.c_str();
    return Result("", 0);
}

// 0x4348e0
// A 16-bit size that counts the text's 0, then the text and its 0 (read
// into the text's own 0 at its end).
Result String::ReadShortLengthIncludesNullTerminator(Stream *pS)
{
    Clear(false);
    short requiredBufSize = 0;
    RESULT_CHECK(SRead("", 0, "&requiredBufSize", pS, &requiredBufSize));
    if (requiredBufSize < 1)
        return Result("", 0, "Bad string length");
    std::string s;
    s.resize(requiredBufSize - 1);
    RESULT_CHECK(ReadArray("", 0, "& s[ 0 ]", pS, &s[0], requiredBufSize));
    RESULT_CHECK(RepairUtf8(s));
    *this = s.c_str();
    return Result("", 0);
}

// 0x434ba0
// A 16-bit length, then the text without its 0.
Result String::ReadShortLengthNoNullTerminator(Stream *pS)
{
    Clear(false);
    short length = 0;
    RESULT_CHECK(SRead("", 0, "&length", pS, &length));
    if (length < 0)
        return Result("", 0, "Bad string length");
    std::string s;
    s.resize(length);
    RESULT_CHECK(ReadArray("", 0, "& s[ 0 ]", pS, &s[0], s.size()));
    RESULT_CHECK(RepairUtf8(s));
    *this = s.c_str();
    return Result("", 0);
}

// 0x434e60
int String::ReplaceAll(const char *find, const char *replace, bool caseSensitive)
{
    if (m_Length == 0 || find == NULL || find[0] == 0)
        return 0;
    unsigned int findLength = strlen(find);
    unsigned int replaceLength = replace != NULL && replace[0] != 0 ? strlen(replace) : 0;
    unsigned int position = 0;
    int count = 0;
    while (position < m_Length) {
        int found = Replace(find, findLength, replace, replaceLength, position, caseSensitive);
        if (found == -1)
            break;
        position = found + replaceLength;
        ++count;
    }
    return count;
}

// 0x434ef0
int String::Replace(const char *find, const char *replace, unsigned int start)
{
    if (m_Length == 0 || find == NULL || find[0] == 0)
        return -1;
    unsigned int findLength = strlen(find);
    unsigned int replaceLength = replace != NULL && replace[0] != 0 ? strlen(replace) : 0;
    return Replace(find, findLength, replace, replaceLength, start, true);
}

// 0x434f60
int String::Replace(const char *find, unsigned int findLength, const char *replace, unsigned int replaceLength,
                    unsigned int start, bool caseSensitive)
{
    if (m_Length == 0 || find == NULL || find[0] == 0 || findLength == 0)
        return -1;
    int position = caseSensitive ? Find(find, start) : FindNoCase(find, start);
    if (position == -1)
        return -1;
    if (replaceLength < findLength) {
        unsigned int difference = findLength - replaceLength;
        if (position + findLength < m_Length) {
            for (unsigned int i = position + replaceLength; i + difference < m_Length; ++i)
                m_Data[i] = m_Data[i + difference];
        }
        m_Length -= difference;
    }
    else if (replaceLength > findLength) {
        unsigned int difference = replaceLength - findLength;
        ResizeBuffer(m_Length + difference + 1, false);
        if (position + findLength < m_Length) {
            for (unsigned int i = m_Length - 1 + difference; i > position + replaceLength - 1; --i)
                m_Data[i] = m_Data[i - difference];
        }
        m_Length += difference;
    }
    if (replaceLength != 0)
        copyBytes(m_Data + position, replace, replaceLength);
    m_Data[m_Length] = 0;
    return position;
}

// 0x4350b0
int String::ReplaceNoCase(const char *find, const char *replace, unsigned int start)
{
    if (m_Length == 0 || find == NULL || find[0] == 0)
        return -1;
    unsigned int findLength = strlen(find);
    unsigned int replaceLength = replace != NULL && replace[0] != 0 ? strlen(replace) : 0;
    return Replace(find, findLength, replace, replaceLength, start, false);
}

// 0x435120
void String::ResizeBuffer(unsigned int size, bool exact)
{
    unsigned int capacity = BufferSize(size);
    if (capacity == m_Capacity)
        return;
    if (capacity == 0) {
        Free();
        return;
    }
    if (capacity < m_Capacity) {
        unsigned int last = capacity - 1;
        unsigned int length = Min(m_Length, last);
        if (exact) {
            char *data = Allocate(capacity);
            copyBytes(data, m_Data, length);
            data[length] = 0;
            Free();
            m_Data = data;
            m_Capacity = capacity;
            m_Length = length;
        }
        else if (length != m_Length) {
            m_Data[length] = 0;
            m_Length = length;
        }
    }
    else {
        char *data = Allocate(capacity);
        unsigned int length = m_Length;
        if (length != 0)
            copyBytes(data, m_Data, length);
        data[m_Length] = 0;
        Free();
        m_Data = data;
        m_Length = length;
        m_Capacity = capacity;
    }
}

// 0x435210
String String::Right(unsigned int count) const
{
    String result;
    if (m_Length != 0 && count != 0) {
        if (count > m_Length)
            count = m_Length;
        result.Assign(m_Data + m_Length - count, count);
    }
    return result;
}

// 0x4352b0
String String::RightAfter(const char *text) const
{
    // Made before anything else, and returned by moving it out: the three
    // returns keep the compiler from building it in the caller's String.
    String result;
    unsigned int length = strlen(text);
    if (length >= m_Length)
        return String("");
    if (length == 0)
        return String(m_Data);
    unsigned int matched = 0;
    for (unsigned int i = 0; i < m_Length; ++i) {
        if (text[matched] == m_Data[i])
            ++matched;
        if (matched == length) {
            unsigned int rest = m_Length - i - 1;
            result.Assign(m_Data + m_Length - rest, rest);
            return result;
        }
    }
    return String("");
}

// 0x435410
int String::Scanf(const char *format, ...) const
{
    va_list arguments;
    va_start(arguments, format);
    int count = vsscanf(m_Data, format, arguments);
    va_end(arguments);
    return count;
}

// 0x435440
void String::SetBufferSize(unsigned int size)
{
    ResizeBuffer(size, true);
}

// 0x435460
void String::SetLength(unsigned int length, char fill)
{
    if (length == m_Length)
        return;
    if (length == 0) {
        Free();
        return;
    }
    if (length >= m_Length) {
        if (length < m_Capacity) {
            fillBytes(m_Data + m_Length, fill, length - m_Length);
        }
        else {
            unsigned int capacity = BufferSize(length + 1);
            char *data = Allocate(capacity);
            copyBytes(data, m_Data, m_Length);
            fillBytes(data + m_Length, fill, length - m_Length);
            data[length] = 0;
            Free();
            m_Capacity = capacity;
            m_Data = data;
            m_Length = length;
            return;
        }
    }
    m_Length = length;
    m_Data[length] = 0;
}

// 0x435520
Result SerializeStream::Skip(unsigned int size)
{
    RESULT_CHECK(m_stream->Skip(size));
    m_count += size;
    return Result("", 0);
}

// 0x435690
// Skipping by reading: whole pages of 0x1000 bytes into a buffer on the
// stack, then the rest.
Result Stream::Skip(unsigned int size)
{
    char buffer[0x1000];
    unsigned int pages = size >> 12;
    size &= 0xfff;
    for (unsigned int i = 0; i < pages; i++) {
        const Result checked = Read(buffer, 0x1000);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    {
        const Result checked = Read(buffer, size);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

// 0x435970
bool String::Split(char separator, String &left, String &right, bool trim) const
{
    left.Clear(false);
    right.Clear(false);
    if (m_Length == 0)
        return false;
    bool found = false;
    for (unsigned int i = 0; i < m_Length; ++i) {
        if (m_Data[i] == separator) {
            found = true;
            if (i == 0 && m_Length > 1)
                right = SubString(1, m_Length - 1);
            else if (i == m_Length - 1)
                left = SubString(0, i);
            else {
                left = SubString(0, i);
                right = SubString(i + 1, m_Length - i - 1);
            }
            break;
        }
    }
    if (trim) {
        left.Trim();
        right.Trim();
    }
    return found;
}

// 0x435b40
bool String::StartsWith(const String &start) const
{
    if (m_Length == 0)
        return false;
    String head = Left(start.m_Length);
    return head.EqualsNoCase(start) != 0;
}

// 0x435be0
String String::SubString(unsigned int start, unsigned int count) const
{
    String result;
    if (m_Length != 0 && start < m_Length) {
        if (count == 0)
            count = m_Length - start;
        result.Assign(m_Data + start, start + count > m_Length ? m_Length - start : count);
    }
    return result;
}

// 0x435ca0
float String::ToFloat(float defaultValue) const
{
    const char *number = FindNumber(true, 0);
    return number != NULL ? (float)atof(number) : defaultValue;
}

// 0x435ce0
int String::ToInt(int defaultValue) const
{
    const char *number = FindNumber(false, 0);
    if (number != NULL)
        return atoi(number);
    return defaultValue;
}

// 0x435d10
unsigned long long String::ToUInt64(unsigned long long defaultValue) const
{
    const char *number = FindNumber(false, 0);
    if (number == NULL)
        return defaultValue;
    return strtoull(number, NULL, 10);
}

// 0x435d40
void String::ChopRight(unsigned int count)
{
    if (m_Length > count) {
        m_Data[m_Length - count] = 0;
        m_Length -= count;
    }
    else if (m_Length != 0) {
        Clear(false);
    }
}

// 0x435d70
void String::Trim()
{
    if (m_Length == 0)
        return;
    int first = FindFirstNonSpace();
    if (first != -1) {
        int last = FindReverseNonSpace();
        unsigned int length = last - first + 1;
        if (length < m_Length) {
            copyBytes(m_Data, m_Data + first, length);
            m_Data[length] = 0;
            m_Length = length;
        }
    }
    else {
        Clear(false);
    }
}

// 0x435dd0
void String::TrimLeft()
{
    String result;
    int first = FindFirstNonSpace();
    if (first != -1)
        result.Assign(m_Data + first, m_Length - first);
    *this = result;
}

// 0x435e70
void String::RemoveFirst(unsigned int count)
{
    if (m_Length != 0) {
        for (unsigned int i = 0; i < m_Length - count; ++i)
            m_Data[i] = m_Data[i + count];
        m_Data[m_Length - count] = 0;
        m_Length -= count;
    }
}

// 0x435ec0
String String::Trimmed() const
{
    String result;
    int first = FindFirstNonSpace();
    if (first != -1) {
        int last = FindReverseNonSpace();
        result.Assign(m_Data + first, last - first + 1);
    }
    return result;
}

// 0x435f70
Result SerializeStream::Write(const void *data, unsigned int size)
{
    RESULT_CHECK(m_stream->Write(data, size));
    m_count += size;
    return Result("", 0);
}

// 0x4360e0
// The length with the signature 0x0a60 in its upper half, then the
// characters (none for an empty text).
Result String::Write(Stream *pS) const
{
    int theLen = (unsigned short)m_Length | 0x0a600000;
    RESULT_CHECK(SWrite("", 0, "theLen", pS, &theLen));
    if (m_Length != 0)
        RESULT_CHECK(WriteArray("", 0, "m_Data", pS, m_Data, m_Length));
    return Result("", 0);
}

// 0x4362d0
// The length as an int, then the characters without the end (none for an
// empty text: WriteArray writes no element). The
// characters' name is "pStr", as the executable passes it (strscan).
Result String::WriteIntLengthNoNullTerminator(Stream *pS) const
{
    int stringLength = m_Length;
    const char *pStr = m_Data;
    RESULT_CHECK(SWrite("", 0, "stringLength", pS, &stringLength));
    RESULT_CHECK(WriteArray("", 0, "pStr", pS, pStr, stringLength));
    return Result("", 0);
}

// 0x4364b0
// The size with the end as an int, then the characters and the end.
Result String::WriteIntSizeIncludesNullTerminator(Stream *pS) const
{
    int requiredBufSize = m_Length + 1;
    const char *pStr = m_Data;
    RESULT_CHECK(SWrite("", 0, "requiredBufSize", pS, &requiredBufSize));
    RESULT_CHECK(WriteArray("", 0, "pStr", pS, pStr, requiredBufSize));
    return Result("", 0);
}

// 0x436690
// The size with the end as a short, then the characters and the end.
Result String::WriteShortLengthIncludesNullTerminator(Stream *pS) const
{
    short requiredBufSize = static_cast<short>(m_Length + 1);
    const char *pStr = m_Data;
    RESULT_CHECK(SWrite("", 0, "requiredBufSize", pS, &requiredBufSize));
    RESULT_CHECK(WriteArray("", 0, "pStr", pS, pStr, requiredBufSize));
    return Result("", 0);
}

// 0x436880
// The length as a short, then the characters without the end.
Result String::WriteShortLengthNoNullTerminator(Stream *pS) const
{
    short length = static_cast<short>(m_Length);
    const char *pStr = m_Data;
    RESULT_CHECK(SWrite("", 0, "length", pS, &length));
    RESULT_CHECK(WriteArray("", 0, "pStr", pS, pStr, length));
    return Result("", 0);
}

// 0x436c30
// The same instructions, but the compiler here gives the argument, its list
// and the flag that says the result is made other stack slots, and picks the
// format with a move where the executable pushes it on each branch: same
// 0.93.
String String::fromFloat(float value)
{
    String result;
    if (value == 0.0f)
        result.Format("0.0", 0, NULL);
    else if (value == 3.402823466e+38f)
        result.Format("FLT_MAX", 0, NULL);
    else {
        FormatArgument *arguments[1];
        FormatArgument argument(value);
        arguments[0] = &argument;
        if ((float)(int)value == value)
            result.Format("%.1f", 1, arguments);
        else
            result.Format("%.10f", 1, arguments);
    }
    return result;
}

// 0x436d30
// 0.953 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// The whole file, read as it is and repaired into UTF-8 when it is not.
// (tools/compare.py: same 0.72; the same instructions, calls and order, but
// the compiler here gives the file, the text and the Results other stack
// slots, and calls Result's constructor for the last Result where the
// executable has it inline: 0.75 in a file without this one's other
// includes, which no order of the includes gets back.) The
// file's counted pointer is a one-element array (lever ag),
// initialised `= {NULL}` (lever ba), and
// the null stored again (lever dx, nullscan): 0.876 (nothing is released).
Result String::loadFile(const FilePath &path)
{
    Free();
    ref_ptr<TFile> file[1] = {NULL};
    file[0] = NULL;
    RESULT_CHECK(g_fileSystem->OpenFile(file, path, 0x1004));
    std::string text;
    text.resize((unsigned int)file[0].pointer->m_size);
    RESULT_CHECK(file[0].pointer->Read(&text[0], text.size()));
    RESULT_CHECK(RepairUtf8(text));
    *this = text.c_str();
    return Result("", 0);
}

// 0x437010
// The whole buffer is read into a text one shorter: its last byte goes where
// the text's 0 is.
Result String::readFixedBufferSize(unsigned int bufferSizeIncludingNullTerminator, Stream *pStream, bool unused)
{
    std::string buffer;
    buffer.resize(bufferSizeIncludingNullTerminator - 1);
    RESULT_CHECK(pStream->Read(&buffer[0], bufferSizeIncludingNullTerminator));
    RESULT_CHECK(RepairUtf8(buffer));
    *this = buffer.c_str();
    return Result("", 0);
}
// 0x437240
// A text longer than a data file ever holds is a corrupted file.
Result String::validateBufferSize(unsigned int requiredBufSize) const
{
    if (requiredBufSize > 0x2800)
        return Result(0, "", 0, "Attempt to serialize a string %d bytes long.  Probably a corrupted file.", requiredBufSize);
    return Result("", 0);
}

// 0x437310
// The whole buffer: the text, cut to one less than its size, and zeroes.
Result String::writeFixedBufferSize(unsigned int bufferSizeIncludingNullTerminator, Stream *pStream) const
{
    std::vector<char> buffer;
    buffer.resize(bufferSizeIncludingNullTerminator, 0);
    unsigned int count = Min(Length(), bufferSizeIncludingNullTerminator - 1);
    for (unsigned int i = 0; i < count; i++)
        buffer[i] = m_Data[i];
    RESULT_CHECK(pStream->Write(&buffer[0], buffer.size()));
    return Result("", 0);
}


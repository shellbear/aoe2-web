// json.cpp: the engine's JSON (json.h). Partly reconstructed: the reader of a
// file and what it makes.
//
// Original path: engine/json/json.cpp, the path the file gives the place of
// its null value (the static initialiser 0x4101b0, the 132nd). The unit runs
// from 0x43c190, an instance of the standard library's fill behind
// HandleObject's file, to 0x4424e0, where the instances of the next file
// begin (the key-value parser's file starts at 0x4430a0). Its statics are the
// 130th to 132nd initialisers (0x4100e0, 0x410190, 0x4101b0): the empty table
// of members (0xad13a4), the empty text (0xaac9bc) and the null (0xad13c4),
// in that order; its data run to the empty name (0xad13c8) and its guard
// (0xad13d4).
//
// Not written here (each identified from its callers and code):
//   The standard library's, for the table of members (std::unordered_map
//   over a std::list of pair<const String, ref_ptr<OmJsonBase>>), an array's
//   elements (std::vector<ref_ptr<OmJsonBase>>), the text the tokenizer
//   collects (std::vector<wchar_t>) and the file's bytes (std::vector<char>),
//   several folded with the same code for other element types and called
//   from all over the executable: the table's destructor at 0x43c310 and
//   at 0x43dca0, the list's at 0x43c370, 0x43c3b0 and 0x43c400, a vector's
//   _Tidy at 0x43c4c0 and 0x43dd00, the table's constructor at 0x43c8c0 and
//   its helper 0x43c830, allocation at 0x43ca10, 0x43cb00, 0x43cb60 and
//   at 0x43cbd0, vector<ref_ptr>::_Emplace_reallocate at 0x43ce70 and
//   vector<wchar_t>'s at 0x43d070, the table's insert at 0x43d1e0 with its
//   helpers 0x43cdd0, 0x43d4f0, 0x43d560 and 0x441e80, vector<char>::_Resize
//   at 0x43d380, a pair's destructor at 0x43dc40, the table's find or insert
//   at 0x43dea0, and 0x43c190, 0x43db50, 0x43dbb0, 0x43ddb0, the run
//   from 0x441f20 to 0x442040, 0x4420e0, 0x442200 and 0x4423d0; the "invalid vector
//   subscript" throw at 0x4420d0; vector<wchar_t>::push_back at 0x442470.
//   Inline functions of other headers the linker kept out of line here,
//   claimed below: ref_ptr<T>::operator=(T *) at 0x43cc10
//   (engine/core/refcounted.h, by instantiation) and String's constructor
//   from text at 0x43dac0 (engine/strings/strings.h, KEPT_OUT_OF_LINE).
//   The constructors of OmJsonBoolean (0x43d7b0), OmJsonInteger (0x43d870)
//   and OmJsonString (0x43d930): inline in json.h, the copies the compiler
//   kept out of line for this file's callers (claimed below with
//   KEPT_OUT_OF_LINE_CALLED); other files' serializers inline them
//   (defined here instead, Serializer<LocalizedString>::write and two
//   others drop by up to 0.14).
//   The compiler's: the deleting destructors of OmJsonNull (0x43c550),
//   OmJsonArray (0x43df90), OmJsonBoolean (0x43e020), OmJsonInteger and
//   OmJsonReal (0x43e0a0, one body) and OmJsonObject (0x43e120), claimed
//   below, and the destructors of OmJsonParser (0x43daf0) and OmJsonInput (0x43de40) kept
//   out of line for unwinding.

#include "engine/json/json.h"

#include <math.h>

#include <string>
#include <unordered_map>
#include <vector>

#include "engine/core/indent.h"
#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/filesystem.h"
#include "engine/localization/common/utf8conversion.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// Defined here.

// The members' table's find-or-insert, 0x43dea0, the library's instance in
// this file's code: every use calls it, where this build would expand it in
// parseObject (lever bb).
extern template ref_ptr<OmJsonBase> &OmJsonMembers::operator[](const String &);

// 0x4100e0 (static initialiser 130)
// The members of a value that is not an object (0xad13a4). Same 0.26: the
// executable's initialiser makes the empty map in place (its list's head, 8
// bytes, and the load factor 1.0), ours calls the map's constructor
// (TODO(decomp): not explained; the template's code, not the definition).
// `= OmJsonMembers()` and `{}` are the same; a bucket count (8)
// expands it, 0.597, but with a rehash the executable lacks.
static OmJsonMembers s_noMembers;

// Made by the compiler, without an initialiser.
static OmJsonReplacement s_jsonEscapeEntries[] = {
    {"\\", "\\\\"},
    {"\n", "\\n"},
    {"\t", "\\t"},
    {"\"", "\\\""},
};
OmJsonReplacements g_jsonEscapes = {s_jsonEscapeEntries, 4};

// 0x410190 (static initialiser 131)
String OmJsonBase::s_emptyString = "";

// 0x4101b0 (static initialiser 132)
// Same 0.79: the executable makes the location's String in a local and
// copies it into the argument; ours makes it in the argument (TODO(decomp)).
ref_ptr<OmJsonBase> g_jsonNull(new OmJsonNull(OmJsonLocation(__FILE__, __LINE__)));   // :9

// What OmJsonTokenizer's constructor makes of the first character read.
enum OmJsonReadResult {
    OMJSON_READ_OK = 100,
    OMJSON_READ_END = 101,
    OMJSON_READ_INVALID = 102,
};

// 0x43c210
// 0.754: the executable expands OmJsonBase's constructor (the place copied
// in by value) where this build calls 0x43d700. The constructor
// defined in json.h's class body (inline) is still called here: left.
OmJsonNull::OmJsonNull(const OmJsonLocation &location) : OmJsonBase(location)
{
}

// 0x43c550 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(OmJsonNull::~OmJsonNull);

// 0x43c5d0
String OmJsonNull::toString(int indent) const
{
    return String("null");
}

// 0x43c640
const OmJsonMembers &OmJsonBase::getMembers() const
{
    return s_noMembers;
}

// 0x43c650
ref_ptr<OmJsonBase> OmJsonBase::getMember(const String &name)
{
    return ref_ptr<OmJsonBase>(new OmJsonNull(m_location));
}

// 0x43c6f0
String replaceAll(const String &text, const OmJsonReplacements &replacements)
{
    String result;
    result = text;
    for (unsigned int i = 0; i < replacements.count; i++)
        result.ReplaceAll(replacements.entries[i].find, replacements.entries[i].replace, true);
    return result;
}

// 0x43c7a0 (folded with setStringMember)
void OmJsonBase::setIntegerMember(const String &name, const unsigned long long &value,
                                  const OmJsonLocation &location)
{
}

// 0x43c7a0 (folded with setIntegerMember)
void OmJsonBase::setStringMember(const String &name, const String &value, const OmJsonLocation &location)
{
}

// 0x43c7b0
void OmJsonBase::setMember(const String &name, const ref_ptr<OmJsonBase> &value)
{
}

// 0x43c7c0
String OmJsonNull::toJson() const
{
    return String("null");
}

// 0x43cc10
// ref_ptr<T>::operator=(T *) (engine/core/refcounted.h): the instance the
// linker kept out of line here (one body for every T).
template
ref_ptr<OmJsonBase> &ref_ptr<OmJsonBase>::operator=(OmJsonBase *object);

// 0x43cc40
// Skips the spaces and the control characters; always true.
static bool skipWhitespace(OmJsonTokenizer &tokenizer)
{
    while (!tokenizer.m_atEnd && tokenizer.getCurrent() <= ' ')
        tokenizer.next();
    return true;
}

// 0x43cc70
// Moves past the current character when it is `c`.
static bool accept(OmJsonTokenizer &tokenizer, char c)
{
    wchar_t current;
    if (tokenizer.peek(&current) && current == c) {
        tokenizer.next();
        return true;
    }
    return false;
}

// 0x43ccb0
// Moves past a word when the text has it at the current character; tries it
// on a copy, and leaves the tokenizer as it was when it is not there.
static bool acceptWord(OmJsonTokenizer &tokenizer, const char *word)
{
    OmJsonTokenizer copy = tokenizer;
    for (; *word != 0; ++word) {
        wchar_t c;
        if (!copy.peek(&c) || c != *word)
            return false;
        copy.next();
    }
    tokenizer = copy;
    return true;
}

// 0x43d5d0
OmJsonParser::OmJsonParser(const OmJsonTokenizer &tokenizer) : m_tokenizer(tokenizer)
{
}

// 0x43d690
OmJsonTokenizer::OmJsonTokenizer(const OmDataStream<char> &stream, std::vector<wchar_t> *text,
                                 const String *source)
    : m_stream(stream)
{
    OmJsonReadResult result;
    int c = m_stream.readCharacter();
    if (c < 0) {
        result = (OmJsonReadResult)((c == -2) + OMJSON_READ_END);
    }
    else {
        m_current = (wchar_t)c;
        result = OMJSON_READ_OK;
    }
    m_column = 0;
    m_line = 0;
    m_atEnd = result != OMJSON_READ_OK;
    m_source = source;
    m_text = text;
}

// 0x43d700
OmJsonBase::OmJsonBase(OmJsonLocation location) : m_location(location)
{
}

// 0x43d7b0
// OmJsonBoolean's constructor (inline in json.h): the copy this file calls.
KEPT_OUT_OF_LINE_CALLED(OmJsonBoolean::OmJsonBoolean);

// 0x43d870
// OmJsonInteger's constructor, likewise.
KEPT_OUT_OF_LINE_CALLED(OmJsonInteger::OmJsonInteger);

// 0x43d930
// OmJsonString's constructor, likewise.
KEPT_OUT_OF_LINE_CALLED(OmJsonString::OmJsonString);

// 0x43da00
OmJsonInput::OmJsonInput(const char *data, unsigned int size, const String &source)
    : m_source(source), m_data(data, size), m_stream(data, size), m_tokenizer(m_stream, &m_text, &m_source)
{
}

// 0x43dac0
// String's constructor from a text (inline in engine/strings/strings.h):
// the copy this file calls.
KEPT_OUT_OF_LINE_CALLED(String::String);

// 0x43df90 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(OmJsonArray::~OmJsonArray);

// 0x43e020 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(OmJsonBoolean::~OmJsonBoolean);

// 0x43e0a0 (deleting)
// The compiler's destructor, expanded in the deleting one, which the linker
// folded with OmJsonReal's (one body).
KEPT_OUT_OF_LINE_CALLED(OmJsonInteger::~OmJsonInteger);

// 0x43e120 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(OmJsonObject::~OmJsonObject);

// 0x43e1d0
void OmJsonTokenizer::updatePosition()
{
    if ('\n' == m_current) {
        m_line++;
        m_column = 0;
    }
    else {
        m_column++;
    }
}

// Four spaces for each step of depth, made in place (the executable expands
// this where Indent, engine/core/indent.h, is called elsewhere).
static inline String indentation(int depth)
{
    String text;
    for (int i = depth; i != 0; i--)
        text += "    ";
    return text;
}

// 0x43e1f0
// Same 0.96 with the count read once (endgreedy
// --size): the same calls with the same arguments in order; the
// temporaries' frame slots and registers differ. Layout only. The count goes to the format as the
// executable's unsigned int (argument kind 7), not an int.
// The count, then each element's text on a line of its own indented one
// step deeper, then the closing bracket at the array's depth.
String OmJsonArray::toString(int indent) const
{
    String text = String("\n") + Indent(indent) + String("[ (%d)\n", m_elements.size());
    for (unsigned int i = 0, iCount = m_elements.size(); i < iCount; i++)
        text += indentation(indent + 1) + m_elements[i].pointer->toString(indent + 2) + String("\n");
    text += Indent(indent) + String("]");
    return text;
}

// 0x43e500
String OmJsonInteger::toString(int indent) const
{
    return String("%llu", m_value);
}

// 0x43e5b0
// 0.997 with the members' end read once before the loop (0.72
// comparing with end() at each pass, which looks like a layout gap).
// Each member's name, " : " and its value's text on a line of its own,
// indented one step deeper, then the closing brace at the object's depth.
String OmJsonObject::toString(int indent) const
{
    String text("{\n");
    for (OmJsonMembers::const_iterator it = m_members.begin(), itEnd = m_members.end(); it != itEnd; ++it) {
        text += indentation(indent + 1) + it->first;
        text += String(" : ");
        text += it->second.pointer->toString(indent + 2);
        text += String("\n");
    }
    text += String("\n") + Indent(indent) + String("}");
    return text;
}

// 0x43e880
bool OmJsonParser::unexpectedEof()
{
    return error(String("Unexpected EOF"));
}

// 0x43e910
ref_ptr<OmJsonBase> OmJsonArray::getElement(unsigned int index) const
{
    return m_elements.at(index);
}

// 0x43e980
bool OmJsonBoolean::getBool() const
{
    return m_value;
}

// 0x43e990
unsigned int OmJsonTokenizer::getColumn() const
{
    return m_column;
}

// 0x43e9a0
unsigned int OmJsonArray::getCount() const
{
    return m_elements.size();
}

// 0x43e9b0
String OmJsonParser::getError() const
{
    return m_error;
}

// 0x43ea20
String OmJsonTokenizer::getSource() const
{
    if (m_source != NULL)
        return *m_source;
    return emptySource();
}

// 0x43eac0
double OmJsonInteger::getDouble() const
{
    return (double)m_value;
}

// 0x43eae0
double OmJsonReal::getDouble() const
{
    return m_value;
}

// 0x43eaf0 (folded with OmJsonInteger::getUnsignedInt and getInt)
unsigned int OmJsonTokenizer::getLine() const
{
    return m_line;
}

// 0x43eb00
// Slot 0 of the stream of characters, inline in json.h; kept out of line
// here, the only file that reads one.
template
bool OmDataStream<char>::isAtEnd() const;

// 0x43eb10
OmJsonBase::Type OmJsonArray::getType() const
{
    return TYPE_ARRAY;
}

// 0x43eb20
OmJsonBase::Type OmJsonBoolean::getType() const
{
    return TYPE_BOOLEAN;
}

// 0x43eb60
long long OmJsonInteger::getInt64() const
{
    return m_value;
}

// 0x43eb70
unsigned int OmJsonReal::getUnsignedInt() const
{
    return (unsigned int)m_value;
}

// 0x43eb80
ref_ptr<OmJsonBase> OmJsonObject::getMember(const String &name)
{
    ref_ptr<OmJsonBase> member = m_members[name];
    if (member.pointer == NULL)
        return ref_ptr<OmJsonBase>(new OmJsonNull(m_location));
    return member;
}

// 0x43ec60
OmJsonLocation OmJsonParser::getLocation() const
{
    unsigned int column = m_tokenizer.getColumn();
    unsigned int line = m_tokenizer.getLine();
    return OmJsonLocation(m_tokenizer.getSource(), (unsigned short)line, (unsigned short)column);
}

// 0x43ed20
bool OmJsonParser::error(const String &message)
{
    m_error = message + String(" Line: %d Column: %d", m_tokenizer.getLine(), m_tokenizer.getColumn());
    return false;
}

// 0x43ee20
bool OmJsonTokenizer::next()
{
    int c = m_stream.readCharacter();
    if (c >= 0) {
        m_current = (wchar_t)c;
        updatePosition();
        return true;
    }
    m_atEnd = true;
    m_current = 0;
    return false;
}

// 0x43ee50
// 0.974 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// With loadJsonText in the file,
// the compiler shifts this function's frame slots by 4 bytes and no longer
// reloads g_jsonNull after taking its reference, as the binary does; the
// calls, tests and stores are the same (layout only). The
// file's counted pointer is a one-element array (lever ag: the
// executable keeps it right under the cookie), the
// array initialised `= {NULL}` (lever ba), and the null
// stored again (lever dx, nullscan); a null assigned to a null pointer
// releases nothing.
Result loadJsonFile(const String &path, OmJson &json)
{
    ref_ptr<TFile> file[1] = {NULL};
    file[0] = NULL;
    {
        Result result = g_fileSystem->OpenFile(file, path.cString());
        if (!result)
            return result;
    }
    std::vector<char> data;
    unsigned long long size = file[0].pointer->m_size;
    data.resize((unsigned int)size);
    {
        Result result = file[0].pointer->Read(&data[0], data.size());
        if (!result)
            return result;
    }
    OmJsonInput input(&data[0], data.size());
    OmJsonParser parser(input.m_tokenizer);
    OmJson value;
    if (!parser.parse(value.m_value))
        return Result(0, "", 0, "%s %s", parser.getError().cString(), path.cString());
    json = value;
    return Result("", 0);
}

// 0x43f2a0
// loadJsonFile's reading without the file: the parser's error alone ("%s").
// Its one caller (0x5b10c0) is in the Steam provider's code. Same 0.91: the
// binary keeps the String temporaries below the input in its frame and
// reloads g_jsonNull after taking its reference (layout only).
Result loadJsonText(const char *text, OmJson &json)
{
    OmJsonInput input(text, strlen(text));
    OmJsonParser parser(input.m_tokenizer);
    OmJson value;
    if (!parser.parse(value.m_value))
        return Result(0, "", 0, "%s", String(parser.m_error).cString());
    json = value;
    return Result("", 0);
}

// 0x43f550
bool OmJsonParser::parse(ref_ptr<OmJsonBase> &value)
{
    ref_ptr<OmJsonBase> result;
    if (!parseValue(result))
        return false;
    value = ref_ptr<OmJsonBase>(ref_ptr<OmJsonBase>(result));
    return true;
}

// 0x43f670
bool OmJsonParser::parseArray(ref_ptr<OmJsonBase> &value)
{
    ref_ptr<OmJsonArray> array = new OmJsonArray(getLocation());
    skipWhitespace(m_tokenizer);
    wchar_t c;
    if (m_tokenizer.peek(&c) && c == ']') {
        m_tokenizer.next();
        value = array.pointer;
        return true;
    }
    for (;;) {
        ref_ptr<OmJsonBase> element;
        if (!parseValue(element)) {
            m_error = String("Failed to parse array item, ") + m_error;
            return false;
        }
        array.pointer->addElement(element);
        skipWhitespace(m_tokenizer);
        if (!m_tokenizer.peek(&c) || c != ',') {
            if (m_tokenizer.peek(&c) && c == ']') {
                m_tokenizer.next();
                value = array.pointer;
                return true;
            }
            m_error = String("Expected ']'");
            return false;
        }
        m_tokenizer.next();
    }
}

// A decimal digit (inline: the executable sets a flag for each bound, the
// upper first, and ands them, as this & does; with && it branches).
static inline bool isDigit(wchar_t c)
{
    return (c <= '9') & (c >= '0');
}

// The counted pointer's assignment, which parseNumber expands where this
// build would call it (lever c).
static __forceinline void assignValue(ref_ptr<OmJsonBase> &value, OmJsonBase *object)
{
    if (object != NULL)
        object->addReference();
    if (value.pointer != NULL)
        value.pointer->removeReference();
    value.pointer = object;
}

// 0x43f9f0
// 0.901 (the value assigned through assignValue, expanded as
// the executable has it; the sign's and the leading
// zero's tests with the constant first, lever ds, as the executable loads it
// into a register): the tests, the calls and the stores match in order; the executable
// sends its three ends of input to one call of unexpectedEof (this build
// keeps three) and keeps the mantissa and the exponent in other slots.
// TODO(decomp): the exponent of an integer multiplies or divides it by ten
// that many times; a real is made of the digits, the power of ten and the
// sign, each converted to a double. The power is stored as a double before
// the products, as the executable rounds pow's x87 result (a
// precision fix: multiplied on the x87 stack, the result would differ).
bool OmJsonParser::parseNumber(ref_ptr<OmJsonBase> &value)
{
    long long sign = 1;
    wchar_t c;
    if (!m_tokenizer.peek(&c) || !(isDigit(c) || L'-' == c))
        return false;
    if (L'-' == c) {
        sign = -1;
        m_tokenizer.next();
        if (!m_tokenizer.peek(&c))
            return false;
        if (!(isDigit(c)))
            return error(String("No digits after '-'"));
    }
    unsigned long long mantissa = 0;
    if (L'0' == c) {
        m_tokenizer.next();
        if (!m_tokenizer.peek(&c))
            return unexpectedEof();
        if (isDigit(c))
            return error(String("Leading zero is invalid"));
    }
    else {
        while (isDigit(c)) {
            mantissa = mantissa * 10 + c - '0';
            m_tokenizer.next();
            if (!m_tokenizer.peek(&c))
                return unexpectedEof();
        }
    }
    bool isReal = false;
    long long exponent = 0;
    if (c == '.') {
        isReal = true;
        m_tokenizer.next();
        if (!m_tokenizer.peek(&c))
            return unexpectedEof();
        if (!(isDigit(c)))
            return error(String("No digits after decimal point"));
        while (isDigit(c)) {
            mantissa = mantissa * 10 + c - '0';
            --exponent;
            m_tokenizer.next();
            if (!m_tokenizer.peek(&c))
                return unexpectedEof();
        }
    }
    if (c == 'e' || c == 'E') {
        m_tokenizer.next();
        if (!m_tokenizer.peek(&c))
            return unexpectedEof();
        bool negative = false;
        if (c == '-') {
            negative = true;
            m_tokenizer.next();
            if (!m_tokenizer.peek(&c))
                return unexpectedEof();
        }
        else if (c == '+') {
            m_tokenizer.next();
            if (!m_tokenizer.peek(&c))
                return unexpectedEof();
        }
        short digits = 0;
        if (!(isDigit(c)))
            return error(String("No digits in exponent"));
        while (isDigit(c)) {
            digits = digits * 10 + c - '0';
            m_tokenizer.next();
            if (!m_tokenizer.peek(&c))
                return unexpectedEof();
        }
        if (negative)
            exponent -= digits;
        else
            exponent += digits;
    }
    if (isReal) {
        double power = pow(10.0, (double)exponent);
        double real = power * (double)mantissa * (double)sign;
        assignValue(value, new OmJsonReal(real, getLocation()));
        return true;
    }
    unsigned long long integer = mantissa * sign;
    if (exponent > 0) {
        for (unsigned int i = 0; i < exponent; i++)
            integer *= 10;
    }
    else if (exponent < 0) {
        exponent = -exponent;
        for (unsigned int i = 0; i < exponent; i++)
            integer /= 10;
    }
    assignValue(value, new OmJsonInteger(integer, getLocation()));
    return true;
}

// 0x4400d0
// 0.906 (the members' table's operator[] declared,
// 0x43dea0, an extern instance, as the executable calls it): the same tests
// and calls in order; the executable shares the ends of two pairs of its
// errors (this build of one pair) (layout only).
bool OmJsonParser::parseObject(ref_ptr<OmJsonBase> &value)
{
    ref_ptr<OmJsonObject> object = new OmJsonObject(getLocation());
    skipWhitespace(m_tokenizer);
    wchar_t c;
    while (m_tokenizer.peek(&c)) {
        if (c == '}') {
            m_tokenizer.next();
            value = object.pointer;
            return true;
        }
        if (c != '"')
            return error(String("Expecting string for object key"));
        m_tokenizer.next();
        ref_ptr<OmJsonBase> key;
        if (!parseString(key))
            return error(String("Expecting string for object key"));
        skipWhitespace(m_tokenizer);
        wchar_t colon;
        if (!m_tokenizer.peek(&colon) || colon != ':')
            return error(String("Expected ':'"));
        m_tokenizer.next();
        skipWhitespace(m_tokenizer);
        ref_ptr<OmJsonBase> member;
        if (!parseValue(member))
            return error(String("Expecting object value, "));
        object.pointer->m_members[key.pointer->getString()] = member;
        skipWhitespace(m_tokenizer);
        wchar_t comma;
        if (!m_tokenizer.peek(&comma) || comma != ',') {
            if (!accept(m_tokenizer, '}'))
                return error(String("Expecting ',' or '}' to close object."));
            value = object.pointer;
            return true;
        }
        m_tokenizer.next();
        skipWhitespace(m_tokenizer);
    }
    return unexpectedEof();
}

// 0x4405b0
// TODO(decomp): an escaped b, f, n, r or t goes into the string twice, as in
// the executable.
bool OmJsonParser::parseString(ref_ptr<OmJsonBase> &value)
{
    bool escaped = false;
    std::vector<wchar_t> &text = *m_tokenizer.m_text;
    text.clear();
    wchar_t c;
    while (m_tokenizer.peek(&c)) {
        if (escaped) {
            switch (c) {
            case '"':
            case '/':
            case '\\':
                break;
            case 'b':
                c = '\b';
                text.push_back(c);
                break;
            case 'f':
                c = '\f';
                text.push_back(c);
                break;
            case 'n':
                c = '\n';
                text.push_back(c);
                break;
            case 'r':
                c = '\r';
                text.push_back(c);
                break;
            case 't':
                c = '\t';
                text.push_back(c);
                break;
            case 'u':
                m_tokenizer.next();
                if (!parseUnicodeEscape(&c))
                    return false;
                text.push_back(c);
                escaped = false;
                continue;
            default:
                return error(String("Unrecognized escape charater: %C", c));
            }
            escaped = false;
        }
        else if (c == '\\') {
            escaped = true;
            m_tokenizer.next();
            continue;
        }
        else if (c == '"') {
            m_tokenizer.next();
            value = new OmJsonString(m_tokenizer.getText(), getLocation());
            return true;
        }
        text.push_back(c);
        m_tokenizer.next();
    }
    return error(String("Unexpected end of file"));
}

// 0x440930
bool OmJsonParser::parseUnicodeEscape(wchar_t *result)
{
    wchar_t c = 0;
    wchar_t code = c;
    for (unsigned int bits = 0; bits < 16; bits += 4) {
        if (!m_tokenizer.peek(&c))
            return error(String("EOF parsing string \\u unicode sequence"));
        wchar_t digit;
        if ((wchar_t)(c - '0') <= 9)
            digit = c - '0';
        else if ((wchar_t)(c - 'a') <= 5)
            digit = c - 'a' + 10;
        else if ((wchar_t)(c - 'A') <= 5)
            digit = c - 'A' + 10;
        else
            return error(String("Not a hex digit in \\u unicode sequence"));
        code |= digit << (12 - bits);
        m_tokenizer.next();
    }
    *result = code;
    return true;
}

// 0x440a80
bool OmJsonParser::parseValue(ref_ptr<OmJsonBase> &value)
{
    skipWhitespace(m_tokenizer);
    wchar_t c;
    if (m_tokenizer.peek(&c) && c == '{') {
        m_tokenizer.next();
        return parseObject(value);
    }
    if (m_tokenizer.peek(&c) && c == '[') {
        m_tokenizer.next();
        return parseArray(value);
    }
    if (m_tokenizer.peek(&c) && c == '"') {
        m_tokenizer.next();
        return parseString(value);
    }
    if (acceptWord(m_tokenizer, "null")) {
        value = new OmJsonNull(getLocation());
        return true;
    }
    if (acceptWord(m_tokenizer, "true")) {
        value = new OmJsonBoolean(true, getLocation());
        return true;
    }
    if (acceptWord(m_tokenizer, "false")) {
        value = new OmJsonBoolean(false, getLocation());
        return true;
    }
    return parseNumber(value);
}

// 0x440d60 (folded with RGE_Active_Sprite's slot 9)
wchar_t OmJsonTokenizer::getCurrent() const
{
    return m_current;
}

// 0x440d70
bool OmJsonTokenizer::peek(wchar_t *c) const
{
    if (m_atEnd)
        return false;
    *c = m_current;
    return true;
}

// 0x440d90
void OmJsonArray::addElement(const ref_ptr<OmJsonBase> &element)
{
    m_elements.push_back(element);
}

// 0x440dd0
// The member set to a new integer.
void OmJsonObject::setIntegerMember(const String &name, const unsigned long long &value,
                                    const OmJsonLocation &location)
{
    setMember(name, ref_ptr<OmJsonBase>(new OmJsonInteger(value, location)));
}

// 0x440e80
// The member set to a new string.
void OmJsonObject::setStringMember(const String &name, const String &value, const OmJsonLocation &location)
{
    setMember(name, ref_ptr<OmJsonBase>(new OmJsonString(value, location)));
}

// 0x440f40
void OmJsonObject::setMember(const String &name, const ref_ptr<OmJsonBase> &value)
{
    m_members[name] = value;
}

// 0x440f80
// 0.70: the same calls in order; the executable expands the wide string's
// construction (its allocation and copy) where this build calls it. With
// the emptiness test as `size() <= 0` (sub, sar, jne): 0.700.
String OmJsonTokenizer::getText() const
{
    if (m_text->size() <= 0)
        return emptySource();
    String text;
    std::wstring wide(&(*m_text)[0], m_text->size());
    std::string utf8;
    WideToUtf8(wide.c_str(), &utf8);
    text.Assign(utf8.c_str(), utf8.length());
    return text;
}

// 0x4411f0
// The elements' JSON between brackets, a comma between two.
String OmJsonArray::toJson() const
{
    String json("[");
    for (unsigned int i = 0; i < m_elements.size(); i++) {
        if (i != 0)
            json += String(",");
        json += m_elements[i].pointer->toJson();
    }
    json += String("]");
    return json;
}

// 0x441350
String OmJsonBoolean::toJson() const
{
    return m_value ? String("true") : String("false");
}

// 0x441470
String OmJsonInteger::toJson() const
{
    return String("%llu", m_value);
}

// 0x441520
// The members' names in quotes, a colon and their values' JSON, between
// braces, a comma between two, in the table's order.
String OmJsonObject::toJson() const
{
    String json("{");
    bool first = true;
    for (OmJsonMembers::const_iterator it = m_members.begin(); it != m_members.end(); ++it) {
        if (!first)
            json += String(",");
        else
            first = false;
        json += String("\"") + it->first + String("\"");
        json += String(":");
        json += it->second.pointer->toJson();
    }
    json += String("}");
    return json;
}

// 0x441780
String OmJsonReal::toJson() const
{
    return String("%g", m_value);
}

// 0x441820
// The count, then each element on a line of its own indented one step
// deeper, then the closing bracket at the array's depth.
// TODO(decomp): the first element is left out: the element is written
// only with the comma in front of it (kept as the executable does it).
// The count goes to the format as the executable's
// unsigned int (argument kind 7, not an int's 2): exact.
String OmJsonArray::toJsonIndented(int indent) const
{
    String json = String("\n") + Indent(indent) + String("[ (%d)\n", m_elements.size());
    for (unsigned int i = 0; i < m_elements.size(); i++) {
        if (i != 0) {
            json += ",\n";
            json += indentation(indent + 1) + m_elements[i].pointer->toJsonIndented(indent + 2) + String("\n");
        }
    }
    json += Indent(indent) + String("]");
    return json;
}

// 0x441b30
// Each member on a line of its own, indented, then the closing brace on a
// line of its own at the object's depth.
// Exact with the members' end read once before the loop (0.72
// comparing with end() at each pass, which looks like a layout gap).
String OmJsonObject::toJsonIndented(int indent) const
{
    String json("{\n");
    bool first = true;
    for (OmJsonMembers::const_iterator it = m_members.begin(), itEnd = m_members.end(); it != itEnd; ++it) {
        if (!first)
            json += String(",\n");
        else
            first = false;
        json += indentation(indent) + String("\"") + it->first + String("\"");
        json += String(":");
        json += it->second.pointer->toJsonIndented(indent + 1);
    }
    json += "\n" + Indent(indent) + String("}");
    return json;
}

// 0x442150
const String &OmJsonTokenizer::emptySource()
{
    static String s_empty;
    return s_empty;
}

// The instances of OmDataStream<char> this file is the first to use.

// 0x4423a0
template
int OmDataStream<char>::readCharacter();

// 0x442240
template
int OmDataStream<char>::readMultibyteCharacter(int first);

// 0x4424a0
template
int OmDataStream<char>::readContinuation();

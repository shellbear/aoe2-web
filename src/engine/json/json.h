// json.h: the engine's JSON: a tree of shared values (OmJsonBase and the
// classes of each kind of value) and the reader that makes one of a text,
// which the reflection reads the data of the game's screens from
// (engine/reflect/reflect.h).
//
// Original path: engine/json/json.h is assumed from engine/json/json.cpp, the
// path the file passes for the place of its null value. The class names are
// from RTTI: OmJsonBase (a RefCounted with 20 virtual functions) and
// OmJsonNull, OmJsonString, OmJsonInteger, OmJsonReal, OmJsonBoolean,
// OmJsonObject and OmJsonArray, and the template OmDataStream<char>. Nothing
// else is named by the executable: the place of a value (OmJsonLocation), the
// reader's three parts (OmJsonTokenizer, OmJsonInput, OmJsonParser), every
// function and member name are ours. The texts the reader fails with are the
// executable's.
//
// Where the executable has the functions: json.cpp (0x43c190 to 0x4424e0)
// holds the reader, the constructors kept out of line and the functions of
// the classes that are not inline; engine/filesystem/filepath.cpp, the first
// file that needed OmJsonString's virtual table, holds the inline functions
// of OmJsonBase and OmJsonString (0x439750 to 0x43a710).
//
// Partly reconstructed: what reading a file needs, and the functions that
// write a value as text. Virtual functions declared here without a body but
// inline in the original (those called only through the virtual tables) are
// defined in the .cpp whose span holds the executable's copy: filepath.cpp
// (OmJsonString's, toJsonIndented) or json.cpp (the getters of OmJsonArray,
// OmJsonBoolean, OmJsonInteger and OmJsonReal).

#pragma once

#include <stddef.h>

#include <unordered_map>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class OmJsonBase;

// Where a value was read: the name of the text (a file's, or json.cpp's for
// the null of the engine), its line and its column. 0x10 bytes.
class OmJsonLocation {
public:
    OmJsonLocation(String source, unsigned short line, unsigned short column = 0)
        : m_source(static_cast<String &&>(source)), m_line(line), m_column(column)
    {
    }

    // "<name>(<line>):<column>", what the readers' failures end with.
    // Inline; 0x44c470 is the copy the compiler kept out of line
    // (engine/reflect/reflect.cpp's span).
    String toString() const { return String("%s(%d):%d", m_source.cString(), m_line, m_column); }

    String m_source;            // +0x0
    unsigned short m_line;      // +0xc
    unsigned short m_column;    // +0xe
};

// The members of an object, by name. The hash is String::Hash, inlined.
struct OmJsonKeyHash {
    size_t operator()(const String &key) const { return key.Hash(); }
};
typedef std::unordered_map<String, ref_ptr<OmJsonBase>, OmJsonKeyHash> OmJsonMembers;

// A value. 0x18 bytes. Every value knows the place it was read at.
class OmJsonBase : public RefCounted {
public:
    // What getType gives.
    enum Type {
        TYPE_NULL = 0,
        TYPE_OBJECT = 1,
        TYPE_ARRAY = 2,
        TYPE_STRING = 3,
        TYPE_INTEGER = 4,
        TYPE_REAL = 5,
        TYPE_BOOLEAN = 6,
    };

    // Inline; 0x43d700 is the copy the compiler kept out of line. The place
    // is taken by value.
    OmJsonBase(OmJsonLocation location);                                         // 0x43d700
    // 0x439750 is the deleting destructor (filepath.cpp's span).
    virtual ~OmJsonBase() {}                                                    // slot 1

    virtual Type getType() const = 0;                                           // slot 2
    // The value as text, and as JSON (with an indentation for the containers;
    // the others give their JSON, 0x43a710).
    virtual String toString(int indent) const = 0;                              // slot 3
    virtual String toJson() const = 0;                                          // slot 4
    // Inline in the original (0x43a710, the copy in filepath.cpp's span);
    // defined there.
    virtual String toJsonIndented(int indent) const;                            // slot 5, 0x43a710
    // An array's elements: their count, one of them (null for another
    // value), and one more at the end.
    virtual unsigned int getCount() const { return 0; }                         // slot 6, 0x439d50
    virtual ref_ptr<OmJsonBase> getElement(unsigned int index) const;           // slot 7, 0x439cf0
    virtual void addElement(const ref_ptr<OmJsonBase> &element) {}              // slot 8, 0x43a3d0
    // An object's member of a name: a new null where there is none.
    virtual ref_ptr<OmJsonBase> getMember(const String &name);                 // slot 9, 0x43c650
    // Set a member of an object (nothing for another value): to a value, to
    // a new integer, to a new string.
    virtual void setMember(const String &name, const ref_ptr<OmJsonBase> &value);   // slot 10, 0x43c7b0
    virtual void setIntegerMember(const String &name, const unsigned long long &value,
                                  const OmJsonLocation &location);              // slot 11, 0x43c7a0
    virtual void setStringMember(const String &name, const String &value,
                                 const OmJsonLocation &location);               // slot 12, 0x43c7a0
    // An object's members; an empty table for another value.
    virtual const OmJsonMembers &getMembers() const;                           // slot 13, 0x43c640
    // The value as each kind of value; 0 and empty for another kind.
    virtual bool getBool() const { return false; }                              // slot 14, 0x428c50
    virtual double getDouble() const { return 0.0; }                            // slot 15, 0x439da0
    virtual unsigned int getUnsignedInt() const { return 0; }                   // slot 16, 0x439d50
    virtual int getInt() const { return 0; }                                    // slot 17, 0x439d50
    virtual long long getInt64() const { return 0; }                            // slot 18, 0x439e20
    virtual const String &getString() const;                                    // slot 19, 0x439df0

    // What getString gives for a value that is not a string (0xaac9bc).
    static String s_emptyString;

    OmJsonLocation m_location;  // +0x8
};

// The null of the engine (0xad13c4), the value every reading starts from.
extern ref_ptr<OmJsonBase> g_jsonNull;

// A text and what replaces it, and a list of them: where they are and how
// many (8 bytes; not the standard library's kind of array). The names are
// ours.
struct OmJsonReplacement {
    const char *find;           // +0x0
    const char *replace;        // +0x4
};
struct OmJsonReplacements {
    const OmJsonReplacement *entries;   // +0x0
    unsigned int count;                 // +0x4
};

// What a string's JSON escapes, in the order it is replaced: the backslash,
// the line feed, the tab and the quote (0xaac9b4, its entries at 0xaac994).
extern OmJsonReplacements g_jsonEscapes;

// A copy of a text with each replacement made in turn, case sensitive
// (0x43c6f0).
String replaceAll(const String &text, const OmJsonReplacements &replacements);

// A value as the readers hand it around: the counted pointer to it, and what
// the readers ask of it (4 bytes). The executable shows a class of its own,
// without virtual functions, whose functions take its address as `this`;
// its name and its members' are ours. Its functions are inline (defined
// here); the compiler kept copies out of line in the first files that called
// them without expanding them: getMember at 0x446730 (JsonStringServer's
// file), getElement at 0x54bb90, error at 0x44b780
// (engine/reflect/reflect.cpp's span).
class OmJson {
public:
    // The null of the engine.
    OmJson() { m_value = g_jsonNull; }
    // A value, taken by value and assigned.
    OmJson(ref_ptr<OmJsonBase> value) { m_value = value; }
    // A new value: the pointer assigned (the writers to JSON).
    OmJson(OmJsonBase *value) { m_value = value; }

    OmJsonBase *operator->() const { return m_value.pointer; }

    // An object's member of a name (a new null when it has none), and an
    // array's element.
    OmJson getMember(const String &name) const { return OmJson(m_value.pointer->getMember(name)); }
    OmJson getElement(unsigned int index) const { return OmJson(m_value.pointer->getElement(index)); }
    // A failure: the message, then the place the value was read at.
    Result error(const String &message) const
    {
        return Result("", 0, (message + "" + m_value.pointer->m_location.toString()).cString());
    }
    // The text of the place the value was read at: the location's toString,
    // expanded with its own return object (lever cn's lambda: same 1.0, the
    // three format type stores in another order). The executable keeps one
    // copy (0x43ab90, engine/filesystem/filepath.cpp's span, claimed there),
    // which the registry's readers and writers from JSON call for their
    // failure in some files (filepath.cpp, resourcename.cpp, textstyle.cpp,
    // bevelledborder.cpp, sinfile.cpp, ...) and expand in others (labelpanel.cpp,
    // newdlccampaign.cpp, commpackets.cpp): the compiler's choice per file.
    // reflect.h writes the expanded form, which the larger group has (a call
    // instead makes 14 instances exact and drops 23 from 0.95 to 0.935).
    // The name is ours.
    __declspec(noinline) String locationText() const
    {
        const OmJsonLocation &location = m_value.pointer->m_location;
        return [&]() { return String("%s(%d):%d", location.m_source.cString(), location.m_line, location.m_column); }();
    }
    // Makes the value a new empty object read at a place. Defined below
    // OmJsonObject; 0x44ab30 is the copy the compiler kept out of line
    // (engine/reflect/reflect.cpp's span).
    void makeObject(const OmJsonLocation &location);
    // Makes the value a new string read at a place. Defined below; 0x497ce0
    // is the copy the compiler kept out of line (engine/ui/alignment.cpp's
    // span), which the reflected enumerations' writers call.
    void makeString(const String &value, const OmJsonLocation &location);
    // Makes the value a new integer, of an int, read at a place. Defined
    // below; 0x58e4d0 is the copy the compiler kept out of line
    // (game/comm/commpackets.cpp's span), which the writers of the numbers
    // to JSON call where they do not expand it.
    void makeInteger(int value, const OmJsonLocation &location);
    // Makes the value a new empty array read at a place. Defined below;
    // 0x58e3c0 is the copy the compiler kept out of line
    // (game/comm/commpackets.cpp's span).
    void makeArray(const OmJsonLocation &location);
    // Sets an object's member of a name to a new integer of a value, read at
    // a place. A member function template defined below; 0x49d9e0 is the
    // instance for a long long (engine/ui/uicolorserializer.cpp's span, the
    // writer of a colour's members).
    template <class T>
    void setIntegerMember(const String &name, const T &value, const OmJsonLocation &location);

    ref_ptr<OmJsonBase> m_value;    // +0x0
};

class OmJsonNull : public OmJsonBase {
public:
    // 0x43c210: kept out of line, with OmJsonBase's constructor inlined.
    OmJsonNull(const OmJsonLocation &location);

    Type getType() const override { return TYPE_NULL; }                         // slot 2, 0x439d50
    String toString(int indent) const override;                                 // slot 3, 0x43c5d0
    String toJson() const override;                                             // slot 4, 0x43c7c0
};

class OmJsonString : public OmJsonBase {
public:
    // Inline; 0x43d930 is the copy the compiler kept out of line.
    OmJsonString(const String &value, const OmJsonLocation &location) : OmJsonBase(location), m_value(value) {}

    Type getType() const override;                                              // slot 2, 0x439e10
    String toString(int indent) const override;                                 // slot 3, 0x4398e0
    String toJson() const override;                                             // slot 4, 0x43a5f0
    const String &getString() const override { return m_value; }                // slot 19, 0x439e00

    String m_value;             // +0x18
};

class OmJsonInteger : public OmJsonBase {
public:
    // Inline; 0x43d870 is the copy the compiler kept out of line.
    OmJsonInteger(unsigned long long value, const OmJsonLocation &location) : OmJsonBase(location), m_value(value) {}

    Type getType() const override { return TYPE_INTEGER; }                      // slot 2, 0x43eb30
    String toString(int indent) const override;                                 // slot 3, 0x43e500
    String toJson() const override;                                             // slot 4, 0x441470
    double getDouble() const override;                                          // slot 15, 0x43eac0
    unsigned int getUnsignedInt() const override { return (unsigned int)m_value; } // slot 16, 0x43eaf0
    int getInt() const override { return (int)m_value; }                        // slot 17, 0x43eaf0
    long long getInt64() const override;                                        // slot 18, 0x43eb60

    unsigned long long m_value; // +0x18
};

class OmJsonReal : public OmJsonBase {
public:
    // Inline: parseNumber expands it.
    OmJsonReal(double value, const OmJsonLocation &location) : OmJsonBase(location), m_value(value) {}

    Type getType() const override { return TYPE_REAL; }                         // slot 2, 0x43eb50
    String toString(int indent) const override;                                 // slot 3, 0x43a710
    String toJson() const override;                                             // slot 4, 0x441780
    double getDouble() const override;                                          // slot 15, 0x43eae0
    unsigned int getUnsignedInt() const override;                               // slot 16, 0x43eb70

    double m_value;             // +0x18
};

class OmJsonBoolean : public OmJsonBase {
public:
    // Inline; 0x43d7b0 is the copy the compiler kept out of line.
    OmJsonBoolean(bool value, const OmJsonLocation &location) : OmJsonBase(location), m_value(value) {}

    Type getType() const override;                                              // slot 2, 0x43eb20
    String toString(int indent) const override;                                 // slot 3, 0x43a710
    String toJson() const override;                                             // slot 4, 0x441350
    bool getBool() const override;                                              // slot 14, 0x43e980

    bool m_value;               // +0x18
};

class OmJsonObject : public OmJsonBase {
public:
    // Inline: parseObject expands it.
    OmJsonObject(const OmJsonLocation &location) : OmJsonBase(location) {}

    Type getType() const override { return TYPE_OBJECT; }                       // slot 2, 0x43eb40
    String toString(int indent) const override;                                 // slot 3, 0x43e5b0
    String toJson() const override;                                             // slot 4, 0x441520
    String toJsonIndented(int indent) const override;                           // slot 5, 0x441b30
    ref_ptr<OmJsonBase> getMember(const String &name) override;                // slot 9, 0x43eb80
    void setMember(const String &name, const ref_ptr<OmJsonBase> &value) override;  // slot 10, 0x440f40
    void setIntegerMember(const String &name, const unsigned long long &value,
                          const OmJsonLocation &location) override;             // slot 11, 0x440dd0
    void setStringMember(const String &name, const String &value,
                         const OmJsonLocation &location) override;              // slot 12, 0x440e80
    const OmJsonMembers &getMembers() const override { return m_members; }     // slot 13, 0x439e00

    // getMember looks a name up with operator[]: a name it does not have
    // gets a null member.
    OmJsonMembers m_members;    // +0x18
};

class OmJsonArray : public OmJsonBase {
public:
    // Inline: parseArray expands it.
    OmJsonArray(const OmJsonLocation &location) : OmJsonBase(location) {}

    Type getType() const override;                                              // slot 2, 0x43eb10
    String toString(int indent) const override;                                 // slot 3, 0x43e1f0
    String toJson() const override;                                             // slot 4, 0x4411f0
    String toJsonIndented(int indent) const override;                           // slot 5, 0x441820
    unsigned int getCount() const override;                                     // slot 6, 0x43e9a0
    ref_ptr<OmJsonBase> getElement(unsigned int index) const override;          // slot 7, 0x43e910
    void addElement(const ref_ptr<OmJsonBase> &element) override;               // slot 8, 0x440d90

    std::vector<ref_ptr<OmJsonBase> > m_elements;  // +0x18
};

inline void OmJson::makeObject(const OmJsonLocation &location)
{
    m_value = new OmJsonObject(location);
}

inline void OmJson::makeString(const String &value, const OmJsonLocation &location)
{
    m_value = new OmJsonString(value, location);
}

inline void OmJson::makeInteger(int value, const OmJsonLocation &location)
{
    m_value = new OmJsonInteger(value, location);
}

inline void OmJson::makeArray(const OmJsonLocation &location)
{
    m_value = new OmJsonArray(location);
}

template <class T>
void OmJson::setIntegerMember(const String &name, const T &value, const OmJsonLocation &location)
{
    m_value.pointer->setMember(name, OmJson(ref_ptr<OmJsonBase>(new OmJsonInteger(value, location))).m_value);
}

// The bytes of a text in memory, read one character at a time
// (OmDataStream<char>, by RTTI). 0x10 bytes; its one virtual function says
// whether it is at its end (0x43eb00).
template <class T>
class OmDataStream {
public:
    OmDataStream(const T *data, unsigned int size) : m_position(0), m_data(data), m_size(size) {}

    virtual bool isAtEnd() const { return m_position >= m_size; }              // slot 0

    // The next byte, -1 at the end.
    int readByte()
    {
        if (m_position < m_size) {
            T c = m_data[m_position];
            m_position++;
            return c;
        }
        return -1;
    }
    // The next character, decoded from UTF-8: -2 for one that is not valid,
    // and at the end.
    int readCharacter();                        // 0x4423a0
    int readMultibyteCharacter(int first);      // 0x442240
    // A byte that continues a character: its six bits, -2 for another.
    int readContinuation();                     // 0x4424a0

    unsigned int m_position;    // +0x4
    const T *m_data;            // +0x8
    unsigned int m_size;        // +0xc
};

template <class T>
int OmDataStream<T>::readCharacter()
{
    int c = readByte();
    if ((char)c < 0)
        return readMultibyteCharacter(c);
    return c;
}

template <class T>
int OmDataStream<T>::readMultibyteCharacter(int first)
{
    if ((first & 0xe0) == 0xc0) {
        int second = readByte();
        if ((second & 0xc0) == 0x80) {
            int code = (first & 0x1f) << 6 | second & 0x3f;
            return code >= 0x80 ? code : -2;
        }
    }
    else if ((first & 0xf0) == 0xe0) {
        int second = readByte();
        int bits1 = (second & 0xc0) == 0x80 ? second & 0x3f : -2;
        int third = readByte();
        int bits2 = (third & 0xc0) == 0x80 ? third & 0x3f : -2;
        if ((bits1 | bits2) >= 0) {
            int code = ((first & 0xf) << 6 | bits1) << 6 | bits2;
            if (code < 0x800 || !(code < 0xd800 || code > 0xdfff))
                code = -2;
            return code;
        }
    }
    else if ((first & 0xf8) == 0xf0) {
        int bits1 = readContinuation();
        int bits2 = readContinuation();
        int bits3 = readContinuation();
        // TODO(decomp): four-byte characters keep four bits of the first
        // byte (not three) and are offset by 0x10000; as in the executable.
        if ((bits1 | bits2 | bits3) >= 0)
            return ((((first & 0xf) << 6 | bits1) << 6 | bits2) << 6 | bits3) + 0x10000;
    }
    return -2;
}

template <class T>
int OmDataStream<T>::readContinuation()
{
    int c = readByte();
    if ((c & 0xc0) == 0x80)
        return c & 0x3f;
    return -2;
}

// The characters of a text one by one, with the place of the current one.
// 0x24 bytes, copied by value: a parser keeps its own copy, and acceptWord
// tries a word on a copy.
class OmJsonTokenizer {
public:
    // Reads the first character.
    OmJsonTokenizer(const OmDataStream<char> &stream, std::vector<wchar_t> *text,
                    const String *source);                                      // 0x43d690

    // The current character, and whether there is one (none at the end).
    wchar_t getCurrent() const;                                                 // 0x440d60 (folded)
    bool peek(wchar_t *c) const;                                                // 0x440d70
    // Moves on to the next character; false at the end.
    bool next();                                                                // 0x43ee20
    // Counts the current character into the line and the column.
    void updatePosition();                                                      // 0x43e1d0
    unsigned int getColumn() const;                                             // 0x43e990
    unsigned int getLine() const;                                               // 0x43eaf0 (folded)
    // The name of the text; an empty one when it has none.
    String getSource() const;                                                   // 0x43ea20
    // The characters of the string read last (m_text), from UTF-16 to UTF-8.
    String getText() const;                                                     // 0x440f80
    // The empty name, a static of its own (0xad13c8).
    static const String &emptySource();                                         // 0x442150

    OmDataStream<char> m_stream;    // +0x0
    wchar_t m_current;              // +0x10
    bool m_atEnd;                   // +0x12
    unsigned int m_column;          // +0x14
    unsigned int m_line;            // +0x18
    const String *m_source;         // +0x1c
    std::vector<wchar_t> *m_text;   // +0x20, what parseString collects
};

// The text a parser reads: its name, its bytes and the buffer of its strings.
// 0x5c bytes.
class OmJsonInput {
public:
    OmJsonInput(const char *data, unsigned int size, const String &source = String());   // 0x43da00

    String m_source;                // +0x0
    OmDataStream<char> m_data;      // +0xc
    OmDataStream<char> m_stream;    // +0x1c
    std::vector<wchar_t> m_text;    // +0x2c
    OmJsonTokenizer m_tokenizer;    // +0x38
};

// Makes a tree of values of a text. 0x3c bytes.
class OmJsonParser {
public:
    OmJsonParser(const OmJsonTokenizer &tokenizer);                             // 0x43d5d0

    // Reads the value of the text into `value`; false, with the error, when
    // the text is not JSON.
    bool parse(ref_ptr<OmJsonBase> &value);                                    // 0x43f550
    // The error of the last parse.
    String getError() const;                                                    // 0x43e9b0

    // A value of each kind; the reader is past its first character for an
    // object, an array and a string.
    bool parseValue(ref_ptr<OmJsonBase> &value);                               // 0x440a80
    bool parseObject(ref_ptr<OmJsonBase> &value);                              // 0x4400d0
    bool parseArray(ref_ptr<OmJsonBase> &value);                               // 0x43f670
    bool parseString(ref_ptr<OmJsonBase> &value);                              // 0x4405b0
    bool parseNumber(ref_ptr<OmJsonBase> &value);                              // 0x43f9f0
    // The four hexadecimal digits of a \u in a string.
    bool parseUnicodeEscape(wchar_t *c);                                        // 0x440930
    // The place of the current character.
    OmJsonLocation getLocation() const;                                         // 0x43ec60
    // Keeps the message, with the line and the column, as the error; false.
    bool error(const String &message);                                          // 0x43ed20
    bool unexpectedEof();                                                       // 0x43e880

    String m_error;                 // +0x0
    OmJsonTokenizer m_tokenizer;    // +0xc
    std::vector<char> unk_0x30;     // +0x30, not used by the reader
};

// Reads the file of a path into a tree of values: a failure when the file
// cannot be read ("%s %s": the error and the path) or is not JSON.
Result loadJsonFile(const String &path, OmJson &json);            // 0x43ee50
// The same for JSON text in memory, ended by a NUL.
Result loadJsonText(const char *text, OmJson &json);              // 0x43f2a0

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(OmJsonLocation, m_line) == 0xc, "");
static_assert(offsetof(OmJsonLocation, m_column) == 0xe, "");
static_assert(sizeof(OmJsonLocation) == 0x10, "");
static_assert(sizeof(OmJsonMembers) == 0x20, "");
static_assert(offsetof(OmJsonBase, m_location) == 0x8, "");
static_assert(sizeof(OmJsonBase) == 0x18, "");
static_assert(sizeof(OmJson) == 0x4, "");
static_assert(sizeof(OmJsonNull) == 0x18, "");
static_assert(sizeof(OmJsonString) == 0x24, "");
static_assert(sizeof(OmJsonInteger) == 0x20, "");
static_assert(sizeof(OmJsonReal) == 0x20, "");
static_assert(sizeof(OmJsonBoolean) == 0x1c, "");
static_assert(sizeof(OmJsonObject) == 0x38, "");
static_assert(sizeof(OmJsonArray) == 0x24, "");
static_assert(sizeof(OmDataStream<char>) == 0x10, "");
static_assert(offsetof(OmJsonTokenizer, m_current) == 0x10, "");
static_assert(offsetof(OmJsonTokenizer, m_atEnd) == 0x12, "");
static_assert(offsetof(OmJsonTokenizer, m_column) == 0x14, "");
static_assert(offsetof(OmJsonTokenizer, m_line) == 0x18, "");
static_assert(offsetof(OmJsonTokenizer, m_text) == 0x20, "");
static_assert(sizeof(OmJsonTokenizer) == 0x24, "");
static_assert(offsetof(OmJsonInput, m_tokenizer) == 0x38, "");
static_assert(sizeof(OmJsonInput) == 0x5c, "");
static_assert(offsetof(OmJsonParser, m_tokenizer) == 0xc, "");
static_assert(offsetof(OmJsonParser, unk_0x30) == 0x30, "");
static_assert(sizeof(OmJsonParser) == 0x3c, "");
#endif

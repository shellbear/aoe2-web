// stringlist.cpp: see stringlist.h.
//
// The file runs from 0x42fe80 to 0x431d60, between engine/core/strformat.cpp
// and engine/strings/strings.cpp (whose first function is Min<unsigned
// int>, 0x431d60). The compiler emitted its functions in the order of their
// decorated names: the instances of templates first (`??$`, 0x42fe80 to
// 0x430780), then the constructors (0x430870 to 0x430bf0), the destructors
// (0x430cb0 to 0x430eb0), the deleting destructors of the two
// std::_Ref_count_obj (0x430f10, 0x430f30), StringList's functions with an
// upper-case name (0x430f50 to 0x431790, String::EqualsNoCase among them),
// the standard library's `?_...` members and its lower-case ones, and get.
// Its data: nothing of its own ("" is shared, 0x9ae6b0).
//
// Much of the span is other files' inline code that this file was the first
// to need, and functions of this file the linker dropped: TFile::Read and
// Write of one 4-byte value (0x42fe80, 0x42fee0, which the Definitive
// Edition's reading and writing of the list in a file call; this build's
// copies of those are gone) and Result's out-of-line copies (result.h).
//
// TFile::Read<T>(T *) and Write<T>(const T *) of a 4-byte T (0x42fe80,
// 0x42fee0) are claimed below by explicit instantiation.
//
// Not written here, as they come from templates, from other headers or
// from the compiler:
//   0x42ff40 to 0x430750   std::vector<std::string>::_Assign_range, copying
//                          and destroying ranges, _Emplace_reallocate for
//                          std::vector<String> and for std::vector<
//                          std::shared_ptr<Result::FailureDescription>>,
//                          construct
//   0x430780               std::make_shared<Result::FailureInfo>()
//   0x430870               std::vector<String>::vector(size_type)
//   0x430920, 0x430a20     Result's copy constructor and its constructor of
//                          a failure (engine/result.h; the copy constructor
//                          is claimed below, the other in strings.cpp, whose
//                          compile calls it as this file's does not)
//   0x430c60               the destruction of a range of String, which only
//                          the unwinding calls
//   0x430cb0               ref_ptr<T>::~ref_ptr (engine/core/refcounted.h)
//   0x430d00, 0x430dd0     the destructors of the vectors of Result::FailureInfo
//   0x430e60               Result::Location's destructor (the linker folded
//                          many destructors of one std::string to it;
//                          claimed in strings.cpp)
//   0x430f10, 0x430f30     the deleting destructors of std::_Ref_count_obj<
//                          Result::FailureDescription> and <FailureInfo>
//   0x431890 to 0x431cb0   std::vector's _Change_array, _Destroy and _Tidy,
//                          _Udefault, allocate, deallocate and erase;
//                          std::_Ref_count_obj's _Delete_this, _Destroy and
//                          _Get_deleter (0x431920 and 0x431a20 are folded with
//                          other classes')

#include "engine/strings/stringlist.h"

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// 0x42fe80
// TFile's read of one 4-byte value (engine/filesystem.h; unsigned int's and
// int's are the same code).
template
Result TFile::Read<int>(int *value);

// 0x42fee0
template
Result TFile::Write<int>(const int *value);

// 0x430920
// Result's copy constructor (inline in engine/result.h): the copy this file
// calls.
KEPT_OUT_OF_LINE_CALLED(Result::Result);

// 0x430bf0
StringList::StringList() : m_Strings(0), unk_0xc(0), unk_0x18(0)
{
}

// 0x430cb0
// ref_ptr<T>'s destructor (engine/core/refcounted.h), the instance kept out
// of line here (one body for every T).
template
ref_ptr<TFile>::~ref_ptr();

// 0x430eb0
StringList::~StringList()
{
}

// 0x430f50
int StringList::Add(const String &text, const String &other)
{
    m_Strings.push_back(text);
    unk_0xc.push_back(other);
    return m_Strings.size() - 1;
}

// 0x430fe0
int StringList::Add(const String &text)
{
    return Add(text, String());
}

// 0x431060
int StringList::Add(const char *text)
{
    return Add(String(text), String(""));
}

// 0x431120
void StringList::Append(const String &text)
{
    Add(text);
}

// 0x431130
void StringList::Append(const char *text)
{
    Add(text);
}

// 0x431140
void StringList::Clear()
{
    m_Strings.clear();
    unk_0xc.clear();
}

// String::EqualsNoCase(const char *) (inline in engine/strings/strings.h)
// as FindNoCase below calls it: the copy the compiler kept out of line
// (claimed here and called from FindNoCase, as the
// executable does, through this derived struct). The same code, called.
struct OutOfLineString : String {
    __declspec(noinline) bool EqualsNoCase(const char *text) const;
};

// 0x431190
bool OutOfLineString::EqualsNoCase(const char *text) const
{
    return String::EqualsNoCase(text);
}

// 0x431200
bool StringList::ExtractWords(const String &text, bool append, bool quotes)
{
    if (!append)
        Clear();
    if (text.Length() == 0)
        return false;
    bool found = false;
    String word;
    unsigned int position = 0;
    while (position < text.Length()) {
        unsigned int start = text.FindNonSpace(position);
        if (start == (unsigned int)-1)
            break;
        if (quotes && text[start] == '"') {
            // The closing quote is the next one no '\' stands in front of.
            unsigned int end = start;
            do {
                end = text.FindChar('"', end + 1);
                if (end == (unsigned int)-1)
                    break;
            } while (text[end - 1] == '\\');
            if (end == (unsigned int)-1) {
                // Not closed: the word runs to the end.
                if (start + 1 < text.Length()) {
                    word.Assign(text.cString() + start + 1, text.Length() - start - 1);
                    Append(word);
                } else {
                    Append("");
                }
                position = text.Length();
            } else if (end - start > 1) {
                word.Assign(text.cString() + 1 + start, end - start - 1);
                Append(word);
                position = end + 1;
            } else {
                Append("");
                position = end + 1;
            }
        } else {
            unsigned int end = text.FindSpace(start);
            if (end == (unsigned int)-1)
                end = text.Length();
            word.Assign(text.cString() + start, end - start);
            Append(word);
            position = end;
        }
        found = true;
    }
    return found;
}

// 0x4313d0
int StringList::Find(const char *text) const
{
    if (text != NULL && *text != 0) {
        for (unsigned int i = 0; i < m_Strings.size(); i++) {
            if (m_Strings[i] == text)
                return i;
        }
    }
    return -1;
}

// 0x431460
// The executable calls String::EqualsNoCase's copy out of line (0x431190,
// in this file), which the compiler here inlined (0.73): called through
// OutOfLineString above (exact).
int StringList::FindNoCase(const String &text) const
{
    if (text.Length() != 0) {
        for (unsigned int i = 0; i < m_Strings.size(); i++) {
            if (static_cast<const OutOfLineString &>(m_Strings[i]).EqualsNoCase(text.cString()))
                return i;
        }
    }
    return -1;
}

// 0x4314e0
// The file is opened for reading with the options 0x1204. Whether it is at
// its end is TFile::IsEOF (0x826050), which the executable inlines here, so
// it is written out: IsEOF is likely inline in the original's header, its
// copy kept out of line for the two calls in filesystem.cpp. Same 0.84: the
// executable keeps the test's bool in a register and does not turn the loop
// round, and its locals lie in another order on the stack. 0.69 with
// Result's copy constructor inline (engine/result.h): the compiler
// here expands the failure's copy, where the executable calls its copy kept
// out of line (0x430920, which lies in this file's span); its inlining
// budget, not the source (layout only). The file and
// the line are one-element arrays (lever ag), both
// initialised (`{NULL}`, `{String()}`, lever ba): 0.760.
Result StringList::Load(const char *path, StoragePoint point)
{
    Clear();
    ref_ptr<TFile> file[1] = {NULL};
    {
        const Result opened = g_fileSystem->CreateFile(file, path, point, 0x1204);
        if (opened.failure)
            return opened;
        opened.inspected = true;
    }
    String line[1] = {String()};
    while (!(file[0].pointer->m_position >= file[0].pointer->m_size)) {
        if (!file[0].pointer->Read(line))
            break;
        Append(line[0]);
    }
    return Result();
}

// 0x431750
void StringList::Remove(unsigned int index)
{
    m_Strings.erase(m_Strings.begin() + index);
    unk_0xc.erase(unk_0xc.begin() + index);
}

// 0x431790
void StringList::SetLines(const char *text)
{
    Clear();
    if (text == NULL || *text == 0)
        return;
    for (;;) {
        const char *start = text;
        int length = 0;
        while (*text != '\r' && *text != '\n' && *text != 0) {
            text++;
            length++;
        }
        if (length > 0 || *text != 0) {
            String line;
            line.Assign(start, length);
            Add(line);
        }
        if (*text == '\r') {
            if (text[1] == '\n')
                text += 2;
            else
                text++;
        } else if (*text == 0) {
            break;
        } else {
            text++;
        }
    }
}

// 0x431d20
const String *StringList::get(unsigned int index) const
{
    if (index < m_Strings.size())
        return &m_Strings[index];
    return NULL;
}

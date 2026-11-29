// keyvaluefileparser.cpp: the reader of the key-value files
// (keyvaluefileparser.h).
//
// The unit runs from 0x4430a0 to 0x443dd0. In front of it, 0x443060 is a
// std::allocator<T>::deallocate (T of 32 bytes), whose decorated name sorts
// behind this file's first; behind it, keyvaluestringtable.cpp starts with
// templates whose names sort in front of this file's last. Its functions lie
// in the order of their decorated names:
//   0x4430a0               std::vector<char>::_Emplace_reallocate (push_back)
//   0x443200, 0x4432d0     formatString<unsigned int> and
//                          formatString<unsigned int, int> (the header's)
//   0x4433b0               the constructor
//   0x443430               std::unique_ptr<char[]>'s destructor, kept out of
//                          line for unwinding
//   0x443440               std::unique_ptr<std::vector<char> >'s destructor,
//                          kept out of line for Open's unwinding
//   0x4434d0, 0x4439a0     GetNextLine, Open
//   0x443c10               std::string::reserve
//   0x443d80, 0x443d90     __local_stdio_printf_options and _snprintf, the C
//                          runtime's inline functions: this file is the first
//                          to call _snprintf
// Its data are the texts of its messages (0x9af2c0 to 0x9af428).
//
// Differences from the executable that are understood (tools/compare.py): the
// constructor stores two of its members later (same 0.91 with the
// destructor of 0x443430, which lies inside its span in analysis); Open
// keeps the address of its result in one stack slot where the executable
// keeps two (0.89). Both are the compiler's allocation, with the same
// instructions otherwise.

// _snprintf, as the original calls it (the secure C runtime would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "engine/localization/common/keyvaluefileparser.h"

#include <stdlib.h>
#include <string.h>

#include <memory>
#include <string>
#include <vector>

#include "engine/core/log.h"
#include "engine/localization/common/filesystemproxy.h"
#include "engine/result.h"

namespace {

// Hands a message to a log. Ours: the executable takes the log from the
// parser before it formats the message, as this helper makes the compiler
// do; how the original wrote the six reports is not known.
inline void Report(LogProxy *log, const std::string &text)
{
    log->log(text.c_str());
}

}  // namespace

// 0x443200
template
std::string formatString<unsigned int>(const char *format, unsigned int);

// 0x4432d0
template
std::string formatString<unsigned int, int>(const char *format, unsigned int, int);

// 0x4433b0
KeyValueFileParser::KeyValueFileParser(FileSystemProxy *fileSystem, LogProxy *log, int mode)
    : m_text(NULL), m_size(0), m_cursor(NULL), m_line(0), m_mode(mode), m_log(log), m_fileSystem(fileSystem)
{
}

// 0x4434d0
// The key is letters, digits and '_' up to the first blank. The text is
// copied down over itself with its escapes (\n, \t, \\, \" and \')
// resolved. A '%' is copied as it is, whatever follows it.
bool KeyValueFileParser::GetNextLine(char **key, char **value, char **comment, std::vector<char> *formats,
                                     bool *formatsValid)
{
    *key = NULL;
    *value = NULL;
    if (comment != NULL)
        *comment = NULL;
    if (formatsValid != NULL)
        *formatsValid = true;

    // The line runs to a CR, an LF, a CR LF or the 0 behind the file, and
    // the next one starts behind that.
    char *line = m_cursor;
    char *end;
    ++m_line;
    for (;;) {
        if (*m_cursor == '\0') {
            end = m_cursor++;
            break;
        }
        if (*m_cursor == '\r') {
            end = m_cursor++;
            if (*m_cursor == '\n')
                ++m_cursor;
            break;
        }
        if (*m_cursor == '\n') {
            end = m_cursor++;
            break;
        }
        ++m_cursor;
    }

    // The blanks at both ends are cut. The 0 that ends the line goes where
    // the line ended before the last blank was cut: one blank stays in front
    // of it when any was.
    while ((*line == ' ' || *line == '\t') && line < end)
        ++line;
    char *terminator = end;
    while (end > line && (end[-1] == ' ' || end[-1] == '\t')) {
        terminator = end;
        --end;
    }
    *terminator = '\0';
    unsigned int length = end - line;
    if (length == 0)
        return true;
    if (length >= 2 && line[0] == '/' && line[1] == '/') {
        if (comment != NULL)
            *comment = line + 2;
        return true;
    }

    char *cursor = line;
    for (;;) {
        if (*cursor == ' ' || *cursor == '\t')
            break;
        if (!(*cursor >= '0' && *cursor <= '9') && !(*cursor >= 'A' && *cursor <= 'Z')
            && !(*cursor >= 'a' && *cursor <= 'z') && *cursor != '_') {
            Report(m_log, formatString("Not a valid key char Line:%d, Column:%d\n", m_line, cursor - line));
            return false;
        }
        ++cursor;
    }
    *cursor = '\0';
    *key = line;
    char *quote = cursor + 1;
    while (*quote == ' ' || *quote == '\t')
        ++quote;
    if (quote >= end) {
        Report(m_log, formatString("Unexpected end of line, parsing value Line:%d, Column:%d\n", m_line,
                                   quote - line));
        return false;
    }
    if (*quote != '"') {
        Report(m_log, formatString("Value doesn't start with a \":%d, Column:%d\n", m_line, quote - line));
        return false;
    }

    char *text = quote + 1;
    char *source = text;
    char *target = text;
    while (*source != '"') {
        if (source >= end) {
            Report(m_log,
                   formatString("Unexpected end of line parsing value (missing closing quote) \":%d, Column:%d\n",
                                m_line, source - line));
            if (m_mode == 1)
                return false;
            break;
        }
        char c = *source;
        if (c == '\\') {
            switch (source[1]) {
            case 'n':
                *target = '\n';
                break;
            case 't':
                *target = '\t';
                break;
            case '\\':
                *target = '\\';
                break;
            case '"':
                *target = '"';
                break;
            case '\'':
                *target = '\'';
                break;
            default:
                Report(m_log, formatString("Not a valid escape character Line:%d, Column:%d\n", m_line,
                                           source - line + 1));
                return false;
            }
            ++source;
        } else {
            *target = c;
            if (c == '%') {
                char specifier = source[1];
                switch (specifier) {
                case '%':
                case 'c':
                case 'd':
                case 'i':
                case 's':
                    if (formats != NULL)
                        formats->push_back(specifier);
                    break;
                default:
                    if (formatsValid != NULL)
                        *formatsValid = false;
                    break;
                }
            }
        }
        ++source;
        ++target;
    }
    *target = '\0';
    *value = text;

    // Behind the closing quotation mark only blanks and a comment may
    // follow. A text that ran to the end of the line has nothing behind it.
    if (source == end)
        return true;
    char *rest = source + 1;
    while ((*rest == ' ' || *rest == '\t') && rest < end)
        ++rest;
    length = end - rest;
    if (length == 0)
        return true;
    if (length >= 2 && rest[0] == '/' && rest[1] == '/') {
        if (comment != NULL)
            *comment = rest + 2;
        return true;
    }
    Report(m_log, formatString("Extra non whitespace junk an end of line (or badly escaped string) Line:%d\n",
                               m_line));
    return false;
}

// 0x4439a0
// The buffer is cleared before the file is read into it. A failure of the
// file system is returned as it is.
Result KeyValueFileParser::Open(const char *path)
{
    // TODO(decomp): never set nor read; only its unwinding is left.
    std::unique_ptr<std::vector<char> > unused;
    unsigned int size = 0;
    {
        Result result = m_fileSystem->getFileSize(path, &size);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    m_buffer = std::make_unique<char[]>(size + 1);
    {
        Result result = m_fileSystem->readFile(path, m_buffer.get(), size);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    m_buffer[size] = '\0';
    m_text = m_buffer.get();
    m_size = size + 1;
    m_cursor = m_buffer.get();
    return Result();
}

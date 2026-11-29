// result.cpp: see result.h.
//
// Result's own file runs from 0x465ab0 to 0x4665f0: behind a file that ends
// with stdserializer.h's helpers (0x4658b0) and in front of one that starts
// with a constructor (0x4665f0). Its functions lie in the order of their
// decorated names: the test of a std::shared_ptr<FailureInfo> against null
// (0x465ab0, a library template, called), std::string's constructor from a
// text (0x465ac0, kept out of line), the constructor with a formatted message
// (0x465be0), Location::description (0x465e30), Result::description
// (0x465f30) and std::vector<char>::resize (0x4664b0), whose user in this
// file the linker dropped. Its data are "%s(%d): " (0x9b061c) and "Success"
// (0x9b0628).
//
// Defined here as well, at its own address: onFailure, which the linker
// folded with the other empty functions. The three inline functions of
// result.h with copies out of line (the copy constructor's 0x430920, which
// result.h explains, 0x430a20, 0x44b900) are the same bytes as the executable's when they
// are compiled out of line in a file like the one that holds each (one user
// of std::make_shared<FailureDescription> for the first, two for the
// second: the compiler inlines it where it has one user).
//
// The executable's file had more users of std::string's constructor from a
// text and of std::string::reserve (functions the linker dropped; one used
// std::vector<char>::resize), so its compiler kept both out of line; here
// they are declared made elsewhere (LIBRARY_INSTANCE below), which gives the
// executable's calls (without it, 0x465be0 0.91, 0x465e30 0.89,
// 0x465f30 0.77).
//
// Not written, as they come from templates or from the compiler:
//   0x430780               std::make_shared<Result::FailureInfo>()
//   0x430920               the copy constructor's copy, inline in result.h
//   0x430160, 0x430330,    the members of std::vector<std::shared_ptr<
//   0x430660, 0x430720,    FailureDescription>> and of std::vector<
//   0x430d00, 0x430dd0,    std::shared_ptr<CallEntry>> that Result needs,
//   0x430e60, 0x431a00,    Location's destructor, std::_Ref_count_obj's
//   0x430f10, 0x430f30,    functions (0x431920 and 0x431a20 are folded with
//   0x431920 to 0x431a20   others'), all in engine/strings/stringlist.cpp's span
//   0x44a120 to 0x44a650   the same that prependFailure needs, in
//                          engine/reflect/reflect.cpp's span (0x44a650 is
//                          std::make_shared<FailureDescription>)
//   0x465ab0, 0x465ac0,    in this file (see above)
//   0x4664b0

#include "engine/result.h"

#include <stdarg.h>
#include <stdio.h>

#include "engine/core/strformat.h"
#include "libraryinstances.h"

// The executable calls std::string::reserve (0x443c10) and the constructor
// from a text (0x465ac0) out of line (lever aj): 0x465be0 0.907,
// 0x465e30 0.891 and 0x465f30 0.773 to exact or 1.000.
LIBRARY_INSTANCE(void std::basic_string<char, std::char_traits<char>, std::allocator<char> >::reserve(size_t))
LIBRARY_INSTANCE(std::basic_string<char, std::char_traits<char>, std::allocator<char> >::basic_string(const char *))

namespace {

// The executable formats with FormatToBuffer and a size of 0x1000, whatever
// the buffer's size, at 200 of its 202 calls of it: a helper that is inlined
// everywhere and takes its arguments by value, whose header is not known.
inline unsigned int FormatPlace(char *buffer, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

}  // namespace

// 0x44a090
void Result::onFailure()
{
}

// 0x465be0
// The place is formatted into a buffer that nothing reads.
Result::Result(int unused, const char *file, int line, const char *format, ...)
    : failure(std::make_shared<FailureInfo>()), inspected(false)
{
    char place[1024];
    FormatPlace(place, "%s(%d): ", file, line);
    char message[2048];
    va_list arguments;
    va_start(arguments, format);
    vsprintf_s(message, sizeof(message), format, arguments);
    va_end(arguments);
    failure->descriptions.push_back(std::make_shared<FailureDescription>(file, line, message));
}

// 0x465e30
std::string Result::Location::description() const
{
    if (file.empty())
        return "";
    char text[1024];
    FormatPlace(text, "%s(%d): ", file.c_str(), line);
    return text;
}

// 0x465f30
std::string Result::description() const
{
    if (failure == nullptr)
        return "Success";
    std::string text;
    for (const std::string &line : lines)
        text += line + "\n";
    for (const std::shared_ptr<FailureDescription> &description : failure->descriptions) {
        text += description->message + "\n";
        text += description->location.description() + "\n";
    }
    text += "\n";
    for (const std::shared_ptr<CallEntry> &call : failure->calls) {
        text += call->location.description();
        text += call->expression + "\n";
    }
    return text;
}

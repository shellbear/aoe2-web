// Result: the value every fallible engine call returns. Success holds no
// failure; a failure holds what went wrong and where, and the lines of text
// gathered on its way up.
//
// Original path: not known (the Definitive Edition's placeholder is
// Engine/Result.cpp). The class and its nested FailureInfo and
// FailureDescription are named by RTTI (std::_Ref_count_obj<Result::
// FailureInfo>, <Result::FailureDescription>); CallEntry is the Definitive
// Edition's name, recovered there from RTTI, and fits where this build's
// compiler put its vector's destructor (0x430d00, in front of the one of
// FailureDescription's). The layout is the Definitive Edition's at half the
// pointer size, except that this build keeps a failure's file and line in a
// Location of their own, which both the failure and the call entry hold. The
// member names are ours.
//
// Where the executable has the functions (engine/result.cpp says more):
// Result's own file is 0x465ab0 to 0x4665f0. The constructor of a failure
// with a message and prependFailure are inline (defined in the class); the
// compiler inlines them at almost no call (reflect.cpp's 0x44b780 inlines the
// first) and keeps copies out of line in the first files that needed them:
// 0x430a20 in engine/strings/stringlist.cpp's span, 0x44b900 in
// engine/reflect/reflect.cpp's. The copy constructor is inline too (its
// copy, 0x430920, lies in stringlist.cpp's span as well, and the Definitive
// Edition has it inline), and there is no move constructor: measured
// over the whole tree (13 functions raised, among them the
// master objects' constructors from 0.70 to exact; 4 lowered by about 0.1,
// noted at them, where the compiler's inlining budget now expands a copy
// the executable calls, or the reverse).

#pragma once

#include <stddef.h>

#include <memory>
#include <string>
#include <vector>

class Result {
public:
    // A place in the source: a file and a line. Its destructor is inline;
    // 0x430e60 is the copy the compiler kept out of line for unwinding (the
    // linker folded many destructors of one std::string to it).
    struct Location {
        Location(const char *file, int line) : file(file), line(line) {}

        // 0x465e30: "file(line): ", or nothing for a place without a file.
        std::string description() const;

        std::string file;   // +0x0
        int line;           // +0x18
    };

    // What went wrong, and where.
    struct FailureDescription {
        FailureDescription(const char *file, int line, const char *message)
            : location(file, line), message(message)
        {
        }

        Location location;      // +0x0
        std::string message;    // +0x1c
    };

    // A checked call a failure passed on its way up: the text of the call
    // and its place. Nothing in this build makes one (there is no
    // std::_Ref_count_obj<Result::CallEntry>), but description() lists them.
    struct CallEntry {
        std::string expression; // +0x0
        Location location;      // +0x18
    };

    // Shared by the copies of a failed result. Value-initialised by
    // std::make_shared (0x430780, kept out of line).
    struct FailureInfo {
        std::vector<std::shared_ptr<FailureDescription>> descriptions;  // +0x0, the most recent first
        std::vector<std::shared_ptr<CallEntry>> calls;                  // +0xc
    };

    Result() : inspected(false) {}
    // A success that names the place it was made; the place is not kept.
    // Inline, and kept out of line (0x4327c0, in strings.cpp) where the
    // compiler calls it.
    Result(const char *file, int line) : inspected(false) {}
    // A failure with a message, made at a place. It leaves `inspected` as
    // it is. 0x430a20 is the copy kept out of line.
    Result(const char *file, int line, const char *message) : failure(std::make_shared<FailureInfo>())
    {
        failure->descriptions.push_back(std::make_shared<FailureDescription>(file, line, message));
        onFailure();
    }
    // 0x465be0 (__cdecl): a failure with a message formatted as printf does.
    // The first argument is not read.
    Result(int unused, const char *file, int line, const char *format, ...);
    // Copying marks the source as inspected and the copy as not. Inline:
    // the compiler expands it at some calls (a returned local's copy, most
    // often) and calls its copy kept out of line, 0x430920, at others (see
    // above). Being user-declared, it leaves Result without a move
    // constructor: a returned local is copied.
    Result(const Result &other) : inspected(false)
    {
        failure = other.failure;
        lines = other.lines;
        other.inspected = true;
    }

    Result &operator=(const Result &other)
    {
        other.inspected = true;
        failure = other.failure;
        lines = other.lines;
        inspected = false;
        return *this;
    }

    // Whether the call succeeded. The result counts as inspected afterwards.
    operator bool() const
    {
        bool succeeded = !failure;
        inspected = true;
        return succeeded;
    }

    // Whether the call failed (`if (!result)`). The result counts as
    // inspected afterwards. The executable tests a failure as
    // `cmp failure, 0; setne` (0x447703, 0x448865, 0x6d1670 ...), never as
    // the sete of !operator bool. Measured over the whole
    // tree: 11 functions rise (TribePopUpHelp's destructor 0.817 to exact),
    // none fall. `failure.get()`: shared_ptr's `!= nullptr` is a call.
    bool operator!() const
    {
        bool failed = failure.get() != nullptr;
        inspected = true;
        return failed;
    }

    // A failure shown in a message box (Warning); whether there was one.
    // An inline function the compiler kept out of line among
    // game/world.cpp's code (0x69a010), where it is written.
    bool warnIfFailed() const;

    // 0x465f30: the failure as text, for a message box or the log: its
    // lines, each message with its place, then the calls it passed; "Success"
    // for a success.
    std::string description() const;
    // Puts a message made at a place in front of the failure's others,
    // making the result a failure if it was not one. 0x44b900 is the copy
    // kept out of line.
    void prependFailure(const char *file, int line, const char *message)
    {
        if (failure == nullptr)
            failure = std::make_shared<FailureInfo>();
        failure->descriptions.insert(failure->descriptions.begin(),
                                     std::make_shared<FailureDescription>(file, line, message));
    }
    // 0x44a090: called once a failure is made with a message; empty (the
    // linker folded it with the other empty functions). A place for a
    // breakpoint.
    void onFailure();

    std::vector<std::string> lines;         // +0x0
    std::shared_ptr<FailureInfo> failure;   // +0xc, null on success
    mutable bool inspected;                 // +0x14
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Result::Location, line) == 0x18, "");
static_assert(sizeof(Result::Location) == 0x1c, "");
static_assert(offsetof(Result::FailureDescription, message) == 0x1c, "");
static_assert(sizeof(Result::FailureDescription) == 0x34, "");
static_assert(offsetof(Result::CallEntry, location) == 0x18, "");
static_assert(sizeof(Result::CallEntry) == 0x34, "");
static_assert(offsetof(Result::FailureInfo, calls) == 0xc, "");
static_assert(sizeof(Result::FailureInfo) == 0x18, "");
static_assert(offsetof(Result, failure) == 0xc, "");
static_assert(offsetof(Result, inspected) == 0x14, "");
static_assert(sizeof(Result) == 0x18, "");
#endif

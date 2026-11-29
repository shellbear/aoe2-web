// mainthread.cpp: the calls kept for the main thread (mainthread.h).
//
// Original path: not known (provisional). The file runs from 0x437730 to
// 0x438590: behind the date and time functions (0x4375a0 and 0x437610, whose
// file ends there) and in front of engine/filesystem/pathutils.cpp. It starts
// with instances of templates (`??$`): std::vector<std::pair<String, String>>'s
// helpers (0x437730 to 0x437d30; 0x437d30 itself is addDetail, written
// here, which later files call: a __fastcall function, so perhaps a
// template's instance too, as its place says) and std::vector<std::function<void()>>'s (0x437db0
// _Destroy_range, 0x437e20 _Emplace_reallocate, 0x438060); then the vector's
// destructor (0x4380e0), the two functions here, and the vector's _Destroy,
// _Umove, its copy and _Xlength (0x438380 to 0x438550). The file's other
// functions, which used the vector of pairs, are gone: nothing called them
// and the linker dropped them. Its static initialiser is 129 (0x4100d0),
// which only registers the queue's destructor (0x9a31d0): the queue itself
// needs no code to start empty. Its data is the queue (0xad1398).
//
// Not written here, as they come from templates or from the compiler:
//   0x437730 to 0x438060   the instances of std::vector's templates, but
//                          0x437d30 (addDetail)
//   0x4380e0               std::vector<std::function<void()>>'s destructor
//   0x438380 to 0x438550   std::vector's _Destroy, _Umove, the copy of a
//                          range and _Xlength

#include "engine/core/mainthread.h"

#include <functional>
#include <utility>
#include <vector>

// 0x437d30
// Same 0.75: the executable calls the allocator's construction of the pair
// from the two moved texts out of line (0x4379e0, an instance of the
// library's template), where this build expands it; the rest (the test for
// room, the reallocation 0x4377a0, the two destructors) is the
// executable's. The library's inlining: left.
void __fastcall addDetail(std::vector<std::pair<String, String>> &details, String name, String value)
{
    details.emplace_back(std::move(name), std::move(value));
}

// 0x4100d0 (static initialiser 129)
// The functions queued since the last run (0xad1398).
static std::vector<std::function<void()>> s_mainThreadCalls;

// 0x438190
// The queue is taken whole first, so that what the functions queue waits for
// the next call; each function is called through a copy of it.
void ProcessMainThreadCalls()
{
    std::vector<std::function<void()>> calls(std::move(s_mainThreadCalls));
    s_mainThreadCalls.clear();
    for (std::function<void()> call : calls)
        call();
}

// 0x4382e0
void QueueMainThreadCall(const std::function<void()> &call)
{
    s_mainThreadCalls.push_back(call);
}

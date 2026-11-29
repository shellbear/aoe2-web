// mainthread.h: calls kept for the main thread. Code that must not do its work
// where it is (the Steam workshop's start, which a callback of Steam can
// reach) queues a function here; the game's update runs every function queued
// since the last frame (Game::update).
//
// Original path: not known; engine/core/mainthread.h is provisional, as are
// the names, which must sort between std::vector's destructor (??1, 0x4380e0)
// and its _Destroy (0x438380): they start with a capital letter, the runner's
// in front of the queue's.

#pragma once

#include <functional>
#include <utility>
#include <vector>

#include <windows.h>

#include "engine/strings/strings.h"

// Runs the functions queued so far, first to last. A function queued while
// they run waits for the next call.
void ProcessMainThreadCalls();                              // 0x438190
// Queues a copy of a function for the next ProcessMainThreadCalls.
void QueueMainThreadCall(const std::function<void()> &call); // 0x4382e0

// Adds a name and its value to a list of details (the options' and the
// files' details the open and save screens show), each taken by value
// (0x437d30, among this file's instances of std::vector's templates). The
// executable passes the list in ecx and the two texts on the stack, which
// the function pops (`ret 0x18`): __fastcall. The Definitive Edition has
// the same function (list, name, value) without a name.
void __fastcall addDetail(std::vector<std::pair<String, String>> &details, String name, String value);

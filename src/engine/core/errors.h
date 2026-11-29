// errors.h: telling the player about an error, and the hook the error code
// asks whether the game window is being repainted.
//
// Original path: not known. The functions sit together in the engine's code,
// after the command-line handlers (0x428370 on).

#pragma once

#include <functional>
#include <string>

#include "engine/result.h"

// Replaces the function that says whether the game is repainting its window.
// WinMain installs one that asks the game.
void SetIsRepaintingCallback(std::function<bool()> callback);

// Shows the message in a "Fatal Error" box and ends the program.
void FatalError(const char *message);

// Shows the message in a "Warning" box.
void Warning(const char *message);

// A check of a call that must not fail: a failure ends the program with its
// description. Either way the result counts as inspected. (Inline: the log
// and the file system expand it.)
inline void FatalOnFailure(const Result &result)
{
    if (result.failure) {
        std::string description = result.description();
        FatalError(description.c_str());
    }
    result.inspected = true;
}

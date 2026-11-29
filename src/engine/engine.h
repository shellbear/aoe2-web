// engine.h: starting and stopping the engine. See engine.cpp.
//
// Original path: not known; engine/engine.h is provisional, and so is the
// class name Engine.

#pragma once

#include "engine/result.h"

class Engine {
public:
    // Starts the engine: the type registry, the command line and the
    // subsystems, in order. On failure what was started is stopped again.
    static Result create(const char *commandLine);
    // The part of the start that needs the file system and the mods: the
    // game calls it from its setup.
    static Result createContent();
    // Stops what create() started, in the reverse order.
    static void destroy();

private:
    // Registers the reflected types of the engine and the game.
    static void createTypes();
};

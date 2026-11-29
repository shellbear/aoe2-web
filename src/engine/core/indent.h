// indent.h: the indentation of the texts the engine describes itself with
// (the command line's help, the reflected types' descriptions): four spaces
// for each step of depth.
//
// Original path: not known; engine/core/indent.h is provisional, as are the
// names. The two functions are a file of their own between
// engine/core/errors.cpp and the log's file (the Definitive Edition has the
// same two in a unit of their own in front of Loggg's).

#pragma once

#include "engine/strings/strings.h"

// `text` with the indentation of `depth` in front of each of its lines.
String Indent(const String &text, int depth);   // 0x42b080
// Four spaces for each step of `depth`.
String Indent(int depth);                       // 0x42b1e0

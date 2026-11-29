// utf8repair.h: the repair of a text read from a file that is not UTF-8: it
// is taken to be in one of the code pages the game's old files were written
// in, and converted.
//
// Original path: not known; engine/filesystem/utf8repair.h is provisional
// (utf8repair.cpp says where the file lies). The name is ours.

#pragma once

#include <string>

#include "engine/result.h"

// Leaves a UTF-8 text as it is; converts another from the first of the code
// pages 1252, 932, 949, 1251 and 936 that takes it. A failure when none
// does.
Result RepairUtf8(std::string &text);                                  // 0x46a840

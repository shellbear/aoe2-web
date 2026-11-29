// pathutils.h: functions on the text of a path: its file's name, its
// extension, its folder.
//
// Original path: not known (provisional); the Definitive Edition knows the
// same functions as "the unit of the path functions" in front of its file
// system. No name is recovered; the names here are ours, chosen to fall in
// the order the compiler put the functions in (engine/filesystem/
// pathutils.cpp). A path's separator is '\'.

#pragma once

#include "engine/strings/strings.h"

// Appends a '\' to a path that is not empty and does not end in one.
void AppendBackslash(String &path);                         // 0x438590
// Whether a path has one of the characters " < > | \ ?.
bool ContainsInvalidCharacters(const String &path);         // 0x4385c0
// The name of a path's file without its extension.
String GetBaseName(const String &path);                     // 0x438600
// The part of a path from "workshop\content\", or else from the '\' behind
// "\game", for showing; the whole path when it has neither.
String GetDisplayPath(const String &path);                  // 0x438710
// A path's extension with its '.', or an empty text.
String GetExtension(const String &path);                    // 0x438840
// What follows a path's last '\' (the whole path when it has none).
String GetFileName(const String &path);                     // 0x4388d0
// A path up to its last '\', which it keeps (nothing when it has none).
String GetFolder(const String &path);                       // 0x438a20
// Gives a path's file another extension (with or without its '.'; an empty
// one removes it). Nothing for a null extension.
void SetExtension(String &path, const char *extension);     // 0x438b60

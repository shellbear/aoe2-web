// moviesequenceitem.cpp: MovieSequenceItem (moviesequenceitem.h). Partly
// reconstructed: only the registration with the reflection, which
// Engine::createTypes calls sixteenth, and the instances of the reflection's
// templates it makes.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it follows MissionScreenSequenceItem's functions and holds from 0x550580
// the instances, the constructor (0x550840), the registration (0x550a20) and the
// class's own functions (0x550b40 on).
//
// The class derives from SequenceItem, so it is added with
// ReflectRegistry::addClass, which finds the parent's class by its name; the
// classes without a parent are made in place.

#include "game/campaign/moviesequenceitem.h"

#include <utility>

#include "engine/reflect/reflect.h"
#include "game/game.h"

// 0x550580
template
void ReflectClass<MovieSequenceItem>::addMember<String>(String name, void (MovieSequenceItem::*set)(const String &),
    String &(MovieSequenceItem::*get)(), const String &(MovieSequenceItem::*getConst)() const);

// 0x5506d0
template
void ReflectRegistry::addClass<MovieSequenceItem>(String name, const char *parentName);

// 0x550840
MovieSequenceItem::MovieSequenceItem(String fileName) : m_fileName(std::move(fileName))
{
}

// 0x5508e0
// Same 0.77: the executable makes the empty name a function-static String
// (0xad13c8) and copies it; the default argument here makes one each time. The
// same empty String.
template
void *ReflectClass<MovieSequenceItem>::create();

// 0x550a10
template
const std::type_info &ReflectClass<MovieSequenceItem>::getTypeInfo() const;

// 0x550a20
void registerMovieSequenceItem()
{
    g_reflectRegistry->addClass<MovieSequenceItem>("MovieSequenceItem", "SequenceItem");
    reflectMember("MovieSequenceItem", "FileName", &MovieSequenceItem::setFileName, &MovieSequenceItem::getFileName,
                  &MovieSequenceItem::getFileName);
}

// 0x550b50
// A movie is a program mode of its own (MovieProgramMode), which calls onDone.
void MovieSequenceItem::play(std::function<void()> onDone, std::shared_ptr<void> keep)
{
    g_game->enterMovieMode(m_fileName, onDone);
}

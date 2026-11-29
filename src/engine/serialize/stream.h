// stream.h: the stream the game's data are read and written through.
//
// Original path: engine/serialize/stream.h is provisional, after the
// Definitive Edition's Engine/Serialize/Stream.h. Stream is the class's RTTI
// name. Its slot 4 (0x435690) lies in engine/strings/strings.cpp's code and
// is written there. The stream on an RgeFile is
// engine/filesystem/rgestream.h.

#pragma once

#include "engine/core/refcounted.h"
#include "engine/result.h"

class Stream : public RefCounted {
public:
    virtual Result Write(const void *data, unsigned int size) = 0;     // slot 2
    virtual Result Read(void *data, unsigned int size) = 0;            // slot 3
    virtual Result Skip(unsigned int size);                            // slot 4, 0x435690
};

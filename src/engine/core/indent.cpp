// indent.cpp: see indent.h.
//
// The file runs from 0x42b080 to 0x42b280: the log's file (engine/core/log.cpp)
// follows. In front of it lies the end of the compressor of the game's files
// (0x428e70 to 0x42b072, engine/compression/deflate.cpp).

#include "engine/core/indent.h"

#include "engine/strings/strings.h"

// 0x42b080
// After a line end the indentation is appended when the character just
// copied is not 0, which it never is: a text that ends with a line end gets
// an indentation behind it.
String Indent(const String &text, int depth)
{
    if (text.Length() <= 0)
        return text;
    String indentation = Indent(depth);
    const char *at = text.cString();
    String result = Indent(depth);
    for (; *at != 0; at++) {
        char c = *at;
        if (c == '\n') {
            result += '\n';
            if (*at != 0)
                result += indentation;
        }
        else
            result += c;
    }
    return result;
}

// 0x42b1e0
String Indent(int depth)
{
    String text;
    for (; depth != 0; depth--)
        text += "    ";
    return text;
}

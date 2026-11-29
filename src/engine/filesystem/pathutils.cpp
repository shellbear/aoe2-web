// pathutils.cpp: see pathutils.h.
//
// The file runs from 0x438590 to 0x438cb0, where engine/filesystem/
// filepath.cpp starts with its instances of templates. In front of it lies
// a file of templates for a std::vector of std::function<void()> and one of
// pairs of String, with two functions of a list of such functions (0x437730
// to 0x438590), behind the date and time functions (0x4375a0). Its
// functions, all here, lie in the order of their decorated names; its data
// are the characters ContainsInvalidCharacters looks for (0x9ae9cc), "."
// and the two texts of GetDisplayPath (0x9ae9d4 to 0x9ae9f4).

#include "engine/filesystem/pathutils.h"

#include "engine/strings/strings.h"

// The characters ContainsInvalidCharacters looks for (0x9ae9cc).
static const char s_invalidCharacters[] = {'"', '<', '>', '|', '\\', '?'};

// 0x438590
void AppendBackslash(String &path)
{
    unsigned int length = path.Length();
    if (length != 0 && path[length - 1] != '\\')
        path += '\\';
}

// 0x4385c0
bool ContainsInvalidCharacters(const String &path)
{
    if (path.Length() != 0) {
        for (int i = 0; i < (int)sizeof(s_invalidCharacters); i++) {
            char c = s_invalidCharacters[i];
            if (path.FindChar(c) != -1)
                return true;
        }
    }
    return false;
}

// 0x438600
String GetBaseName(const String &path)
{
    String name = GetFileName(path);
    if (name.Length() == 0)
        return name;
    int dot = name.FindReverse('.');
    if (dot == -1)
        return name;
    if (dot == 0)
        return String();
    return name.SubString(0, dot);
}

// 0x438710
String GetDisplayPath(const String &path)
{
    String shown = path;
    int found = path.FindNoCase("workshop\\content\\", 0);
    if (found != -1) {
        shown = path.SubString(found, 0);
    } else {
        found = path.FindNoCase("\\game\\", 0);
        if (found != -1)
            shown = path.SubString(found + 5, 0);
    }
    return shown;
}

// 0x438840
String GetExtension(const String &path)
{
    int dot = path.FindReverse('.');
    if (dot == -1)
        return String("");
    return path.SubString(dot, 0);
}

// 0x4388d0
String GetFileName(const String &path)
{
    String name;
    if (path.Length() == 0)
        return name;
    int slash = path.FindReverse('\\');
    if (slash == -1)
        name = path;
    else
        name = path.SubString(slash + 1, 0);
    return name;
}

// 0x438a20
String GetFolder(const String &path)
{
    String folder;
    if (path.Length() == 0)
        return folder;
    int slash = path.FindReverse('\\');
    if (slash != -1)
        folder = path.Left(slash + 1);
    return folder;
}

// 0x438b60
void SetExtension(String &path, const char *extension)
{
    if (extension == NULL)
        return;
    String dotted;
    if (*extension != 0) {
        if (*extension == '.') {
            dotted = extension;
        } else {
            dotted = ".";
            dotted += extension;
        }
    }
    unsigned int slash = path.FindReverse('\\');
    unsigned int dot = path.FindReverse('.');
    // An extension is one behind the last '\'.
    if (dot == (unsigned int)-1 || (slash != (unsigned int)-1 && dot < slash))
        path += dotted;
    else if (dot == 0)
        path = dotted;
    else
        path = path.Left(dot) + dotted;
}

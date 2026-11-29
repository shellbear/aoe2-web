// filetime.cpp: the order of the times of files and their text (FileTime,
// declared in engine/filesystem.h).
//
// Original path: not known; engine/filetime.cpp is provisional. The unit
// runs from 0x4375a0 to 0x437730: behind engine/strings/strings.cpp (which
// ends at 0x437590) and in front of engine/core/mainthread.cpp. Its two
// functions are the comparison and the text; the names are ours.

#include "engine/filesystem.h"

#include "engine/core/strformat.h"
#include "engine/strings/strings.h"

// 0x4375a0
// Year, month, day, hour, minute, then second.
bool FileTime::operator<(const FileTime &other) const
{
    if (year < other.year)
        return true;
    if (year > other.year)
        return false;
    if (month < other.month)
        return true;
    if (month > other.month)
        return false;
    if (day < other.day)
        return true;
    if (day > other.day)
        return false;
    if (hour < other.hour)
        return true;
    if (hour > other.hour)
        return false;
    if (minute < other.minute)
        return true;
    if (minute > other.minute)
        return false;
    return second < other.second;
}

// 0x437610
// "year-month-day hour:minute:second", the numbers without leading zeros.
String FileTime::toText() const
{
    return String("%d-%d-%d %d:%d:%d", year, month, day, hour, minute, second);
}

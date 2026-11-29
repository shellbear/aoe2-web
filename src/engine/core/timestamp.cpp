// timestamp.cpp: time stamps (timestamp.h).
//
// Original path: not known (provisional). The file runs from 0x426490 to
// 0x426720: it is the first of the game's code (in front of it lie the
// copies of String's constructor and destructor and of the `vector
// constructor iterator` that the linker kept), and engine/core/
// commandline.cpp follows. Its six functions lie in the order of their
// decorated names.

#include "engine/core/timestamp.h"

#include <windows.h>

#include "engine/core/strformat.h"
#include "engine/strings/strings.h"

// 0x426490
void formatSystemTime(const SYSTEMTIME *time, String *text, int style)
{
    switch (style) {
    case 1:
        text->Format("%04d-%02d-%02d-%02d-%02d-%02dUTC", time->wYear, time->wMonth, time->wDay, time->wHour,
                     time->wMinute, time->wSecond);
        break;
    default:
        text->Format("%04d.%02d.%02d %02d:%02d:%02dUTC", time->wYear, time->wMonth, time->wDay, time->wHour,
                     time->wMinute, time->wSecond);
        break;
    }
}

// 0x4265c0
void formatTimeStamp(int timeStamp, String *text, int style)
{
    SYSTEMTIME time;
    makeSystemTime(timeStamp, &time);
    formatSystemTime(&time, text, style);
}

// 0x4265f0
int getDayNumber(int timeStamp)
{
    unsigned int year = (timeStamp >> 26) & 0x1f;
    unsigned int month = (timeStamp >> 22) & 0xf;
    unsigned int day = (timeStamp >> 17) & 0x1f;
    return year * 365 + 703027 + (month * 153 + 2) / 5 + (year + 2014) / 4 + day;
}

// 0x426640
void makeSystemTime(int timeStamp, SYSTEMTIME *time)
{
    time->wYear = ((timeStamp >> 26) & 0x1f) + 2014;
    time->wMonth = (timeStamp >> 22) & 0xf;
    time->wDay = (timeStamp >> 17) & 0x1f;
    time->wHour = (timeStamp >> 12) & 0x1f;
    time->wMinute = (timeStamp >> 6) & 0x3f;
    time->wSecond = timeStamp & 0x3f;
    time->wMilliseconds = 0;
    time->wDayOfWeek = 0;
}

// 0x4266a0
int makeTimeStamp(const SYSTEMTIME *time)
{
    return (((((time->wYear - 2014) * 16 + time->wMonth) * 32 + time->wDay) * 32 + time->wHour) * 64 + time->wMinute) *
               64 +
           time->wSecond;
}

// 0x4266e0
int timeStampNow()
{
    SYSTEMTIME time;
    GetSystemTime(&time);
    return makeTimeStamp(&time);
}

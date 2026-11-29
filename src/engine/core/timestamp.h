// timestamp.h: dates and times packed into an int (a time stamp, to the
// second, in Coordinated Universal Time), and their texts. The years are
// kept in five bits, from 2014 on.
//
// Original path: not known; engine/core/timestamp.cpp is provisional. No
// name is recovered: the names are ours, chosen to sort in the order the
// functions lie in (timestamp.cpp).

#pragma once

#include <windows.h>

class String;

// 0x426490: the text of a time: "2018-08-22-14-05-09UTC" for a file name
// (`style` 1), or "2018.08.22 14:05:09UTC".
void formatSystemTime(const SYSTEMTIME *time, String *text, int style);
// 0x4265c0: the text of a time stamp, as formatSystemTime.
void formatTimeStamp(int timeStamp, String *text, int style);
// 0x4265f0: the number of the day of a time stamp, counted in days from a
// fixed day (consecutive days have consecutive numbers).
int getDayNumber(int timeStamp);
// 0x426640: the time of a time stamp (no day of the week, no
// milliseconds).
void makeSystemTime(int timeStamp, SYSTEMTIME *time);
// 0x4266a0: the time stamp of a time: from the top, the year (5 bits, from
// 2014), the month (4), the day (5), the hour (5), the minute (6) and the
// second (6).
int makeTimeStamp(const SYSTEMTIME *time);
// 0x4266e0: the time stamp of now.
int timeStampNow();

// The system's sys/stat.h, and the permissions of Visual C++'s, which the C
// runtime's _open takes for a file it makes.

#pragma once

#include_next <sys/stat.h>

#define _S_IREAD 0x0100
#define _S_IWRITE 0x0080

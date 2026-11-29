// The system's fcntl.h, and the open flags of Visual C++'s fcntl.h, which the
// C runtime's _open takes (platform/web/files.cpp turns them into the
// system's).

#pragma once

#include_next <fcntl.h>

#define _O_RDONLY 0x0000
#define _O_WRONLY 0x0001
#define _O_RDWR 0x0002
#define _O_APPEND 0x0008
#define _O_CREAT 0x0100
#define _O_TRUNC 0x0200
#define _O_EXCL 0x0400
#define _O_TEXT 0x4000
#define _O_BINARY 0x8000

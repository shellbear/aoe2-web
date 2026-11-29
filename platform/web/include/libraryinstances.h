// libraryinstances.h for the browser: the original compiler's library
// internals that platform/include/libraryinstances.h declares do not exist
// in libc++, and the browser's compiler makes its own code; nothing to declare.
#pragma once

#define LIBRARY_INSTANCE(...)

// libraryinstances.h: LIBRARY_INSTANCE(declaration) declares an instance of
// one of the original compiler's library internals (std::vector's
// _Assign_range and the like) as made elsewhere: `extern template`. Where the
// executable expands a library member at its call site but calls a helper of
// that member out of line, a source file names the helper's instance with it,
// and this compiler then calls it as the executable does (for example
// RGE_Zone_Map's vector assignment 0x888b60).
//
// The browser's library (libc++) has no such helpers:
// platform/web/include/libraryinstances.h, in front of this one there,
// defines the macro to nothing.
#pragma once

#define LIBRARY_INSTANCE(...) extern template __VA_ARGS__;

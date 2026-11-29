// temporaryaddress.h: TEMPORARY_ADDRESS(expression), the address of a
// temporary (a value a call returns), alive to the end of the full
// expression. The original compiler takes it with `&` (an extension of its
// own, warning C4238), and evaluates it in its place among a call's
// arguments; an inline function taking a reference makes it build the
// temporary before the other arguments instead (as in group.cpp).
//
// The browser's compiler refuses `&` on a temporary:
// platform/web/include/temporaryaddress.h, in front of this one there,
// takes it through an inline function.
#pragma once

#pragma warning(disable : 4238)
#define TEMPORARY_ADDRESS(expression) (&(expression))

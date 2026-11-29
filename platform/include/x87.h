// x87.h: X87(value), an operand of a float expression the executable
// computes on the x87 stack. Its x87 keeps 53 bits between operations and
// rounds to a float only at the fstp that stores the result (`call; fdivs;
// fadds; fstps` rounds once); the browser's float arithmetic rounds after
// every operation, so a chain of two or more operations can end an ulp away
// (a town centre's arrow count, for one). Wrap an operand of each
// operation of such a chain:
//
//     *projectiles = X87(getAttackRate()) / carrierRate + *projectiles;
//
// For the original compiler X87 is nothing: the source stays float and it
// emits the executable's x87 code. platform/web/include/x87.h, in front of
// this one in the browser, makes the operand a double: the chain is then
// computed in double and rounded once where it is stored to a float, as the
// x87 does (53 bits; only the exponent range differs, past float's anyway).
// Where the browser's result then meets a float again (a compare, an
// integer conversion, an argument), write the executable's fstps as a
// (float) cast; for this compiler it is a float's cast to a float, nothing.
//
// X87Float is the return type of a float function the executable returns
// unrounded (st0 straight from an operation: `call; fmuls; ret`) to a caller
// that goes on computing with it (BaseWorld::getTimeScale): float here, a
// double in the browser. Its own operations still need X87.
//
// tools/greedy/x87chain.py lists the executable's chains.
#pragma once

#define X87(value) (value)
typedef float X87Float;

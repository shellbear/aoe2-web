// x87.h for the browser: X87(value) makes the operand a double, so a float
// chain is computed at the precision the executable's x87 keeps between
// operations and rounded once where it is stored, and X87Float a double;
// see platform/include/x87.h.
#pragma once

#define X87(value) (static_cast<double>(value))
typedef double X87Float;

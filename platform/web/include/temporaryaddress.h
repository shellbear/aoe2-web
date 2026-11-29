// temporaryaddress.h for the browser: the address of a temporary through
// an inline function (its compiler refuses `&` on a temporary); see
// platform/include/temporaryaddress.h.
#pragma once

template <class T>
inline T *temporaryAddressOf(const T &value)
{
    return const_cast<T *>(&value);
}

#define TEMPORARY_ADDRESS(expression) temporaryAddressOf(expression)

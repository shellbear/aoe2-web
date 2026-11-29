// What the Microsoft C runtime gives the game beyond the standard library.

#include <eh.h>

// A crash in the browser stops the WebAssembly program; there is nothing to
// translate it into.
_se_translator_function __cdecl _set_se_translator(_se_translator_function)
{
    return NULL;
}

// The game was built with /sdl, under which the compiler zeroes an object
// before its constructor runs (docs/binary.md): members a constructor leaves
// alone are zero in the original. So memory from new is zeroed here too (and
// tools/build_web.py has the compiler zero every local variable).

#include <new>
#include <stdlib.h>

void *operator new(size_t size)
{
    void *memory = calloc(1, size != 0 ? size : 1);
    if (memory == NULL)
        throw std::bad_alloc();
    return memory;
}

void *operator new[](size_t size)
{
    return operator new(size);
}

void operator delete(void *memory) noexcept
{
    free(memory);
}

void operator delete[](void *memory) noexcept
{
    free(memory);
}

void operator delete(void *memory, size_t) noexcept
{
    free(memory);
}

void operator delete[](void *memory, size_t) noexcept
{
    free(memory);
}

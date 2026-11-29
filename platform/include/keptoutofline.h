// keptoutofline.h: KEPT_OUT_OF_LINE(Class::member) claims the copy of an
// inline function (defined in a class body or a header, not a template) that
// the executable kept out of line in a file's span: a virtual slot the
// compiler emitted for a virtual table, or a copy it called instead of
// expanding. Under the function's address comment in the .cpp of that span:
//
//     // 0x477440
//     KEPT_OUT_OF_LINE(Panel::set_enabled);
//
// tools/compare.py then scores the function the compiler emits for that
// name. The macro takes the function's address, so that this file emits its
// copy; it changes nothing else (a constant, no code). The pointer is not
// const: a const one unused is dropped with the copy of a function no code of
// the file calls (OmJson::locationText, 0x43ab90, and the font's
// writer, 0x4724a0, were never emitted). A constructor or a
// destructor, whose address cannot be taken, is claimed with
// KEPT_OUT_OF_LINE_CALLED(Class::Class) in a file that calls the copy (the
// compiler emits it there; the macro does nothing). A template's instance
// is claimed by explicit instantiation instead (docs/levers.md, br and by).
#pragma once

#define KEPT_OUT_OF_LINE_JOIN2(a, b) a##b
#define KEPT_OUT_OF_LINE_JOIN(a, b) KEPT_OUT_OF_LINE_JOIN2(a, b)
#define KEPT_OUT_OF_LINE(...) \
    static auto KEPT_OUT_OF_LINE_JOIN(keptOutOfLine_, __LINE__) = &__VA_ARGS__
#define KEPT_OUT_OF_LINE_CALLED(...) static_assert(true, "")

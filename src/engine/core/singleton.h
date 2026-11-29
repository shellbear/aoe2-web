// singleton.h: the engine's subsystems as a list of objects that create and
// destroy them in order. The engine's start (Engine::create, engine/engine.cpp)
// puts one Singleton<T> per subsystem in its list, creates them first to last
// and destroys them last to first (Engine::destroy).
//
// Original path: not known; engine/core/ is provisional. The class names are
// from RTTI (Singleton<SteamSystem>, Singleton<TErrorHandler>, ... with the
// base SingletonBase; the Definitive Edition still has SingletonBase and
// Singleton<SteamSystem>). The member names are ours.
//
// T provides two static functions, `Result create()` and `Result destroy()`,
// that make and delete its one instance. Some subsystems define them in
// their class (they are inlined into the instantiations below), others in
// their .cpp (called). The names create and destroy are ours, but fit the
// order the compiler emitted engine.cpp's functions in (by decorated name).
//
// Every instantiation lives in engine.cpp's object, the only file that makes
// singletons. Slots 2 and 3 of every Singleton<T> are folded with other code
// of the same bytes: isCreated() with other getters of a byte at +0xc
// (0x76afc0), the deleting destructor with those of other classes of 0x10
// bytes (0x4572d0). SingletonBase has no virtual table of its own in the
// executable. create and destroy are defined with their addresses in
// engine.cpp, where tools/compare.py scores them (all 59 the same bytes).

#pragma once

#include <stddef.h>

#include "engine/core/intrusivelist.h"
#include "engine/result.h"

class SingletonBase {
public:
    SingletonBase() {}

    virtual Result create() = 0;            // slot 0
    virtual Result destroy() = 0;           // slot 1
    virtual bool isCreated() const = 0;     // slot 2
    // Defaulted, not written with an empty body: the inlined constructors of
    // Singleton<T> then have no cleanup state for the base and no store of
    // its virtual table, as in the binary.
    virtual ~SingletonBase() = default;     // slot 3

    // Its links in the engine's list of singletons (engine/core/intrusivelist.h).
    IntrusiveListLink<SingletonBase> link;  // +0x4
};

template <class T>
class Singleton : public SingletonBase {
public:
    Singleton() : created(false) {}

    virtual Result create();
    virtual Result destroy();
    virtual bool isCreated() const { return created; }

    bool created;   // +0xc
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SingletonBase, link) == 0x4, "");
static_assert(sizeof(SingletonBase) == 0xc, "");
struct SingletonLayoutCheck {
    static Result create();
    static Result destroy();
};
static_assert(offsetof(Singleton<SingletonLayoutCheck>, created) == 0xc, "");
static_assert(sizeof(Singleton<SingletonLayoutCheck>) == 0x10, "");
#endif

// Singleton<T>::create and ::destroy are defined in engine/engine.cpp, the
// only file that makes singletons (every instantiation lives in its object).

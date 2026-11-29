// callback.h: the engine's events and their listeners. A part of the engine
// that has something to tell keeps a list of callbacks; whoever wants to hear
// it makes a Callback, a function with a link into that list, and connects it.
// The comm handler tells of players that drop out and the chat of messages
// this way; the game listens (game/game.cpp).
//
// Original path: not known; engine/core/callback.h is provisional. Callback
// is the RTTI's name for the listener (it appears as the argument of
// std::function<void(Callback<void, const ChatMessage &> *)> and others);
// CallbackList and all member names are ours. Only what the game uses is
// declared so far.
//
// The list's functions are defined below the class, which under /Ob1 keeps
// them out of line; the linker kept one copy of each code that came out the
// same: 0x57d8b0 is IntrusiveList's Append for the list (link at +0x2c, with
// ToLink at 0x44e660), 0x57da70 its Remove, 0x57d830 its GetNext, 0x5879e0
// CallbackList's remove and 0x57c910 its destructor, for every kind of
// callback (game/comm/commhandler/commhandler.cpp holds the copies).

#pragma once

#include <stddef.h>

#include <functional>
#include <vector>

#include "engine/core/intrusivelist.h"

template <typename R, typename... Arguments>
class CallbackList;

// A listener: the function to call, the list it is in and its link there.
// A class, not a struct: /sdl zeroes an object before its constructor runs
// when it has a pointer member. Aligned to 8 by its std::function (0x38 bytes).
template <typename R, typename... Arguments>
class Callback {
public:
    Callback() : m_list(NULL) {}
    // Leaves the list it is in.
    ~Callback()
    {
        if (m_list != NULL)
            m_list->remove(this);
        m_list = NULL;
    }

    // Leaves the list it is in, enters `list` and calls `function` from then
    // on. The function is taken by reference: the caller's temporary is not
    // handed over (no unwinding state for it in Game's and
    // CommStateJoinGame's connects).
    void connect(CallbackList<R, Arguments...> *list, const std::function<R(Arguments...)> &function)
    {
        if (m_list != NULL)
            m_list->remove(this);
        m_list = list;
        list->m_callbacks.Append(this);
        m_function = function;
    }

    std::function<R(Arguments...)> m_function;      // +0x0
    CallbackList<R, Arguments...> *m_list;           // +0x28
    IntrusiveListLink<Callback> m_link;              // +0x2c, in CallbackList::m_callbacks
};

// The callbacks of an event, and those of them that it is calling right now
// (a callback that leaves the list leaves that too).
template <typename R, typename... Arguments>
class CallbackList {
public:
    typedef Callback<R, Arguments...> CallbackType;

    // Lets every callback go: each is left without a list.
    ~CallbackList();

    // Takes a callback out of the list.
    void remove(CallbackType *callback);

    IntrusiveList<CallbackType, &CallbackType::m_link> m_callbacks;   // +0x0
    std::vector<CallbackType *> m_calling;                              // +0x8
};

// Inline: the client's player list's destructor 0x648b20 expands
// it (exact); every other destructor of a class with a callback
// list still calls the out-of-line copy (0x57c910), as the executable does
// (56 including files rescored, no other change).
template <typename R, typename... Arguments>
inline CallbackList<R, Arguments...>::~CallbackList()
{
    CallbackType *callback = m_callbacks.GetFirst();
    while (callback != NULL) {
        CallbackType *next = m_callbacks.GetNext(callback);
        callback->m_list = NULL;
        m_callbacks.Remove(callback);
        callback = next;
    }
}

template <typename R, typename... Arguments>
void CallbackList<R, Arguments...>::remove(CallbackType *callback)
{
    for (unsigned int i = 0; i < m_calling.size(); i++) {
        if (m_calling[i] == callback) {
            m_calling.erase(m_calling.begin() + i);
            break;
        }
    }
    m_callbacks.Remove(callback);
}

// The call of a list's callbacks (class and member names ours): a temporary
// that points at the list is made where the event happens, and Call calls
// every callback in the list, each once (the list's callbacks are gathered
// first, then called from the last gathered; one that leaves the list
// before its turn is not called). Its instances lie in
// game/comm/commhandler/commhandler.cpp's span: 0x57d740 for the lists
// without arguments, 0x57d640 for the players' drops; the other files'
// calls are the same copies.
template <typename R, typename... Arguments>
class CallbackInvoker {
public:
    typedef Callback<R, Arguments...> CallbackType;

    explicit CallbackInvoker(CallbackList<R, Arguments...> *list) : m_list(list) {}

    void Call(Arguments... arguments);
    // The same for callbacks that answer: the answer of the last one called,
    // R() when none is. Defined in the class, so inline: the comm handler's
    // 0x584140 expands it (the only list of its kind).
    R CallForAnswer(Arguments... arguments)
    {
        R answer = R();
        m_list->m_callbacks.ForEach([this](CallbackType *callback) { m_list->m_calling.push_back(callback); });
        while (m_list->m_calling.size() > 0) {
            CallbackType *callback = m_list->m_calling[m_list->m_calling.size() - 1];
            m_list->m_calling.erase(m_list->m_calling.end() - 1);
            answer = callback->m_function(arguments...);
        }
        m_list->m_calling.clear();
        return answer;
    }

    CallbackList<R, Arguments...> *m_list;  // +0x0
};

template <typename R, typename... Arguments>
void CallbackInvoker<R, Arguments...>::Call(Arguments... arguments)
{
    m_list->m_callbacks.ForEach([this](CallbackType *callback) { m_list->m_calling.push_back(callback); });
    while (m_list->m_calling.size() > 0) {
        CallbackType *callback = m_list->m_calling[m_list->m_calling.size() - 1];
        m_list->m_calling.erase(m_list->m_calling.end() - 1);
        callback->m_function(arguments...);
    }
    m_list->m_calling.clear();
}

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Callback<void>, m_list) == 0x28, "");
static_assert(offsetof(Callback<void>, m_link) == 0x2c, "");
static_assert(sizeof(Callback<void>) == 0x38, "");
static_assert(offsetof(CallbackList<void>, m_calling) == 0x8, "");
static_assert(sizeof(CallbackList<void>) == 0x14, "");
#endif

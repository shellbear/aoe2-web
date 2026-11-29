// intrusivelist.h: the engine's intrusive list, a doubly linked list whose
// links are members of the elements themselves. The engine keeps its
// subsystems in one (engine/engine.cpp), the screens in another.
//
// Original path: not known, and no name of the template survives; the names
// are ours, in the style of the intrusive tree beside it
// (engine/core/intrusivetree.h), with which it shares its helpers: the
// executable's ToLink for a link at +0x4 (0x427940) and IsValid (0x426720)
// serve both. The names fit the order the compiler emitted the list's
// functions in engine.cpp (the destructor, GetPrevious, Remove, RemoveAll):
// they start with a capital letter, as the tree's do.
//
// As with the tree, the executable calls every one of these functions, even
// the one-instruction ones, so each is defined below the class, which under
// /Ob1 keeps it out of line, and the linker kept one copy of each code that
// came out the same. Where each copy is:
//   0x4472c0   the constructor (folded with other code of the same bytes)
//   0x43c0d0   GetFirst, 0x4833c0 GetLast (folded with other getters)
//   0x4a2ea0   GetNext, 0x4728f0 Append (first used outside engine.cpp)
//   0x81ac70   the destructor of the list of subsystems (a jump to RemoveAll)
//   0x81ac80   GetPrevious, 0x81aca0 Remove, 0x81ad00 RemoveAll (engine.cpp)
//   0x57f600   ForEach (the comm code's copy; the chat's and the game setup
//              player list's callbacks are walked with it)

#pragma once

#include <stddef.h>

#include <functional>
#include <type_traits>

// What an element holds for the list it is in. A class, not a struct: /sdl
// zeroes an object before its constructor runs when it has a pointer member of
// its own or a member of class type that has one, and the executable zeroes
// each Singleton<T> it makes; declared `struct` the link would not count.
template <typename T>
class IntrusiveListLink {
public:
    IntrusiveListLink() : next(NULL), previous(NULL) {}

    T *next;        // +0x0
    T *previous;    // +0x4
};

// The list of the elements T, linked through their member `Link`. With
// `Owner` set the list deletes an element it takes out.
template <typename T, IntrusiveListLink<T> T::*Link, bool Owner = false>
class IntrusiveList {
public:
    IntrusiveList();
    // Takes every element out (and deletes them when the list owns them).
    ~IntrusiveList();

    // The first and the last element, null when the list is empty.
    T *GetFirst();
    T *GetLast();
    // The element behind and the element in front of `element`, null at the
    // ends.
    T *GetNext(T *element);
    T *GetPrevious(T *element);
    // Puts an element in at the end, and at the front.
    void Append(T *element);
    void InsertHead(T *element);
    // Takes an element out, and deletes it when the list owns its elements.
    void Remove(T *element);
    // Takes every element out, first to last.
    void RemoveAll();
    // Hands every element in turn, first to last, to a function (which may
    // change the pointer it is given: the walk goes on from the element).
    void ForEach(const std::function<void(T *&)> &function);
    // The number of elements, counted from the last (the screen stack's
    // instance is 0x700c70, in the slide show screen's file).
    unsigned int Count();

private:
    // Deletes an element taken out of a list that owns its elements; a list
    // that does not own them does not even name the elements' destructor.
    static void DeleteIfOwner(T *element, std::true_type) { delete element; }
    static void DeleteIfOwner(T *, std::false_type) {}
    // Whether a pointer to an element is set.
    template <typename P>
    static bool IsValid(P *pointer);
    // The link of an element: its member `Link`.
    static IntrusiveListLink<T> *ToLink(T *element);

    T *m_head;  // +0x0
    T *m_tail;  // +0x4
};

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
IntrusiveList<T, Link, Owner>::IntrusiveList() : m_head(NULL), m_tail(NULL)
{
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
IntrusiveList<T, Link, Owner>::~IntrusiveList()
{
    RemoveAll();
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
T *IntrusiveList<T, Link, Owner>::GetFirst()
{
    return m_head;
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
T *IntrusiveList<T, Link, Owner>::GetLast()
{
    return m_tail;
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
T *IntrusiveList<T, Link, Owner>::GetNext(T *element)
{
    return ToLink(element)->next;
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
T *IntrusiveList<T, Link, Owner>::GetPrevious(T *element)
{
    return ToLink(element)->previous;
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
unsigned int IntrusiveList<T, Link, Owner>::Count()
{
    unsigned int count = 0;
    for (T *element = GetLast(); IsValid(element); element = GetPrevious(element))
        count++;
    return count;
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
void IntrusiveList<T, Link, Owner>::Append(T *element)
{
    IntrusiveListLink<T> *link = ToLink(element);
    link->next = NULL;
    link->previous = m_tail;
    if (m_tail == NULL) {
        m_head = element;
        m_tail = element;
    }
    else {
        ToLink(m_tail)->next = element;
        m_tail = element;
    }
}

// safebuffers: this build guards the copy whose address the function is
// given with a stack cookie, the executable does not (0x57f600, lever ax).
template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
__declspec(safebuffers) void IntrusiveList<T, Link, Owner>::ForEach(const std::function<void(T *&)> &function)
{
    for (T *element = GetFirst(); element != NULL; element = GetNext(element)) {
        T *current = element;
        function(current);
    }
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
void IntrusiveList<T, Link, Owner>::InsertHead(T *element)
{
    IntrusiveListLink<T> *link = ToLink(element);
    link->next = m_head;
    link->previous = NULL;
    if (m_head == NULL) {
        m_tail = element;
        m_head = element;
    }
    else {
        ToLink(m_head)->previous = element;
        m_head = element;
    }
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
void IntrusiveList<T, Link, Owner>::Remove(T *element)
{
    IntrusiveListLink<T> *link = ToLink(element);
    if (link->next != NULL)
        ToLink(link->next)->previous = link->previous;
    else
        m_tail = link->previous;
    if (link->previous != NULL)
        ToLink(link->previous)->next = link->next;
    else
        m_head = link->next;
    DeleteIfOwner(element, std::integral_constant<bool, Owner>());
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
void IntrusiveList<T, Link, Owner>::RemoveAll()
{
    T *element;
    while (IsValid(element = GetFirst()))
        Remove(element);
    m_tail = NULL;
    m_head = NULL;
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
template <typename P>
bool IntrusiveList<T, Link, Owner>::IsValid(P *pointer)
{
    return pointer != NULL;
}

template <typename T, IntrusiveListLink<T> T::*Link, bool Owner>
IntrusiveListLink<T> *IntrusiveList<T, Link, Owner>::ToLink(T *element)
{
    return &(element->*Link);
}

// The list of counted elements T (RefCounted, engine/core/refcounted.h),
// linked through their member `Link`. It holds a reference to each element
// in it: counted when the element is put in, dropped when it is taken out.
// The same shape as IntrusiveList, and the same helpers (the executable's
// GetFirst, IsValid and ToLink are folded with the plain list's). Terrain
// keeps the terrains of the DLC packages in one (terrain.h). Where the
// executable's copies are: 0x4472c0 the constructor (folded), 0x76f310 the
// destructor and 0x76f3e0 RemoveAll (terrain.cpp), 0x5d31c0 Append and
// 0x5d34f0 Remove (the DLC packages' file, game/dlc), and 0x5d3170 Append
// for the packages' own lists (link at +0x8). RemoveAll clears the head
// before the tail, where the plain list clears the tail first: the two are
// not one template. All six are the same bytes as the executable.
template <typename T, IntrusiveListLink<T> T::*Link>
class CountedIntrusiveList {
public:
    CountedIntrusiveList();
    // Takes every element out, dropping the list's references.
    ~CountedIntrusiveList();

    // The first and the last element, null when the list is empty.
    T *GetFirst();
    T *GetLast();
    // The element behind and the element in front of `element`, null at the
    // ends.
    T *GetNext(T *element);
    T *GetPrevious(T *element);
    // Counts a reference to an element and puts it in at the end.
    void Append(T *element);
    // Takes an element out and drops the list's reference to it.
    void Remove(T *element);
    // Takes every element out, first to last.
    void RemoveAll();
    // The number of elements, counted from the last to the first (0x5d5de0
    // is the DLC packages' civilizations' copy, game/dlc/gamedataset.cpp).
    int Count();

private:
    // GetPrevious, called through a function of its own: the executable's
    // Count calls 0x5d6450, a jump to GetPrevious (0x5d6430). The name is
    // ours; what the original's function was is not known.
    T *GetPreceding(T *element);
    // Whether a pointer to an element is set.
    template <typename P>
    static bool IsValid(P *pointer);
    // The link of an element: its member `Link`.
    static IntrusiveListLink<T> *ToLink(T *element);

    T *m_head;  // +0x0
    T *m_tail;  // +0x4
};

template <typename T, IntrusiveListLink<T> T::*Link>
CountedIntrusiveList<T, Link>::CountedIntrusiveList() : m_head(NULL), m_tail(NULL)
{
}

template <typename T, IntrusiveListLink<T> T::*Link>
CountedIntrusiveList<T, Link>::~CountedIntrusiveList()
{
    RemoveAll();
}

template <typename T, IntrusiveListLink<T> T::*Link>
T *CountedIntrusiveList<T, Link>::GetFirst()
{
    return m_head;
}

template <typename T, IntrusiveListLink<T> T::*Link>
T *CountedIntrusiveList<T, Link>::GetLast()
{
    return m_tail;
}

template <typename T, IntrusiveListLink<T> T::*Link>
T *CountedIntrusiveList<T, Link>::GetNext(T *element)
{
    return ToLink(element)->next;
}

template <typename T, IntrusiveListLink<T> T::*Link>
T *CountedIntrusiveList<T, Link>::GetPrevious(T *element)
{
    return ToLink(element)->previous;
}

template <typename T, IntrusiveListLink<T> T::*Link>
void CountedIntrusiveList<T, Link>::Append(T *element)
{
    element->addReference();
    IntrusiveListLink<T> *link = ToLink(element);
    link->next = NULL;
    link->previous = m_tail;
    if (m_tail == NULL) {
        m_head = element;
        m_tail = element;
    }
    else {
        ToLink(m_tail)->next = element;
        m_tail = element;
    }
}

template <typename T, IntrusiveListLink<T> T::*Link>
void CountedIntrusiveList<T, Link>::Remove(T *element)
{
    IntrusiveListLink<T> *link = ToLink(element);
    if (link->next != NULL)
        ToLink(link->next)->previous = link->previous;
    else
        m_tail = link->previous;
    if (link->previous != NULL)
        ToLink(link->previous)->next = link->next;
    else
        m_head = link->next;
    element->removeReference();
}

template <typename T, IntrusiveListLink<T> T::*Link>
void CountedIntrusiveList<T, Link>::RemoveAll()
{
    T *element;
    while (IsValid(element = GetFirst()))
        Remove(element);
    m_head = NULL;
    m_tail = NULL;
}

template <typename T, IntrusiveListLink<T> T::*Link>
int CountedIntrusiveList<T, Link>::Count()
{
    int count = 0;
    for (T *element = GetLast(); IsValid(element); element = GetPreceding(element))
        count++;
    return count;
}

template <typename T, IntrusiveListLink<T> T::*Link>
T *CountedIntrusiveList<T, Link>::GetPreceding(T *element)
{
    return GetPrevious(element);
}

template <typename T, IntrusiveListLink<T> T::*Link>
template <typename P>
bool CountedIntrusiveList<T, Link>::IsValid(P *pointer)
{
    return pointer != NULL;
}

template <typename T, IntrusiveListLink<T> T::*Link>
IntrusiveListLink<T> *CountedIntrusiveList<T, Link>::ToLink(T *element)
{
    return &(element->*Link);
}

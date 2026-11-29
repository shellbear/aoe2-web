// tarray.h: the engine's growable array of plain values. The elements live in
// one block from malloc, which grows in steps (32 elements unless changed);
// copying and moving them are byte copies and constructing and destroying
// them does nothing.
//
// Original path and names: not known. engine/core/tarray.h and TArray are
// provisional; the member names are ours and are chosen to fall where the
// executable has the instances, in the order of their decorated names. The
// file system (engine/filesystem.cpp) instantiates eleven of them first
// (those of TextRange, and Add, CheckSize and Expand of unsigned int): they
// lie in its code, and filesystem.cpp repeats their addresses on explicit
// instantiations. The constructor, the destructor and the other members of
// unsigned int lie in front of it (0x451630 to 0x4550f0): they are the draw
// system's (engine/render/drawsystem.cpp), the first file to make an array
// (of the device's users, TArray<DeviceResourceUserBase *, GrowByDoubling>),
// which the linker folded with the same code of unsigned int; drawsystem.cpp
// lists them on explicit instantiations, among them the members only it uses
// (Find, Remove, RemoveAt and ShiftDown) and its own GetCapacity.
//
// Every member is defined outside the class and not declared inline, so
// under /Ob1 they are all called, as in the executable. The linker folded the
// members that compile to the same code for both element types (GetCapacity,
// Free) and the empty ones (Construct, Destruct, 0x43c7b0).
//
// The executable calls the empty Construct and Destruct (Add() at 0x820020,
// Free, RemoveAt, Resize), which a compiler that sees their bodies drops:
// they are defined out of the callers' sight, in engine/core/tarray.cpp, for
// every element type the game uses, which makes those four
// exact. An array of a new element type adds its instances there.
//
// Known differences, all in code the compiler decides:
//   - Move of TextRange (0x826a00) has copyBytes inlined, while Copy of
//     unsigned int (0x452770) calls its out-of-line copy: filesystem.cpp
//     specialises that Move with the loop forced inline (exact);
//   - GetCapacity (0x8249b0): the same instructions scheduled differently
//     (same 0.91).
// Create multiplies before calling malloc: with the product written in the
// call, /sdl makes it saturate on overflow, which the executable does not.

#pragma once

#include <stdlib.h>
#include <string.h>

#include "engine/strings/strings.h"

// How an array's block grows: by its step, to the multiple of the step that
// holds the new elements (the default); or to the smaller of that and the
// capacity doubled until it holds them (the draw system's list of the
// device's users, engine/render/drawsystem.cpp: its GetCapacity is 0x4531f0,
// which another array, at 0x8971a0, shares).
enum TArrayGrowth {
    GrowByStep,
    GrowByDoubling
};

template <class T, TArrayGrowth Growth = GrowByStep>
class TArray {
public:
    TArray();                                               // 0x451630 (folded)
    ~TArray();                                              // 0x451e20 (folded)

    T &operator[](unsigned int index);
    // Appends a copy of the value; and an element left as it was, returning
    // it (the last element when there was no room).
    void Add(const T &value);
    T &Add();
    // The index of the first element equal to the value from `start` on; -1
    // for none.
    int Find(const T &value, unsigned int start);
    // Takes out the first element equal to the value; false for none.
    bool Remove(const T &value);
    // Takes out the element at an index; the ones behind it move down.
    void RemoveAt(unsigned int index);
    // Moves the elements from `start` on down by `count` places, in steps of
    // at most `count` elements.
    void ShiftDown(unsigned int start, unsigned int count);
    // Makes room for `extra` more elements. Always true.
    bool CheckSize(unsigned int extra);
    // Gives the block room for at least `capacity` elements, exactly that
    // many when it grows (no rounding). Always true. The name is ours
    // (0x6acf40, game/ui/configdialog.cpp: Assign's).
    bool Reserve(unsigned int capacity);
    // A block for `count` elements; null for none.
    T *Create(unsigned int count);
    // Grows the block by `extra` elements, rounded up to the step.
    void Expand(unsigned int extra);
    // The capacity after growing by `extra` elements.
    unsigned int GetCapacity(unsigned int extra);
    // Gives the block room for `capacity` elements; the elements behind it
    // are dropped. 0 frees it.
    void Resize(unsigned int capacity);
    // Empties it and gives it `count` elements of a value (0x6acf60, folded:
    // the block made room for by Reserve). Defined below, out of the class:
    // the executable calls it (game/ui/configdialog.cpp).
    void Assign(unsigned int count, const T &value);
    // Empties it, the block kept (0x6acf20, folded: the master objects'
    // slot 9 calls it for an array of short).
    void Clear();

    // The element operations. Copy and Move are byte copies that do nothing
    // when an argument is null or the count is 0.
    void Construct(T *elements, unsigned int count) noexcept; // 0x43c7b0 (folded)
    void Copy(const T *source, T *destination, unsigned int count);
    void Destruct(T *elements, unsigned int count) noexcept;  // 0x43c7b0 (folded)
    void Free(T *data, unsigned int count, unsigned int capacity); // 0x453070 (folded)
    void Move(const T *source, T *destination, unsigned int count);

    T *m_data;                  // +0x0
    unsigned int m_capacity;    // +0x4
    unsigned int m_count;       // +0x8
    unsigned int m_growBy;      // +0xc, the step the block grows in; 32
};

template <class T, TArrayGrowth Growth>
TArray<T, Growth>::TArray() : m_data(NULL), m_capacity(0), m_count(0), m_growBy(0x20)
{
}

template <class T, TArrayGrowth Growth>
TArray<T, Growth>::~TArray()
{
    Free(m_data, m_count, m_capacity);
    m_data = NULL;
}

template <class T, TArrayGrowth Growth>
T &TArray<T, Growth>::operator[](unsigned int index)
{
    return m_data[index];
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Add(const T &value)
{
    if (CheckSize(1)) {
        Copy(&value, &m_data[m_count], 1);
        ++m_count;
    }
}

template <class T, TArrayGrowth Growth>
T &TArray<T, Growth>::Add()
{
    bool room = CheckSize(1);
    T &element = m_data[m_count];
    if (!room)
        return element;
    Construct(&element, 1);
    ++m_count;
    return m_data[m_count - 1];
}

template <class T, TArrayGrowth Growth>
int TArray<T, Growth>::Find(const T &value, unsigned int start)
{
    if (m_count != 0 && start < m_count) {
        for (unsigned int i = start; i < m_count; i++) {
            if (value == m_data[i])
                return i;
        }
    }
    return -1;
}

template <class T, TArrayGrowth Growth>
bool TArray<T, Growth>::Remove(const T &value)
{
    int index = Find(value, 0);
    if (index == -1)
        return false;
    RemoveAt(index);
    return true;
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::RemoveAt(unsigned int index)
{
    if (index >= m_count)
        return;
    Destruct(&m_data[index], 1);
    if (index < m_count - 1)
        ShiftDown(index + 1, 1);
    --m_count;
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::ShiftDown(unsigned int start, unsigned int count)
{
    if (count == 0 || start >= m_count || start < count)
        return;
    unsigned int left = m_count - start;
    if (left <= count) {
        Move(&m_data[start], &m_data[start - count], left);
        return;
    }
    while (left != 0) {
        unsigned int step = Min(count, left);
        Move(&m_data[start], &m_data[start - count], step);
        start += step;
        left -= step;
    }
}

template <class T, TArrayGrowth Growth>
bool TArray<T, Growth>::CheckSize(unsigned int extra)
{
    if (m_count + extra > m_capacity)
        Expand(m_count - m_capacity + extra);
    return true;
}

template <class T, TArrayGrowth Growth>
bool TArray<T, Growth>::Reserve(unsigned int capacity)
{
    if (m_capacity < capacity)
        Resize(capacity);
    return true;
}

template <class T, TArrayGrowth Growth>
T *TArray<T, Growth>::Create(unsigned int count)
{
    if (count == 0)
        return NULL;
    unsigned int size = count * sizeof(T);
    return (T *)malloc(size);
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Expand(unsigned int extra)
{
    if (extra != 0)
        Resize(GetCapacity(extra));
}

template <class T, TArrayGrowth Growth>
unsigned int TArray<T, Growth>::GetCapacity(unsigned int extra)
{
    if (extra == 0)
        return m_capacity;
    unsigned int step = m_growBy != 0 ? m_growBy : 1;
    if (Growth == GrowByDoubling) {
        unsigned int doubled = m_capacity != 0 ? m_capacity : 1;
        while (doubled < m_capacity + extra)
            doubled *= 2;
        unsigned int rounded = extra - 1 + step;
        unsigned int stepped = rounded - rounded % step + m_capacity;
        return Min(stepped, doubled);
    }
    unsigned int rounded = extra - 1 + step;
    return m_capacity + (rounded - rounded % step);
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Assign(unsigned int count, const T &value)
{
    Clear();
    if (count != 0 && Reserve(count)) {
        for (unsigned int i = 0; i < count; i++) {
            char *element = (char *)&m_data[i];
            for (unsigned int b = 0; b < sizeof(T); b++)
                element[b] = ((const char *)&value)[b];
        }
        m_count = count;
    }
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Clear()
{
    if (m_count != 0) {
        Destruct(m_data, m_count);
        m_count = 0;
    }
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Resize(unsigned int capacity)
{
    if (capacity == m_capacity)
        return;
    if (capacity == 0) {
        Free(m_data, m_count, m_capacity);
        m_data = NULL;
        m_count = 0;
        m_capacity = 0;
        return;
    }
    T *data = Create(capacity);
    if (m_data != NULL) {
        if (m_count > 0) {
            Move(m_data, data, Min(m_count, capacity));
            if (capacity < m_count) {
                Destruct(&m_data[capacity], m_count - capacity);
                m_count = capacity;
            }
        }
        Free(m_data, 0, m_capacity);
    }
    m_data = data;
    m_capacity = capacity;
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Copy(const T *source, T *destination, unsigned int count)
{
    if (source != NULL && destination != NULL && count != 0)
        copyBytes((char *)destination, (const char *)source, count * sizeof(T));
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Free(T *data, unsigned int count, unsigned int capacity)
{
    if (data != NULL && capacity != 0) {
        if (count != 0)
            Destruct(data, count);
        free(data);
    }
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Move(const T *source, T *destination, unsigned int count)
{
    if (count != 0 && source != NULL && destination != NULL)
        copyBytes((char *)destination, (const char *)source, count * sizeof(T));
}

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TArray<unsigned int>) == 0x10, "");
#endif

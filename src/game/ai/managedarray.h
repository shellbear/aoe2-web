// managedarray.h: a growable array the AI modules keep (ManagedArray, our
// name: the executable has no name for it). Its constructor and destructor
// are inline: their stores (four zeros, a step of 16) and the array's
// delete[] show at the start and end of the modules that hold one (the main
// decision AI's +0xf4, the build AI's +0x5b4), its destructor in an
// exception state of its own.
//
// Original path: not known; game/ai/managedarray.h is provisional. Its
// out-of-line methods are template members defined below: the one instance
// (ManagedArray<int>) the linker kept lies in the main decision AI's code
// (aimdmd.cpp's range), where it was first used.

#pragma once

template <typename T>
class ManagedArray {
public:
    ManagedArray() : m_values(0), m_count(0), unk_0x8(0), m_capacity(0), m_growBy(16) {}
    // Another step (the unit AI's array grows by 10). The executable keeps
    // an out-of-line copy (0x511ed0, the step stored first) that the main
    // decision AI's 0x5159f0 and the information AI's 0x5130d0 call; made
    // out of line here (tried) it lifts 0x5159f0 by 0.005 and
    // drops the unit AI's constructor, which expands it, from 1.0 to
    // 0.961: kept inline.
    explicit ManagedArray(int growBy) : m_values(0), m_count(0), unk_0x8(0), m_capacity(0), m_growBy(growBy) {}
    ~ManagedArray() { delete[] m_values; }

    // An element, the array grown first to hold it (inline where it is
    // used).
    T &operator[](int index)
    {
        if (index > m_capacity - 1)
            resize(index + 1);
        return m_values[index];
    }
    // Whether the value is in the array (inline where it is used).
    bool contains(T value)
    {
        for (int i = 0; i < m_count; i++) {
            if (m_values[i] == value)
                return true;
        }
        return false;
    }
    // The same as add, written in the class: the strategy AI's code expands
    // it where the main decision AI's calls add.
    bool addUnique(T value)
    {
        for (int i = 0; i < m_count; i++) {
            if (m_values[i] == value)
                return false;
        }
        if (m_count >= m_capacity)
            resize(m_count + 1);
        m_values[m_count] = value;
        m_count++;
        return true;
    }
    // Takes the first of the value out, the rest moved down; whether it
    // was there.
    bool remove(T value)
    {
        for (int i = 0; i < m_count; i++) {
            if (m_values[i] == value) {
                for (; i < m_count - 1; i++)
                    m_values[i] = m_values[i + 1];
                m_count--;
                return true;
            }
        }
        return false;
    }
    // The value added at the end, the array grown first to hold it (inline
    // where it is used: the information AI's load, after containsValue).
    void append(T value)
    {
        if (m_count >= m_capacity)
            resize(m_count + 1);
        m_values[m_count] = value;
        m_count++;
    }
    // The value added at the end unless it is there already; whether it
    // was added.
    bool add(T value);                      // 0x4d69c0 (ManagedArray<int>)
    // Room for at least a number of elements: the capacity (or the step,
    // from none) grown by 103/64 and one at a time until it does; the
    // elements kept.
    bool resize(int size);                  // 0x4d6e70 (ManagedArray<int>)
    // The same as remove, out of line: the unit AI's and the computer
    // player's modules call it (aimdmd.cpp's removeObject expands remove).
    bool removeValue(T value);              // 0x4df850 (ManagedArray<int>)
    // The same as contains, out of line (the tactical AI's removeObject
    // calls it for its boats' arrays and expands contains for the others;
    // the unit AI's notifications call it).
    bool containsValue(T value);            // 0x4db140 (ManagedArray<int>)
    // operator[]'s copy kept out of line, for the callers that call it
    // where this compiler would expand operator[] (the unit AI's
    // moveAwayFromTarget).
    T &element(int index);                  // 0x4d87d0 (ManagedArray<int>)

    T *m_values;        // +0x0
    int m_count;        // +0x4
    int unk_0x8;        // +0x8
    int m_capacity;     // +0xc
    int m_growBy;       // +0x10, 16
};

// 0x4d69c0
template <typename T>
bool ManagedArray<T>::add(T value)
{
    for (int i = 0; i < m_count; i++) {
        if (m_values[i] == value)
            return false;
    }
    if (m_count >= m_capacity)
        resize(m_count + 1);
    m_values[m_count] = value;
    m_count++;
    return true;
}

// 0x4d6e70
template <typename T>
bool ManagedArray<T>::resize(int size)
{
    int capacity = m_capacity;
    if (capacity == 0)
        capacity = m_growBy;
    while (capacity < size)
        capacity = capacity * 103 / 64 + 1;
    T *old = m_values;
    m_values = new T[capacity];
    for (int i = 0; i < m_count && i < capacity; i++)
        m_values[i] = old[i];
    delete[] old;
    m_capacity = capacity;
    return true;
}

// 0x4df850
template <typename T>
bool ManagedArray<T>::removeValue(T value)
{
    for (int i = 0; i < m_count; i++) {
        if (m_values[i] == value) {
            for (; i < m_count - 1; i++)
                m_values[i] = m_values[i + 1];
            m_count--;
            return true;
        }
    }
    return false;
}

// 0x4db140
template <typename T>
bool ManagedArray<T>::containsValue(T value)
{
    for (int i = 0; i < m_count; i++) {
        if (m_values[i] == value)
            return true;
    }
    return false;
}

// 0x4d87d0
template <typename T>
T &ManagedArray<T>::element(int index)
{
    if (index > m_capacity - 1)
        resize(index + 1);
    return m_values[index];
}

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ManagedArray<int>) == 0x14, "");
#endif

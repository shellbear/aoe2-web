// intrusivetree.h: the engine's intrusive red-black tree, a tree whose links
// are members of the elements themselves, so that putting an element in or
// taking it out allocates nothing.
//
// Original path: not known, and no name of the template survives; the file
// name and every name below are ours. Its shape is that of Emin Martinian's
// red-black tree in C: a root sentinel whose left link is the tree's root, a
// nil sentinel every leaf points at, a colour field called red; insertion,
// deletion and their repairs follow his step for step, and the functions are
// named after his (TreeInsertHelp, LeftRotate, TreeSuccessor, RBDeleteFixUp).
// The Definitive Edition reconstruction has the same template
// (Engine/TYPE_102c70c24.h).
//
// The names also fit the one thing the executable says about them: the
// compiler emits the functions of a file in the order of their decorated
// names, and the instances in engine/core/commandline.cpp lie in this order:
// IsValid (a function template, so among the `??$` names), the constructor,
// the destructor, then Find, FromLink, GetFirst, GetNext, Insert, InsertHelp,
// LeftRotate, Predecessor, Remove, RemoveAll, RemoveFixUp, Reset,
// RightRotate, Successor, ToLink. The const accessors first() and next() lie
// far from GetFirst and GetNext, among the names in lower case, so they had
// names of their own; the const Find lies right behind Find, an overload.
//
// The executable calls every one of these functions, even the one-instruction
// ones, so none is inline: each is defined below the class, which under /Ob1
// keeps it out of line. Each file that uses a function emits its instance,
// and the linker kept one copy of each code that came out the same: one
// constructor serves every tree in the game, one LeftRotate every tree, and
// so on. The first file to use a function holds its address comment, on an
// explicit instantiation.

#pragma once

#include <stddef.h>

// The order a tree compares by inside its loops (Find's descent and its
// walk back over equal elements, InsertHelp's descent): the tree's own, or
// the type its order names `InLoop`. The orders by resource name name one,
// which expands the comparison the executable expands in those loops and
// calls elsewhere (resourcename.h; as the instances of Find and
// InsertHelp need).
template <typename T>
struct IntrusiveTreeVoid {
    typedef void type;
};
template <typename Compare, typename = void>
struct IntrusiveTreeLoopOrder {
    typedef Compare type;
};
template <typename Compare>
struct IntrusiveTreeLoopOrder<Compare, typename IntrusiveTreeVoid<typename Compare::InLoop>::type> {
    typedef typename Compare::InLoop type;
};

// What an element holds for each tree it can be in.
struct IntrusiveTreeLink {
    int red;                    // +0x0, 1 for red, 0 for black
    IntrusiveTreeLink *left;    // +0x4, the elements that order before this one
    IntrusiveTreeLink *right;   // +0x8, the elements that order after it, or the same
    IntrusiveTreeLink *parent;  // +0xc
};

// What a tree does with the count of references of an element it puts in
// and takes out: nothing, or (Counted) count one for the tree. Inline: the
// trees' Insert and Remove expand them.
template <bool Counted>
struct IntrusiveTreeCount {
    template <typename T>
    static void add(T *) {}
    template <typename T>
    static void remove(T *) {}
};

template <>
struct IntrusiveTreeCount<true> {
    template <typename T>
    static void add(T *element) { element->addReference(); }
    template <typename T>
    static void remove(T *element) { element->removeReference(); }
};

// What a tree does with an element it takes out: nothing, or (Owner)
// delete it. Inline. A template, not `if (Owner) delete element;`: that
// delete, though a non-owning tree never runs it, made this compiler give
// the command line's categories' tree's destructor (0x426a70) an exception
// frame the executable lacks.
template <bool Owner>
struct IntrusiveTreeOwner {
    template <typename T>
    static void release(T *) {}
};

template <>
struct IntrusiveTreeOwner<true> {
    template <typename T>
    static void release(T *element) { delete element; }
};

// The tree of the elements T, linked through their member `Link`.
//
// `Compare` orders them: Compare()(element, other) is negative, 0 or positive
// as `element` orders before, with or after `other`, which is another element
// or a key. Elements that compare equal are all kept, a later one behind the
// earlier ones. With `Owner` set the tree deletes an element it takes out.
// With `Counted` set the elements are RefCounted (engine/core/refcounted.h)
// and the tree holds a reference to each: counted when it is put in, dropped
// when it is taken out (the tree of civilizations, game/dlc/civilization.h).
template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner = false, bool Counted = false>
class IntrusiveTree {
public:
    IntrusiveTree();
    // Takes every element out (and deletes them when the tree owns them).
    ~IntrusiveTree();

    // The number of the elements, counted from the first (game/campaign/
    // newdlccampaign.cpp's 0x555340, the instance for a group's campaigns).
    unsigned int Count() const;
    // The element at an index in order, null past the last (0x555380), and
    // the same for a tree that is const (0x5553e0, a jump to the other).
    // Their instances lie in front of FromLink, so their names sort there.
    T *ElementAt(unsigned int index);
    const T *ElementAt(unsigned int index) const;
    // The first of the elements that compare equal to `key`, null when there
    // is none.
    template <typename Key>
    T *Find(const Key &key);
    // The same, for a tree that is const: a jump to the other. Its instances
    // lie right behind the other's (0x4680d0 behind 0x468000 in
    // engine/filesystem/storagepoint.cpp), so it is an overload of the same
    // name.
    template <typename Key>
    const T *Find(const Key &key) const;
    // The first element in order, null when the tree is empty, and the same
    // for a tree that is const (a jump to the other: 0x555440 lies right
    // behind GetFirst's 0x555400, an overload).
    T *GetFirst();
    const T *GetFirst() const;
    // The element behind `element`, null after the last one, and the same
    // for a tree that is const (0x555490, behind 0x555450).
    T *GetNext(T *element);
    const T *GetNext(const T *element) const;
    // Puts an element in, behind those that compare equal to it (counting a
    // reference to it in a counted tree).
    void Insert(T *element);
    // Takes an element out, and deletes it when the tree owns its elements.
    void Remove(T *element);
    // Takes every element out, in order.
    void RemoveAll();

    // GetFirst and GetNext for a tree that is const.
    const T *first() const;
    const T *next(const T *element) const;

private:
    // Whether a pointer to a link or an element is set.
    template <typename P>
    static bool IsValid(P *pointer);
    // The element a link is the member `Link` of, and the reverse.
    static T *FromLink(IntrusiveTreeLink *link);
    static IntrusiveTreeLink *ToLink(T *element);

    // Links `z` in below the leaf its order leads to.
    void InsertHelp(IntrusiveTreeLink *z);
    // `x` goes down to the left and its right child takes its place.
    void LeftRotate(IntrusiveTreeLink *x);
    // `y` goes down to the right and its left child takes its place.
    void RightRotate(IntrusiveTreeLink *y);
    // The link in front of `x` in order, the nil sentinel before the first.
    IntrusiveTreeLink *Predecessor(IntrusiveTreeLink *x);
    // The link behind `x` in order, the nil sentinel after the last.
    IntrusiveTreeLink *Successor(IntrusiveTreeLink *x);
    // Restores the colours after a black link was taken out; `x` is the link
    // that took its place.
    void RemoveFixUp(IntrusiveTreeLink *x);
    // Makes the tree empty, without looking at what was in it.
    void Reset();

    IntrusiveTreeLink m_root;   // +0x0, its left link is the tree's root, and the root's parent is it
    IntrusiveTreeLink m_nil;    // +0x10, where every leaf points
};

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
IntrusiveTree<T, Link, Compare, Owner, Counted>::IntrusiveTree()
{
    Reset();
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
IntrusiveTree<T, Link, Compare, Owner, Counted>::~IntrusiveTree()
{
    RemoveAll();
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
template <typename P>
bool IntrusiveTree<T, Link, Compare, Owner, Counted>::IsValid(P *pointer)
{
    return pointer != NULL;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
T *IntrusiveTree<T, Link, Compare, Owner, Counted>::FromLink(IntrusiveTreeLink *link)
{
    // The offset of the link in T, taken from an address that is not null:
    // the distance from `link` to the link of a T that would start there.
    char *address = reinterpret_cast<char *>(link);
    ptrdiff_t offset = reinterpret_cast<char *>(&(reinterpret_cast<T *>(address)->*Link)) - address;
    return reinterpret_cast<T *>(address - offset);
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
IntrusiveTreeLink *IntrusiveTree<T, Link, Compare, Owner, Counted>::ToLink(T *element)
{
    return &(element->*Link);
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
template <typename Key>
T *IntrusiveTree<T, Link, Compare, Owner, Counted>::Find(const Key &key)
{
    IntrusiveTreeLink *x = m_root.left;
    if (x == &m_nil)
        return NULL;
    int order = Compare()(*FromLink(x), key);
    while (order != 0) {
        x = order >= 1 ? x->left : x->right;
        if (x == &m_nil)
            return NULL;
        order = typename IntrusiveTreeLoopOrder<Compare>::type()(*FromLink(x), key);
    }
    // One was found: back to the first of those that compare equal.
    for (IntrusiveTreeLink *previous = Predecessor(x);
         previous != &m_nil && typename IntrusiveTreeLoopOrder<Compare>::type()(*FromLink(previous), key) == 0; previous = Predecessor(previous))
        x = previous;
    return FromLink(x);
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
T *IntrusiveTree<T, Link, Compare, Owner, Counted>::GetFirst()
{
    IntrusiveTreeLink *found = NULL;
    for (IntrusiveTreeLink *link = m_root.left; link != &m_nil; link = link->left)
        found = link;
    if (IsValid(found))
        return FromLink(found);
    return NULL;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
T *IntrusiveTree<T, Link, Compare, Owner, Counted>::GetNext(T *element)
{
    IntrusiveTreeLink *link = Successor(ToLink(element));
    if (link == &m_nil)
        return NULL;
    return FromLink(link);
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
void IntrusiveTree<T, Link, Compare, Owner, Counted>::Insert(T *element)
{
    IntrusiveTreeCount<Counted>::add(element);
    IntrusiveTreeLink *x = ToLink(element);
    InsertHelp(x);
    x->red = 1;
    while (x->parent->red) {
        if (x->parent == x->parent->parent->left) {
            IntrusiveTreeLink *y = x->parent->parent->right;
            if (y->red) {
                x->parent->red = 0;
                y->red = 0;
                x->parent->parent->red = 1;
                x = x->parent->parent;
            } else {
                if (x == x->parent->right) {
                    x = x->parent;
                    LeftRotate(x);
                }
                x->parent->red = 0;
                x->parent->parent->red = 1;
                RightRotate(x->parent->parent);
            }
        } else {
            IntrusiveTreeLink *y = x->parent->parent->left;
            if (y->red) {
                x->parent->red = 0;
                y->red = 0;
                x->parent->parent->red = 1;
                x = x->parent->parent;
            } else {
                if (x == x->parent->left) {
                    x = x->parent;
                    RightRotate(x);
                }
                x->parent->red = 0;
                x->parent->parent->red = 1;
                LeftRotate(x->parent->parent);
            }
        }
    }
    m_root.left->red = 0;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
void IntrusiveTree<T, Link, Compare, Owner, Counted>::Remove(T *element)
{
    IntrusiveTreeLink *nil = &m_nil;
    IntrusiveTreeLink *root = &m_root;
    IntrusiveTreeLink *z = ToLink(element);
    IntrusiveTreeLink *y = z->left == nil || z->right == nil ? z : Successor(z);
    IntrusiveTreeLink *x = y->left == nil ? y->right : y->left;
    if (root == (x->parent = y->parent)) {
        root->left = x;
    } else {
        if (y == y->parent->left)
            y->parent->left = x;
        else
            y->parent->right = x;
    }
    if (y != z) {
        // y takes z's place.
        if (!y->red)
            RemoveFixUp(x);
        y->left = z->left;
        y->right = z->right;
        y->parent = z->parent;
        y->red = z->red;
        z->left->parent = z->right->parent = y;
        if (z == z->parent->left)
            z->parent->left = y;
        else
            z->parent->right = y;
    } else {
        if (!y->red)
            RemoveFixUp(x);
    }
    IntrusiveTreeOwner<Owner>::release(element);
    IntrusiveTreeCount<Counted>::remove(element);
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
void IntrusiveTree<T, Link, Compare, Owner, Counted>::RemoveAll()
{
    T *element = GetFirst();
    while (IsValid(element)) {
        T *following = GetNext(element);
        Remove(element);
        element = following;
    }
    Reset();
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
template <typename Key>
const T *IntrusiveTree<T, Link, Compare, Owner, Counted>::Find(const Key &key) const
{
    return const_cast<IntrusiveTree *>(this)->Find(key);
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
const T *IntrusiveTree<T, Link, Compare, Owner, Counted>::first() const
{
    return const_cast<IntrusiveTree *>(this)->GetFirst();
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
const T *IntrusiveTree<T, Link, Compare, Owner, Counted>::next(const T *element) const
{
    return const_cast<IntrusiveTree *>(this)->GetNext(const_cast<T *>(element));
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
unsigned int IntrusiveTree<T, Link, Compare, Owner, Counted>::Count() const
{
    unsigned int count = 0;
    for (const T *element = GetFirst(); IsValid(element); element = GetNext(element))
        count++;
    return count;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
T *IntrusiveTree<T, Link, Compare, Owner, Counted>::ElementAt(unsigned int index)
{
    unsigned int i = 0;
    for (T *element = GetFirst(); IsValid(element); element = GetNext(element)) {
        if (i == index)
            return element;
        i++;
    }
    return NULL;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
const T *IntrusiveTree<T, Link, Compare, Owner, Counted>::ElementAt(unsigned int index) const
{
    return const_cast<IntrusiveTree *>(this)->ElementAt(index);
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
const T *IntrusiveTree<T, Link, Compare, Owner, Counted>::GetFirst() const
{
    return const_cast<IntrusiveTree *>(this)->GetFirst();
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
const T *IntrusiveTree<T, Link, Compare, Owner, Counted>::GetNext(const T *element) const
{
    return const_cast<IntrusiveTree *>(this)->GetNext(const_cast<T *>(element));
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
void IntrusiveTree<T, Link, Compare, Owner, Counted>::InsertHelp(IntrusiveTreeLink *z)
{
    z->left = z->right = &m_nil;
    IntrusiveTreeLink *y = &m_root;
    IntrusiveTreeLink *x = m_root.left;
    while (x != &m_nil) {
        y = x;
        if (typename IntrusiveTreeLoopOrder<Compare>::type()(*FromLink(x), *FromLink(z)) >= 1)
            x = x->left;
        else
            x = x->right;
    }
    z->parent = y;
    if (y == &m_root || Compare()(*FromLink(y), *FromLink(z)) >= 1)
        y->left = z;
    else
        y->right = z;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
void IntrusiveTree<T, Link, Compare, Owner, Counted>::LeftRotate(IntrusiveTreeLink *x)
{
    IntrusiveTreeLink *y = x->right;
    x->right = y->left;
    if (y->left != &m_nil)
        y->left->parent = x;
    y->parent = x->parent;
    if (x == x->parent->left)
        x->parent->left = y;
    else
        x->parent->right = y;
    y->left = x;
    x->parent = y;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
void IntrusiveTree<T, Link, Compare, Owner, Counted>::RightRotate(IntrusiveTreeLink *y)
{
    IntrusiveTreeLink *x = y->left;
    y->left = x->right;
    if (&m_nil != x->right)
        x->right->parent = y;
    x->parent = y->parent;
    if (y == y->parent->left)
        y->parent->left = x;
    else
        y->parent->right = x;
    x->right = y;
    y->parent = x;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
IntrusiveTreeLink *IntrusiveTree<T, Link, Compare, Owner, Counted>::Predecessor(IntrusiveTreeLink *x)
{
    IntrusiveTreeLink *y;
    if (&m_nil != (y = x->left)) {
        while (y->right != &m_nil)
            y = y->right;
        return y;
    }
    y = x->parent;
    while (x == y->left) {
        if (y == &m_root)
            return &m_nil;
        x = y;
        y = y->parent;
    }
    return y;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
IntrusiveTreeLink *IntrusiveTree<T, Link, Compare, Owner, Counted>::Successor(IntrusiveTreeLink *x)
{
    IntrusiveTreeLink *y;
    if (&m_nil != (y = x->right)) {
        while (y->left != &m_nil)
            y = y->left;
        return y;
    }
    y = x->parent;
    while (x == y->right) {
        x = y;
        y = y->parent;
    }
    if (y == &m_root)
        return &m_nil;
    return y;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
void IntrusiveTree<T, Link, Compare, Owner, Counted>::RemoveFixUp(IntrusiveTreeLink *x)
{
    IntrusiveTreeLink *root = m_root.left;
    while (!x->red && root != x) {
        if (x == x->parent->left) {
            IntrusiveTreeLink *w = x->parent->right;
            if (w->red) {
                w->red = 0;
                x->parent->red = 1;
                LeftRotate(x->parent);
                w = x->parent->right;
            }
            if (!w->right->red && !w->left->red) {
                w->red = 1;
                x = x->parent;
            } else {
                if (!w->right->red) {
                    w->left->red = 0;
                    w->red = 1;
                    RightRotate(w);
                    w = x->parent->right;
                }
                w->red = x->parent->red;
                x->parent->red = 0;
                w->right->red = 0;
                LeftRotate(x->parent);
                x = root; // leaves the loop
            }
        } else {
            IntrusiveTreeLink *w = x->parent->left;
            if (w->red) {
                w->red = 0;
                x->parent->red = 1;
                RightRotate(x->parent);
                w = x->parent->left;
            }
            if (!w->right->red && !w->left->red) {
                w->red = 1;
                x = x->parent;
            } else {
                if (!w->left->red) {
                    w->right->red = 0;
                    w->red = 1;
                    LeftRotate(w);
                    w = x->parent->left;
                }
                w->red = x->parent->red;
                x->parent->red = 0;
                w->left->red = 0;
                RightRotate(x->parent);
                x = root; // leaves the loop
            }
        }
    }
    x->red = 0;
}

template <typename T, IntrusiveTreeLink T::*Link, typename Compare, bool Owner, bool Counted>
void IntrusiveTree<T, Link, Compare, Owner, Counted>::Reset()
{
    m_nil.red = 0;
    m_nil.left = &m_nil;
    m_nil.right = &m_nil;
    m_nil.parent = &m_nil;
    m_root = m_nil;
}

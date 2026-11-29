// msvc_xhash.h: std::unordered_map and std::unordered_set for the browser,
// as the game's compiler's library makes them (the Visual C++ toolchain's
// <xhash>, toolchain/msvc/.../include/xhash, class _Hash), so that a table
// visits its elements in the order the game does.
//
// The order matters: the game iterates hash tables in its logic (the launch
// level deals the reserved civilizations, launchlevel.cpp's 0x75fb10, in the
// order of an unordered_map<int, unsigned int>), and the browser's own
// library (libc++) orders them otherwise, so the same random seed would deal
// other civilizations. platform/web/include/unordered_map and unordered_set
// stand in front of libc++'s headers of those names and define the
// containers here, in libc++'s namespace, so that the game's source spells
// them std::unordered_map as it does for the original compiler.
//
// What decides the order, all as in <xhash> (and the executable: its
// _Check_size at 0x441e80 grows by 8 below 512 buckets and by 2 below
// 0x1fffffff, then calls _Init and reinserts):
//   - every element lies in one list; each bucket is the run [lo, hi] of
//     that list, or empty;
//   - a new key goes in front of its bucket's run (an empty bucket's at the
//     end of the list); its node is made at the list's front first and then
//     spliced into place;
//   - when size / bucket_count exceeds max_load_factor (1), the table grows
//     and the list is reinserted from its front, element by element;
//   - clear() (and erasing everything at once) goes back to 8 buckets;
//   - std::hash is FNV-1a over the key's bytes (_Hash_bytes, type_traits;
//     -0.0 hashed as 0.0), and over the characters of a std::string.
// A bucket here keeps an `empty` flag where <xhash> keeps the list's end:
// libc++'s list holds its end in the object, so moving the list would leave
// stale ends behind.

#pragma once

#include <__config>

#include <cstddef>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <list>
#include <memory>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

_LIBCPP_BEGIN_NAMESPACE_STD

namespace __msvc {

// _Fnv1a_hasher for a 32-bit size_t.
inline size_t hash_bytes(const unsigned char *first, size_t count)
{
    size_t value = 2166136261U;
    for (size_t i = 0; i < count; ++i) {
        value ^= static_cast<size_t>(first[i]);
        value *= 16777619U;
    }
    return value;
}

template <class T>
inline size_t hash_representation(const T &key)
{
    return hash_bytes(reinterpret_cast<const unsigned char *>(&key), sizeof(T));
}

// std::hash as the game's library defines it, for the keys that have one.
template <class Key, class = void>
struct hash;

template <class Key>
struct hash<Key, typename enable_if<is_integral<Key>::value || is_enum<Key>::value || is_pointer<Key>::value>::type> {
    size_t operator()(const Key &key) const { return hash_representation(key); }
};

template <class Key>
struct hash<Key, typename enable_if<is_floating_point<Key>::value>::type> {
    size_t operator()(const Key &key) const { return hash_representation(key == 0 ? Key(0) : key); }
};

template <class Char, class Traits, class Allocator>
struct hash<basic_string<Char, Traits, Allocator>, void> {
    size_t operator()(const basic_string<Char, Traits, Allocator> &key) const
    {
        return hash_bytes(reinterpret_cast<const unsigned char *>(key.c_str()), key.size() * sizeof(Char));
    }
};

template <>
struct hash<nullptr_t, void> {
    size_t operator()(nullptr_t) const
    {
        void *null = nullptr;
        return hash_representation(null);
    }
};

// What _Umap_traits and _Uset_traits give _Hash: the key of a value.
template <class Key, class Value>
struct map_traits {
    typedef pair<const Key, Value> value_type;
    static const Key &key(const value_type &value) { return value.first; }
};

template <class Key>
struct set_traits {
    typedef Key value_type;
    static const Key &key(const value_type &value) { return value; }
};

// _Hash. Multi is _Traits::_Multi; IsSet makes iterator the list's
// const_iterator, as <xhash> does when key_type and value_type are the same.
template <class Key, class Traits, class Hasher, class KeyEqual, class Allocator, bool Multi, bool IsSet>
class hash_table {
public:
    typedef Key key_type;
    typedef typename Traits::value_type value_type;
    typedef Hasher hasher;
    typedef KeyEqual key_equal;
    typedef typename allocator_traits<Allocator>::template rebind_alloc<value_type> allocator_type;
    typedef list<value_type, allocator_type> list_type;
    typedef typename list_type::size_type size_type;
    typedef typename list_type::difference_type difference_type;
    typedef value_type &reference;
    typedef const value_type &const_reference;
    typedef typename allocator_traits<allocator_type>::pointer pointer;
    typedef typename allocator_traits<allocator_type>::const_pointer const_pointer;
    typedef typename conditional<IsSet, typename list_type::const_iterator, typename list_type::iterator>::type iterator;
    typedef typename list_type::const_iterator const_iterator;
    typedef iterator local_iterator;
    typedef const_iterator const_local_iterator;

private:
    typedef typename list_type::iterator node;     // _Unchecked_iterator (always mutable here)
    struct bucket_range {
        node lo;
        node hi;
        bool empty;
    };
    enum { min_buckets = 8 };
    struct not_a_node {};

public:
    explicit hash_table(const hasher &h = hasher(), const key_equal &eq = key_equal(),
                        const allocator_type &al = allocator_type())
        : m_hash(h), m_equal(eq), m_maxLoadFactor(1.0f), m_list(al)
    {
        init();
    }

    hash_table(const hash_table &right)
        : m_hash(right.m_hash), m_equal(right.m_equal), m_maxLoadFactor(right.m_maxLoadFactor),
          m_list(allocator_traits<allocator_type>::select_on_container_copy_construction(right.m_list.get_allocator()))
    {
        copy(right);
    }

    hash_table(hash_table &&right)
        : m_hash(right.m_hash), m_equal(right.m_equal), m_maxLoadFactor(right.m_maxLoadFactor),
          m_list(std::move(right.m_list)), m_buckets(std::move(right.m_buckets)), m_mask(right.m_mask),
          m_maxidx(right.m_maxidx)
    {
        right.clear();
    }

    hash_table &operator=(const hash_table &right)
    {
        if (this != std::addressof(right)) {
            m_list.clear();
            m_buckets.clear();
            copy(right);
        }
        return *this;
    }

    hash_table &operator=(hash_table &&right)
    {
        if (this != std::addressof(right)) {
            m_hash = right.m_hash;
            m_equal = right.m_equal;
            m_maxLoadFactor = right.m_maxLoadFactor;
            m_buckets = std::move(right.m_buckets);
            m_mask = right.m_mask;
            m_maxidx = right.m_maxidx;
            m_list = std::move(right.m_list);
            right.clear();
        }
        return *this;
    }

    hash_table &operator=(initializer_list<value_type> values)
    {
        clear();
        insert(values.begin(), values.end());
        return *this;
    }

    iterator begin() noexcept { return m_list.begin(); }
    const_iterator begin() const noexcept { return m_list.begin(); }
    iterator end() noexcept { return m_list.end(); }
    const_iterator end() const noexcept { return m_list.end(); }
    const_iterator cbegin() const noexcept { return m_list.begin(); }
    const_iterator cend() const noexcept { return m_list.end(); }

    size_type size() const noexcept { return m_list.size(); }
    size_type max_size() const noexcept { return m_list.max_size(); }
    bool empty() const noexcept { return m_list.empty(); }
    allocator_type get_allocator() const noexcept { return m_list.get_allocator(); }
    hasher hash_function() const { return m_hash; }
    key_equal key_eq() const { return m_equal; }

    size_type bucket_count() const noexcept { return m_maxidx; }
    size_type max_bucket_count() const noexcept { return m_buckets.max_size(); }
    size_type bucket(const key_type &key) const { return hashval(key); }
    size_type bucket_size(size_type b) const
    {
        size_type count = 0;
        if (b < m_maxidx && !m_buckets[b].empty) {
            for (node i = m_buckets[b].lo;; ++i) {
                ++count;
                if (i == m_buckets[b].hi)
                    break;
            }
        }
        return count;
    }
    local_iterator begin(size_type b) { return b < m_maxidx ? iterator(bucket_begin(b)) : end(); }
    local_iterator end(size_type b) { return b < m_maxidx ? iterator(bucket_end(b)) : end(); }
    const_local_iterator begin(size_type b) const
    {
        return b < m_maxidx ? const_iterator(const_cast<hash_table *>(this)->bucket_begin(b)) : end();
    }
    const_local_iterator end(size_type b) const
    {
        return b < m_maxidx ? const_iterator(const_cast<hash_table *>(this)->bucket_end(b)) : end();
    }

    float load_factor() const noexcept { return (float)size() / (float)bucket_count(); }
    float max_load_factor() const noexcept { return m_maxLoadFactor; }
    void max_load_factor(float value)
    {
        if (value != value || value < 0)
            throw out_of_range("invalid hash load factor");
        m_maxLoadFactor = value;
    }

    void rehash(size_type buckets)
    {
        size_type maxsize = m_buckets.max_size() / 2;
        size_type newsize = min_buckets;
        while (newsize < buckets && newsize < maxsize)
            newsize *= 2;
        if (newsize < buckets)
            throw out_of_range("invalid hash bucket count");
        while (!(size() / max_load_factor() < newsize) && newsize < maxsize)
            newsize *= 2;
        init(newsize);
        reinsert();
    }

    void reserve(size_type count) { rehash((size_type)((float)(count / max_load_factor() + 0.5F))); }

    template <class... Args>
    pair<iterator, bool> emplace(Args &&...args)
    {
        m_list.emplace_front(std::forward<Args>(args)...);
        return insert_node(m_list.front(), m_list.begin());
    }

    template <class... Args>
    iterator emplace_hint(const_iterator, Args &&...args)
    {
        return emplace(std::forward<Args>(args)...).first;
    }

    pair<iterator, bool> insert(const value_type &value) { return insert_node(value, not_a_node()); }
    pair<iterator, bool> insert(value_type &&value) { return insert_node(std::move(value), not_a_node()); }
    iterator insert(const_iterator, const value_type &value) { return insert_node(value, not_a_node()).first; }
    iterator insert(const_iterator, value_type &&value) { return insert_node(std::move(value), not_a_node()).first; }

    // A value of another type (a map's pair<Key, Value> and the like): made
    // as a node first, as the original's insert(_Valty&&) does through
    // emplace.
    template <class Value, class = typename enable_if<is_constructible<value_type, Value &&>::value
                                                      && !is_same<typename decay<Value>::type, value_type>::value>::type>
    pair<iterator, bool> insert(Value &&value)
    {
        return emplace(std::forward<Value>(value));
    }

    template <class Iterator>
    void insert(Iterator first, Iterator last)
    {
        for (; first != last; ++first)
            emplace(*first);
    }

    void insert(initializer_list<value_type> values) { insert(values.begin(), values.end()); }

    iterator erase(const_iterator where)
    {
        size_type b = hashval(Traits::key(*where));
        erase_bucket(const_node(where), b);
        return iterator(m_list.erase(where));
    }

    template <class It = iterator, class = typename enable_if<!is_same<It, const_iterator>::value>::type>
    iterator erase(iterator where)
    {
        return erase(const_iterator(where));
    }

    iterator erase(const_iterator first, const_iterator last)
    {
        if (first == cbegin() && last == cend()) {
            clear();
            return begin();
        }
        while (first != last)
            erase(first++);
        return iterator(const_node(first));
    }

    size_type erase(const key_type &key)
    {
        pair<iterator, iterator> range = equal_range(key);
        size_type count = static_cast<size_type>(std::distance(range.first, range.second));
        erase(const_iterator(range.first), const_iterator(range.second));
        return count;
    }

    void clear() noexcept
    {
        m_list.clear();
        init();
    }

    iterator find(const key_type &key) { return lower_bound(key); }
    const_iterator find(const key_type &key) const { return const_cast<hash_table *>(this)->lower_bound(key); }

    size_type count(const key_type &key) const
    {
        pair<const_iterator, const_iterator> range = equal_range(key);
        return static_cast<size_type>(std::distance(range.first, range.second));
    }

    pair<iterator, iterator> equal_range(const key_type &key)
    {
        size_type b = hashval(key);
        node last = bucket_end(b);
        for (node where = bucket_begin(b); where != last; ++where) {
            if (equal(Traits::key(*where), key)) {
                node first = where;
                for (; where != last; ++where) {
                    if (!equal(key, Traits::key(*where)))
                        break;
                }
                return pair<iterator, iterator>(iterator(first), iterator(where));
            }
        }
        return pair<iterator, iterator>(end(), end());
    }

    pair<const_iterator, const_iterator> equal_range(const key_type &key) const
    {
        pair<iterator, iterator> range = const_cast<hash_table *>(this)->equal_range(key);
        return pair<const_iterator, const_iterator>(range.first, range.second);
    }

    void swap(hash_table &right)
    {
        if (this != std::addressof(right)) {
            std::swap(m_hash, right.m_hash);
            std::swap(m_equal, right.m_equal);
            std::swap(m_maxLoadFactor, right.m_maxLoadFactor);
            m_list.swap(right.m_list);
            m_buckets.swap(right.m_buckets);
            std::swap(m_mask, right.m_mask);
            std::swap(m_maxidx, right.m_maxidx);
        }
    }

protected:
    // lower_bound: the first element whose key equals, in the key's bucket.
    iterator lower_bound(const key_type &key)
    {
        size_type b = hashval(key);
        node last = bucket_end(b);
        for (node where = bucket_begin(b); where != last; ++where) {
            if (equal(Traits::key(*where), key))
                return iterator(where);
        }
        return end();
    }

    bool equal(const key_type &a, const key_type &b) const { return m_equal(a, b); }

    // _Insert. `existing` is the node already in the list (emplace, the
    // reinsertion), or not_a_node to make one from the value.
    template <class Value, class Node>
    pair<iterator, bool> insert_node(Value &&value, Node existing)
    {
        size_type b = hashval(Traits::key(value));
        node where = bucket_end(b);
        node first = bucket_begin(b);
        while (where != first) {
            --where;
            if (equal(Traits::key(value), Traits::key(*where))) {
                if (Multi) {
                    ++where;
                    break;
                }
                destroy_if_node(existing);
                return pair<iterator, bool>(iterator(where), false);
            }
        }

        node plist = buy_if_not_node(std::forward<Value>(value), existing);
        node next = plist;
        if (where != ++next)
            m_list.splice(where, m_list, plist);

        insert_bucket(plist, where, b);
        check_size();
        return pair<iterator, bool>(iterator(plist), true);
    }

    template <class Value>
    node buy_if_not_node(Value &&, node plist)
    {
        return plist;
    }

    template <class Value>
    node buy_if_not_node(Value &&value, not_a_node)
    {
        m_list.push_front(std::forward<Value>(value));
        return m_list.begin();
    }

    void destroy_if_node(node plist) { m_list.erase(plist); }
    void destroy_if_node(not_a_node) {}

    node bucket_begin(size_type b) { return m_buckets[b].empty ? m_list.end() : m_buckets[b].lo; }

    node bucket_end(size_type b)
    {
        if (m_buckets[b].empty)
            return m_list.end();
        node answer = m_buckets[b].hi;
        return ++answer;
    }

    void erase_bucket(node plist, size_type b)
    {
        bucket_range &range = m_buckets[b];
        if (range.hi == plist) {
            if (range.lo == plist)
                range.empty = true;
            else
                range.hi = --plist;
        } else if (range.lo == plist) {
            range.lo = ++plist;
        }
    }

    void insert_bucket(node plist, node where, size_type b)
    {
        bucket_range &range = m_buckets[b];
        if (range.empty) {
            range.lo = plist;
            range.hi = plist;
            range.empty = false;
        } else if (range.lo == where) {
            range.lo = plist;
        } else {
            node next = range.hi;
            if (++next == plist)
                range.hi = plist;
        }
    }

    void copy(const hash_table &right)
    {
        m_mask = right.m_mask;
        m_maxidx = right.m_maxidx;
        m_list.clear();
        m_hash = right.m_hash;
        m_equal = right.m_equal;
        m_maxLoadFactor = right.m_maxLoadFactor;
        bucket_range none = {m_list.end(), m_list.end(), true};
        m_buckets.assign(right.m_buckets.size(), none);
        insert(right.begin(), right.end());
    }

    size_type hashval(const key_type &key) const { return m_hash(key) & m_mask; }

    void init(size_type buckets = min_buckets)
    {
        bucket_range none = {m_list.end(), m_list.end(), true};
        m_buckets.assign(buckets, none);
        m_mask = buckets - 1;
        m_maxidx = buckets;
    }

    void check_size()
    {
        if (max_load_factor() < load_factor()) {
            size_type newsize = bucket_count();
            if (newsize < 512)
                newsize *= 8;
            else if (newsize < m_buckets.max_size() / 2)
                newsize *= 2;
            init(newsize);
            reinsert();
        }
    }

    void reinsert()
    {
        if (m_list.empty())
            return;
        node last = m_list.end();
        --last;
        for (;;) {
            node first = m_list.begin();
            bool done = first == last;
            insert_node(*first, first);
            if (done)
                break;
        }
    }

    // A list's const_iterator as its iterator: erasing an empty range gives
    // one back.
    node const_node(const_iterator where) { return m_list.erase(where, where); }

    hasher m_hash;
    key_equal m_equal;
    float m_maxLoadFactor;      // _Max_bucket_size, 1 from the constructor
    list_type m_list;
    vector<bucket_range> m_buckets;
    size_type m_mask;
    size_type m_maxidx;
};

}   // namespace __msvc

template <class Key, class Value, class Hasher = __msvc::hash<Key>, class KeyEqual = equal_to<Key>,
          class Allocator = allocator<pair<const Key, Value>>>
class unordered_map : public __msvc::hash_table<Key, __msvc::map_traits<Key, Value>, Hasher, KeyEqual, Allocator,
                                                false, false> {
    typedef __msvc::hash_table<Key, __msvc::map_traits<Key, Value>, Hasher, KeyEqual, Allocator, false, false> base;

public:
    typedef Value mapped_type;
    typedef typename base::key_type key_type;
    typedef typename base::value_type value_type;
    typedef typename base::size_type size_type;
    typedef typename base::hasher hasher;
    typedef typename base::key_equal key_equal;
    typedef typename base::allocator_type allocator_type;
    typedef typename base::iterator iterator;
    typedef typename base::const_iterator const_iterator;

    unordered_map() : base() {}
    explicit unordered_map(size_type buckets, const hasher &h = hasher(), const key_equal &eq = key_equal(),
                           const allocator_type &al = allocator_type())
        : base(h, eq, al)
    {
        base::rehash(buckets);
    }
    explicit unordered_map(const allocator_type &al) : base(hasher(), key_equal(), al) {}
    template <class Iterator>
    unordered_map(Iterator first, Iterator last) : base()
    {
        base::insert(first, last);
    }
    template <class Iterator>
    unordered_map(Iterator first, Iterator last, size_type buckets, const hasher &h = hasher(),
                  const key_equal &eq = key_equal(), const allocator_type &al = allocator_type())
        : base(h, eq, al)
    {
        base::rehash(buckets);
        base::insert(first, last);
    }
    unordered_map(initializer_list<value_type> values) : base() { base::insert(values.begin(), values.end()); }
    unordered_map(initializer_list<value_type> values, size_type buckets, const hasher &h = hasher(),
                  const key_equal &eq = key_equal(), const allocator_type &al = allocator_type())
        : base(h, eq, al)
    {
        base::rehash(buckets);
        base::insert(values.begin(), values.end());
    }
    unordered_map(const unordered_map &right) = default;
    unordered_map(unordered_map &&right) = default;
    unordered_map &operator=(const unordered_map &right) = default;
    unordered_map &operator=(unordered_map &&right) = default;
    unordered_map &operator=(initializer_list<value_type> values)
    {
        base::operator=(values);
        return *this;
    }

    // _Try_emplace: find, else emplace (a node at the front, then put in
    // place).
    template <class KeyArg, class... Args>
    pair<iterator, bool> try_emplace_impl(KeyArg &&key, Args &&...args)
    {
        iterator where = base::find(key);
        if (where == base::end())
            return base::emplace(piecewise_construct, std::forward_as_tuple(std::forward<KeyArg>(key)),
                                 std::forward_as_tuple(std::forward<Args>(args)...));
        return pair<iterator, bool>(where, false);
    }
    template <class... Args>
    pair<iterator, bool> try_emplace(const key_type &key, Args &&...args)
    {
        return try_emplace_impl(key, std::forward<Args>(args)...);
    }
    template <class... Args>
    pair<iterator, bool> try_emplace(key_type &&key, Args &&...args)
    {
        return try_emplace_impl(std::move(key), std::forward<Args>(args)...);
    }

    template <class Mapped>
    pair<iterator, bool> insert_or_assign(const key_type &key, Mapped &&value)
    {
        iterator where = base::find(key);
        if (where == base::end())
            return base::emplace(key, std::forward<Mapped>(value));
        where->second = std::forward<Mapped>(value);
        return pair<iterator, bool>(where, false);
    }

    mapped_type &operator[](const key_type &key) { return try_emplace(key).first->second; }
    mapped_type &operator[](key_type &&key) { return try_emplace(std::move(key)).first->second; }

    mapped_type &at(const key_type &key)
    {
        iterator where = base::find(key);
        if (where == base::end())
            throw out_of_range("invalid unordered_map<K, T> key");
        return where->second;
    }
    const mapped_type &at(const key_type &key) const
    {
        const_iterator where = base::find(key);
        if (where == base::end())
            throw out_of_range("invalid unordered_map<K, T> key");
        return where->second;
    }

    void swap(unordered_map &right) { base::swap(right); }
};

template <class Key, class Value, class Hasher, class KeyEqual, class Allocator>
inline void swap(unordered_map<Key, Value, Hasher, KeyEqual, Allocator> &left,
                 unordered_map<Key, Value, Hasher, KeyEqual, Allocator> &right)
{
    left.swap(right);
}

template <class Key, class Hasher = __msvc::hash<Key>, class KeyEqual = equal_to<Key>, class Allocator = allocator<Key>>
class unordered_set : public __msvc::hash_table<Key, __msvc::set_traits<Key>, Hasher, KeyEqual, Allocator, false, true> {
    typedef __msvc::hash_table<Key, __msvc::set_traits<Key>, Hasher, KeyEqual, Allocator, false, true> base;

public:
    typedef typename base::key_type key_type;
    typedef typename base::value_type value_type;
    typedef typename base::size_type size_type;
    typedef typename base::hasher hasher;
    typedef typename base::key_equal key_equal;
    typedef typename base::allocator_type allocator_type;
    typedef typename base::iterator iterator;
    typedef typename base::const_iterator const_iterator;

    unordered_set() : base() {}
    explicit unordered_set(size_type buckets, const hasher &h = hasher(), const key_equal &eq = key_equal(),
                           const allocator_type &al = allocator_type())
        : base(h, eq, al)
    {
        base::rehash(buckets);
    }
    template <class Iterator>
    unordered_set(Iterator first, Iterator last) : base()
    {
        base::insert(first, last);
    }
    unordered_set(initializer_list<value_type> values) : base() { base::insert(values.begin(), values.end()); }
    unordered_set(const unordered_set &right) = default;
    unordered_set(unordered_set &&right) = default;
    unordered_set &operator=(const unordered_set &right) = default;
    unordered_set &operator=(unordered_set &&right) = default;

    void swap(unordered_set &right) { base::swap(right); }
};

template <class Key, class Hasher, class KeyEqual, class Allocator>
inline void swap(unordered_set<Key, Hasher, KeyEqual, Allocator> &left,
                 unordered_set<Key, Hasher, KeyEqual, Allocator> &right)
{
    left.swap(right);
}

_LIBCPP_END_NAMESPACE_STD

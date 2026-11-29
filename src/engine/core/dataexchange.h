// dataexchange.h: a value a panel shows and changes without knowing where it
// lies (DataExchange<T>, by RTTI, a RefCounted with a setter and a getter),
// and the one made of two functions (DataExchangeFx<T>, by RTTI). The icon
// screens' difficulty drop-down holds a DataExchange<ref_ptr<const
// Difficulty>> (game/ui/iconscreenpanel.h); the campaigns of the expansions
// make a DataExchangeFx of the player profile's campaign difficulty.
//
// Original path: not known; engine/core/dataexchange.h is ours, as are the
// names of the functions and members. Templates: their instances lie where
// they are first used (DataExchangeFx<ref_ptr<const Difficulty>>'s
// constructor 0x553c30, deleting destructor 0x555050 and slots 2 and 3,
// 0x558f00 and 0x556710, in game/campaign/newdlccampaign.cpp's span).

#pragma once

#include <functional>

#include "engine/core/refcounted.h"

template <class T>
class DataExchange : public RefCounted {
public:
    virtual void set(const T &value) = 0;      // slot 2
    virtual T get() = 0;                       // slot 3
};

template <class T>
class DataExchangeFx : public DataExchange<T> {
public:
    // Called, not inlined: defined outside the class.
    DataExchangeFx(const std::function<void(const T &)> &setter, const std::function<T()> &getter);

    void set(const T &value) override;
    T get() override;

    std::function<void(const T &)> m_setter;    // +0x8
    std::function<T()> m_getter;                // +0x30
};

template <class T>
DataExchangeFx<T>::DataExchangeFx(const std::function<void(const T &)> &setter, const std::function<T()> &getter)
    : m_setter(setter), m_getter(getter)
{
}

template <class T>
void DataExchangeFx<T>::set(const T &value)
{
    m_setter(value);
}

template <class T>
T DataExchangeFx<T>::get()
{
    return m_getter();
}

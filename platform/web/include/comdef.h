// The COM smart pointer of Visual C++ (comdef.h, comip.h), as much of it as
// the reconstructed game uses, for the browser build: a pointer to an
// interface that counts it while it holds it and releases it when it goes,
// with the SDK's semantics (an assignment counts the new interface, & lets
// go of the old one).

#pragma once

#include <stddef.h>

#include <windows.h>

template <typename Interface>
class _com_ptr_t {
public:
    _com_ptr_t() : m_pInterface(NULL) {}
    // Saves the interface and counts it (as the SDK's does).
    _com_ptr_t(Interface *pInterface) : m_pInterface(pInterface) { _AddRef(); }
    _com_ptr_t(const _com_ptr_t &cp) : m_pInterface(cp.m_pInterface) { _AddRef(); }
    _com_ptr_t(_com_ptr_t &&cp) : m_pInterface(cp.m_pInterface) { cp.m_pInterface = NULL; }
    ~_com_ptr_t() { _Release(); }

    // Counts the new interface, then lets go of the old one.
    _com_ptr_t &operator=(Interface *pInterface)
    {
        if (m_pInterface != pInterface) {
            Interface *pOldInterface = m_pInterface;
            m_pInterface = pInterface;
            _AddRef();
            if (pOldInterface != NULL)
                pOldInterface->Release();
        }
        return *this;
    }
    _com_ptr_t &operator=(const _com_ptr_t &cp) { return operator=(cp.m_pInterface); }
    _com_ptr_t &operator=(_com_ptr_t &&cp)
    {
        if (m_pInterface != cp.m_pInterface) {
            Interface *pOldInterface = m_pInterface;
            m_pInterface = cp.m_pInterface;
            cp.m_pInterface = NULL;
            if (pOldInterface != NULL)
                pOldInterface->Release();
        }
        return *this;
    }
    void Attach(Interface *pInterface)
    {
        _Release();
        m_pInterface = pInterface;
    }
    Interface *Detach()
    {
        Interface *pInterface = m_pInterface;
        m_pInterface = NULL;
        return pInterface;
    }
    void Release()
    {
        if (m_pInterface != NULL) {
            m_pInterface->Release();
            m_pInterface = NULL;
        }
    }
    Interface *GetInterfacePtr() const { return m_pInterface; }
    // Lets go of the interface held, for an out parameter (as the SDK's does).
    Interface **operator&()
    {
        _Release();
        m_pInterface = NULL;
        return &m_pInterface;
    }
    Interface *operator->() const { return m_pInterface; }
    operator Interface *() const { return m_pInterface; }
    operator bool() const { return m_pInterface != NULL; }

private:
    void _AddRef()
    {
        if (m_pInterface != NULL)
            m_pInterface->AddRef();
    }
    void _Release()
    {
        if (m_pInterface != NULL)
            m_pInterface->Release();
    }

    Interface *m_pInterface;
};

#define _COM_SMARTPTR_TYPEDEF(Interface, IID) typedef _com_ptr_t<Interface> Interface##Ptr

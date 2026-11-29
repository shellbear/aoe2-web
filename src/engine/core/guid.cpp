// guid.cpp: an identifier of sixteen bytes (guid.h).
//
// Original path: not known (provisional). The file runs from 0x43bd60 to
// 0x43c010: in front of it lies AppendToFilePathFileServer's function
// (0x43bc10, whose virtual table, 0x9aed8c, its format follows in the
// executable's data), behind it engine/core/handleobject.cpp. Its five
// functions lie in the order of their decorated names: the constructor from
// a GUID (`??0Guid@@QAE@ABU_GUID@@@Z`) and the one without arguments
// (`...@XZ`), then create, then the two toString, the member before the
// static one (`QBE` sorts before `SA`).

#include "engine/core/guid.h"

#include <windows.h>

#include "engine/core/strformat.h"
#include "engine/strings/strings.h"

// 0x43bd60
Guid::Guid(const GUID &guid)
{
    m_guid.Data1 = guid.Data1;
    m_guid.Data2 = guid.Data2;
    m_guid.Data3 = guid.Data3;
    m_guid.Data4[0] = guid.Data4[0];
    m_guid.Data4[1] = guid.Data4[1];
    m_guid.Data4[2] = guid.Data4[2];
    m_guid.Data4[3] = guid.Data4[3];
    m_guid.Data4[4] = guid.Data4[4];
    m_guid.Data4[5] = guid.Data4[5];
    m_guid.Data4[6] = guid.Data4[6];
    m_guid.Data4[7] = guid.Data4[7];
}

// 0x43bdc0
Guid::Guid()
{
    m_guid.Data1 = 0;
    m_guid.Data2 = 0;
    m_guid.Data3 = 0;
    m_guid.Data4[0] = 0;
    m_guid.Data4[1] = 0;
    m_guid.Data4[2] = 0;
    m_guid.Data4[3] = 0;
    m_guid.Data4[4] = 0;
    m_guid.Data4[5] = 0;
    m_guid.Data4[6] = 0;
    m_guid.Data4[7] = 0;
}

// 0x43bde0
GUID Guid::create()
{
    GUID guid;
    CoCreateGuid(&guid);
    return guid;
}

// 0x43be00
String Guid::toString() const
{
    return toString(m_guid);
}

// 0x43be60
String Guid::toString(const GUID &guid)
{
    return String("%08x-%04x-%04x-%02x%02x%02x%02x%02x%02x%02x%02x", guid.Data1, guid.Data2, guid.Data3,
                  guid.Data4[0], guid.Data4[1], guid.Data4[2], guid.Data4[3], guid.Data4[4], guid.Data4[5],
                  guid.Data4[6], guid.Data4[7]);
}

// guid.h: an identifier of sixteen bytes, a Windows GUID, which the
// operating system makes new and which spells itself in the usual form
// ("%08x-%04x-%04x-%02x%02x%02x%02x%02x%02x%02x%02x"). The game's options
// (game/settings/gameoptions.h, "&mGuid" in their reading) get a new one
// with each reset, and the transfers of files name theirs by it
// ("FileTransferMsgAck: guid: %s ...").
//
// Original path: not known; engine/core/guid.cpp is provisional (the
// Definitive Edition's identifier lies, without a path of its own, in front
// of Engine/Core/Guid/StreamableGuid.cpp). The class has no virtual
// function, so no RTTI: its name and every other name here are ours, chosen
// to sort in the order the functions lie in (guid.cpp).

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/strings/strings.h"

class Guid {
public:
    // 0x43bdc0: all zero.
    Guid();
    // 0x43bd60: a copy of the parts of a GUID, one after the other.
    Guid(const GUID &guid);

    // 0x43bde0: a new GUID, from the operating system (CoCreateGuid; what
    // it returns is not looked at).
    static GUID create();

    // 0x43be00: the identifier spelt in the usual form.
    String toString() const;
    // 0x43be60: a GUID spelt in the usual form: the first part in eight
    // hexadecimal digits, the next two in four, then the eight bytes in two
    // each.
    static String toString(const GUID &guid);

    GUID m_guid;    // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Guid, m_guid) == 0x0, "");
static_assert(sizeof(Guid) == 0x10, "");
#endif

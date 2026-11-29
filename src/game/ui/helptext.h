// helptext.h: the help texts of the game's buttons and screens, made from a
// text of the string tables: its tags filled in with the cost and the
// figures of a unit type or a technology, and its changes of font marked.
//
// Original path: not known; game/ui/helptext.h is provisional (helptext.cpp).

#pragma once

#include "engine/ui/textpanel.h"

// The text a help shows (0x773f70): `text` with each tag between < and >
// replaced. <cost> is the cost of the unit type `id` of the player whose
// view the game shows (of the world's when there is none), or of the
// technology `id` when `isTech`; <hp>, <attack>, <range>, <armor>,
// <piercearmor> and <garrison> are the unit type's figures (<invalid tag> for
// a technology or a type that is neither a unit nor a building); <b> and <i>
// turn bold and italic on and off from that point, which the text's font
// changes record; any other tag becomes <unknown tag>. The name is ours.
FormattedText FormatHelpText(const char *text, int id, bool isTech);

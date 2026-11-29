// maplocationdropdowndata.cpp: the kinds of map of the game setup screen's
// map-location drop-down list (maplocationdropdowndata.h).
//
// Original path: not known. 0x655040 is the game setup screen file's
// (game/ui/gamesetupscreen.cpp, 0x644550 to 0x662330), split out with its
// class. The constructor is defined in the header, where the screen's code
// inlines it (0x65afc5) as the executable does; the deleting destructor
// (0x57d460) is the compiler's.
//
// MapLocationDropDownDataCustom (0x662330, 0x662490, 0x662530, vtable
// 0x9d16e0) is the next translation unit: maplocationdropdowndatacustom.cpp.

#include "game/ui/gamesetupscreen/maplocationdropdowndata.h"

#include "game/settings/gameoptions.h"

// 0x655040
void MapLocationDropDownData::apply(GameOptions *options) const
{
    options->setUserChosenMapType(m_mapType);
}

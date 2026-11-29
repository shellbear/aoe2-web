// maplocationdropdowndatacustom.cpp: the custom map's choice of the game
// setup screen's map-location drop-down list (maplocationdropdowndata.h).
//
// Original path: not known; the name is ours, after the class (RTTI:
// MapLocationDropDownDataCustom, derived from MapLocationDropDownData). The
// unit runs from 0x662330 to 0x662680, behind the game setup screen's and in
// front of InGameMenuDialog's. Its deleting destructor (0x662490) is the
// compiler's.

#include "game/ui/gamesetupscreen/maplocationdropdowndata.h"

#include <utility>

#include "game/settings/gameoptions.h"

// 0x662330
MapLocationDropDownDataCustom::MapLocationDropDownDataCustom(UniqueFile mapFile, UniqueFile scenarioFile)
    : MapLocationDropDownData(0x3b)
{
    m_mapFile = std::move(mapFile);
    m_scenarioFile = std::move(scenarioFile);
}

// 0x662530
void MapLocationDropDownDataCustom::apply(GameOptions *options) const
{
    options->setUserChosenMapType(0x3b);
    options->mCustomRandomMapFile = m_mapFile;
    options->mCustomRandomMapScenarioFile = m_scenarioFile;
}

// 0x662580
// TODO(decomp): the scenario's part is its file's extension (0x43ad30,
// FilePath::getExtension), as the executable has it.
String MapLocationDropDownDataCustom::getName() const
{
    if (m_scenarioFile.m_filePath.m_fileName.Length() == 0)
        return m_mapFile.m_filePath.m_fileName;
    return String("%s(+%s)", m_mapFile.m_filePath.m_fileName.cString(), m_scenarioFile.m_filePath.getExtension());
}

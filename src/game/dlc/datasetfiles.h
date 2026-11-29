// datasetfiles.h: the files of a kind a data set's content has (the AI's
// scripts and personalities, the data).
//
// Original path: not known; game/dlc/datasetfiles.h is provisional. The
// names are ours.

#pragma once

#include <vector>

#include "engine/filesystem.h"
#include "engine/filesystem/storagepoint.h"

class GameDataSet;

// 0x5e0190: whether the files of a kind (DataSetFileExtensions::Kind) may
// lie in the archives (StoragePoint::DRS) as well: the AI's scripts and
// personalities.
bool isArchivedKind(unsigned int kind);
// 0x5e01a0: the name itself when the file is in the storage point or, for a
// kind the archives may hold, in a package of the resource manager; else for
// such a kind the data set's folder and the name ("<folder>\\<name>") when
// that is in the archives' storage point; else empty.
String findFile(const String &name, unsigned int kind, StoragePoint point, const GameDataSet *dataSet);
// 0x5dfaa0: the file of a name with one of the names a kind accepts: the
// name as it is when its extension is one of them, else the name with each
// one appended in turn (findFile); empty when there is none.
String findFileWithExtensions(const String &name, unsigned int kind, StoragePoint point, const GameDataSet *dataSet);
// 0x5dff60: the path on disk of a data set's file of a kind by its name,
// looked for in a storage point (through the mods), then for a kind the
// archives may hold, in the archives' storage point (StoragePoint::DRS);
// empty when there is none. The result is a copy of a text the function
// keeps (a static local). A scenario's AI rules look for theirs as kind 1 in
// the AI's storage point, as do the AI's scripts (0x4a43e0).
String findDataSetFile(const String &name, unsigned int kind, StoragePoint point, const GameDataSet *dataSet);
// 0x5dfdb0: adds to `found` the files of a storage point that have a kind's
// extension or one of its other ones, and those of the archives for a kind
// they may lie in. The flags are FindAllMatchingFiles'; the files after the
// first search are added to what the list holds.
void findDataSetFiles(unsigned int kind, StoragePoint point, const GameDataSet *dataSet,
                      std::vector<TFileInfo> *found, FindFlags flags);

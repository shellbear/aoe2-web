// uniquefile.cpp: UniqueFile (uniquefile.h): its description, the
// computation of its CRC, the registration with the reflection, which
// Engine::createTypes calls first, and the instances of the reflection's
// templates it makes.
//
// Original path: not known (provisional). The unit runs from 0x4a2420 to
// 0x4a2d90 (UpdateManager's file follows).

#include "engine/filesystem/uniquefile.h"

#include "engine/core/indent.h"
#include "engine/core/strformat.h"
#include "engine/reflect/reflect.h"
#include "keptoutofline.h"

// A call that must succeed: its failure is returned at once.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x4a2420
template
void ReflectClass<UniqueFile>::addMember<unsigned int>(String name, void (UniqueFile::*set)(const unsigned int &),
    unsigned int &(UniqueFile::*get)(), const unsigned int &(UniqueFile::*getConst)() const);

// 0x4a2570
template
void ReflectClass<UniqueFile>::addMember<FilePath>(String name, void (UniqueFile::*set)(const FilePath &),
    FilePath &(UniqueFile::*get)(), const FilePath &(UniqueFile::*getConst)() const);

// 0x4a26c0
template
void *ReflectClass<UniqueFile>::create();

// 0x4a2770
// The second line's indentation is made again, not the first's reused.
String UniqueFile::getDescription(int depth) const
{
    String indentation = Indent(depth);
    String text = indentation + m_filePath.getDescription() + "\n";
    text += String("%sCrc: %d\n", Indent(depth), m_crc);
    return text;
}

// 0x4a28f0
template
const std::type_info &ReflectClass<UniqueFile>::getTypeInfo() const;

// 0x4a2900
// Result's copy constructor is expanded where the failure is returned
// (zeroed, the failure shared, the lines assigned, as operator= does).
Result UniqueFile::updateCrc()
{
    unsigned int crc = 0;
    RESULT_CHECK(m_filePath.getCrc32(&crc));
    m_crc = crc;
    return Result();
}

// 0x4a2b20
void registerUniqueFile()
{
    g_reflectRegistry->add(new ReflectClass<UniqueFile>("UniqueFile"));
    reflectMember("UniqueFile", "FilePath", &UniqueFile::setFilePath, &UniqueFile::getFilePath,
                  &UniqueFile::getFilePath);
    reflectMember("UniqueFile", "Crc", &UniqueFile::setCrc, &UniqueFile::getCrc, &UniqueFile::getCrc);
}

// 0x4a2d70
// The setter the registration takes the address of, kept out of line.
KEPT_OUT_OF_LINE(UniqueFile::setFilePath);

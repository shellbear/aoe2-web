// registryoptions.cpp: the options the game keeps in the registry
// (RegistryOptions, src/Decomp/Placeholders.h). The class is replaced
// (docs/reconstruction.md: the browser keeps the options in its storage,
// platform/web/subsystems.cpp) but for the file's static scroll scale and
// the number options' getter and setter, which are the game's own: the
// setter keeps a value within its table entry's bounds, then writes it
// through the key of the registry (RegistryKey, whose browser copy keeps
// it in the page's storage).
//
// Original path: not known; engine/registryoptions.cpp is provisional. The
// class's code lies at 0x44cb80 to 0x44cd20 and on, behind the reflection's
// file. Its statics: the instance's pointer (0xad146c), a scale of the
// scroll speed (0xad1470, the static initialiser 133) right behind it, and
// the table of the number options (0xaaca40 to 0xaace00: for each its
// index, its name in 32 characters, its default, least and most), which
// the static initialiser 134 (0x4102f0) fills and decomp/replaced.tsv
// lists as replaced: platform/web/subsystems.cpp keeps the same defaults
// and bounds.

#include "scrollspeedscale.h"

#include "Decomp/Placeholders.h"

// 0x4102e0 (static initialiser 133)
// Nothing reads it: most likely the original header's static
// (scrollspeedscale.h).
static ScrollSpeedScale s_scrollSpeed;

// 0x44cd20
int RegistryOptions::getNumberOption(unsigned int index)
{
    if (index <= 19)
        return m_numbers[index];
    return 0;
}

// 0x44cfc0
void RegistryOptions::setNumberOption(unsigned int index, int value)
{
    if (index <= 19) {
        const NumberOption &option = m_numberTable[index];
        int kept = value < option.least ? option.least : value > option.most ? option.most : value;
        m_numbers[index] = kept;
        m_key->setNumberValue(true, m_numberTable[index].name, kept);
    }
}

// tarray.cpp: TArray's empty element operations (engine/core/tarray.h),
// defined apart from every file that calls them.
//
// The executable calls Construct and Destruct from the arrays' Add(), Free,
// RemoveAt and Resize, although they do nothing (the linker's one empty body
// of two arguments, 0x43c7b0, which src/stat_obj.cpp carries). A compiler
// that sees an empty body drops the call, so the bodies are here, out of the
// callers' sight, with an instance for each array the game makes. Original
// path not known; this file is ours.

#include "engine/core/tarray.h"

class ButtonPanel;
class DeviceResourceUserBase;
class Panel;
struct TextRange;

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Construct(T *elements, unsigned int count) noexcept
{
}

template <class T, TArrayGrowth Growth>
void TArray<T, Growth>::Destruct(T *elements, unsigned int count) noexcept
{
}

// The arrays of the file system (engine/filesystem.cpp), of the draw
// system's users (engine/render/drawsystem.cpp), of the master objects'
// terrains (m_s_obj.cpp) and of the options dialog's check boxes
// (game/ui/configdialog.h).
template void TArray<TextRange>::Construct(TextRange *elements, unsigned int count) noexcept;
template void TArray<TextRange>::Destruct(TextRange *elements, unsigned int count) noexcept;
template void TArray<unsigned int>::Construct(unsigned int *elements, unsigned int count) noexcept;
template void TArray<unsigned int>::Destruct(unsigned int *elements, unsigned int count) noexcept;
template void TArray<DeviceResourceUserBase *, GrowByDoubling>::Construct(DeviceResourceUserBase **elements,
                                                                          unsigned int count) noexcept;
template void TArray<DeviceResourceUserBase *, GrowByDoubling>::Destruct(DeviceResourceUserBase **elements,
                                                                         unsigned int count) noexcept;
template void TArray<short, GrowByDoubling>::Construct(short *elements, unsigned int count) noexcept;
template void TArray<short, GrowByDoubling>::Destruct(short *elements, unsigned int count) noexcept;
template void TArray<ButtonPanel *>::Construct(ButtonPanel **elements, unsigned int count) noexcept;
template void TArray<ButtonPanel *>::Destruct(ButtonPanel **elements, unsigned int count) noexcept;
template void TArray<Panel *>::Construct(Panel **elements, unsigned int count) noexcept;
template void TArray<Panel *>::Destruct(Panel **elements, unsigned int count) noexcept;

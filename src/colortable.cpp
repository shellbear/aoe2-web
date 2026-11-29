// colortable.cpp: see colortable.h. Reconstructed: the constructor, which
// reads a table from the data file, and the destructor.

// sscanf, as the original calls it (the secure C runtime would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "colortable.h"

#include <stdio.h>
#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/filesystem.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/strings/strings.h"

// 0x56ab80
// 0.78: the executable expands Result's assignment for the first four
// reads, with a test that the result is not assigned to itself that
// engine/result.h's inline operator= does not have, and calls it out of line
// (0x45bac0) for the other five.
// The shadows' table is a text file of 256 numbers, one a line, in the
// data's storage point; a line that cannot be read ends it.
RGE_Color_Table::RGE_Color_Table(Result *result, Stream *stream)
{
    *result = stream->Read(&m_id, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_playerColorBase, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_unitOutlineColor, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_unitSelectionColor1, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_unitSelectionColor2, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_minimapColor, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_minimapColor2, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_minimapColor3, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_statisticsText, 4);
    if (result->failure)
        return;
    m_shadows = NULL;
    if (m_id == 10) {
        String line;
        m_shadows = new unsigned char[256];
        for (int i = 0; i < 256; i++)
            m_shadows[i] = 0;
        ref_ptr<TFile> file;
        Result opened = g_fileSystem->CreateFile(&file, "shadow.col", StoragePoint::DAT, 0x1204);
        opened.inspected = true;
        if (!opened.failure) {
            for (int i = 0; i < 256; i++) {
                if (!file.pointer->Read(&line))
                    break;
                int value;
                sscanf(line.cString(), "%d", &value);
                m_shadows[i] = (unsigned char)value;
            }
        }
    }
    unk_0x30 = 0;
    unk_0x34 = 0;
    unk_0x38 = 0;
}

// 0x56b010, 0x56b080 (deleting)
RGE_Color_Table::~RGE_Color_Table()
{
    if (m_shadows != NULL) {
        delete[] m_shadows;
        m_shadows = NULL;
    }
}

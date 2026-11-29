// influencemap.cpp: a grid of byte values over the map (influencemap.h).
// Partly reconstructed: the constructor and the destructor, a tile's value
// read and set (what the information AI's update reaches), and what the
// information AI's placement map uses: the values lowered, raised and set
// by tile and by rectangle, the fill and the ceiling; the save
// and the load.
//
// Original path: not known; influencemap.cpp is provisional.

#include "influencemap.h"

#include <string.h>

#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x7ebf70
InfluenceMap::InfluenceMap(int width, int height, unsigned char value)
    : m_width(width), m_height(height), m_originX(0), m_originY(0)
{
    int size = width * height;
    unsigned char *values = new unsigned char[size];
    m_values = values;
    if (size > 0) {
        for (int i = 0; i < size; i++)
            values[i] = value;
    }
    m_rows = new unsigned char *[m_height];
    if (m_rows != NULL) {
        int offset = 0;
        for (int row = 0; row < m_height; row++) {
            m_rows[row] = m_values + offset;
            offset += m_width;
        }
    }
}

// 0x7ec020, 0x7ec050 (deleting)
InfluenceMap::~InfluenceMap()
{
    if (m_values != NULL)
        delete[] m_values;
    if (m_rows != NULL)
        delete[] m_rows;
}

// 0x7ec080
// 0.899 (the floor as a ternary in the
// executable's sense, `lowered < 0 ? 0 : lowered`, cast once). The tests
// and store match; the executable takes the grid's origin off both
// coordinates before the first test, the compiler here between them.
int InfluenceMap::lowerValue(int x, int y, unsigned char amount)
{
    int row = y - m_originY;
    int column = x - m_originX;
    if (column >= 0 && row >= 0 && column < m_width && row < m_height) {
        unsigned char *value = m_rows[row] + column;
        if (*value < m_ceiling) {
            int lowered = *value - amount;
            *value = (unsigned char)(lowered < 0 ? 0 : lowered);
        }
        return 1;
    }
    return 0;
}

// 0x7ec0e0
// 0.971 with the floor cast once after the
// ternary, as in lowerValue.
// TODO(decomp): the rows are kept on the grid by its width, not its
// height, as the executable has it (the grid is square where it is used).
int InfluenceMap::lowerArea(int left, int top, int right, int bottom, unsigned char amount)
{
    left -= m_originX;
    right -= m_originX;
    top -= m_originY;
    bottom -= m_originY;
    if (left < 0)
        left = 0;
    else if (left >= m_width)
        left = m_width - 1;
    if (top < 0)
        top = 0;
    else if (top >= m_width)
        top = m_width - 1;
    if (right < 0)
        right = 0;
    else if (right >= m_width)
        right = m_width - 1;
    if (bottom < 0)
        bottom = 0;
    else if (bottom >= m_width)
        bottom = m_width - 1;
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            unsigned char *value = &m_rows[y][x];
            if (*value < m_ceiling) {
                int lowered = *value - amount;
                *value = (unsigned char)(lowered < 0 ? 0 : lowered);
            }
        }
    }
    return 1;
}

// 0x7ec1b0
// 0.860: as lowerValue.
int InfluenceMap::raiseValue(int x, int y, unsigned char amount)
{
    int row = y - m_originY;
    int column = x - m_originX;
    if (column >= 0 && row >= 0 && column < m_width && row < m_height) {
        unsigned char *value = m_rows[row] + column;
        unsigned char ceiling = m_ceiling;
        if (*value < ceiling) {
            unsigned int raised = *value + amount;
            if (raised >= ceiling)
                *value = ceiling - 1;
            else
                *value = (unsigned char)raised;
        }
        return 1;
    }
    return 0;
}

// 0x7ec220
// TODO(decomp): the rows kept on the grid by its width, as lowerArea.
int InfluenceMap::raiseArea(int left, int top, int right, int bottom, unsigned char amount)
{
    right -= m_originX;
    bottom -= m_originY;
    top -= m_originY;
    left -= m_originX;
    if (left < 0)
        left = 0;
    else if (left >= m_width)
        left = m_width - 1;
    if (top < 0)
        top = 0;
    else if (top >= m_width)
        top = m_width - 1;
    if (right < 0)
        right = 0;
    else if (right >= m_width)
        right = m_width - 1;
    if (bottom < 0)
        bottom = 0;
    else if (bottom >= m_width)
        bottom = m_width - 1;
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            unsigned char *value = &m_rows[y][x];
            unsigned char ceiling = m_ceiling;
            if (*value < ceiling) {
                unsigned int raised = *value + amount;
                if (raised >= ceiling)
                    *value = ceiling - 1;
                else
                    *value = (unsigned char)raised;
            }
        }
    }
    return 1;
}

// 0x7ec300
int InfluenceMap::fill(unsigned char value)
{
    int size = m_height * m_width;
    unsigned char *values = m_values;
    if (size > 0) {
        for (int i = 0; i < size; i++)
            values[i] = value;
    }
    return 1;
}

// 0x7ec340
// TODO(decomp): the size read replaces the grid's without reallocating it,
// as the executable does.
Result InfluenceMap::load(Stream *stream)
{
    RESULT_CHECK(stream->Read(&m_width, 4));
    RESULT_CHECK(stream->Read(&m_height, 4));
    RESULT_CHECK(stream->Read(&m_originX, 4));
    RESULT_CHECK(stream->Read(&m_originY, 4));
    RESULT_CHECK(stream->Read(&m_ceiling, 1));
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            unsigned char value;
            RESULT_CHECK(stream->Read(&value, 1));
            m_rows[y][x] = value;
        }
    }
    return Result("", 0);
}

// 0x7ec700
int InfluenceMap::getValue(int x, int y)
{
    return (m_rows[y - m_originY] - m_originX)[x];
}

// 0x7ec720
int InfluenceMap::maxValue()
{
    int size = m_height * m_width;
    unsigned char *values = m_values;
    int best = values[0];
    for (int i = 0; i < size; i++) {
        if (values[i] > best)
            best = values[i];
    }
    return best;
}

// 0x7ec7e0
Result InfluenceMap::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_width, 4));
    RESULT_CHECK(stream->Write(&m_height, 4));
    RESULT_CHECK(stream->Write(&m_originX, 4));
    RESULT_CHECK(stream->Write(&m_originY, 4));
    RESULT_CHECK(stream->Write(&m_ceiling, 1));
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++)
            RESULT_CHECK(stream->Write(&m_rows[y][x], 1));
    }
    return Result();
}

// 0x7ecba0
void InfluenceMap::setOrigin(int x, int y)
{
    m_originX = x;
    m_originY = y;
}

// 0x7ecbc0
void InfluenceMap::setCeiling(unsigned char value)
{
    if (value != 0)
        m_ceiling = value;
}

// 0x7ecbe0
int InfluenceMap::setValue(int x, int y, unsigned char value)
{
    x -= m_originX;
    if (x < 0)
        return 0;
    y -= m_originY;
    if (y < 0)
        return 0;
    if (x >= m_width || y >= m_height)
        return 0;
    m_rows[y][x] = value;
    return 1;
}

// 0x7ecc20
int InfluenceMap::setArea(int left, int top, int right, int bottom, unsigned char value)
{
    left -= m_originX;
    bottom -= m_originY;
    right -= m_originX;
    top -= m_originY;
    if (left < 0 || top < 0 || left >= m_width || top >= m_height || right < 0 || bottom < 0 || right >= m_width
        || bottom >= m_height)
        return 0;
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++)
            m_rows[y][x] = value;
    }
    return 1;
}

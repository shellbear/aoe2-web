// tmasterplayer.cpp: the game's template of a player of a civilization
// (tmasterplayer.h).

#include "tmasterplayer.h"

#include "tmasterobject.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x8d1b30
TRIBE_Master_Player::TRIBE_Master_Player(Result *result, Stream *stream) : RGE_Master_Player(result, stream)
{
    m_type = 1;
    *result = Result(*result);
}

// 0x8d1c10, 0x8d1c60 (deleting)
TRIBE_Master_Player::~TRIBE_Master_Player()
{
}

// 0x8d1c90
// 0.989: the calls and their order match; the executable shares one store
// of the new object for the three kinds.
Result TRIBE_Master_Player::createObject(Stream *stream, unsigned char type, MasterSprites *sprites,
                                         MasterSounds *sounds, short index)
{
    Result result;
    if (type == 15)
        m_masterObjects[index] = new TRIBE_Master_Tree_Object(&result, stream, sprites, sounds, 1);
    else if (type == 70)
        m_masterObjects[index] = new TRIBE_Master_Combat_Object(&result, stream, sprites, sounds, 1);
    else if (type == 80)
        m_masterObjects[index] = new TRIBE_Master_Building_Object(&result, stream, sprites, sounds, 1);
    else
        result = RGE_Master_Player::createObject(stream, type, sprites, sounds, index);
    RESULT_CHECK(result);
    return Result();
}

// 0x8d2010
void TRIBE_Master_Player::createObjectText(FILE *infile, unsigned char type, MasterSprites *sprites,
                                           MasterSounds *sounds, short index)
{
    if (type == 15)
        m_masterObjects[index] = new TRIBE_Master_Tree_Object(infile, sprites, sounds, index, 1);
    else if (type == 70)
        m_masterObjects[index] = new TRIBE_Master_Combat_Object(infile, sprites, sounds, index, 1);
    else if (type == 80)
        m_masterObjects[index] = new TRIBE_Master_Building_Object(infile, sprites, sounds, index, 1);
    else
        RGE_Master_Player::createObjectText(infile, type, sprites, sounds, index);
}

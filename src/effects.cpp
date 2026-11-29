// effects.cpp: see effects.h. Reconstructed: the reading of the effects, the
// destructor and the doing of an effect. Not reconstructed yet: slot 1
// (0x833b80).

#include "effects.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"
#include "game/world/worldplayer.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x8332c0
// The fields in the data file's order (checked against empires2_x2_p1.dat:
// 798 effects, "New Technology" first); the name is read at +0x2, as the
// executable passes.
RGE_Effects::RGE_Effects(Result *result, Stream *stream)
{
    *result = stream->Read(&m_count, 4);
    if (result->failure)
        return;
    if (m_count < 1) {
        m_effects = NULL;
        m_count = 0;
        return;
    }
    m_effects = (RGE_Effect *)calloc(m_count, sizeof(RGE_Effect));
    for (int i = 0; i < m_count; i++) {
        RGE_Effect *effect = &m_effects[i];
        *result = stream->Read(effect->m_name, 31);
        if (result->failure)
            return;
        *result = stream->Read(&effect->m_commandCount, 2);
        if (result->failure)
            return;
        if (effect->m_commandCount < 1) {
            effect->m_commands = NULL;
        } else {
            effect->m_commands = (RGE_Effect_Command *)calloc(effect->m_commandCount, sizeof(RGE_Effect_Command));
            for (int j = 0; j < effect->m_commandCount; j++) {
                RGE_Effect_Command *command = &effect->m_commands[j];
                *result = stream->Read(&command->m_type, 1);
                if (result->failure)
                    return;
                *result = stream->Read(&command->m_a, 2);
                if (result->failure)
                    return;
                *result = stream->Read(&command->m_b, 2);
                if (result->failure)
                    return;
                *result = stream->Read(&command->m_c, 2);
                if (result->failure)
                    return;
                *result = stream->Read(&command->m_d, 4);
                if (result->failure)
                    return;
            }
        }
    }
}

// 0x8337a0, 0x833840 (deleting)
RGE_Effects::~RGE_Effects()
{
    for (short i = 0; i < m_count; i++) {
        if (m_effects[i].m_commands != NULL)
            free(m_effects[i].m_commands);
        m_effects[i].m_commands = NULL;
    }
    if (m_effects != NULL) {
        free(m_effects);
        m_effects = NULL;
    }
    m_count = 0;
}

// 0x833870
void RGE_Effects::applyEffect(short effect, WorldPlayer *player)
{
    if (effect >= m_count || effect < 0)
        return;
    RGE_Effect *entry = &m_effects[effect];
    if (entry == NULL)
        return;
    for (short i = 0; i < entry->m_commandCount; i++) {
        RGE_Effect_Command *command = &entry->m_commands[i];
        switch (command->m_type) {
        case 0:
            player->ModifyOwnMasterObjects(command->m_a, command->m_b, command->m_d, command->m_c);
            break;
        case 1:
            if (command->m_a > -1)
                player->modifyResource(command->m_a, command->m_d, (unsigned char)command->m_b);
            break;
        case 2:
            if (command->m_a > -1)
                player->enableMasterObject(command->m_a, (unsigned char)command->m_b);
            break;
        case 3:
            player->upgradeMasterObject(command->m_a, command->m_b);
            break;
        case 4:
            player->ModifyOwnMasterObjectsDelta(command->m_a, command->m_b, command->m_d, command->m_c);
            break;
        case 5:
            player->ModifyOwnMasterObjectsPercent(command->m_a, command->m_b, command->m_d, command->m_c);
            break;
        case 6:
            if (command->m_a > -1)
                player->multiplyResource(command->m_a, command->m_d);
            break;
        case 10:
            player->teamModifyOwnMasterObjects(command->m_a, command->m_b, command->m_d, command->m_c);
            break;
        case 11:
            if (command->m_a > -1)
                player->teamModifyResource(command->m_a, command->m_d, (unsigned char)command->m_b);
            break;
        case 12:
            if (command->m_a > -1)
                player->teamEnableMasterObject(command->m_a, (unsigned char)command->m_b);
            break;
        case 13:
            player->teamUpgradeMasterObject(command->m_a, command->m_b);
            break;
        case 14:
            player->teamModifyOwnMasterObjectsDelta(command->m_a, command->m_b, command->m_d, command->m_c);
            break;
        case 15:
            player->teamModifyOwnMasterObjectsPercent(command->m_a, command->m_b, command->m_d, command->m_c);
            break;
        case 16:
            if (command->m_a > -1)
                player->teamMultiplyResource(command->m_a, command->m_d);
            break;
        }
    }
}

// 0x833b50
RGE_Effect *RGE_Effects::getEffect(short effect)
{
    if (effect < m_count && effect >= 0)
        return &m_effects[effect];
    return NULL;
}

// 0x833b80
// The number of effects, then each one's name, its number of commands and its
// commands; the first failure is the result.
Result RGE_Effects::write(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_count, 4));
    for (int i = 0; i < m_count; i++) {
        RGE_Effect *effect = &m_effects[i];
        RESULT_CHECK(stream->Write(effect->m_name, 31));
        RESULT_CHECK(stream->Write(&effect->m_commandCount, 2));
        for (int j = 0; j < effect->m_commandCount; j++) {
            RGE_Effect_Command *command = &effect->m_commands[j];
            RESULT_CHECK(stream->Write(&command->m_type, 1));
            RESULT_CHECK(stream->Write(&command->m_a, 2));
            RESULT_CHECK(stream->Write(&command->m_b, 2));
            RESULT_CHECK(stream->Write(&command->m_c, 2));
            RESULT_CHECK(stream->Write(&command->m_d, 4));
        }
    }
    return Result();
}

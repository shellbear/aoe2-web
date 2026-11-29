// teffects.cpp: see teffects.h.

#include "teffects.h"

#include "game/world/worldplayer.h"
#include "keptoutofline.h"

// 0x855f80
TRIBE_Effects::TRIBE_Effects(Result *result, Stream *stream) : RGE_Effects(result, stream)
{
}

// 0x855fe0 (deleting)
// The scalar deleting destructor of the compiler's destructor (teffects.h).
KEPT_OUT_OF_LINE_CALLED(TRIBE_Effects::~TRIBE_Effects);

// 0x856040
void TRIBE_Effects::applyEffect(short effect, WorldPlayer *player)
{
    if (effect >= m_count || effect < 0)
        return;
    RGE_Effect *entry = &m_effects[effect];
    if (entry == NULL)
        return;
    for (int i = 0; i < entry->m_commandCount; i++) {
        RGE_Effect_Command *command = &entry->m_commands[i];
        switch (command->m_type) {
        case 'e':
            player->m_techTree->modifyTechCost(command->m_a, command->m_b, (unsigned short)(int)command->m_d,
                                               command->m_c);
            break;
        case 'f':
            if ((int)command->m_d != -1)
                player->disableTech((int)command->m_d, 0);
            break;
        case 'g':
            player->m_techTree->modifyTechTime(command->m_a, (unsigned short)(int)command->m_d, command->m_c);
            break;
        }
    }
    RGE_Effects::applyEffect(effect, player);
}

// 0x856130
void TRIBE_Effects::applyTechEffects(short effect, WorldPlayer *player)
{
    RGE_Effect *entry = &m_effects[effect];
    for (int i = 0; i < entry->m_commandCount; i++) {
        RGE_Effect_Command *command = &entry->m_commands[i];
        switch (command->m_type) {
        case 'e':
            player->m_techTree->modifyTechCost(command->m_a, command->m_b, (unsigned short)(int)command->m_d,
                                               command->m_c);
            break;
        case 'f':
            if ((int)command->m_d != -1)
                player->disableTech((int)command->m_d, 0);
            break;
        case 'g':
            player->m_techTree->modifyTechTime(command->m_a, (unsigned short)(int)command->m_d, command->m_c);
            break;
        }
    }
}
